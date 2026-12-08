/* 无界面端到端测试：连接真实 DtsJobQueue 引擎，提交 7.1 编码任务并监视结果 */
#include "../src/enc.h"
#include "../src/engine.h"
#include "../src/util.h"
#include "../src/wav.h"
#include <stdio.h>

static EngineHost enc;
static JobQueue q;

#define LOG(...)            \
	do {                  \
		fprintf(stderr, __VA_ARGS__); \
	} while (0)

static void on_payload(void *ud, const char *p) {
	(void) ud;
	LOG("[rx] %.120s\n", p);
	jq_on_response(&q, p);
}
static void on_diag(void *ud, const char *t) {
	(void) ud;
	LOG("[diag] %.160s\n", t);
}

int main(int argc, char **argv) {
	const char *tool = argc > 1 ? argv[1] : "D:\\APP_Developer\\DTS-HD_Master_Audio_New\\DTS-HD_Encoder_C\\Tool";
	LOG("main start\n");
	char tmp[1024];
	snprintf(tmp, sizeof tmp, "%s\\enctest_queue", getenv("TEMP") ? getenv("TEMP") : ".");
	LOG("step1\n");
	mkdirs(tmp);
	LOG("step2\n");
	jq_init(&q, tmp);
	LOG("step3\n");

	host_init(&enc, tool, "DtsJobQueue.exe", 4444);
	LOG("step4\n");
	enc.on_payload = on_payload;
	enc.on_diag = on_diag;
	LOG("connecting...\n");
	if (!host_ensure_connected(&enc)) {
		LOG("CONNECT FAILED\n");
		return 1;
	}
	LOG("connected. master=%d auth=%d\n", host_is_master(&enc), host_is_authorized(&enc));

	WavInfo w;
	if (wav_read("test_wav\\movie_L.wav", &w)) LOG("wav: ch=%d bits=%d rate=%d sec=%.2f\n", w.channels, w.bits, w.sample_rate, w.seconds);
	else LOG("wav parse FAILED\n");
	LOG("8ch needs_remap=%d\n", wav_needs_remap("test_wav\\movie_8ch.wav", CL_PA_71_LssRss_LsrRsr));

	EncodeSettings s;
	es_defaults(&s);
	s.layout = CL_PA_71_LssRss_LsrRsr;
	s.sample_rate = s.core_sample_rate = 48000;
	s.bit_width = s.core_bit_width = 24;
	strcpy(s.frame_rate, "23.976");
	s.use_lfe = true;
	s.is_lossless = true;
	s.bit_rate = 1509;
	strcpy(s.residual, "-r1");
	s.dialnorm = -31;
	s.use_dialnorm = true;
	s.encode_entire = true;
	strcpy(s.tc_start, "00:00:00:00");
	strcpy(s.tc_end, "00:00:07:05");
	strcpy(s.tc_from, "00:00:00:00");
	strcpy(s.tc_to, "00:00:07:05");
	s.dest_format = DF_BD;
	s.mt_bd = true;
	strcpy(s.file_type, ".dtshd");
	s.wide_remap = true;
	const char *order[8] = {"L", "R", "C", "LFE", "Lss", "Rss", "Lsr", "Rsr"};
	Sb ord;
	sb_init(&ord);
	char cwd[512];
	GetCurrentDirectoryA(sizeof cwd, cwd);
	for (int i = 0; i < 8; i++) {
		if (i) sb_putc(&ord, ' ');
		sb_printf(&ord, "\"%s\\test_wav\\movie_%s.wav\"", cwd, order[i]);
	}
	snprintf(s.input_order, sizeof s.input_order, "%s", sb_str(&ord));
	sb_free(&ord);
	snprintf(s.save_dir, sizeof s.save_dir, "%s\\test_out\\", cwd);
	snprintf(s.save_name, sizeof s.save_name, "enctest");
	mkdirs(s.save_dir);

	char *cfg = cfg_build(&s);
	LOG("--- cfg len %d ---\n", (int) strlen(cfg));
	free(cfg);

	char err[1500] = "";
	int h = jq_submit(&q, &enc, &s, false, err, sizeof err);
	if (h < 0) {
		LOG("SUBMIT FAILED: %s\n", err);
		return 2;
	}
	LOG("submitted handle=%d\n", h);
	LOG("cmd: %.300s\n", jq_last_command(&q));
	char *out = path_join(s.save_dir, "enctest.dtshd");
	char *logp = path_join(s.save_dir, "enctest.dtshd_log.txt");
	jq_set_output(&q, h, out, logp);

	double t0 = now_ms();
	while (now_ms() - t0 < 120000) {
		Sleep(1000);
		EncodeJob j;
		jq_get(&q, h, &j);
		int64_t sz = file_size(out);
		LOG("[%ds] status=%s pct=%d eng=%d size=%lld final=%d rc=%d\n", (int) ((now_ms() - t0) / 1000), j.status, j.percent, j.engine_pct, (long long) sz, j.is_final,
		    j.result_code);
		if (j.is_final || strstr(j.status, "完成") || strstr(j.status, "错误")) break;
	}
	EncodeJob j;
	jq_get(&q, h, &j);
	LOG("final: status=%s rc=%d msg=%.100s size=%lld\n", j.status, j.result_code, j.result_msg, (long long) file_size(out));
	size_t ln;
	char *logtxt = read_file(logp, &ln);
	if (logtxt) {
		LOG("--- log tail ---\n%.500s\n", logtxt + (ln > 500 ? ln - 500 : 0));
		free(logtxt);
	}
	host_shutdown(&enc);
	host_free(&enc);
	return 0;
}
