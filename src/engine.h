#pragma once
#include "enc.h"
#include <winsock2.h>

/* 与原生引擎（DtsJobQueue.exe:4444 / DTSToolFramewrk.exe:4442）的通信：
 * 帧 = [4 位 ASCII 十进制长度][payload（系统 ANSI 代码页）]，对应 DtsCommClient.cs / EngineHost.cs */

typedef struct EngineHost EngineHost;
typedef void (*HostPayloadFn)(void *ud, const char *utf8_payload);
typedef void (*HostTextFn)(void *ud, const char *utf8_text);
typedef void (*HostStateFn)(void *ud, bool connected);

struct EngineHost {
	char             tool_dir[1024];
	char             server_exe[64];
	int              port;
	SOCKET           sock;
	HANDLE           rx_thread;
	volatile LONG    connected;
	volatile LONG    connecting;
	volatile LONG    stop;
	CRITICAL_SECTION lock;
	CRITICAL_SECTION connect_lock;
	char             license[32];
	HostPayloadFn    on_payload;
	HostTextFn       on_diag;
	HostStateFn      on_state;
	void            *ud;
};

void host_init(EngineHost *h, const char *tool_dir, const char *exe, int port);
void host_free(EngineHost *h);
void host_set_toolDir(EngineHost *h, const char *tool_dir);
bool host_connected(EngineHost *h);
bool host_ensure_connected(EngineHost *h);          /* 阻塞（只在工作线程调用） */
void host_ensure_connected_async(EngineHost *h);    /* 后台线程连接 */
bool host_send(EngineHost *h, const char *utf8_cmd);
void host_shutdown(EngineHost *h);                  /* 发送 X 并清理进程 */
bool host_is_master(EngineHost *h);
bool host_is_authorized(EngineHost *h);

/* ---- 任务队列（JobQueueService.cs）---- */
#define MAX_JOBS 64
typedef struct EncodeJob {
	bool   used;
	int    handle;
	bool   folder_based;
	char   name[256];
	char   output[1024];
	char   log_path[1100];
	int    engine_handle;
	int    engine_pct;
	double last_frame_ms;
	bool   is_final;
	int    result_code;
	char   result_msg[512];
	int    percent;
	char   status[96];
} EncodeJob;

typedef struct JobQueue {
	EncodeJob        jobs[MAX_JOBS];
	int              next_handle;
	CRITICAL_SECTION lock;
	char             queue_dir[1024];
	char             last_command[8192];
	void           (*on_changed)(void *ud);
	void            *ud;
} JobQueue;

void jq_init(JobQueue *q, const char *queue_dir);
void jq_free(JobQueue *q);
/* 返回任务句柄；<0 失败，err 里是可直接展示的说明。含写 .cfg、路径转换、发送命令 */
int  jq_submit(JobQueue *q, EngineHost *h, EncodeSettings *s, bool folder, char *err, size_t errcap);
void jq_cancel(JobQueue *q, EngineHost *h, int handle);
void jq_move(JobQueue *q, EngineHost *h, int handle, int dir);
void jq_remove_local(JobQueue *q, int handle);
void jq_clear_completed(JobQueue *q);
bool jq_get(JobQueue *q, int handle, EncodeJob *out);
int  jq_snapshot(JobQueue *q, EncodeJob *out, int cap);
void jq_set_status(JobQueue *q, int handle, int percent, const char *status);
void jq_on_response(JobQueue *q, const char *payload);       /* rx 线程 */
void jq_fail_active(JobQueue *q, const char *msg);
bool jq_set_output(JobQueue *q, int handle, const char *output, const char *log);
const char *jq_last_command(JobQueue *q);

/* ---- 文本/路径转换（EngineText.cs）---- */
bool  et_is_ascii(const char *s);
char *et_safe_existing(const char *u8);                    /* NULL = 引擎无法识别 */
char *et_safe_output_prefix(const char *dir, const char *name);
char *et_command_paths_safe(const char *cmd, char **bad);  /* bad: 换行分隔的无法识别路径，可为 NULL */
