#pragma once
#include "util.h"

/* ---------- 声道布局 / 选项目录（移植自 Models/Enums.cs + OptionCatalog.cs）---------- */
enum {
	CL_SA_10_C = 1, CL_SA_20_LoRo, CL_SA_51, CL_PA_10_C, CL_PA_11_C_LFE, CL_PA_20_LtRt, CL_PA_20_LoRo,
	CL_PA_21_LtRt_LFE, CL_PA_21_LRLFE, CL_PA_30_LRS, CL_PA_30_LCR, CL_PA_31_LRS_LFE, CL_PA_31_LCR_LFE,
	CL_PA_40_LCRS, CL_PA_40_LRLsRs, CL_PA_41_LCRS_LFE, CL_PA_41_LRLsRs_LFE, CL_PA_50, CL_PA_51,
	CL_PA_60_ES_Matrix, CL_PA_61_ES_Matrix, CL_PA_60_ES_Discrete, CL_PA_61_ES_Discrete, CL_PA_70,
	CL_PA_71_LwRw, CL_PA_71_CsOh, CL_PA_71_CsCh, CL_PA_71_LsrRsr, CL_PA_71_LhsRhs, CL_PA_71_LhRh,
	CL_PA_71_LssRss_LsrRsr, CL_COUNT_PLUS1
};
#define LAYOUT_COUNT 31

typedef struct LayoutInfo {
	int         id;
	int         main_ch;
	bool        lfe;
	const char *display;
	const char *props;
	const char *key;
	const char *labels; /* 空格分隔的输入框标签 */
} LayoutInfo;

extern const LayoutInfo kLayouts[LAYOUT_COUNT];
const LayoutInfo *layout_by_id(int id);
int               layout_index_by_id(int id);
int               layout_labels(const LayoutInfo *l, char out[][8], int cap);
int               layout_cfg_order(const LayoutInfo *l, char out[][8], int cap);
bool              layout_is_matrix(int id);
bool              layout_is_lbr(int id);

extern const char *kDestFormats[5];
extern const char *kStreamTypes[6];
extern const char *kEncodeTypes[4];
extern const int   kSampleRates[6];
extern const int   kBitWidths[2];
extern const int   kCoreBitRates[6];
extern const char *kFrameRates[7];
extern const char *kPaFades[9];

enum { DF_BD = 1, DF_BD_SECONDARY, DF_DVD, DF_CD, DF_DECE };
enum { DM20_LA, DM20_LB, DM20_RA, DM20_RB, DM20_CA, DM20_CB, DM20_LFEA, DM20_LFEB, DM20_LSA, DM20_LSB, DM20_RSA, DM20_RSB, DM20_N };
enum { CH51_L, CH51_R, CH51_C, CH51_LFE, CH51_LS, CH51_RS, CH51_N };
#define DM51(ch, part) ((ch) * 3 + (part)) /* part: 0 primary, 1 xchA, 2 xchB */
#define DM51_N 18

typedef struct EncodeSettings {
	int  dest_format, layout, sample_rate, bit_width, bit_rate, core_bit_width, core_sample_rate;
	char input_order[12288];
	char residual[8];
	char save_dir[1024];
	char save_name[512];
	char file_type[16];
	char cfg_path[1024];
	char frame_rate[16];
	char tc_start[16], tc_end[16], tc_from[16], tc_to[16], tc_ref[16];
	bool encode_entire, use_ref_tc;
	bool is_lossless, is_lbr, is_secondary, use9624, es_phase, premixed, atten_rear, express_dialog, use_lfe, wide_remap;
	bool use_dialnorm;
	int  dialnorm;
	bool mt_dvd, mt_cd, mt_bd, mt_bd_secondary, bd_secondary_meta, is_dece, is_express;
	bool dmx20, dmx51, embedded_dmx, dmx_ltrt, is51_es, legacy_matrix, use_current, saturation;
	char d20[DM20_N][16];
	char d51[DM51_N][16];
	bool auto_pbr;
	char input_label[10][8];
	char input_path[10][1024];
	int  ninput;
	bool seamless_single, seamless_csv;
	char csv_file[1024];
	bool use_pa_atten;
	char pa_primary[16], pa_fade_down[16], pa_fade_up[16];
	bool using_aaf, use_aaf;
	char aaf_file[1024];
	bool aaf_independent;
	char aaf_unison[16], aaf_lf[16], aaf_rf[16], aaf_c[16], aaf_ls[16], aaf_rs[16], aaf_lfe[16];
	bool aaf_pan_enabled, aaf_pan_active;
	char pan_lf[16], pan_rf[16], pan_c[16], pan_ls[16], pan_rs[16];
	char mono_l[16], mono_r[16], mono_c[16], mono_ls[16], mono_rs[16], mono_lfe[16];
	char program_info[4096];
} EncodeSettings;

void  es_defaults(EncodeSettings *s);
char *cfg_build(const EncodeSettings *s);       /* malloc'd (ANSI-unconverted UTF-8 text) */

typedef struct EnginePaths {
	const char *input_order, *config_file, *output_prefix, *csv_file, *aaf_file;
} EnginePaths;
char *cmd_build_encode(const EncodeSettings *s, bool folder_based, const EnginePaths *paths);
char *log_build_header(const EncodeSettings *s, const char *tool_dir);

/* StreamTools "T" 命令（移植自 DtsCommandBuilder.cs / ToolsCommands） */
char *tc_info(const char *file);
char *tc_split(const char *in, const char *tc, const char *o1, const char *o2);
char *tc_join(const char *out, const char *f1, const char *f2);
char *tc_trim(const char *in, const char *s, const char *e, const char *out);
char *tc_addsilence(const char *out, const char *in, const char *head, const char *tail, const char *newtc);
char *tc_restripe(const char *file, const char *start, const char *fps);
char *tc_metadata(const char *file, const char *start, const char *fps, const char *dial);
char *tc_pbr(const char *file, const char *pbr);
char *tc_filemeta(const char *file);
#define TC_CANCEL "T Z"
