#include "engine.h"
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tlhelp32.h>

#pragma comment(lib, "ws2_32.lib")

/* =========================================================
 *  文本 / 路径转换
 * ========================================================= */
bool et_is_ascii(const char *s) {
	for (; s && *s; s++) if ((unsigned char) *s > 0x7F) return false;
	return true;
}
static bool can_encode(const char *u8) {
	if (et_is_ascii(u8)) return true;
	bool lossy = false;
	char *a = u2ansi(u8, &lossy);
	free(a);
	return !lossy;
}
char *et_safe_existing(const char *u8) {
	if (sempty(u8) || et_is_ascii(u8)) return sdup(u8);
	wchar_t *w = u2w(u8);
	wchar_t buf[2048];
	DWORD n = GetShortPathNameW(w, buf, 2048);
	free(w);
	if (n > 0 && n < 2048) {
		char *s = w2u(buf);
		if (et_is_ascii(s)) return s;
		free(s);
	}
	return can_encode(u8) ? sdup(u8) : NULL;
}
char *et_safe_output_prefix(const char *dir_sep, const char *name) {
	char *dir = sdup(dir_sep);
	if (!sempty(dir) && !et_is_ascii(dir)) {
		mkdirs(dir);
		char *tmp = sdup(dir);
		size_t n = strlen(tmp);
		while (n && (tmp[n - 1] == '\\' || tmp[n - 1] == '/')) tmp[--n] = 0;
		char *safe = et_safe_existing(tmp);
		free(tmp);
		if (!safe) { free(dir); return NULL; }
		free(dir);
		dir = path_join(safe, "");
		free(safe);
	}
	if (!can_encode(name)) { free(dir); return NULL; }
	Sb s; sb_init(&s);
	sb_puts(&s, dir);
	sb_puts(&s, name);
	free(dir);
	return sb_take(&s);
}
char *et_command_paths_safe(const char *cmd, char **bad) {
	Sb out, badsb;
	sb_init(&out); sb_init(&badsb);
	const char *p = cmd;
	while (*p) {
		if (*p != '"') { sb_putc(&out, *p++); continue; }
		const char *q = strchr(p + 1, '"');
		if (!q) { sb_puts(&out, p); break; }
		char *arg = (char *) malloc((size_t) (q - p));
		memcpy(arg, p + 1, (size_t) (q - p - 1));
		arg[q - p - 1] = 0;
		char *safe = NULL;
		if (et_is_ascii(arg)) safe = sdup(arg);
		else if (path_exists(arg)) safe = et_safe_existing(arg);
		else {
			char *dir = path_dirname(arg);
			char *dsep = sempty(dir) ? sdup("") : path_join(dir, "");
			safe = et_safe_output_prefix(dsep, path_filename(arg));
			free(dir); free(dsep);
		}
		if (!safe) { sb_puts(&badsb, arg); sb_putc(&badsb, '\n'); sb_putc(&out, '"'); sb_puts(&out, arg); sb_putc(&out, '"'); }
		else { sb_putc(&out, '"'); sb_puts(&out, safe); sb_putc(&out, '"'); }
		free(safe); free(arg);
		p = q + 1;
	}
	if (bad) *bad = sb_take(&badsb); else sb_free(&badsb);
	return sb_take(&out);
}

/* =========================================================
 *  进程工具
 * ========================================================= */
static int proc_count(const wchar_t *name) {
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snap == INVALID_HANDLE_VALUE) return 0;
	PROCESSENTRY32W pe = {sizeof pe};
	int n = 0;
	if (Process32FirstW(snap, &pe)) do { if (_wcsicmp(pe.szExeFile, name) == 0) n++; } while (Process32NextW(snap, &pe));
	CloseHandle(snap);
	return n;
}
static void proc_kill(const wchar_t *name) {
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snap == INVALID_HANDLE_VALUE) return;
	PROCESSENTRY32W pe = {sizeof pe};
	if (Process32FirstW(snap, &pe)) do {
		if (_wcsicmp(pe.szExeFile, name) != 0) continue;
		HANDLE h = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, pe.th32ProcessID);
		if (h) { TerminateProcess(h, 0); WaitForSingleObject(h, 2000); CloseHandle(h); }
	} while (Process32NextW(snap, &pe));
	CloseHandle(snap);
}

/* =========================================================
 *  EngineHost
 * ========================================================= */
static void diag(EngineHost *h, const char *fmt, ...) {
	if (!h->on_diag) return;
	char buf[1024], out[1100];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof buf, fmt, ap);
	va_end(ap);
	snprintf(out, sizeof out, "[EngineHost] %s", buf);
	h->on_diag(h->ud, out);
}

void host_init(EngineHost *h, const char *tool_dir, const char *exe, int port) {
	memset(h, 0, sizeof *h);
	h->sock = INVALID_SOCKET;
	strncpy(h->tool_dir, tool_dir ? tool_dir : "", sizeof h->tool_dir - 1);
	strncpy(h->server_exe, exe, sizeof h->server_exe - 1);
	h->port = port;
	InitializeCriticalSection(&h->lock);
	InitializeCriticalSection(&h->connect_lock);
	WSADATA wsa;
	WSAStartup(MAKEWORD(2, 2), &wsa);
}
void host_set_toolDir(EngineHost *h, const char *tool_dir) {
	strncpy(h->tool_dir, tool_dir ? tool_dir : "", sizeof h->tool_dir - 1);
}
bool host_connected(EngineHost *h) { return InterlockedCompareExchange(&h->connected, 0, 0) != 0; }
bool host_is_master(EngineHost *h) { return atoi(h->license) == 101; }
bool host_is_authorized(EngineHost *h) { int v = atoi(h->license); return v == 101 || v == 10; }

static void close_sock(EngineHost *h) {
	EnterCriticalSection(&h->lock);
	if (h->sock != INVALID_SOCKET) { shutdown(h->sock, SD_BOTH); closesocket(h->sock); h->sock = INVALID_SOCKET; }
	LeaveCriticalSection(&h->lock);
}

static void frame_arrived(EngineHost *h, const char *ansi, int len) {
	char *u8 = ansi2u(ansi, (size_t) len);
	if (len > 0 && ansi[0] == 'C') {
		const char *s = u8 + (strlen(u8) > 2 ? 2 : strlen(u8));
		char *t = trimmed_dup(s);
		strncpy(h->license, t, sizeof h->license - 1);
		free(t);
	}
	if (h->on_payload) h->on_payload(h->ud, u8);
	free(u8);
}

static DWORD WINAPI rx_main(void *arg) {
	EngineHost *h = (EngineHost *) arg;
	SOCKET s = h->sock;
	char  *acc = (char *) malloc(65536);
	int    n = 0, cap = 65536;
	char   buf[4096];
	while (!h->stop) {
		int r = recv(s, buf, sizeof buf, 0);
		if (r <= 0) break;
		if (n + r > cap) { cap = (n + r) * 2; acc = (char *) realloc(acc, (size_t) cap); }
		memcpy(acc + n, buf, (size_t) r);
		n += r;
		while (n >= 4) {
			char hdr[5] = {acc[0], acc[1], acc[2], acc[3], 0};
			char *e = NULL;
			long len = strtol(hdr, &e, 10);
			if (*e || len < 0) { n = 0; break; }
			if (n < 4 + len) break;
			frame_arrived(h, acc + 4, (int) len);
			memmove(acc, acc + 4 + len, (size_t) (n - 4 - len));
			n -= 4 + (int) len;
		}
	}
	free(acc);
	if (!h->stop && h->sock == s) {
		InterlockedExchange(&h->connected, 0);
		h->license[0] = 0;
		if (h->on_state) h->on_state(h->ud, false);
	}
	return 0;
}

static bool try_connect(EngineHost *h) {
	SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (s == INVALID_SOCKET) return false;
	struct sockaddr_in a = {0};
	a.sin_family = AF_INET;
	a.sin_port = htons((u_short) h->port);
	a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if (connect(s, (struct sockaddr *) &a, sizeof a) != 0) { closesocket(s); return false; }
	int one = 1;
	setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *) &one, sizeof one);
	h->stop = 0;
	h->sock = s;
	InterlockedExchange(&h->connected, 1);
	h->rx_thread = CreateThread(NULL, 0, rx_main, h, 0, NULL);
	return true;
}
static bool connect_retry(EngineHost *h, int attempts, int delay_ms) {
	for (int i = 0; i < attempts; i++) {
		if (try_connect(h)) return true;
		Sleep((DWORD) delay_ms);
	}
	return false;
}

static void ensure_process(EngineHost *h) {
	wchar_t *wname = u2w(h->server_exe);
	if (proc_count(wname) > 0) { diag(h, "%s 已在运行", h->server_exe); free(wname); return; }
	free(wname);
	char *path = path_join(h->tool_dir, h->server_exe);
	if (!path_exists(path)) { diag(h, "%s 不存在: %s", h->server_exe, path); free(path); return; }
	wchar_t *wp = u2w(path), *wd = u2w(h->tool_dir);
	wchar_t cmd[2200];
	_snwprintf(cmd, 2200, L"\"%s\"", wp);
	STARTUPINFOW si = {sizeof si};
	si.dwFlags = STARTF_USESHOWWINDOW;
	si.wShowWindow = SW_HIDE;
	PROCESS_INFORMATION pi = {0};
	if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, wd, &si, &pi)) {
		diag(h, "%s 已启动 (PID=%lu)", h->server_exe, pi.dwProcessId);
		Sleep(150);
		DWORD ec = STILL_ACTIVE;
		if (GetExitCodeProcess(pi.hProcess, &ec) && ec != STILL_ACTIVE)
			diag(h, "!! %s 启动后立即退出 (ExitCode=%lu)，可能缺少依赖或配置", h->server_exe, ec);
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
	} else diag(h, "启动 %s 失败: %lu", h->server_exe, GetLastError());
	free(path); free(wp); free(wd);
}

bool host_ensure_connected(EngineHost *h) {
	if (host_connected(h)) return true;
	EnterCriticalSection(&h->connect_lock);
	bool ok = host_connected(h);
	if (!ok) {
		if (h->rx_thread) { WaitForSingleObject(h->rx_thread, 500); CloseHandle(h->rx_thread); h->rx_thread = NULL; }
		wchar_t *wname = u2w(h->server_exe);
		if (proc_count(wname) > 0) {
			diag(h, "尝试连接已有引擎实例…");
			if (connect_retry(h, 5, 200)) {
				diag(h, "已连接到现有引擎实例。");
				ok = true;
			} else {
				diag(h, "现有实例无法连接（可能已停止监听），清理后重启…");
				proc_kill(wname);
				Sleep(200);
			}
		}
		free(wname);
		if (!ok) {
			diag(h, "启动 %s …", h->server_exe);
			ensure_process(h);
			ok = connect_retry(h, 20, 200);
			if (ok) diag(h, "引擎已连接。");
			else diag(h, "!! 无法连接 %s（已启动但连接失败，请检查 DTS-HD_Tool 依赖）", h->server_exe);
		}
		if (ok && h->on_state) h->on_state(h->ud, true);
	}
	LeaveCriticalSection(&h->connect_lock);
	return ok;
}

static DWORD WINAPI connect_thread(void *arg) {
	EngineHost *h = (EngineHost *) arg;
	char *p = path_join(h->tool_dir, h->server_exe);
	bool have = path_exists(p);
	free(p);
	if (have) host_ensure_connected(h);
	InterlockedExchange(&h->connecting, 0);
	if (h->on_state) h->on_state(h->ud, host_connected(h));
	return 0;
}
void host_ensure_connected_async(EngineHost *h) {
	if (InterlockedExchange(&h->connecting, 1)) return;
	HANDLE t = CreateThread(NULL, 0, connect_thread, h, 0, NULL);
	if (t) CloseHandle(t); else InterlockedExchange(&h->connecting, 0);
}

bool host_send(EngineHost *h, const char *utf8_cmd) {
	if (!host_connected(h)) return false;
	char *ansi = u2ansi(utf8_cmd, NULL);
	size_t n = strlen(ansi);
	if (n > 9999) { free(ansi); return false; }
	char *frame = (char *) malloc(n + 5);
	snprintf(frame, 5, "%04d", (int) n);
	memcpy(frame + 4, ansi, n);
	free(ansi);
	bool ok = true;
	EnterCriticalSection(&h->lock);
	size_t sent = 0;
	while (sent < n + 4) {
		int r = send(h->sock, frame + sent, (int) (n + 4 - sent), 0);
		if (r <= 0) { ok = false; break; }
		sent += (size_t) r;
	}
	LeaveCriticalSection(&h->lock);
	free(frame);
	return ok;
}

void host_shutdown(EngineHost *h) {
	if (host_connected(h)) host_send(h, "X");
	h->stop = 1;
	close_sock(h);
	if (h->rx_thread) { WaitForSingleObject(h->rx_thread, 1000); CloseHandle(h->rx_thread); h->rx_thread = NULL; }
	InterlockedExchange(&h->connected, 0);
	wchar_t *w = u2w(h->server_exe);
	proc_kill(w);
	free(w);
}
void host_free(EngineHost *h) {
	host_shutdown(h);
	DeleteCriticalSection(&h->lock);
	DeleteCriticalSection(&h->connect_lock);
}

/* =========================================================
 *  JobQueue
 * ========================================================= */
void jq_init(JobQueue *q, const char *queue_dir) {
	memset(q, 0, sizeof *q);
	q->next_handle = 1;
	InitializeCriticalSection(&q->lock);
	strncpy(q->queue_dir, queue_dir, sizeof q->queue_dir - 1);
}
void jq_free(JobQueue *q) { DeleteCriticalSection(&q->lock); }

static void changed(JobQueue *q) { if (q->on_changed) q->on_changed(q->ud); }

static EncodeJob *find_job(JobQueue *q, int handle) {
	for (int i = 0; i < MAX_JOBS; i++) if (q->jobs[i].used && q->jobs[i].handle == handle) return &q->jobs[i];
	return NULL;
}
static void mark_final(EncodeJob *j, int code, const char *msg) {
	j->result_code = code;
	snprintf(j->result_msg, sizeof j->result_msg, "%s", msg ? msg : "");
	j->is_final = true;
}

int jq_submit(JobQueue *q, EngineHost *h, EncodeSettings *s, bool folder, char *err, size_t errcap) {
	err[0] = 0;
	EnterCriticalSection(&q->lock);
	int handle = q->next_handle++;
	LeaveCriticalSection(&q->lock);

	char hs[16];
	snprintf(hs, sizeof hs, "%d", handle);
	char cfgname[600];
	if (et_is_ascii(s->save_name) && s->save_name[0]) snprintf(cfgname, sizeof cfgname, "%s.cfg", s->save_name);
	else strcpy(cfgname, "encode.cfg");

	char *cfg_text = cfg_build(s);
	char *cfg_ansi = u2ansi(cfg_text, NULL);
	free(cfg_text);
	char *safe_cfg = NULL;
	char cfg_path[1100] = "";
	for (int c = 0; c < 3 && !safe_cfg; c++) {
		char *base = NULL;
		if (c == 0) base = sdup(q->queue_dir);
		else if (c == 1) {
			PWSTR pd = NULL;
			if (SHGetKnownFolderPath(&FOLDERID_ProgramData, 0, NULL, &pd) == S_OK) { char *u = w2u(pd); base = path_join(u, "DTS-HD_Encoder_Queue"); free(u); CoTaskMemFree(pd); }
			else continue;
		} else { char *e = exe_dir(); base = path_join(e, "EncoderQueue"); free(e); }
		char *d1 = path_join(base, hs);
		free(base);
		char *p = path_join(d1, cfgname);
		strncpy(cfg_path, p, sizeof cfg_path - 1);
		if (mkdirs(d1) && write_file(p, cfg_ansi, strlen(cfg_ansi))) safe_cfg = et_safe_existing(p);
		free(d1); free(p);
	}
	free(cfg_ansi);
	strncpy(s->cfg_path, cfg_path, sizeof s->cfg_path - 1);
	if (!safe_cfg) {
		snprintf(err, errcap, "无法创建引擎可读取的 .cfg 文件：%s", cfg_path);
		return -1;
	}

	/* 引擎可识别路径 */
	Sb bad; sb_init(&bad);
	Sb inputs; sb_init(&inputs);
	for (const char *p = s->input_order; *p;) {
		if (*p != '"') { p++; continue; }
		const char *e = strchr(p + 1, '"');
		if (!e) break;
		char *arg = (char *) malloc((size_t) (e - p));
		memcpy(arg, p + 1, (size_t) (e - p - 1));
		arg[e - p - 1] = 0;
		char *sp = et_safe_existing(arg);
		if (!sp) { sb_puts(&bad, "  "); sb_puts(&bad, arg); sb_putc(&bad, '\n'); sp = sdup(arg); }
		if (inputs.n) sb_putc(&inputs, ' ');
		sb_printf(&inputs, "\"%s\"", sp);
		free(sp); free(arg);
		p = e + 1;
	}
	char *out_prefix = et_safe_output_prefix(s->save_dir, s->save_name);
	if (!out_prefix) {
		Sb t; sb_init(&t); sb_puts(&t, s->save_dir); sb_puts(&t, s->save_name); sb_puts(&t, s->file_type);
		sb_printf(&bad, "  %s\n", sb_str(&t));
		sb_free(&t);
		out_prefix = sdup("");
	}
	char *csv = s->seamless_csv && s->csv_file[0] ? et_safe_existing(s->csv_file) : sdup(s->csv_file);
	char *aaf = s->using_aaf && s->aaf_file[0] ? et_safe_existing(s->aaf_file) : sdup(s->aaf_file);
	if (!csv) { sb_printf(&bad, "  %s\n", s->csv_file); csv = sdup(s->csv_file); }
	if (!aaf) { sb_printf(&bad, "  %s\n", s->aaf_file); aaf = sdup(s->aaf_file); }
	if (bad.n) {
		snprintf(err, errcap, "以下路径包含 DTS 引擎无法识别的字符（当前系统代码页无法表示，且该磁盘未启用 8.3 短文件名）：\n%s\n请把文件/文件夹改名为英文或数字后重试。", bad.p);
		sb_free(&bad); sb_free(&inputs); free(out_prefix); free(csv); free(aaf); free(safe_cfg);
		return -2;
	}
	sb_free(&bad);

	EnterCriticalSection(&q->lock);
	EncodeJob *j = NULL;
	for (int i = 0; i < MAX_JOBS; i++) if (!q->jobs[i].used) { j = &q->jobs[i]; break; }
	if (!j) { LeaveCriticalSection(&q->lock); snprintf(err, errcap, "任务队列已满，请先清除已完成任务。"); sb_free(&inputs); free(out_prefix); free(csv); free(aaf); free(safe_cfg); return -3; }
	memset(j, 0, sizeof *j);
	j->used = true; j->handle = handle; j->folder_based = folder; j->engine_handle = -1; j->engine_pct = -1; j->result_code = -1;
	snprintf(j->name, sizeof j->name, "%s", s->save_name);
	snprintf(j->status, sizeof j->status, "排队中");
	LeaveCriticalSection(&q->lock);
	changed(q);

	EnginePaths ep = {sb_str(&inputs), safe_cfg, out_prefix, csv, aaf};
	char *cmd = cmd_build_encode(s, folder, &ep);
	EnterCriticalSection(&q->lock);
	snprintf(q->last_command, sizeof q->last_command, "%s", cmd);
	LeaveCriticalSection(&q->lock);
	bool sent = host_send(h, cmd);
	free(cmd); sb_free(&inputs); free(out_prefix); free(csv); free(aaf); free(safe_cfg);
	if (!sent) {
		EnterCriticalSection(&q->lock);
		snprintf(j->status, sizeof j->status, "提交失败: 连接已断开");
		mark_final(j, -3, "提交失败");
		LeaveCriticalSection(&q->lock);
		changed(q);
		snprintf(err, errcap, "提交失败：引擎连接已断开。");
		return -4;
	}
	return handle;
}

static int engine_handle_of(JobQueue *q, int handle) {
	EncodeJob *j = find_job(q, handle);
	return j && j->engine_handle >= 0 ? j->engine_handle : handle;
}
void jq_cancel(JobQueue *q, EngineHost *h, int handle) {
	char cmd[64];
	EnterCriticalSection(&q->lock);
	EncodeJob *j = find_job(q, handle);
	bool folder = j ? j->folder_based : false;
	int eh = engine_handle_of(q, handle);
	LeaveCriticalSection(&q->lock);
	snprintf(cmd, sizeof cmd, "%s %d", folder ? "E c" : "E C", eh);
	host_send(h, cmd);
}
void jq_move(JobQueue *q, EngineHost *h, int handle, int dir) {
	char cmd[64];
	EnterCriticalSection(&q->lock);
	int eh = engine_handle_of(q, handle);
	LeaveCriticalSection(&q->lock);
	snprintf(cmd, sizeof cmd, "%s %d", dir < 0 ? "U" : "D", eh);
	host_send(h, cmd);
}
void jq_remove_local(JobQueue *q, int handle) {
	EnterCriticalSection(&q->lock);
	EncodeJob *j = find_job(q, handle);
	if (j) j->used = false;
	LeaveCriticalSection(&q->lock);
	if (j) changed(q);
}
static bool is_done(const EncodeJob *j) { return strstr(j->status, "完成") != NULL; }
static bool is_error(const EncodeJob *j) { return strstr(j->status, "错误") || strstr(j->status, "失败"); }
void jq_clear_completed(JobQueue *q) {
	bool any = false;
	EnterCriticalSection(&q->lock);
	for (int i = 0; i < MAX_JOBS; i++)
		if (q->jobs[i].used && (is_done(&q->jobs[i]) || is_error(&q->jobs[i]))) { q->jobs[i].used = false; any = true; }
	LeaveCriticalSection(&q->lock);
	if (any) changed(q);
}
bool jq_get(JobQueue *q, int handle, EncodeJob *out) {
	EnterCriticalSection(&q->lock);
	EncodeJob *j = find_job(q, handle);
	if (j && out) *out = *j;
	LeaveCriticalSection(&q->lock);
	return j != NULL;
}
int jq_snapshot(JobQueue *q, EncodeJob *out, int cap) {
	int n = 0;
	EnterCriticalSection(&q->lock);
	/* 按 handle 升序 */
	for (int pass = 0; pass < MAX_JOBS && n < cap; pass++) {
		EncodeJob *best = NULL;
		for (int i = 0; i < MAX_JOBS; i++) {
			EncodeJob *j = &q->jobs[i];
			if (!j->used) continue;
			if (n && j->handle <= out[n - 1].handle) continue;
			if (!best || j->handle < best->handle) best = j;
		}
		if (!best) break;
		out[n++] = *best;
	}
	LeaveCriticalSection(&q->lock);
	return n;
}
void jq_set_status(JobQueue *q, int handle, int percent, const char *status) {
	EnterCriticalSection(&q->lock);
	EncodeJob *j = find_job(q, handle);
	if (j) { if (percent >= 0) j->percent = percent; if (status) snprintf(j->status, sizeof j->status, "%s", status); }
	LeaveCriticalSection(&q->lock);
	if (j) changed(q);
}
bool jq_set_output(JobQueue *q, int handle, const char *output, const char *log) {
	EnterCriticalSection(&q->lock);
	EncodeJob *j = find_job(q, handle);
	if (j) { snprintf(j->output, sizeof j->output, "%s", output); snprintf(j->log_path, sizeof j->log_path, "%s", log); }
	LeaveCriticalSection(&q->lock);
	return j != NULL;
}
const char *jq_last_command(JobQueue *q) { return q->last_command; }

void jq_fail_active(JobQueue *q, const char *msg) {
	bool any = false;
	EnterCriticalSection(&q->lock);
	for (int i = 0; i < MAX_JOBS; i++) {
		EncodeJob *j = &q->jobs[i];
		if (!j->used || j->is_final) continue;
		mark_final(j, -2, msg);
		snprintf(j->status, sizeof j->status, "错误: 引擎连接断开");
		any = true;
	}
	LeaveCriticalSection(&q->lock);
	if (any) changed(q);
}

/* 引擎响应 → 任务状态（JobResponseParser + JobQueueService.OnResponse） */
static EncodeJob *resolve(JobQueue *q, int engine_handle) {
	if (engine_handle < 0) return NULL;
	for (int i = 0; i < MAX_JOBS; i++) if (q->jobs[i].used && q->jobs[i].engine_handle == engine_handle) return &q->jobs[i];
	EncodeJob *best = NULL;
	for (int i = 0; i < MAX_JOBS; i++) {
		EncodeJob *j = &q->jobs[i];
		if (j->used && j->engine_handle < 0 && !j->is_final && (!best || j->handle < best->handle)) best = j;
	}
	if (best) best->engine_handle = engine_handle;
	return best;
}
static int safe_int(const char *s, int dflt) {
	char *t = trimmed_dup(s), *e = NULL;
	long v = strtol(t, &e, 10);
	int r = (e == t || *e) ? dflt : (int) v;
	free(t);
	return r;
}
void jq_on_response(JobQueue *q, const char *p) {
	size_t len = strlen(p);
	if (!len) return;
	char c = p[0];
	if (c == 'C' || c == 'R') return;
	int hjob = -1;
	if (len >= 8) { char t[8]; memcpy(t, p + 2, 6); t[6] = 0; hjob = safe_int(t, -1); }
	if (!strchr("JPDXr", c)) return;
	EnterCriticalSection(&q->lock);
	EncodeJob *j = resolve(q, hjob);
	if (!j) { LeaveCriticalSection(&q->lock); return; }
	j->last_frame_ms = now_ms();
	switch (c) {
	case 'J': snprintf(j->status, sizeof j->status, "编码中"); break;
	case 'P': snprintf(j->status, sizeof j->status, "PBR 分析"); break;
	case 'D': {
		const char *rest = len > 9 ? p + 9 : "";
		int pct = -1;
		if (strlen(rest) >= 3) { char t[4] = {rest[0], rest[1], rest[2], 0}; pct = safe_int(t, -1); }
		if (pct >= 0) { j->percent = pct; j->engine_pct = pct; }
		if (pct == 100) snprintf(j->status, sizeof j->status, "校验 MD5");
		else snprintf(j->status, sizeof j->status, "编码中 %d%%", pct);
		break;
	}
	case 'X': {
		int k = -1;
		if (len >= 14) { char t[6]; memcpy(t, p + 9, 5); t[5] = 0; k = safe_int(t, -1); }
		const char *msg = (k != 0 && k != 1 && len > 15) ? p + 15 : "";
		if (k == 0) j->percent = 100;
		if (k == 0) snprintf(j->status, sizeof j->status, "完成");
		else if (k == 1) snprintf(j->status, sizeof j->status, "已取消");
		else snprintf(j->status, sizeof j->status, "错误: %.60s", msg);
		mark_final(j, k, msg);
		break;
	}
	case 'r': j->used = false; break;
	}
	LeaveCriticalSection(&q->lock);
	changed(q);
}
