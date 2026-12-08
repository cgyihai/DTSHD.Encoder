#include <fluxent/fluxent.h>
#include <fluxent/flux_app.h>

#include <math.h>

enum
{
	MSG_INC = 1,
	MSG_DEC,
	MSG_RESET,
};

typedef struct Model {
	int n;
} Model;

static void update(void *model, XtkMsg msg) {
	Model *m = model;
	switch (msg.tag) {
	case MSG_INC   : m->n++; break;
	case MSG_DEC   : m->n--; break;
	case MSG_RESET : m->n = 0; break;
	default        : break;
	}
}

static XtkEl *view(XtkUi *ui, void *model) {
	Model const *m = model;
	return xtk_column(
	  ui, (XtkStackDesc) {.gap = 16, .padding = {32, 32, 32, 32}, .align = XENT_FLEX_ALIGN_START},
	  xtk_kids(
		xtk_text(ui, "Counter", (XtkTextDesc) {.size = 28, .weight = XTK_FONT_SEMI_BOLD}),
		xtk_text(ui, xtk_fmt(ui, "Value: %d", m->n), (XtkTextDesc) {.size = 20}),
		xtk_row(
		  ui, (XtkStackDesc) {.gap = 8, .align = XENT_FLEX_ALIGN_CENTER},
		  xtk_kids(
			xtk_sized(xtk_button(ui, "−", (XtkButtonDesc) {.click = xtk_msg(MSG_DEC)}), 48, NAN),
			xtk_sized(
			  xtk_button(ui, "+", (XtkButtonDesc) {.style = XTK_BUTTON_ACCENT, .click = xtk_msg(MSG_INC)}), 48, NAN
			),
			xtk_button(ui, "Reset", (XtkButtonDesc) {.style = XTK_BUTTON_SUBTLE, .click = xtk_msg(MSG_RESET)})
		  )
		)
	  )
	);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmdLine, int showCmd) {
	( void ) hInst;
	( void ) hPrev;
	( void ) cmdLine;
	( void ) showCmd;

	flux_controls_use(&flux_ctrl_container);
	flux_controls_use(&flux_ctrl_text);
	flux_controls_use(&flux_ctrl_button);
	static Model model;
	return flux_run(
	  &(FluxAppCfg) {.title = L"${TARGET_NAME}", .width = 480, .height = 320, .backdrop = FLUX_BACKDROP_MICA},
	  &model, update, view
	);
}
