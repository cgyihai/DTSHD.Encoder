#pragma once
#include <fluxent/fluxent.h>
#include <fluxent/flux_app.h>
#include <fluxent/flux_filedialog.h>
#include <math.h>
#include "enc.h"
#include "engine.h"
#include "lang.h"
#include "recognizer.h"
#include "util.h"
#include "wav.h"

#define APP_VERSION "1.2.0"
#define APP_REPO_OWNER "cgyihai"
#define APP_REPO_NAME "DTSHD.Encoder"

/* ---- 文本字段 ---- */
enum {
	TF_SINGLE, TF_OUTPUT,
	TF_CH0, TF_CH1, TF_CH2, TF_CH3, TF_CH4, TF_CH5, TF_CH6, TF_CH7,
	TF_START, TF_END, TF_FROM, TF_TO, TF_REF,
	TF_PRIMARY, TF_MONO_L, TF_MONO_R, TF_MONO_C, TF_MONO_LS, TF_MONO_RS,
	TF_AAF_FILE, TF_AAF_UNI, TF_AAF_LF, TF_AAF_RF, TF_AAF_C, TF_AAF_LS, TF_AAF_RS, TF_AAF_LFE,
	TF_PAN_LF, TF_PAN_RF, TF_PAN_C, TF_PAN_LS, TF_PAN_RS,
	TF_CSV, TF_PROGINFO,
	TF_INFO_FILE, TF_VERIFY_FILE, TF_SPLIT_IN, TF_SPLIT_TC, TF_SPLIT_O1, TF_SPLIT_O2,
	TF_JOIN_1, TF_JOIN_2, TF_JOIN_OUT, TF_TRIM_IN, TF_TRIM_S, TF_TRIM_E, TF_TRIM_OUT,
	TF_SIL_IN, TF_SIL_HEAD, TF_SIL_TAIL, TF_SIL_NEW, TF_SIL_OUT,
	TF_RE_FILE, TF_RE_START, TF_META_FILE, TF_META_START, TF_META_DIAL,
	TF_APPEND_OUT, TF_PBR_FILE, TF_RAWCMD, TF_TOOLDIR,
	TF_D51 = 100, /* 18 */
	TF_D20 = 120, /* 12 */
	TF_APP = 140, /* 12 行 x 3 (file,start,end) */
	TF_COUNT = 180
};
#define APP_ROWS 12

enum {
	BF_SINGLE, BF_AUTODETECT, BF_9624, BF_ATTEN, BF_ESPHASE, BF_PREMIX, BF_ENTIRE, BF_USEREF, BF_USEPA, BF_AAF, BF_AAFINDEP,
	BF_AAFPAN, BF_SEAMSINGLE, BF_SEAMCSV, BF_EXPRESS, BF_WIDE, BF_USE51, BF_USECUR, BF_LEGACY, BF_USE20, BF_LTRT, BF_SATUR,
	BF_EMBDMX, BF_EXP_BS, BF_EXP_DMX, BF_MICA, BF_TIPS, BF_ANIM, BF_AUTOUPD, BF_COUNT
};
enum {
	SF_DEST, SF_STREAM, SF_ENCTYPE, SF_RATE, SF_BW, SF_CORE, SF_DIAL, SF_FADE_DN, SF_FADE_UP, SF_FRAMERATE, SF_LAYOUT,
	SF_RE_FPS, SF_META_FPS, SF_THEME, SF_LANG, SF_COUNT
};

/* ---- 消息 ---- */
enum {
	MSG_NONE, MSG_NAV, MSG_RESIZE, MSG_TEXT, MSG_BOOL, MSG_FADER, MSG_ACT, MSG_FILE, MSG_DROP, MSG_RADIO_MODE, MSG_DLG,
	MSG_LOG, MSG_ENG_STATE, MSG_TOOL_FRAME, MSG_ENC_PROGRESS, MSG_ENC_DONE, MSG_ENC_ERROR, MSG_CONFIRM_ASK, MSG_REMAPLOG,
	MSG_JOBS_CHANGED, MSG_UPDATE_RESULT, MSG_BROWSE, MSG_BROWSE_SAVE, MSG_ST_TAB, MSG_PBR_DATA, MSG_JOB_SEL,
	MSG_SEL_BASE = 1000
};

enum {
	ACT_RESET = 1, ACT_LOAD, ACT_SAVE, ACT_SAVEAS, ACT_CLEARALL, ACT_BROWSE_SINGLE, ACT_BROWSE_OUT, ACT_BROWSE_AAF, ACT_BROWSE_CSV,
	ACT_ENCODE, ACT_ABORT, ACT_QUEUE, ACT_PREV_CFG, ACT_PREV_CMD, ACT_VIEWLOG,
	ACT_Q_UP, ACT_Q_DOWN, ACT_Q_CLEARDONE, ACT_Q_CLEAR, ACT_Q_INFO,
	ACT_BROWSE_TOOLDIR, ACT_DETECT, ACT_OPENDIR, ACT_SAVE_RECONNECT, ACT_GITHUB, ACT_CHECKUPD, ACT_DOWNLOAD,
	ACT_ST_INFO, ACT_ST_VERIFY, ACT_ST_SPLIT, ACT_ST_JOIN, ACT_ST_TRIM, ACT_ST_SIL, ACT_ST_RESTRIPE, ACT_ST_META, ACT_ST_APPEND,
	ACT_ST_PBR, ACT_ST_RAW, ACT_ST_CANCEL, ACT_ST_ADDROW, ACT_DLG_CLOSE, ACT_DLG_COPY,
	ACT_BROWSE_CH = 100,  /* +0..7 */
	ACT_TOGGLE_BASE = 200, /* 保留 */
	ACT_ROW_BROWSE = 300, /* +row */
	ACT_ROW_REMOVE = 330  /* +row */
};

enum { DLG_NONE, DLG_PREVIEW, DLG_QUEUE, DLG_INFO, DLG_CONFIRM };
enum { DK_QUEUE, DK_CFG, DK_CMD, DK_LOG, DK_COUNT };
enum { PS_IDLE, PS_WORKING, PS_DONE, PS_ERROR };

typedef struct RowInfo { char ch[8], bw[8], fs[12], dur[20]; double sec; int bits, rate; } RowInfo;

typedef struct Model {
	int   page;
	int   prev_page;
	int   win_w;
	int   win_h;
	bool  nav_open;
	char *tf[TF_COUNT];
	bool  bf[BF_COUNT];
	int   sf[SF_COUNT];
	RowInfo row[8];
	RowInfo single;
	int   single_chcount;
	int   nrows_append;
	int   st_tab;
	/* 进度/引擎 */
	char  progress_text[640];
	float progress;
	bool  indeterminate;
	int   pstate;
	int   eng_state;     /* 0 未就绪 1 连接中 2 已连接 */
	int   tools_state;
	char  eng_text[256];
	Sb    log;
	Sb    st_log;
	char  op_status[160];
	bool  op_visible, op_indet;
	/* 对话框 */
	int   dialog;
	char  dlg_title[160];
	char *dlg_text;
	bool  dlg_editable;
	int   sel_job;
	/* 设置页 */
	bool  tool_ok;
	char  update_status[256];
	bool  update_avail;
	char  download_url[256];
	/* PBR */
	double *pbr; int npbr;
	/* 工具集检测 */
	bool  file_ok[5];
} Model;

typedef struct Ctx {
	FluxApp   *app;
	Model     *m;
	EngineHost enc, tools;
	JobQueue   q;
	char       tool_dir[1024];
	volatile LONG aborted;
	volatile LONG encoding;
	HANDLE     confirm_evt;
	volatile LONG confirm_result;
	char       queue_dir[1024];
} Ctx;
extern Ctx G;

/* app.c */
void   model_init(Model *m);
void   app_update(void *model, XtkMsg msg);
void   app_on_start(FluxApp *app, void *user);
void   app_on_stop(FluxApp *app, void *user);
void   app_log(Model *m, const char *msg);
void   post_str(int tag, const char *s);
void   settings_load(Model *m);
void   settings_save(Model *m);
bool   toolset_ready(void);
const char *tf_get(const Model *m, int f);
int    cur_layout_id(const Model *m);
int    layout_channels(const Model *m, char out[][8]);
void   encode_cfg_text(Model *m, char **out);

/* ui.c */
XtkEl *app_view(XtkUi *ui, void *model);

/* 独立弹窗（队列 / 预览 / 日志）：每个都是单独的 FluxApp 窗口 */
typedef struct DlgWin {
	struct Model *m;
	int      kind;
	char     heading[160], sub[200];
	wchar_t  wtitle[160];
	char    *text;
	FluxApp *app;
	XtkHost *host;
	XtkRt   *rt;
	HWND     hwnd;
	size_t   last_len;
} DlgWin;
XtkEl *dlgwin_view(XtkUi *ui, void *model);
