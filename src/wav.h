#pragma once
#include "util.h"

typedef struct WavInfo {
	int      channels, bits, sample_rate;
	double   seconds;
	unsigned format_tag;
	uint32_t channel_mask;
} WavInfo;

bool wav_read(const char *u8path, WavInfo *out);
void wav_fmt_ch(const WavInfo *w, char *buf, size_t cap);
void wav_fmt_bw(const WavInfo *w, char *buf, size_t cap);
void wav_fmt_fs(const WavInfo *w, char *buf, size_t cap);
void wav_fmt_dur(const WavInfo *w, char *buf, size_t cap);

typedef void (*WavProgressFn)(void *ud, int pct);
bool  wav_needs_remap(const char *path, int layout_id);
char *wav_remap_to_temp(const char *path, int layout_id, WavProgressFn cb, void *ud, char *err, size_t errcap);
char *wav_diagnostic(const char *path, int layout_id);
