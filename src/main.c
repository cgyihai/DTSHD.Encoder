#include "app.h"
#include <windows.h>
#include <mmsystem.h>

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmdLine, int showCmd) {
	timeBeginPeriod(1); /* smooth animation pacing: 1ms timer granularity for the whole process */
	(void) hInst; (void) hPrev; (void) cmdLine; (void) showCmd;
	/* 必须最先设置 DPI awareness：OleInitialize 等 COM 初始化一旦先跑会锁定 awareness context，
	   之后再设会失败，导致进程按 dpi-unaware 运行（窗口小且被系统位图拉伸模糊）。 */
	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
	flux_controls_all();
	static Model model;
	model_init(&model);
	FluxAppCfg cfg = {
	  .title = L"DTS-HD Master Audio Suite",
	  .width = 1440,
	  .height = 940,
	  .backdrop = model.bf[BF_MICA] ? FLUX_BACKDROP_MICA : FLUX_BACKDROP_NONE,
	  .on_start = app_on_start,
	  .on_stop = app_on_stop,
	  .user = &model,
	};
	return flux_run(&cfg, &model, app_update, app_view);
}
