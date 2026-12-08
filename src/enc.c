#include "enc.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* =========================================================
 *  声道布局表（与 Models/Enums.cs ChannelLayouts.All 完全一致）
 * ========================================================= */
#define LI(id, mc, lfe, disp, props, key, labels) {id, mc, lfe, disp, props, key, labels}
const LayoutInfo kLayouts[LAYOUT_COUNT] = {
	LI(1, 1, false, "1.0 - Mono (LBR)", "C_LBR.properties", "C", "C"),
	LI(2, 2, false, "2.0 - Stereo (LBR)", "L_R_LBR.properties", "L_R", "Lo Ro"),
	LI(3, 5, true, "5.1 - L, R, C, LFE, Ls, Rs (LBR)", "L_R_C_LFE_Ls_Rs_LBR.properties", "L_C_R_Ls_Rs", "L R C LFE Ls Rs"),
	LI(4, 1, false, "1.0 - C (Mono)", "C.properties", "C", "C"),
	LI(5, 1, true, "1.1 - C, LFE", "C_LFE.properties", "C", "C LFE"),
	LI(6, 2, false, "2.0 - Lt, Rt", "Lt_Rt.properties", "Lt_Rt", "Lt Rt"),
	LI(7, 2, false, "2.0 - L, R", "L_R.properties", "L_R", "Lo Ro"),
	LI(8, 2, true, "2.1 - Lt, Rt, LFE", "Lt_Rt.properties", "Lt_Rt", "Lt Rt LFE"),
	LI(9, 2, true, "2.1 - L, R, LFE", "L_R_LFE.properties", "L_R", "L R LFE"),
	LI(10, 3, false, "3.0 - L, R, S", "L_R_S.properties", "L_R_S", "L R S"),
	LI(11, 3, false, "3.0 - L, C, R", "L_C_R.properties", "L_C_R", "L C R"),
	LI(12, 3, true, "3.1 - L, R, S, LFE", "L_R_S_LFE.properties", "L_R_S", "L R S LFE"),
	LI(13, 3, true, "3.1 - L, C, R, LFE", "L_C_R_LFE.properties", "L_C_R", "L C R LFE"),
	LI(14, 4, false, "4.0 - L, C, R, S", "L_C_R_S.properties", "L_C_R_S", "L C R S"),
	LI(15, 4, false, "4.0 - L, R, Ls, Rs", "L_R_Ls_Rs.properties", "L_R_Ls_Rs", "L R Ls Rs"),
	LI(16, 4, true, "4.1 - L, C, R, S, LFE", "L_C_R_S_LFE.properties", "L_C_R_S", "L C R S LFE"),
	LI(17, 4, true, "4.1 - L, R, Ls, Rs, LFE", "L_R_Ls_Rs_LFE.properties", "L_R_Ls_Rs", "L R Ls Rs LFE"),
	LI(18, 5, false, "5.0 - L, R, C, Ls, Rs", "L_R_C_Ls_Rs.properties", "L_C_R_Ls_Rs", "L R C Ls Rs"),
	LI(19, 5, true, "5.1 - L, R, C, LFE, Ls, Rs", "L_R_C_LFE_Ls_Rs.properties", "L_C_R_Ls_Rs", "L R C LFE Ls Rs"),
	LI(20, 6, false, "6.0 ES Matrix - L, R, C, Ls, Rs, Cs", "L_R_C_Ls_Rs_Cs_60_ES_Matrix.properties", "L_C_R_Ls_Rs_Cs_ES_Matrix", "L R C Ls Rs Cs"),
	LI(21, 6, true, "6.1 ES Matrix - L, R, C, LFE, Ls, Rs, Cs", "L_R_C_LFE_Ls_Rs_Cs_61_ES_Matrix.properties", "L_C_R_Ls_Rs_Cs_ES_Matrix", "L R C LFE Ls Rs Cs"),
	LI(22, 6, false, "6.0 ES Discrete - L, R, C, Ls, Rs, Cs", "L_R_C_Ls_Rs_Cs_60_ES_Matrix.properties", "L_C_R_Ls_Rs_Cs_ES_Discrete", "L R C Ls Rs Cs"),
	LI(23, 6, true, "6.1 ES Discrete - L, R, C, LFE, Ls, Rs, Cs", "L_R_C_LFE_Ls_Rs_Cs_61_ES_Discrete.properties", "L_C_R_Ls_Rs_Cs_ES_Discrete", "L R C LFE Ls Rs Cs"),
	LI(24, 7, false, "7.0 - L, R, C, Lss, Rss, Lsr, Rsr", "L_R_C_Lss_Rss_Lsr_Rsr.properties", "L_C_R_Lss_Rss_Lsr_Rsr", "L R C Lss Rss Lsr Rsr"),
	LI(25, 7, true, "7.1 - L, R, C, LFE, Ls, Rs, Lw, Rw", "L_R_C_LFE_Ls_Rs_Lw_Rw.properties", "L_C_R_Ls_Rs_Lw_Rw", "L R C LFE Ls Rs Lw Rw"),
	LI(26, 7, true, "7.1 - L, R, C, LFE, Ls, Rs, Cs, Oh", "L_R_C_LFE_Ls_Rs_Cs_Oh.properties", "L_C_R_Ls_Rs_Cs_Oh", "L R C LFE Ls Rs Cs Oh"),
	LI(27, 7, true, "7.1 - L, R, C, LFE, Ls, Rs, Cs, Ch", "L_R_C_LFE_Ls_Rs_Cs_Ch.properties", "L_C_R_Ls_Rs_Cs_Ch", "L R C LFE Ls Rs Cs Ch"),
	LI(28, 7, true, "7.1 - L, R, C, LFE, Ls, Rs, Lsr, Rsr", "L_R_C_LFE_Ls_Rs_Lsr_Rsr.properties", "L_C_R_Ls_Rs_Lsr_Rsr", "L R C LFE Ls Rs Lsr Rsr"),
	LI(29, 7, true, "7.1 - L, R, C, LFE, Ls, Rs, Lhs, Rhs", "L_R_C_LFE_Ls_Rs_Lhs_Rhs.properties", "L_C_R_Ls_Rs_Lhs_Rhs", "L R C LFE Ls Rs Lhs Rhs"),
	LI(30, 7, true, "7.1 - L, R, C, LFE, Ls, Rs, Lh, Rh", "L_R_C_LFE_Ls_Rs_Lh_Rh.properties", "L_C_R_Ls_Rs_Lh_Rh", "L R C LFE Ls Rs Lh Rh"),
	LI(31, 7, true, "7.1 - L, R, C, LFE, Lss, Rss, Lsr, Rsr", "L_R_C_LFE_Lss_Rss_Lsr_Rsr.properties", "L_C_R_Lss_Rss_Lsr_Rsr", "L R C LFE Lss Rss Lsr Rsr"),
};

const LayoutInfo *layout_by_id(int id) {
	for (int i = 0; i < LAYOUT_COUNT; i++) if (kLayouts[i].id == id) return &kLayouts[i];
	return &kLayouts[18];
}
int layout_index_by_id(int id) {
	for (int i = 0; i < LAYOUT_COUNT; i++) if (kLayouts[i].id == id) return i;
	return 18;
}
bool layout_is_matrix(int id) { return id == CL_PA_60_ES_Matrix || id == CL_PA_61_ES_Matrix; }
bool layout_is_lbr(int id) { return id == CL_SA_10_C || id == CL_SA_20_LoRo || id == CL_SA_51; }

int layout_labels(const LayoutInfo *l, char out[][8], int cap) {
	int n = 0;
	const char *p = l->labels;
	while (*p && n < cap) {
		while (*p == ' ') p++;
		int k = 0;
		while (*p && *p != ' ' && k < 7) out[n][k++] = *p++;
		out[n][k] = 0;
		if (k) n++;
	}
	return n;
}

static bool is_core_label(const char *t) { return !strcmp(t, "L") || !strcmp(t, "R") || !strcmp(t, "C") || !strcmp(t, "LFE"); }

/* CfgChannelOrder：L,R,核心环绕对,C,LFE,扩展声道(xch) */
int layout_cfg_order(const LayoutInfo *l, char out[][8], int cap) {
	char tok[12][8];
	int n = layout_labels(l, tok, 12);
	char sur[12][8];
	int ns = 0;
	bool hasL = false, hasR = false, hasC = false, hasLFE = false;
	for (int i = 0; i < n; i++) {
		if (!strcmp(tok[i], "L")) hasL = true;
		else if (!strcmp(tok[i], "R")) hasR = true;
		else if (!strcmp(tok[i], "C")) hasC = true;
		else if (!strcmp(tok[i], "LFE")) hasLFE = true;
		if (!is_core_label(tok[i])) strcpy(sur[ns++], tok[i]);
	}
	int m = 0;
	if (hasL) strcpy(out[m++], "L");
	if (hasR) strcpy(out[m++], "R");
	for (int i = 0; i < ns && i < 2; i++) strcpy(out[m++], sur[i]);
	if (hasC) strcpy(out[m++], "C");
	if (hasLFE) strcpy(out[m++], "LFE");
	for (int i = 2; i < ns; i++) strcpy(out[m++], sur[i]);
	(void) cap;
	return m;
}

const char *kDestFormats[5] = {"Blu-ray Disc (.dtshd)", "BD Secondary Audio (.dtshd)", "DVD (.cpt)", "DTS Music Disc (.wav)", "Digital Delivery (.dtshd)"};
const char *kStreamTypes[6] = {"DTS-HD Master Audio", "DTS-HD High Res", "DTS Digital Surround", "DTS Digital Surround ES", "DTS 96/24", "DTS-HD LBR (Express)"};
const char *kEncodeTypes[4] = {"Lossless and Core", "Lossless Only", "Core Encode", "LBR"};
const int   kSampleRates[6] = {44100, 48000, 88200, 96000, 176400, 192000};
const int   kBitWidths[2] = {16, 24};
const int   kCoreBitRates[6] = {768, 960, 1152, 1280, 1411, 1509};
const char *kFrameRates[7] = {"23.976", "24", "25", "29.97", "29.97 Drop", "30", "30 Drop"};
const char *kPaFades[9] = {"0.0", "0.5", "1.0", "1.5", "2.0", "2.5", "3.0", "4.0", "5.0"};

void es_defaults(EncodeSettings *s) {
	memset(s, 0, sizeof *s);
	s->dest_format = DF_BD;
	s->layout = CL_PA_51;
	s->sample_rate = 48000; s->bit_width = 24; s->bit_rate = 1509; s->core_bit_width = 24; s->core_sample_rate = 48000;
	strcpy(s->save_name, "output");
	strcpy(s->file_type, ".dtshd");
	strcpy(s->frame_rate, "30");
	strcpy(s->tc_start, "00:00:00:00"); strcpy(s->tc_end, "00:00:00:00");
	strcpy(s->tc_from, "00:00:00:00"); strcpy(s->tc_to, "00:00:00:00"); strcpy(s->tc_ref, "00:00:00:00");
	s->encode_entire = true; s->is_lossless = true; s->use_lfe = true; s->wide_remap = true; s->mt_bd = true; s->auto_pbr = true;
	s->dialnorm = -31;
	static const char *d20[DM20_N] = {"3.0", "INF", "INF", "3.0", "6.0", "6.0", "INF", "INF", "6.0", "INF", "INF", "6.0"};
	for (int i = 0; i < DM20_N; i++) strcpy(s->d20[i], d20[i]);
	static const char *d51[DM51_N] = {"3.0", "INF", "INF", "3.0", "INF", "INF", "3.0", "INF", "INF", "3.0", "INF", "INF", "3.0", "3.0", "INF", "3.0", "INF", "3.0"};
	for (int i = 0; i < DM51_N; i++) strcpy(s->d51[i], d51[i]);
	strcpy(s->pa_primary, "INF"); strcpy(s->pa_fade_down, "0"); strcpy(s->pa_fade_up, "0");
	strcpy(s->aaf_unison, "0"); strcpy(s->aaf_lf, "0"); strcpy(s->aaf_rf, "0"); strcpy(s->aaf_c, "0");
	strcpy(s->aaf_ls, "0"); strcpy(s->aaf_rs, "0"); strcpy(s->aaf_lfe, "0");
	strcpy(s->pan_lf, "0"); strcpy(s->pan_rf, "0"); strcpy(s->pan_c, "0"); strcpy(s->pan_ls, "0"); strcpy(s->pan_rs, "0");
	strcpy(s->mono_l, "0"); strcpy(s->mono_r, "0"); strcpy(s->mono_c, "0"); strcpy(s->mono_ls, "0"); strcpy(s->mono_rs, "0");
	strcpy(s->mono_lfe, "INF");
}

/* =========================================================
 *  CfgWriter（精确移植自 Services/CfgWriter.cs）
 * ========================================================= */
typedef struct Cw {
	Sb                    sb;
	const EncodeSettings *s;
} Cw;

static void wl(Cw *w, const char *line) { sb_puts(&w->sb, line); sb_putc(&w->sb, '\n'); }
static void wlf(Cw *w, const char *fmt, ...) {
	char buf[1024];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof buf, fmt, ap);
	va_end(ap);
	wl(w, buf);
}
static void nl(Cw *w) { sb_putc(&w->sb, '\n'); }
static void begin_core(Cw *w) { wl(w, "BEGIN CHSETOBJ core"); }
static void begin_core2(Cw *w) { wl(w, "BEGIN CHSETOBJ core2"); }
static void begin_xch(Cw *w) { wl(w, "BEGIN CHSETOBJ xch"); }
static void end_core(Cw *w) { wl(w, "END CHSETOBJ"); nl(w); }
static void write_rates(Cw *w) { wlf(w, "\tBITWIDTH = %d", w->s->bit_width); wlf(w, "\tSAMPLERATE = %d", w->s->sample_rate); }
static void print_lfe(Cw *w) { if (w->s->use_lfe) wl(w, "\tCHANNEL lfe DTS_CHCFG_LFE_1"); }
static void print_es_phase(Cw *w) { if (w->s->es_phase && !w->s->is_lossless) wl(w, "\tCHANNEL es DTS_CHCFG_SRRD_CENTER"); }

static long long bitrate_bps(const EncodeSettings *s) { return s->bit_rate < 100000 ? (long long) s->bit_rate * 1000 : s->bit_rate; }

static void build_lossy(Cw *w) {
	const EncodeSettings *s = w->s;
	if (s->is_dece && s->is_lossless && s->bit_rate == 0) return;
	wl(w, "BEGIN LOSSY");
	wlf(w, "\tBITRATE = %lld", bitrate_bps(s));
	if (s->es_phase && !s->is_lossless) wl(w, "\tES_PHASE_SHIFT");
	if (s->premixed) wl(w, "\tPRE_MIXED_ES");
	if (s->is_secondary || s->mt_bd_secondary) wl(w, "\tSECONDARY_AUDIO");
	if (s->atten_rear) wl(w, "\tATTENUATE_REAR_CH");
	if (s->use9624) wl(w, "\tENABLE_CORE_X96_XLL_COMBO");
	wl(w, "END LOSSY");
	nl(w);
}
static void build_lossless(Cw *w) {
	const EncodeSettings *s = w->s;
	if (!s->is_lossless) return;
	wl(w, "BEGIN LOSSLESS");
	if (!s->wide_remap && s->embedded_dmx && s->is_lossless) wl(w, "\t EMBED_STEREO");
	wl(w, "END LOSSLESS");
	nl(w);
}
static void build_lbr(Cw *w) { wl(w, "BEGIN LBR"); wl(w, "END LBR"); nl(w); }
static void build_lbr_data(Cw *w) {
	const EncodeSettings *s = w->s;
	wl(w, "BEGIN LBR");
	wlf(w, "\tBITRATE = %lld", bitrate_bps(s));
	if (s->es_phase && !s->is_lossless) wl(w, "\tES_PHASE_SHIFT");
	if (s->premixed) wl(w, "\tPRE_MIXED_ES");
	if (s->is_secondary || s->mt_bd_secondary) wl(w, "\tSECONDARY_AUDIO");
	if (s->express_dialog) wl(w, "\tBAND_LIMIT_RATIO = 0.5");
	if (s->is_dece && s->embedded_dmx) wl(w, "\tLBR_EMBED_STEREO");
	wl(w, "END LBR");
	nl(w);
}

static void write_media_type(Cw *w) {
	const EncodeSettings *s = w->s;
	if (s->mt_dvd) wl(w, "\tMEDIA_TYPE = DVDVideo");
	else if (s->mt_cd) wl(w, "\tMEDIA_TYPE = CD");
	else if (s->mt_bd) wl(w, "\tMEDIA_TYPE = BD");
	else if (s->mt_bd_secondary) wl(w, "\tMEDIA_TYPE = BD");
	else if (s->is_dece) wl(w, s->is_express ? "\tMEDIA_TYPE = DTSHD_INTERNAL_TEST" : "\tMEDIA_TYPE = BD");
}
static void handle_prm_scale(Cw *w) {
	const EncodeSettings *s = w->s;
	if (!s->use_aaf) return;
	const LayoutInfo *li = layout_by_id(s->layout);
	bool multiple = (li->main_ch == 1 && s->aaf_pan_active) || s->aaf_independent;
	wl(w, multiple ? "\tMULTIPLE_PRM_SCALE" : "\tSINGLE_PRM_SCALE");
}
static void build_package(Cw *w, bool core2, bool xch) {
	const EncodeSettings *s = w->s;
	wl(w, "BEGIN PACKAGE");
	if (s->saturation) wl(w, "\tTEST_DOWNMIX_SATURATION");
	wl(w, "\tcore");
	if (core2) wl(w, "\tcore2");
	if (xch) wl(w, "\txch");
	if (s->use_dialnorm) wlf(w, "\tDIALOGNORM = %d", s->dialnorm);
	write_media_type(w);
	wlf(w, "\tTIMECODE START = %s", s->encode_entire ? s->tc_start : s->tc_from);
	char fr[16];
	strncpy(fr, s->frame_rate, sizeof fr - 1);
	fr[sizeof fr - 1] = 0;
	for (char *c = fr; *c; c++) *c = (char) toupper((unsigned char) *c);
	wlf(w, "\tTIMECODE RATE = %s", fr);
	if (s->use_ref_tc) wlf(w, "\tTIMECODE REF = %s", s->tc_ref);
	handle_prm_scale(w);
	wl(w, "END PACKAGE");
	nl(w);
}
static void pkg_core(Cw *w) { build_package(w, false, false); }
static void pkg_core_xch(Cw *w) { build_package(w, false, true); }
static void pkg_core_core2(Cw *w) { build_package(w, true, false); }
static void pkg_all(Cw *w) { build_package(w, true, true); }

static void do_program_info(Cw *w) {
	wl(w, ""); wl(w, "BEGIN FILEINFO");
	wlf(w, "\t%s", w->s->program_info);
	wl(w, "END FILEINFO"); wl(w, "");
}

static void declare_mixmatrix(Cw *w) { wl(w, ""); wl(w, "BEGIN MIXCONFIG"); wl(w, "\tMixMatrix0"); wl(w, "END MIXCONFIG"); wl(w, ""); }

static const char *pa_primary_value(const EncodeSettings *s, char *buf) {
	if (_stricmp(s->pa_primary, "INF") == 0) return strcpy(buf, "40.0");
	char *end = NULL;
	float f = strtof(s->pa_primary, &end);
	if (end == s->pa_primary || *end) return strcpy(buf, "40.0");
	if (f > 40.0f) f = 40.0f;
	sprintf(buf, "%.1f", f);
	return buf;
}

/* ---- 下混矩阵 ---- */
static void handle_dmx_stereo(Cw *w) {
	const EncodeSettings *s = w->s;
	if (!s->dmx20) return;
	const char (*d)[16] = s->d20;
	bool lfe = s->use_lfe;
	bool emb = s->embedded_dmx && s->is_lossless;
	wl(w, "");
	wl(w, "BEGIN MATRIX dmx_to_stereo");
	if (lfe) {
		if (emb) {
			wl(w, "\tINPUT\t\t\tsr\tsl\tlfe\tc");
			wlf(w, "\tl=\t\t%s\t%s\t%s\t%s\t%s", d[DM20_LA], d[DM20_RSA], d[DM20_LSA], d[DM20_LFEA], d[DM20_CA]);
			wlf(w, "\tr=\t\t%s\t%s\t%s\t%s\t%s", d[DM20_RB], d[DM20_RSB], d[DM20_LSB], d[DM20_LFEB], d[DM20_CB]);
		} else {
			const char *n1 = s->dmx_ltrt ? "Lt" : "Lo", *n2 = s->dmx_ltrt ? "Rt" : "Ro";
			wl(w, "\tINPUT\t\tr\tl\tsr\tsl\tlfe\tc");
			wlf(w, "\t%s=\t\t%s\t%s\t%s\t%s\t%s\t%s", n1, d[DM20_RA], d[DM20_LA], d[DM20_RSA], d[DM20_LSA], d[DM20_LFEA], d[DM20_CA]);
			wlf(w, "\t%s=\t\t%s\t%s\t%s\t%s\t%s\t%s", n2, d[DM20_RB], d[DM20_LB], d[DM20_RSB], d[DM20_LSB], d[DM20_LFEB], d[DM20_CB]);
		}
	} else {
		if (emb) {
			wl(w, "\tINPUT\t\t\tsr\tsl\tc");
			wlf(w, "\tl=\t\t%s\t%s\t%s\t%s", d[DM20_LA], d[DM20_RSA], d[DM20_LSA], d[DM20_CA]);
			wlf(w, "\tr=\t\t%s\t%s\t%s\t%s", d[DM20_RB], d[DM20_RSB], d[DM20_LSB], d[DM20_CB]);
		} else {
			const char *n1 = s->dmx_ltrt ? "Lt" : "Lo", *n2 = s->dmx_ltrt ? "Rt" : "Ro";
			wl(w, "\tINPUT\t\tr\tl\tsr\tsl\tc");
			wlf(w, "\t%s=\t\t%s\t%s\t%s\t%s\t%s", n1, d[DM20_RA], d[DM20_LA], d[DM20_RSA], d[DM20_LSA], d[DM20_CA]);
			wlf(w, "\t%s=\t\t%s\t%s\t%s\t%s\t%s", n2, d[DM20_RB], d[DM20_LB], d[DM20_RSB], d[DM20_LSB], d[DM20_CB]);
		}
	}
	wl(w, "END MATRIX");
	wl(w, "");
}

/* 通用 5.1 下混矩阵：name 为矩阵名；n_xch=1(6.x) 或 2(7.x)；lfe 决定是否输出 lfe 行 */
static void setup_to51(Cw *w, const char *name, int nxch, bool lfe, bool cur) {
	const EncodeSettings *s = w->s;
	const char (*c)[16] = s->d51;
	wl(w, ""); wlf(w, "BEGIN MATRIX %s", name);
	/* 行顺序（与原实现一致）：r, l, sr, sl, [lfe], c */
	struct { const char *n; int ch; } rows[6] = {{"r", CH51_R}, {"l", CH51_L}, {"sr", CH51_RS}, {"sl", CH51_LS}, {"lfe", CH51_LFE}, {"c", CH51_C}};
	if (!cur) wl(w, nxch == 2 ? "\tINPUT\t\tes\tesb" : "\tINPUT\t\tes");
	else if (nxch == 2) wl(w, lfe ? "\tINPUT\t\t\tes\tesb" : "\tINPUT\t\tes\tesb");
	else wl(w, lfe ? "\tINPUT\t\t\tes" : "\tINPUT\t\tes");
	for (int i = 0; i < 6; i++) {
		if (rows[i].ch == CH51_LFE && !lfe) continue;
		int ch = rows[i].ch;
		char line[256];
		if (!cur) {
			if (nxch == 2) snprintf(line, sizeof line, "\t%s=\t\t%s\t%s", rows[i].n, c[DM51(ch, 1)], c[DM51(ch, 2)]);
			else snprintf(line, sizeof line, "\t%s=\t\t%s", rows[i].n, c[DM51(ch, 1)]);
		} else {
			if (nxch == 2) snprintf(line, sizeof line, "\t%s=\t\t%s\t%s\t%s", rows[i].n, c[DM51(ch, 0)], c[DM51(ch, 1)], c[DM51(ch, 2)]);
			else snprintf(line, sizeof line, "\t%s=\t\t%s\t%s", rows[i].n, c[DM51(ch, 0)], c[DM51(ch, 1)]);
		}
		/* lfe 行在原实现里的位置：6.1/7.1 在 sl 之后、c 之前 */
		wl(w, line);
	}
	wl(w, "END MATRIX"); wl(w, "");
}

static void handle_dmx_51(Cw *w) {
	const EncodeSettings *s = w->s;
	if (!s->dmx51 || s->is51_es) return;
	const LayoutInfo *li = layout_by_id(s->layout);
	int mc = li->main_ch;
	bool matrix = layout_is_matrix(s->layout);
	if (mc == 6 && li->lfe && !matrix) setup_to51(w, "six_one_to_five_one", 1, true, s->use_current);
	else if (mc == 6 && !li->lfe && !matrix) setup_to51(w, "six_zero_to_five_one", 1, false, s->use_current);
	else if (mc == 7 && li->lfe) setup_to51(w, "seven_one_to_five_one", 2, true, s->use_current);
	else if (mc == 7 && !li->lfe) setup_to51(w, "seven_zero_to_five_one", 2, false, s->use_current);
}

static void manage_loro_dmx(Cw *w) {
	const EncodeSettings *s = w->s;
	if (!s->dmx20) return;
	const LayoutInfo *li = layout_by_id(s->layout);
	int mc = li->main_ch;
	if (mc >= 5) return;
	const char (*d)[16] = s->d20;
	bool lfe = s->use_lfe;
	const char *disp = li->display;
	char head[128] = "\tINPUT\t\tl\tr\t", lrow[128], rrow[128];
	snprintf(lrow, sizeof lrow, "\tl=\t\t%s\t%s\t", d[DM20_LA], d[DM20_LB]);
	snprintf(rrow, sizeof rrow, "\tr=\t\t%s\t%s\t", d[DM20_RA], d[DM20_RB]);
	wl(w, "");
	wl(w, "BEGIN MATRIX StereoDmixMatrix");
	if (mc == 3) {
		bool hasC = strstr(disp, "L, C, R") != NULL;
		strcat(head, hasC ? "c" : "es");
		strcat(lrow, hasC ? d[DM20_CA] : d[DM20_LSA]);
		strcat(rrow, hasC ? d[DM20_CB] : d[DM20_LSB]);
		strcat(head, "\t"); strcat(lrow, "\t"); strcat(rrow, "\t");
	} else if (mc == 4) {
		bool hasC = strstr(disp, "L, C, R, S") != NULL;
		strcat(head, hasC ? "c\tes" : "sl\tsr");
		char t[64];
		snprintf(t, sizeof t, hasC ? "%s\t%s" : "%s\t%s", hasC ? d[DM20_CA] : d[DM20_LSA], hasC ? d[DM20_LSA] : d[DM20_RSA]);
		strcat(lrow, t);
		snprintf(t, sizeof t, "%s\t%s", hasC ? d[DM20_CB] : d[DM20_LSB], hasC ? d[DM20_LSB] : d[DM20_RSB]);
		strcat(rrow, t);
		strcat(head, "\t"); strcat(lrow, "\t"); strcat(rrow, "\t");
	}
	if (lfe) { strcat(head, "lfe"); strcat(lrow, d[DM20_LFEA]); strcat(rrow, d[DM20_LFEB]); }
	wl(w, head);
	wl(w, "");
	wl(w, lrow);
	wl(w, rrow);
	wl(w, "END MATRIX");
	wl(w, "");
}

/* ---- MixMatrix0 系列 ---- */
static void do_mono_mixmatrix(Cw *w) {
	const EncodeSettings *s = w->s;
	char prm[32];
	pa_primary_value(s, prm);
	wl(w, ""); wl(w, "BEGIN MATRIX MixMatrix0");
	wl(w, "\tINPUT\t\t\t\t\tc");
	wlf(w, "\tDTS_CHCFG_LEFT=\t\t%s\t%s", prm, s->mono_l);
	wlf(w, "\tDTS_CHCFG_RIGHT=\t\t%s\t%s", prm, s->mono_r);
	wlf(w, "\tDTS_CHCFG_CENTER=\t\t%s\t%s", prm, s->mono_c);
	wlf(w, "\tDTS_CHCFG_SRRD_LEFT=\t%s\t%s", prm, s->mono_ls);
	wlf(w, "\tDTS_CHCFG_SRRD_RIGHT=\t%s\t%s", prm, s->mono_rs);
	wlf(w, "\tDTS_CHCFG_LFE_1=\t\t%s\tINF", prm);
	wl(w, "END MATRIX"); wl(w, "");
}
static void do_20_mixmatrix(Cw *w) {
	char prm[32];
	pa_primary_value(w->s, prm);
	wl(w, ""); wl(w, "BEGIN MATRIX MixMatrix0");
	wl(w, "\tINPUT\t\t\t\t\tl\tr");
	wlf(w, "\tDTS_CHCFG_LEFT=\t\t%s\t0.0\tINF", prm);
	wlf(w, "\tDTS_CHCFG_RIGHT=\t\t%s\tINF\t0.0", prm);
	wlf(w, "\tDTS_CHCFG_CENTER=\t\t%s\tINF\tINF", prm);
	wlf(w, "\tDTS_CHCFG_SRRD_LEFT=\t%s\tINF\tINF", prm);
	wlf(w, "\tDTS_CHCFG_SRRD_RIGHT=\t%s\tINF\tINF", prm);
	wlf(w, "\tDTS_CHCFG_LFE_1=\t\t%s\tINF\tINF", prm);
	wl(w, "END MATRIX"); wl(w, "");
}
static void do_dynamic20_mixmatrix(Cw *w) {
	wl(w, ""); wl(w, "BEGIN MATRIX MixMatrix0");
	wl(w, "\tINPUT\t\t\t\t\tl\tr");
	wl(w, "\tDTS_CHCFG_LEFT=\t\t\t6.0\t0.0\tINF");
	wl(w, "\tDTS_CHCFG_RIGHT=\t\t6.0\tINF\t0.0");
	wl(w, "\tDTS_CHCFG_CENTER=\t\t6.0\tINF\tINF");
	wl(w, "\tDTS_CHCFG_SRRD_LEFT=\t\t6.0\tINF\tINF");
	wl(w, "\tDTS_CHCFG_SRRD_RIGHT=\t\t6.0\tINF\tINF");
	wl(w, "\tDTS_CHCFG_LFE_1=\t\t3.0\tINF\tINF");
	wl(w, "END MATRIX"); wl(w, "");
}
static void do_51_mixmatrix(Cw *w) {
	char prm[32];
	pa_primary_value(w->s, prm);
	wl(w, ""); wl(w, "BEGIN MATRIX MixMatrix0");
	wl(w, "\tINPUT\t\t\t\t\tl\tr\tc\tsl\tsr\tlfe");
	wlf(w, "\tDTS_CHCFG_LEFT=\t\t%s\t0.0\tINF\tINF\tINF\tINF\tINF", prm);
	wlf(w, "\tDTS_CHCFG_RIGHT=\t\t%s\tINF\t0.0\tINF\tINF\tINF\tINF", prm);
	wlf(w, "\tDTS_CHCFG_CENTER=\t\t%s\tINF\tINF\t0.0\tINF\tINF\tINF", prm);
	wlf(w, "\tDTS_CHCFG_SRRD_LEFT=\t%s\tINF\tINF\tINF\t0.0\tINF\tINF", prm);
	wlf(w, "\tDTS_CHCFG_SRRD_RIGHT=\t%s\tINF\tINF\tINF\tINF\t0.0\tINF", prm);
	wlf(w, "\tDTS_CHCFG_LFE_1=\t\t%s\tINF\tINF\tINF\tINF\tINF\t0.0", prm);
	wl(w, "END MATRIX"); wl(w, "");
}
static void do_51_dynamic_mixmatrix(Cw *w) {
	wl(w, ""); wl(w, "BEGIN MATRIX MixMatrix0");
	wl(w, "\tINPUT\t\t\t\t\tl\tr\tc\tsl\tsr\tlfe");
	wl(w, "\tDTS_CHCFG_LEFT=\t\t\t6.0\t0.0\tINF\tINF\tINF\tINF\tINF");
	wl(w, "\tDTS_CHCFG_RIGHT=\t\t6.0\tINF\t0.0\tINF\tINF\tINF\tINF");
	wl(w, "\tDTS_CHCFG_CENTER=\t\t6.0\tINF\tINF\t0.0\tINF\tINF\tINF");
	wl(w, "\tDTS_CHCFG_SRRD_LEFT=\t\t6.0\tINF\tINF\tINF\t0.0\tINF\tINF");
	wl(w, "\tDTS_CHCFG_SRRD_RIGHT=\t\t6.0\tINF\tINF\tINF\tINF\t0.0\tINF");
	wl(w, "\tDTS_CHCFG_LFE_1=\t\t3.0\tINF\tINF\tINF\tINF\tINF\t0.0");
	wl(w, "END MATRIX"); wl(w, "");
}
static void do_mono_panning(Cw *w, bool indep) {
	const EncodeSettings *s = w->s;
	wl(w, ""); wl(w, "BEGIN MATRIX MixMatrix0");
	wl(w, "\tINPUT\t\t\t\t\tc");
	wlf(w, "\tDTS_CHCFG_LEFT=\t\t6.0\t%s", s->mono_l);
	wlf(w, "\tDTS_CHCFG_RIGHT=\t\t6.0\t%s", s->mono_r);
	wlf(w, "\tDTS_CHCFG_CENTER=\t\t6.0\t%s", s->mono_c);
	wlf(w, "\tDTS_CHCFG_SRRD_LEFT=\t6.0\t%s", s->mono_ls);
	wlf(w, "\tDTS_CHCFG_SRRD_RIGHT=\t6.0\t%s", s->mono_rs);
	wlf(w, "\tDTS_CHCFG_LFE_1=\t\t%s\t%s", indep ? "3.0" : "6.0", s->mono_lfe);
	wl(w, "END MATRIX"); wl(w, "");
}
static void do_mono_aaf_enabled(Cw *w) {
	wl(w, ""); wl(w, "BEGIN MATRIX MixMatrix0");
	wl(w, "\tINPUT\t\t\t\t\tc");
	wl(w, "\tDTS_CHCFG_LEFT=\t\t6.0\t0.0");
	wl(w, "\tDTS_CHCFG_RIGHT=\t\t6.0\t0.0");
	wl(w, "\tDTS_CHCFG_CENTER=\t\t6.0\t0.0");
	wl(w, "\tDTS_CHCFG_SRRD_LEFT=\t\t6.0\t0.0");
	wl(w, "\tDTS_CHCFG_SRRD_RIGHT=\t\t6.0\t0.0");
	wl(w, "\tDTS_CHCFG_LFE_1=\t\t3.0\tINF");
	wl(w, "END MATRIX"); wl(w, "");
}

/* ---- 各布局 ---- */
static void build_mono(Cw *w) {
	const EncodeSettings *s = w->s;
	bool aaf = s->bd_secondary_meta || s->use_aaf;
	if (aaf) {
		if (s->using_aaf) {
			if (s->aaf_pan_active) do_mono_aaf_enabled(w);
			else if (!s->aaf_independent) do_mono_panning(w, false);
			else do_mono_panning(w, true);
		} else do_mono_mixmatrix(w);
	}
	begin_core(w);
	wl(w, s->is_lbr && aaf ? "\tCHANNEL c DTS_CHCFG_UNDEFINED" : "\tCHANNEL c DTS_CHCFG_CENTER");
	print_lfe(w);
	write_rates(w);
	end_core(w);
	if (s->is_lbr) build_lbr_data(w); else build_lossy(w);
	build_lossless(w);
	if (aaf) declare_mixmatrix(w);
	pkg_core(w);
	do_program_info(w);
}
static void build_lr(Cw *w) {
	const EncodeSettings *s = w->s;
	manage_loro_dmx(w);
	if (s->use_aaf || s->bd_secondary_meta) {
		if (s->use_aaf && s->aaf_independent) do_dynamic20_mixmatrix(w); else do_20_mixmatrix(w);
	}
	begin_core(w);
	wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
	wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
	print_lfe(w);
	write_rates(w);
	end_core(w);
	if (s->is_lbr || (s->is_dece && s->is_express)) build_lbr_data(w); else build_lossy(w);
	build_lossless(w);
	if (s->bd_secondary_meta || s->use_aaf) declare_mixmatrix(w);
	pkg_core(w);
	do_program_info(w);
}
static void build_ltrt(Cw *w) {
	const EncodeSettings *s = w->s;
	if (s->bd_secondary_meta) do_20_mixmatrix(w);
	begin_core(w);
	wl(w, "\tCHANNEL l DTS_CHCFG_LT");
	wl(w, "\tCHANNEL r DTS_CHCFG_RT");
	print_lfe(w);
	print_es_phase(w);
	write_rates(w);
	end_core(w);
	if (!s->is_dece || !s->is_lossless || s->bit_rate != 0) build_lossy(w);
	build_lossless(w);
	if (s->bd_secondary_meta) declare_mixmatrix(w);
	pkg_core(w);
	do_program_info(w);
}
static void build_lrs(Cw *w) {
	manage_loro_dmx(w);
	begin_core(w);
	wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
	wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
	print_lfe(w);
	wl(w, "\tCHANNEL es DTS_CHCFG_SRRD_CENTER");
	write_rates(w);
	end_core(w);
	build_lossy(w); build_lossless(w); pkg_core(w); do_program_info(w);
}
static void build_lcr(Cw *w) {
	manage_loro_dmx(w);
	begin_core(w);
	wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
	wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
	wl(w, "\tCHANNEL c DTS_CHCFG_CENTER");
	print_lfe(w);
	write_rates(w);
	end_core(w);
	build_lossy(w); build_lossless(w); pkg_core(w); do_program_info(w);
}
static void build_lcrs(Cw *w) {
	manage_loro_dmx(w);
	begin_core(w);
	wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
	wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
	wl(w, "\tCHANNEL c DTS_CHCFG_CENTER");
	print_lfe(w);
	wl(w, "\tCHANNEL es DTS_CHCFG_SRRD_CENTER");
	write_rates(w);
	end_core(w);
	build_lossy(w); build_lossless(w); pkg_core(w); do_program_info(w);
}
static void build_lrlsrs(Cw *w) {
	manage_loro_dmx(w);
	begin_core(w);
	wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
	wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
	wl(w, "\tCHANNEL sl DTS_CHCFG_SRRD_LEFT");
	wl(w, "\tCHANNEL sr DTS_CHCFG_SRRD_RIGHT");
	print_lfe(w);
	write_rates(w);
	end_core(w);
	build_lossy(w); build_lossless(w); pkg_core(w); do_program_info(w);
}
static void build_lcrlsrs(Cw *w) {
	const EncodeSettings *s = w->s;
	if (s->use_aaf || s->bd_secondary_meta) {
		if (s->use_aaf && s->aaf_independent) do_51_dynamic_mixmatrix(w); else do_51_mixmatrix(w);
	}
	handle_dmx_stereo(w);
	if (s->embedded_dmx && s->is_lossless) {
		begin_core(w);
		wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
		wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		end_core(w);
		nl(w);
		begin_core2(w);
		wl(w, "\tCHANNEL sl DTS_CHCFG_SRRD_LEFT");
		wl(w, "\tCHANNEL sr DTS_CHCFG_SRRD_RIGHT");
		wl(w, "\tCHANNEL c DTS_CHCFG_CENTER");
		print_lfe(w);
		print_es_phase(w);
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		if (s->dmx20) wl(w, "\tDOWNMIX_MATRIX = dmx_to_stereo");
		end_core(w);
		build_lossy(w);
		build_lossless(w);
		if (s->bd_secondary_meta || s->use_aaf) declare_mixmatrix(w);
		if (s->is_lbr) build_lbr(w);
		pkg_core_core2(w);
	} else {
		begin_core(w);
		wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
		wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
		wl(w, "\tCHANNEL sl DTS_CHCFG_SRRD_LEFT");
		wl(w, "\tCHANNEL sr DTS_CHCFG_SRRD_RIGHT");
		wl(w, "\tCHANNEL c DTS_CHCFG_CENTER");
		print_lfe(w);
		print_es_phase(w);
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		if (s->dmx20) wl(w, "\tDOWNMIX_MATRIX = dmx_to_stereo");
		end_core(w);
		if (s->is_lbr || (s->is_dece && s->is_express)) build_lbr_data(w); else build_lossy(w);
		build_lossless(w);
		if (s->bd_secondary_meta || s->use_aaf) declare_mixmatrix(w);
		pkg_core(w);
	}
	do_program_info(w);
}
static void build_es_matrix(Cw *w) {
	const EncodeSettings *s = w->s;
	handle_dmx_stereo(w);
	if (s->embedded_dmx && s->is_lossless) {
		begin_core(w);
		wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
		wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		if (s->dmx20) wl(w, "\tDOWNMIX_MATRIX = dmx_to_stereo");
		end_core(w);
		nl(w);
		begin_core2(w);
		wl(w, "\tCHANNEL sl DTS_CHCFG_SRRD_LEFT");
		wl(w, "\tCHANNEL sr DTS_CHCFG_SRRD_RIGHT");
		wl(w, "\tCHANNEL c DTS_CHCFG_CENTER");
		if (s->use_lfe) wl(w, "\tCHANNEL lfe DTS_CHCFG_LFE_1");
		wl(w, "\tCHANNEL es DTS_CHCFG_SRRD_CENTER");
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		end_core(w);
		build_lossy(w); build_lossless(w); pkg_core_core2(w);
	} else {
		begin_core(w);
		wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
		wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
		wl(w, "\tCHANNEL sl DTS_CHCFG_SRRD_LEFT");
		wl(w, "\tCHANNEL sr DTS_CHCFG_SRRD_RIGHT");
		wl(w, "\tCHANNEL c DTS_CHCFG_CENTER");
		print_lfe(w);
		wl(w, "\tCHANNEL es DTS_CHCFG_SRRD_CENTER");
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		if (s->dmx20) wl(w, "\tDOWNMIX_MATRIX = dmx_to_stereo");
		end_core(w);
		build_lossy(w); build_lossless(w); pkg_core(w);
	}
	do_program_info(w);
}
static void build_es_matrix_premixed(Cw *w) {
	const EncodeSettings *s = w->s;
	handle_dmx_stereo(w);
	if (s->embedded_dmx && s->is_lossless) {
		begin_core(w);
		wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
		wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		end_core(w);
		nl(w);
		begin_core2(w);
		wl(w, "\tCHANNEL sl DTS_CHCFG_SRRD_LEFT");
		wl(w, "\tCHANNEL sr DTS_CHCFG_SRRD_RIGHT");
		wl(w, "\tCHANNEL c DTS_CHCFG_CENTER");
		if (s->use_lfe) wl(w, "\tCHANNEL lfe DTS_CHCFG_LFE_1");
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		if (s->dmx20) wl(w, "\tDOWNMIX_MATRIX = dmx_to_stereo");
		end_core(w);
		build_lossy(w); build_lossless(w); pkg_core_core2(w);
	} else {
		begin_core(w);
		wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
		wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
		wl(w, "\tCHANNEL sl DTS_CHCFG_SRRD_LEFT");
		wl(w, "\tCHANNEL sr DTS_CHCFG_SRRD_RIGHT");
		wl(w, "\tCHANNEL c DTS_CHCFG_CENTER");
		if (s->use_lfe) wl(w, "\tCHANNEL lfe DTS_CHCFG_LFE_1");
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		if (s->dmx20) wl(w, "\tDOWNMIX_MATRIX = dmx_to_stereo");
		end_core(w);
		build_lossy(w); build_lossless(w); pkg_core(w);
	}
	do_program_info(w);
}
static void es_discrete_xch_dmx(Cw *w, bool lfe) {
	const EncodeSettings *s = w->s;
	bool legacy_by_media = s->mt_dvd || s->mt_cd;
	if (s->dmx51) {
		if (legacy_by_media || (s->legacy_matrix && !legacy_by_media))
			wl(w, lfe ? "\tDOWNMIX_MATRIX = DTSES_LEGACY_DM_MATRIX" : "\tDOWNMIX_MATRIX = DTSES_LEGACY_DM_MATRIX_NO_LFE");
		else
			wl(w, lfe ? "\tDOWNMIX_MATRIX = six_one_to_five_one" : "\tDOWNMIX_MATRIX = six_zero_to_five_one");
	} else if (s->legacy_matrix || legacy_by_media) {
		wl(w, lfe ? "\tDOWNMIX_MATRIX = DTSES_LEGACY_DM_MATRIX" : "\tDOWNMIX_MATRIX = DTSES_LEGACY_DM_MATRIX_NO_LFE");
	}
}
static void build_es_discrete(Cw *w) {
	const EncodeSettings *s = w->s;
	handle_dmx_stereo(w);
	handle_dmx_51(w);
	bool lfe = s->use_lfe;
	if (s->embedded_dmx && s->is_lossless) {
		begin_core(w);
		wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
		wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		end_core(w);
		nl(w);
		begin_core2(w);
		wl(w, "\tCHANNEL sl DTS_CHCFG_SRRD_LEFT");
		wl(w, "\tCHANNEL sr DTS_CHCFG_SRRD_RIGHT");
		wl(w, "\tCHANNEL c DTS_CHCFG_CENTER");
		if (lfe) wl(w, "\tCHANNEL lfe DTS_CHCFG_LFE_1");
		wlf(w, "\tBITWIDTH = %d", s->core_bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->core_sample_rate);
		if (s->dmx20) wl(w, "\tDOWNMIX_MATRIX = dmx_to_stereo");
		end_core(w);
		begin_xch(w);
		wl(w, "\tCHANNEL es DTS_CHCFG_SRRD_CENTER");
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		es_discrete_xch_dmx(w, lfe);
		end_core(w);
		build_lossy(w); build_lossless(w); pkg_all(w);
	} else {
		begin_core(w);
		wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
		wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
		wl(w, "\tCHANNEL sl DTS_CHCFG_SRRD_LEFT");
		wl(w, "\tCHANNEL sr DTS_CHCFG_SRRD_RIGHT");
		wl(w, "\tCHANNEL c DTS_CHCFG_CENTER");
		print_lfe(w);
		wlf(w, "\tBITWIDTH = %d", s->core_bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->core_sample_rate);
		if (s->dmx20) wl(w, "\tDOWNMIX_MATRIX = dmx_to_stereo");
		end_core(w);
		begin_xch(w);
		wl(w, "\tCHANNEL es DTS_CHCFG_SRRD_CENTER");
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		es_discrete_xch_dmx(w, lfe);
		end_core(w);
		build_lossy(w); build_lossless(w); pkg_core_xch(w);
	}
	do_program_info(w);
}
static void build_71(Cw *w, const char *es, const char *esb, bool side) {
	const EncodeSettings *s = w->s;
	handle_dmx_stereo(w);
	handle_dmx_51(w);
	bool lfe = s->use_lfe;
	const char *sl = side ? "sl DTS_CHCFG_SIDE_SRRD_LEFT" : "sl DTS_CHCFG_SRRD_LEFT";
	const char *sr = side ? "sr DTS_CHCFG_SIDE_SRRD_RIGHT" : "sr DTS_CHCFG_SRRD_RIGHT";
	const char *dmx = lfe ? "\tDOWNMIX_MATRIX = seven_one_to_five_one" : "\tDOWNMIX_MATRIX = seven_zero_to_five_one";
	if (s->embedded_dmx && s->is_lossless) {
		begin_core(w);
		wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
		wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		end_core(w);
		nl(w);
		begin_core2(w);
		wlf(w, "\tCHANNEL %s", sl);
		wlf(w, "\tCHANNEL %s", sr);
		wl(w, "\tCHANNEL c DTS_CHCFG_CENTER");
		print_lfe(w);
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		if (s->dmx20) wl(w, "\tDOWNMIX_MATRIX = dmx_to_stereo");
		end_core(w);
		nl(w);
		begin_xch(w);
		wlf(w, "\tCHANNEL %s", es);
		wlf(w, "\tCHANNEL %s", esb);
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		wl(w, dmx);
		end_core(w);
		build_lossy(w); build_lossless(w); pkg_all(w);
	} else {
		begin_core(w);
		wl(w, "\tCHANNEL l DTS_CHCFG_LEFT");
		wl(w, "\tCHANNEL r DTS_CHCFG_RIGHT");
		wlf(w, "\tCHANNEL %s", sl);
		wlf(w, "\tCHANNEL %s", sr);
		wl(w, "\tCHANNEL c DTS_CHCFG_CENTER");
		print_lfe(w);
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		if (s->dmx20) wl(w, "\tDOWNMIX_MATRIX = dmx_to_stereo");
		end_core(w);
		nl(w);
		begin_xch(w);
		wlf(w, "\tCHANNEL %s", es);
		wlf(w, "\tCHANNEL %s", esb);
		wlf(w, "\tBITWIDTH = %d", s->bit_width);
		wlf(w, "\tSAMPLERATE = %d", s->sample_rate);
		wl(w, dmx);
		end_core(w);
		build_lossy(w); build_lossless(w); pkg_core_xch(w);
	}
	do_program_info(w);
}

char *cfg_build(const EncodeSettings *s) {
	Cw w;
	sb_init(&w.sb);
	w.s = s;
	const char *k = layout_by_id(s->layout)->key;
#define IS(x) (strcmp(k, x) == 0)
	if (IS("C")) build_mono(&w);
	else if (IS("L_R")) build_lr(&w);
	else if (IS("Lt_Rt")) build_ltrt(&w);
	else if (IS("L_R_S")) build_lrs(&w);
	else if (IS("L_C_R")) build_lcr(&w);
	else if (IS("L_C_R_S")) build_lcrs(&w);
	else if (IS("L_R_Ls_Rs")) build_lrlsrs(&w);
	else if (IS("L_C_R_Ls_Rs")) build_lcrlsrs(&w);
	else if (IS("L_C_R_Ls_Rs_Cs_ES_Matrix")) { if (s->premixed) build_es_matrix_premixed(&w); else build_es_matrix(&w); }
	else if (IS("L_C_R_Ls_Rs_Cs_ES_Discrete")) build_es_discrete(&w);
	else if (IS("L_C_R_Ls_Rs_Cs_Ch")) build_71(&w, "es DTS_CHCFG_SRRD_CENTER", "esb DTS_CHCFG_HIGH_CENTER", false);
	else if (IS("L_C_R_Ls_Rs_Cs_Oh")) build_71(&w, "es DTS_CHCFG_SRRD_CENTER", "esb DTS_CHCFG_TOP_CENTER_SRRD", false);
	else if (IS("L_C_R_Ls_Rs_Lh_Rh")) build_71(&w, "es DTS_CHCFG_HIGH_LEFT", "esb DTS_CHCFG_HIGH_RIGHT", false);
	else if (IS("L_C_R_Ls_Rs_Lhs_Rhs")) build_71(&w, "es DTS_CHCFG_HIGH_SIDE_LEFT", "esb DTS_CHCFG_HIGH_SIDE_RIGHT", false);
	else if (IS("L_C_R_Ls_Rs_Lsr_Rsr")) build_71(&w, "es DTS_CHCFG_REAR_SRRD_LEFT", "esb DTS_CHCFG_REAR_SRRD_RIGHT", false);
	else if (IS("L_C_R_Ls_Rs_Lw_Rw")) build_71(&w, "es DTS_CHCFG_LEFT_WIDE", "esb DTS_CHCFG_RIGHT_WIDE", false);
	else if (IS("L_C_R_Lss_Rss_Lsr_Rsr")) build_71(&w, "es DTS_CHCFG_REAR_SRRD_LEFT", "esb DTS_CHCFG_REAR_SRRD_RIGHT", true);
	else build_lcrlsrs(&w);
#undef IS
	return sb_take(&w.sb);
}

/* =========================================================
 *  编码命令（移植自 DtsCommandBuilder.BuildEncodeCommand）
 * ========================================================= */
char *cmd_build_encode(const EncodeSettings *s, bool folder_based, const EnginePaths *paths) {
	Sb b;
	sb_init(&b);
	Sb outp; sb_init(&outp);
	sb_puts(&outp, s->save_dir); sb_puts(&outp, s->save_name);
	EnginePaths def = {s->input_order, s->cfg_path, outp.p ? outp.p : "", s->csv_file, s->aaf_file};
	if (!paths) paths = &def;
	char fr[16];
	strncpy(fr, s->frame_rate, 15); fr[15] = 0;
	for (char *c = fr; *c; c++) if (*c == ' ') *c = '_';
	sb_printf(&b, "E %s ", folder_based ? "F" : "E");
	sb_printf(&b, "%s %s ", paths->input_order, s->residual);
	sb_printf(&b, "-s%s ", fr);
	sb_printf(&b, "-t%s ", s->tc_start);
	sb_printf(&b, "-u%s ", s->tc_end);
	if (s->encode_entire) { sb_printf(&b, "-v%s ", s->tc_start); sb_printf(&b, "-w%s ", s->tc_end); }
	else { sb_printf(&b, "-v%s ", s->tc_from); sb_printf(&b, "-w%s ", s->tc_to); }
	if (s->is_lossless && s->auto_pbr) sb_printf(&b, "-p\"%s.dtspbr\" ", paths->output_prefix);
	if (s->seamless_single) sb_puts(&b, "-y ");
	if (s->seamless_csv) sb_printf(&b, "-y\"%s\" ", paths->csv_file);
	if (s->use_pa_atten) {
		sb_printf(&b, "-j%s ", s->pa_primary);
		sb_printf(&b, "-k%s ", s->pa_fade_down);
		sb_printf(&b, "-l%s ", s->pa_fade_up);
	}
	sb_printf(&b, "-f\"%s\" ", paths->config_file);
	if (s->using_aaf) {
		sb_printf(&b, "-a\"%s\" ", paths->aaf_file);
		if (!s->aaf_independent) sb_printf(&b, "-AS%s ", s->aaf_unison);
		else {
			sb_printf(&b, "-AL%s ", s->aaf_lf);
			sb_printf(&b, "-AR%s ", s->aaf_rf);
			sb_printf(&b, "-AC%s ", s->aaf_c);
			sb_printf(&b, "-AP%s ", s->aaf_ls);
			sb_printf(&b, "-AQ%s ", s->aaf_rs);
			sb_printf(&b, "-AB%s ", s->aaf_lfe);
		}
		if (s->aaf_pan_enabled) {
			sb_printf(&b, "-PL%s ", s->pan_lf);
			sb_printf(&b, "-PR%s ", s->pan_rf);
			sb_printf(&b, "-PC%s ", s->pan_c);
			sb_printf(&b, "-PP%s ", s->pan_ls);
			sb_printf(&b, "-PQ%s ", s->pan_rs);
		}
	}
	if (folder_based) sb_printf(&b, "-L%d ", s->layout);
	sb_printf(&b, "-o\"%s\"", paths->output_prefix);
	sb_free(&outp);
	return sb_take(&b);
}

static char *fmtq(const char *fmt, ...) {
	char *buf = (char *) malloc(8192);
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, 8192, fmt, ap);
	va_end(ap);
	return buf;
}
char *tc_info(const char *f) { return fmtq("T I \"%s\"", f); }
char *tc_split(const char *i, const char *t, const char *a, const char *b) { return fmtq("T S \"%s\" \"%s\" \"%s\" \"%s\"", i, t, a, b); }
char *tc_join(const char *o, const char *a, const char *b) { return fmtq("T J \"%s\" \"%s\" \"%s\"", o, a, b); }
char *tc_trim(const char *i, const char *s, const char *e, const char *o) { return fmtq("T T \"%s\" \"%s\" \"%s\" \"%s\"", i, s, e, o); }
char *tc_addsilence(const char *o, const char *i, const char *h, const char *t, const char *n) { return fmtq("T N \"%s\" \"%s\" \"%s\" \"%s\" \"%s\"", o, i, h, t, n); }
char *tc_restripe(const char *f, const char *s, const char *r) { return fmtq("T R \"%s\" \"%s\" \"%s\"", f, s, r); }
char *tc_metadata(const char *f, const char *s, const char *r, const char *d) { return fmtq("T M \"%s\" \"%s\" \"%s\" \"%s\"", f, s, r, d); }
char *tc_pbr(const char *f, const char *p) { return fmtq("T P \"%s\" \"%s\"", f, p); }
char *tc_filemeta(const char *f) { return fmtq("T F \"%s\"", f); }

/* =========================================================
 *  官方格式日志头（移植自 EncodeLogWriter.BuildHeader）
 * ========================================================= */
static const char *kSep54 = "------------------------------------------------------";
static const char *kSep52 = "----------------------------------------------------";
static const struct { const char *label, *role; } kRoleNames[] = {
	{"L", "Left"}, {"R", "Right"}, {"C", "Center"}, {"LFE", "Low Frequency Effects"},
	{"Lss", "Left Side Surround"}, {"Rss", "Right Side Surround"}, {"Ls", "Left Surround"}, {"Rs", "Right Surround"},
	{"Lsr", "Left Surround Rear"}, {"Rsr", "Right Surround Rear"}, {"S", "Surround"}, {"Cs", "Center Surround"},
	{"Lt", "Left Total"}, {"Rt", "Right Total"}, {"Lh", "Left High"}, {"Rh", "Right High"},
	{"Lhs", "Left High Side"}, {"Rhs", "Right High Side"}, {"Lw", "Left Wide"}, {"Rw", "Right Wide"},
	{"Oh", "Overhead"}, {"Ch", "Center High"},
};
static const char *kRoleOrder[] = {"Lt", "Rt", "L", "R", "C", "LFE", "Lss", "Ls", "Rss", "Rs", "S", "Cs", "Lsr", "Lhs", "Lh", "Lw", "Rsr", "Rhs", "Rh", "Rw", "Oh", "Ch"};

static void ln(Sb *w, const char *line) { sb_puts(w, line); sb_puts(w, "\r\n"); }
static void lnf(Sb *w, const char *fmt, ...) {
	char buf[2048];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof buf, fmt, ap);
	va_end(ap);
	ln(w, buf);
}
static const char *tf(bool b) { return b ? "true" : "false"; }

static char *mas_version(const char *tool_dir) {
	char *p = path_join(tool_dir, "conf\\about.properties");
	size_t n;
	char *t = read_file(p, &n);
	free(p);
	if (t) {
		char *save = NULL;
		for (char *line = strtok_s(t, "\r\n", &save); line; line = strtok_s(NULL, "\r\n", &save))
			if (starts_i(line, "version=")) { char *r = trimmed_dup(line + 8); free(t); return r; }
		free(t);
	}
	return sdup("2.60.22");
}

static void write_20_table(Sb *w, const EncodeSettings *s, const LayoutInfo *li) {
	const char (*d)[16] = s->d20;
	bool lfe = li->lfe;
	bool embedded = s->embedded_dmx || s->bd_secondary_meta || s->use_aaf;
	ln(w, "");
	ln(w, "\t2.0 Downmix Settings");
	lnf(w, "\t%s", kSep52);
	if (embedded) {
		ln(w, "\t2.0 Downmix Embedded");
		ln(w, "\t      \t\tScale \t\t    \t\t    ");
		lnf(w, "\tInput \t\tFactor%s\t\tLs  \t\tRs", lfe ? "\t\tCenter \t\tLFE  " : "\t\tCenter ");
		lnf(w, "\t------\t\t------\t\t----\t\t----\t\t---  %s", lfe ? "\t\t------  " : "");
		if (lfe) {
			lnf(w, "\tLeft \t\t%s\t\t%s\t\t%s\t\t%s\t\t%s", d[DM20_LA], d[DM20_CA], d[DM20_LFEA], d[DM20_LSA], d[DM20_RSA]);
			lnf(w, "\tRight\t\t%s\t\t%s\t\t%s  \t\t%s\t\t%s", d[DM20_RB], d[DM20_CB], d[DM20_LFEB], d[DM20_LSB], d[DM20_RSB]);
		} else {
			lnf(w, "\tLeft \t\t%s\t\t%s\t\t%s\t\t%s", d[DM20_LA], d[DM20_CA], d[DM20_LSA], d[DM20_RSA]);
			lnf(w, "\tRight\t\t%s\t\t%s\t\t%s\t\t%s", d[DM20_RB], d[DM20_CB], d[DM20_LSB], d[DM20_RSB]);
		}
	} else {
		ln(w, s->dmx_ltrt ? "\tLtRt 2.0 Downmix" : "\tLoRo 2.0 Downmix");
		const char *r5 = s->dmx_ltrt ? "\tLt \t\t" : "\tLo \t\t";
		const char *r6 = s->dmx_ltrt ? "\tRt \t\t" : "\tRo \t\t";
		ln(w, "\t2.0 Downmix Not Embedded");
		ln(w, "");
		lnf(w, "\tInput \t\tLeft \t\tRight%s\t\tLs  \t\tRs ", lfe ? "\t\tCenter \t\tLFE  " : "\t\tCenter ");
		lnf(w, "\t------\t\t------\t\t----\t\t----\t\t---%s\t\t------", lfe ? "\t\t-----" : "");
		if (lfe) {
			lnf(w, "%s%s\t\t%s\t\t%s\t\t%s\t\t%s\t\t%s", r5, d[DM20_LA], d[DM20_RA], d[DM20_CA], d[DM20_LFEA], d[DM20_LSA], d[DM20_RSA]);
			lnf(w, "%s%s\t\t%s\t\t%s\t\t%s\t\t%s\t\t%s", r6, d[DM20_LB], d[DM20_RB], d[DM20_CB], d[DM20_LFEB], d[DM20_LSB], d[DM20_RSB]);
		} else {
			lnf(w, "%s%s\t\t%s\t\t%s\t\t%s\t\t%s", r5, d[DM20_LA], d[DM20_RA], d[DM20_CA], d[DM20_LSA], d[DM20_RSA]);
			lnf(w, "%s%s\t\t%s\t\t%s\t\t%s\t\t%s", r6, d[DM20_LB], d[DM20_RB], d[DM20_CB], d[DM20_LSB], d[DM20_RSB]);
		}
	}
}

char *log_build_header(const EncodeSettings *s, const char *tool_dir) {
	const LayoutInfo *info = layout_by_id(s->layout);
	char disp4[128];
	strncpy(disp4, info->display, sizeof disp4 - 1); disp4[sizeof disp4 - 1] = 0;
	if (s->is_lossless) {
		char *p = strstr(disp4, " ES ");
		if (p) memmove(p, p + 3, strlen(p + 3) + 1);
	}
	bool is7x = info->display[0] == '7';
	Sb w; sb_init(&w);
	char *ver = mas_version(tool_dir);
	const char *media = kDestFormats[(s->dest_format >= 1 && s->dest_format <= 5 ? s->dest_format : 1) - 1];
	const char *product = s->is_lbr ? "DTS Express" : s->is_lossless ? "DTS-HD Master Audio" : "DTS Digital Surround";
	ln(&w, "****************************************");
	lnf(&w, "MAS Version Number = %s", ver);
	ln(&w, ""); ln(&w, "");
	ln(&w, "AUDIO INPUT SETTINGS");
	ln(&w, kSep54);
	lnf(&w, "%-22s= %s", "Media Type", media);
	lnf(&w, "%-22s= %s", "Product Type", product);
	if (s->bit_rate > 0) lnf(&w, "%-22s= %d kbps", "Bit Rate", s->bit_rate); else lnf(&w, "%-22s= No Core", "Bit Rate");
	lnf(&w, "%-22s= %s", "Channel Layout", disp4);
	lnf(&w, "%-22s= %d", "Bit Width", s->bit_width);
	if (s->use_dialnorm) lnf(&w, "%-22s= %d dBFS%s", "DialNorm", s->dialnorm, s->dialnorm == -31 ? " (No Attenuation)" : "");
	else ln(&w, "Not using Dialog Normalization");
	lnf(&w, "%-22s= %d kHz", "Sample Rate", s->sample_rate / 1000);
	lnf(&w, "%-22s= %s", "-3db Rear Attenuation", tf(s->atten_rear));
	lnf(&w, "%-22s= %s", "ES Phase Shift", tf(s->es_phase));
	lnf(&w, "%-22s= %s", "ES Pre-Mixed", tf(s->premixed));
	lnf(&w, "%-22s= %s", "Using 96/24 Core", tf(s->use9624));
	ln(&w, "");
	ln(&w, "INPUT FILES");
	ln(&w, kSep54);
	for (size_t o = 0; o < sizeof kRoleOrder / sizeof kRoleOrder[0]; o++) {
		for (int i = 0; i < s->ninput; i++) {
			if (strcmp(s->input_label[i], kRoleOrder[o]) != 0) continue;
			for (size_t r = 0; r < sizeof kRoleNames / sizeof kRoleNames[0]; r++)
				if (!strcmp(kRoleNames[r].label, kRoleOrder[o])) lnf(&w, "%-26s= %s", kRoleNames[r].role, s->input_path[i]);
		}
	}
	for (int i = 0; i < s->ninput; i++) if (!strcmp(s->input_label[i], "*")) lnf(&w, "%-26s= %s", "Input", s->input_path[i]);
	ln(&w, "");
	ln(&w, "BITSTREAM SETTINGS");
	ln(&w, kSep54);
	ln(&w, "Program Info                                     = ");
	if (s->program_info[0]) { ln(&w, ""); ln(&w, s->program_info); ln(&w, ""); ln(&w, "----------------------------------"); }
	lnf(&w, "Enable Remapping                                 = %s", tf(s->wide_remap));
	ln(&w, "");
	ln(&w, "TIME CODE SETTINGS");
	ln(&w, kSep54);
	lnf(&w, "%-22s= %s", "Frame Rate", s->frame_rate);
	lnf(&w, "%-22s= %s", "Encode Entire File", tf(s->encode_entire));
	lnf(&w, "%-22s= %s", "Start Time", s->tc_start);
	lnf(&w, "%-22s= %s", "End   Time", s->tc_end);
	if (!s->encode_entire) {
		lnf(&w, "%-22s= %s", "Encode From", s->tc_from);
		lnf(&w, "%-22s= %s", "Encode To", s->tc_to);
	}
	lnf(&w, "%-22s= %s", "Use Reference", tf(s->use_ref_tc));
	if (s->use_ref_tc) lnf(&w, "%-22s= %s", "Reference Time", s->tc_ref);
	ln(&w, "");
	ln(&w, "OUTPUT LOCATION");
	ln(&w, kSep54);
	lnf(&w, "%-22s= %s", "Directory", s->save_dir);
	lnf(&w, "%-22s= %s%s", "Filename", s->save_name, s->file_type);
	ln(&w, "");
	ln(&w, "DOWNMIX SETTINGS");
	ln(&w, kSep54);
	const char (*c)[16] = s->d51;
	if (s->wide_remap) {
		ln(&w, "Using 7.1 Wide Remapping Downmix Settings");
	} else if (s->dmx51 && !s->legacy_matrix) {
		ln(&w, "\t5.1 Downmix Settings");
		lnf(&w, "\t%s", kSep52);
		ln(&w, "\t      \t\tScale \t\t    \t\t    ");
		lnf(&w, "\tInput \t\tFactor\t\tXCH1%s", is7x ? "\t\tXCH2" : "");
		lnf(&w, "\t------\t\t------\t\t---%s", is7x ? "\t\t----" : "");
		struct { const char *n; int ch; } rows[] = {{"Left", CH51_L}, {"Right", CH51_R}, {"Center", CH51_C}, {"LFE", CH51_LFE}, {"Ls", CH51_LS}, {"Rs", CH51_RS}};
		for (int i = 0; i < 6; i++) {
			if (rows[i].ch == CH51_LFE && !info->lfe) continue;
			int ch = rows[i].ch;
			if (is7x) lnf(&w, "\t%s\t\t%s\t\t%s\t\t%s", rows[i].n, c[DM51(ch, 0)], c[DM51(ch, 1)], c[DM51(ch, 2)]);
			else lnf(&w, "\t%s\t\t%s\t\t%s", rows[i].n, c[DM51(ch, 0)], c[DM51(ch, 1)]);
		}
		ln(&w, "");
	} else if (s->legacy_matrix) {
		ln(&w, info->lfe ? "Using Legacy 5.1 Downmix Matrix" : "Using Legacy 5.0 Downmix Matrix");
	} else {
		ln(&w, "5.x Downmix Not Enabled");
	}
	if (s->dmx20) write_20_table(&w, s, info); else ln(&w, "2.0 Downmix Not Enabled");
	ln(&w, "");
	ln(&w, kSep52);
	ln(&w, "");
	free(ver);
	return sb_take(&w);
}
