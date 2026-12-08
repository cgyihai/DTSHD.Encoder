#include "wav.h"
#include "enc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t rd32(const unsigned char *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t) p[3] << 24); }
static uint16_t rd16(const unsigned char *p) { return (uint16_t) (p[0] | (p[1] << 8)); }

static HANDLE open_read(const char *u8, DWORD flags) {
	wchar_t *w = u2w(u8);
	HANDLE h = CreateFileW(w, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, flags, NULL);
	free(w);
	return h;
}
static bool read_at(HANDLE h, int64_t off, void *buf, DWORD n) {
	LARGE_INTEGER li;
	li.QuadPart = off;
	if (!SetFilePointerEx(h, li, NULL, FILE_BEGIN)) return false;
	DWORD got = 0;
	return ReadFile(h, buf, n, &got, NULL) && got == n;
}

/* 轻量 RIFF/WAVE 头解析（WavInfo.TryRead） */
bool wav_read(const char *u8path, WavInfo *out) {
	memset(out, 0, sizeof *out);
	HANDLE h = open_read(u8path, 0);
	if (h == INVALID_HANDLE_VALUE) return false;
	LARGE_INTEGER sz;
	GetFileSizeEx(h, &sz);
	int64_t len = sz.QuadPart;
	unsigned char hd[12];
	bool ok = false;
	if (!read_at(h, 0, hd, 12) || rd32(hd) != 0x46464952 || rd32(hd + 8) != 0x45564157) goto done;
	int64_t pos = 12, data_bytes = 0;
	int byte_rate = 0;
	while (pos + 8 <= len) {
		unsigned char ch[8];
		if (!read_at(h, pos, ch, 8)) break;
		uint32_t id = rd32(ch), size = rd32(ch + 4);
		int64_t cstart = pos + 8;
		int64_t next = cstart + size + (size & 1);
		if (id == 0x20746d66) {
			unsigned char f[40];
			DWORD want = size < sizeof f ? size : (DWORD) sizeof f;
			if (want >= 16 && read_at(h, cstart, f, want)) {
				out->format_tag = rd16(f);
				out->channels = rd16(f + 2);
				out->sample_rate = (int) rd32(f + 4);
				byte_rate = (int) rd32(f + 8);
				out->bits = rd16(f + 14);
				if (out->format_tag == 0xFFFE && size >= 22 && want >= 32) {
					uint16_t cb = rd16(f + 16);
					if (cb >= 22) out->channel_mask = rd32(f + 20);
				}
			}
		} else if (id == 0x61746164) {
			data_bytes = (size == 0 || size == 0xFFFFFFFF) ? (len - cstart) : size;
		}
		if (next <= cstart || next > len) break;
		pos = next;
	}
	if (data_bytes > 0) {
		if (byte_rate <= 0 && out->sample_rate > 0 && out->channels > 0 && out->bits > 0) byte_rate = out->sample_rate * out->channels * (out->bits / 8);
		if (byte_rate > 0) out->seconds = (double) data_bytes / byte_rate;
	}
	ok = true;
done:
	CloseHandle(h);
	return ok;
}

void wav_fmt_ch(const WavInfo *w, char *b, size_t c) {
	if (w->channels <= 0) snprintf(b, c, "-");
	else if (w->channels == 1) snprintf(b, c, "M");
	else snprintf(b, c, "%d", w->channels);
}
void wav_fmt_bw(const WavInfo *w, char *b, size_t c) { if (w->bits > 0) snprintf(b, c, "%d", w->bits); else snprintf(b, c, "-"); }
void wav_fmt_fs(const WavInfo *w, char *b, size_t c) { if (w->sample_rate > 0) snprintf(b, c, "%d", w->sample_rate); else snprintf(b, c, "-"); }
void wav_fmt_dur(const WavInfo *w, char *b, size_t c) {
	if (w->seconds <= 0) { snprintf(b, c, "-"); return; }
	long long ms = (long long) (w->seconds * 1000.0);
	snprintf(b, c, "%02lld:%02lld:%02lld.%03lld", (ms / 3600000) % 24, (ms / 60000) % 60, (ms / 1000) % 60, ms % 1000);
}

/* =========================================================
 *  声道重排（WavChannelRemapper.cs）
 * ========================================================= */
#define MAXCH 16
typedef struct Order { char l[MAXCH][8]; int n; } Order;

static void wave_order(uint32_t mask, int channels, Order *o) {
	static const char *names[18] = {"L", "R", "C", "LFE", "BL", "BR", "FLC", "FRC", "BC", "SL", "SR", "TC", "TFL", "TFR", "TFC", "TBL", "TBR", "TBC"};
	o->n = 0;
	for (int i = 0; i < 32 && o->n < channels && o->n < MAXCH; i++) {
		if (!(mask & (1u << i))) continue;
		if (i < 18) strcpy(o->l[o->n++], names[i]);
		else snprintf(o->l[o->n++], 8, "ch%d", i);
	}
	if (o->n < channels) {
		o->n = 0;
		static const char *std[9][8] = {
			{0}, {"L"}, {"L", "R"}, {"L", "R", "C"}, {"L", "R", "C", "LFE"}, {"L", "R", "C", "LFE", "BL"},
			{"L", "R", "C", "LFE", "BL", "BR"}, {"L", "R", "C", "LFE", "BL", "BR", "BC"}, {"L", "R", "C", "LFE", "BL", "BR", "SL", "SR"}};
		if (channels >= 1 && channels <= 8) for (int i = 0; i < channels; i++) strcpy(o->l[o->n++], std[channels][i]);
	}
}

static void es_labels(int id, const char **es, const char **esb) {
	switch (id) {
	case CL_PA_71_LwRw: *es = "Lw"; *esb = "Rw"; break;
	case CL_PA_71_CsOh: *es = "Cs"; *esb = "Oh"; break;
	case CL_PA_71_CsCh: *es = "Cs"; *esb = "Ch"; break;
	case CL_PA_71_LhsRhs: *es = "Lhs"; *esb = "Rhs"; break;
	case CL_PA_71_LhRh: *es = "Lh"; *esb = "Rh"; break;
	default: *es = "Lsr"; *esb = "Rsr"; break;
	}
}
static void cfg_order(int id, Order *o) {
	const LayoutInfo *li = layout_by_id(id);
	bool lfe = li->lfe;
	o->n = 0;
#define ADD(x) strcpy(o->l[o->n++], x)
	switch (id) {
	case CL_SA_10_C: case CL_PA_10_C: ADD("L"); break;
	case CL_PA_11_C_LFE: ADD("L"); ADD("LFE"); break;
	case CL_SA_20_LoRo: case CL_PA_20_LoRo: ADD("L"); ADD("R"); break;
	case CL_PA_20_LtRt: ADD("Lt"); ADD("Rt"); break;
	case CL_PA_21_LtRt_LFE: ADD("Lt"); ADD("Rt"); ADD("LFE"); break;
	case CL_PA_21_LRLFE: ADD("L"); ADD("R"); ADD("LFE"); break;
	case CL_PA_30_LRS: case CL_PA_31_LRS_LFE: ADD("L"); ADD("R"); if (lfe) ADD("LFE"); ADD("S"); break;
	case CL_PA_30_LCR: case CL_PA_31_LCR_LFE: ADD("L"); ADD("R"); ADD("C"); if (lfe) ADD("LFE"); break;
	case CL_PA_40_LRLsRs: case CL_PA_41_LRLsRs_LFE: ADD("L"); ADD("R"); ADD("Ls"); ADD("Rs"); if (lfe) ADD("LFE"); break;
	case CL_PA_40_LCRS: case CL_PA_41_LCRS_LFE: ADD("L"); ADD("R"); ADD("C"); if (lfe) ADD("LFE"); ADD("S"); break;
	case CL_PA_50: case CL_PA_51: ADD("L"); ADD("R"); ADD("Ls"); ADD("Rs"); ADD("C"); if (lfe) ADD("LFE"); break;
	case CL_PA_60_ES_Matrix: case CL_PA_61_ES_Matrix: case CL_PA_60_ES_Discrete: case CL_PA_61_ES_Discrete:
		ADD("L"); ADD("R"); ADD("Ls"); ADD("Rs"); ADD("C"); if (lfe) ADD("LFE"); ADD("Cs"); break;
	default: {
		const char *es, *esb;
		es_labels(id, &es, &esb);
		ADD("L"); ADD("R"); ADD("Ls"); ADD("Rs"); ADD("C"); if (lfe) ADD("LFE"); ADD(es); ADD(esb);
	}
	}
#undef ADD
}
static int find_ch(const Order *o, const char *l) {
	for (int i = 0; i < o->n; i++) if (_stricmp(o->l[i], l) == 0) return i;
	return -1;
}
static void remap_order(const Order *wave, const Order *cfg, int *out) {
	for (int i = 0; i < cfg->n; i++) {
		const char *t = cfg->l[i];
		int idx = find_ch(wave, t);
		if (idx < 0) {
			if (!strcmp(t, "Lsr")) idx = find_ch(wave, "BL");
			else if (!strcmp(t, "Rsr")) idx = find_ch(wave, "BR");
			else if (!strcmp(t, "Ls")) idx = find_ch(wave, "SL");
			else if (!strcmp(t, "Rs")) idx = find_ch(wave, "SR");
			else if (!strcmp(t, "Cs")) idx = find_ch(wave, "BC");
			else if (!strcmp(t, "Oh")) idx = find_ch(wave, "TC");
		}
		out[i] = idx >= 0 ? idx : i;
	}
}

bool wav_needs_remap(const char *path, int layout_id) {
	WavInfo wi;
	if (!wav_read(path, &wi)) return false;
	Order cfg, wave;
	cfg_order(layout_id, &cfg);
	if (cfg.n == 0 || wi.channels != cfg.n) return false;
	wave_order(wi.channel_mask, wi.channels, &wave);
	if (wave.n != cfg.n) return false;
	int map[MAXCH];
	remap_order(&wave, &cfg, map);
	for (int i = 0; i < cfg.n; i++) if (map[i] != i) return true;
	return false;
}

char *wav_diagnostic(const char *path, int layout_id) {
	WavInfo wi;
	if (!wav_read(path, &wi)) return sdup("解析失败");
	Order wave, cfg;
	wave_order(wi.channel_mask, wi.channels, &wave);
	cfg_order(layout_id, &cfg);
	int map[MAXCH] = {0};
	if (cfg.n) remap_order(&wave, &cfg, map);
	Sb s; sb_init(&s);
	sb_printf(&s, "channels=%d, formatTag=0x%04X, channelMask=0x%X, layout=%d, waveOrder=[", wi.channels, wi.format_tag, wi.channel_mask, layout_id);
	for (int i = 0; i < wave.n; i++) sb_printf(&s, "%s%s", i ? "," : "", wave.l[i]);
	sb_puts(&s, "], cfgOrder=[");
	for (int i = 0; i < cfg.n; i++) sb_printf(&s, "%s%s", i ? "," : "", cfg.l[i]);
	sb_puts(&s, "], remap=[");
	for (int i = 0; i < cfg.n; i++) sb_printf(&s, "%s%d", i ? "," : "", map[i]);
	sb_puts(&s, "]");
	return sb_take(&s);
}

static void wr32(unsigned char *p, uint32_t v) { p[0] = (unsigned char) v; p[1] = (unsigned char) (v >> 8); p[2] = (unsigned char) (v >> 16); p[3] = (unsigned char) (v >> 24); }
static void wr16(unsigned char *p, uint16_t v) { p[0] = (unsigned char) v; p[1] = (unsigned char) (v >> 8); }

/* 流式重排：重写 fmt 为 WAVE_FORMAT_PCM（去掉 dwChannelMask）。返回临时文件路径；无需重排返回 NULL（err 为空）。 */
char *wav_remap_to_temp(const char *path, int layout_id, WavProgressFn cb, void *ud, char *err, size_t errcap) {
	err[0] = 0;
	WavInfo wi;
	if (!wav_read(path, &wi)) { snprintf(err, errcap, "不是有效的 WAV 文件"); return NULL; }
	int channels = wi.channels;
	Order cfg, wave;
	cfg_order(layout_id, &cfg);
	if (cfg.n == 0 || channels != cfg.n) return NULL;
	wave_order(wi.channel_mask, channels, &wave);
	int order[MAXCH];
	remap_order(&wave, &cfg, order);
	bool need = false;
	for (int i = 0; i < cfg.n; i++) if (order[i] != i) need = true;
	if (!need) return NULL;

	int bits = wi.bits > 0 ? wi.bits : 16;
	int bps = bits / 8, block = channels * bps;
	HANDLE src = open_read(path, FILE_FLAG_SEQUENTIAL_SCAN);
	if (src == INVALID_HANDLE_VALUE) { snprintf(err, errcap, "无法打开源文件"); return NULL; }
	LARGE_INTEGER sz;
	GetFileSizeEx(src, &sz);
	int64_t flen = sz.QuadPart, pos = 12, data_pos = -1, data_size = 0;
	while (pos + 8 <= flen) {
		unsigned char ch[8];
		if (!read_at(src, pos, ch, 8)) break;
		uint32_t id = rd32(ch), size = rd32(ch + 4);
		int64_t cstart = pos + 8;
		if (id == 0x61746164) { data_pos = cstart; data_size = (size == 0 || size == 0xFFFFFFFF) ? flen - cstart : size; }
		int64_t next = cstart + size + (size & 1);
		if (next <= cstart || next > flen) break;
		pos = next;
	}
	if (data_pos < 0) { CloseHandle(src); snprintf(err, errcap, "找不到 data chunk"); return NULL; }

	wchar_t tmpdir[MAX_PATH], tmpname[MAX_PATH + 64];
	GetTempPathW(MAX_PATH, tmpdir);
	GUID g;
	CoCreateGuid(&g);
	_snwprintf(tmpname, MAX_PATH + 64, L"%sdts_remap_%08lx%04x%04x.wav", tmpdir, g.Data1, g.Data2, g.Data3);
	HANDLE dst = CreateFileW(tmpname, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
	if (dst == INVALID_HANDLE_VALUE) { CloseHandle(src); snprintf(err, errcap, "无法创建临时文件"); return NULL; }

	unsigned char hdr[44];
	memcpy(hdr, "RIFF", 4);
	wr32(hdr + 4, (uint32_t) (4 + 8 + 16 + 8 + data_size));
	memcpy(hdr + 8, "WAVEfmt ", 8);
	wr32(hdr + 16, 16);
	wr16(hdr + 20, 1);
	wr16(hdr + 22, (uint16_t) channels);
	wr32(hdr + 24, (uint32_t) wi.sample_rate);
	wr32(hdr + 28, (uint32_t) (wi.sample_rate * block));
	wr16(hdr + 32, (uint16_t) block);
	wr16(hdr + 34, (uint16_t) bits);
	memcpy(hdr + 36, "data", 4);
	wr32(hdr + 40, data_size > 0xFFFFFFFFll ? 0xFFFFFFFFu : (uint32_t) data_size);
	DWORD put = 0;
	WriteFile(dst, hdr, 44, &put, NULL);

	int frames_per = 1048576 / block;
	if (frames_per < 8192) frames_per = 8192;
	size_t bufsz = (size_t) frames_per * block;
	unsigned char *rb = (unsigned char *) malloc(bufsz), *wb = (unsigned char *) malloc(bufsz);
	LARGE_INTEGER li;
	li.QuadPart = data_pos;
	SetFilePointerEx(src, li, NULL, FILE_BEGIN);
	int64_t remaining = data_size, processed = 0;
	int last_pct = -1;
	bool fail = false;
	while (remaining > 0 && rb && wb) {
		DWORD to_read = (DWORD) (remaining < (int64_t) bufsz ? remaining : (int64_t) bufsz), got = 0, total = 0;
		while (total < to_read) {
			if (!ReadFile(src, rb + total, to_read - total, &got, NULL) || got == 0) break;
			total += got;
		}
		if (total == 0) break;
		int frames = (int) (total / block);
		int actual = frames * block;
		for (int f = 0; f < frames; f++) {
			const unsigned char *s = rb + (size_t) f * block;
			unsigned char *d = wb + (size_t) f * block;
			for (int c = 0; c < channels; c++) memcpy(d + c * bps, s + order[c] * bps, (size_t) bps);
		}
		if (actual && !WriteFile(dst, wb, (DWORD) actual, &put, NULL)) { fail = true; break; }
		remaining -= actual;
		processed += actual;
		if (total < to_read || actual == 0) break;
		int pct = (int) (processed * 100 / data_size);
		if (pct != last_pct && (pct & 1) == 0) { if (cb) cb(ud, pct); last_pct = pct; }
	}
	if (cb) cb(ud, 100);
	free(rb); free(wb);
	CloseHandle(src);
	CloseHandle(dst);
	char *out = w2u(tmpname);
	if (fail) { snprintf(err, errcap, "写入临时文件失败"); DeleteFileW(tmpname); free(out); return NULL; }
	return out;
}
