#ifndef XTK_TYPES_H
#define XTK_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <assert.h>

#include "xtk_ids.h"

typedef struct XtkColor {
	uint32_t rgba;
} XtkColor;

static_assert(sizeof(XtkColor) == 4, "XtkColor is a packed 0xRRGGBBAA word");

static XtkColor inline xtk_color_rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
	XtkColor c = {(( uint32_t ) r << 24) | (( uint32_t ) g << 16) | (( uint32_t ) b << 8) | a};
	return c;
}

static XtkColor inline xtk_color_rgb(uint8_t r, uint8_t g, uint8_t b) { return xtk_color_rgba(r, g, b, 255); }

static XtkColor inline xtk_color_hex(uint32_t hex) {
	uint8_t r = (hex >> 16) & 0xff;
	uint8_t g = (hex >> 8) & 0xff;
	uint8_t b = hex & 0xff;
	return xtk_color_rgb(r, g, b);
}

static float inline xtk_color_rf(XtkColor c) { return ((c.rgba >> 24) & 0xff) / 255.0f; }

static float inline xtk_color_gf(XtkColor c) { return ((c.rgba >> 16) & 0xff) / 255.0f; }

static float inline xtk_color_bf(XtkColor c) { return ((c.rgba >> 8) & 0xff) / 255.0f; }

static float inline xtk_color_af(XtkColor c) { return (c.rgba & 0xff) / 255.0f; }

static int inline xtk_utf8_len(char const *s) {
	int n = 0;
	for (; s && *s; s++)
		if ((*s & 0xc0) != 0x80) n++;
	return n;
}

static bool inline xtk_ctrl_islist(XtkCtrlType t) {
	return t == XTK_CTRL_LIST
	    || t == XTK_CTRL_LISTBOX
	    || t == XTK_CTRL_GRIDVIEW
	    || t == XTK_CTRL_REPEATER
	    || t == XTK_CTRL_ITEMSVIEW;
}

typedef enum XtkFontWeight
{
	XTK_FONT_INHERIT     = 0,
	XTK_FONT_THIN        = 100,
	XTK_FONT_EXTRA_LIGHT = 200,
	XTK_FONT_LIGHT       = 300,
	XTK_FONT_REGULAR     = 400,
	XTK_FONT_MEDIUM      = 500,
	XTK_FONT_SEMI_BOLD   = 600,
	XTK_FONT_BOLD        = 700,
	XTK_FONT_EXTRA_BOLD  = 800,
	XTK_FONT_BLACK       = 900,
} XtkFontWeight;

typedef enum XtkTextAlign
{
	XTK_TEXT_LEFT,
	XTK_TEXT_CENTER,
	XTK_TEXT_RIGHT,
	XTK_TEXT_JUSTIFY,
} XtkTextAlign;

typedef enum XtkTextTrim
{
	XTK_TRIM_NONE,
	XTK_TRIM_CHAR,
	XTK_TRIM_CHAR_ELLIPSIS,
	XTK_TRIM_WORD,
	XTK_TRIM_WORD_ELLIPSIS,
	XTK_TRIM_PATH_ELLIPSIS,
} XtkTextTrim;

typedef enum XtkDropOperation
{
	XTK_DROP_NONE,
	XTK_DROP_COPY,
	XTK_DROP_MOVE,
	XTK_DROP_LINK,
} XtkDropOperation;

typedef enum XtkButtonStyle
{
	XTK_BUTTON_STANDARD,
	XTK_BUTTON_SUBTLE,
	XTK_BUTTON_TEXT,
	XTK_BUTTON_ACCENT,
} XtkButtonStyle;

typedef enum XtkTickPlacement
{
	XTK_TICK_INLINE = 0,
	XTK_TICK_TOP_LEFT,
	XTK_TICK_BOTTOM_RIGHT,
	XTK_TICK_OUTSIDE,
	XTK_TICK_NONE,
} XtkTickPlacement;

typedef enum XtkSliderSnap
{
	XTK_SLIDER_SNAP_STEP = 0,
	XTK_SLIDER_SNAP_TICKS,
} XtkSliderSnap;

typedef enum XtkCheckState
{
	XTK_CHECK_UNCHECKED = 0,
	XTK_CHECK_CHECKED,
	XTK_CHECK_INDETERMINATE,
} XtkCheckState;

typedef enum XtkProgressState
{
	XTK_PROGRESS_NORMAL = 0,
	XTK_PROGRESS_PAUSED,
	XTK_PROGRESS_ERROR,
} XtkProgressState;

typedef enum XtkImageStretch
{
	XTK_IMAGE_NONE = 0,
	XTK_IMAGE_FILL,
	XTK_IMAGE_UNIFORM,
	XTK_IMAGE_UNIFORM_TO_FILL,
} XtkImageStretch;

typedef enum XtkBadgeMode
{
	XTK_BADGE_DOT,
	XTK_BADGE_NUMBER,
	XTK_BADGE_ICON,
} XtkBadgeMode;

typedef enum XtkLandmark
{
	XTK_LANDMARK_NONE = 0,
	XTK_LANDMARK_CUSTOM,
	XTK_LANDMARK_FORM,
	XTK_LANDMARK_MAIN,
	XTK_LANDMARK_NAVIGATION,
	XTK_LANDMARK_SEARCH,
} XtkLandmark;

typedef enum XtkLiveSetting
{
	XTK_LIVE_OFF = 0,
	XTK_LIVE_POLITE,
	XTK_LIVE_ASSERTIVE,
} XtkLiveSetting;

typedef enum XtkHeadingLevel
{
	XTK_HEADING_NONE = 0,
	XTK_HEADING_LEVEL1,
	XTK_HEADING_LEVEL2,
	XTK_HEADING_LEVEL3,
	XTK_HEADING_LEVEL4,
	XTK_HEADING_LEVEL5,
	XTK_HEADING_LEVEL6,
	XTK_HEADING_LEVEL7,
	XTK_HEADING_LEVEL8,
	XTK_HEADING_LEVEL9,
} XtkHeadingLevel;

typedef enum XtkAccessView
{
	XTK_ACCESS_VIEW_CONTENT = 0,
	XTK_ACCESS_VIEW_CONTROL,
	XTK_ACCESS_VIEW_RAW,
} XtkAccessView;

typedef enum XtkInfoBarSeverity
{
	XTK_INFOBAR_INFORMATIONAL = 0,
	XTK_INFOBAR_SUCCESS,
	XTK_INFOBAR_WARNING,
	XTK_INFOBAR_ERROR,
} XtkInfoBarSeverity;

typedef enum XtkDialogResult
{
	XTK_DIALOG_NONE = 0,
	XTK_DIALOG_PRIMARY,
	XTK_DIALOG_SECONDARY,
} XtkDialogResult;

typedef enum XtkTeachingTipPlacement
{
	XTK_TIP_PLACE_AUTO = 0,
	XTK_TIP_PLACE_TOP,
	XTK_TIP_PLACE_BOTTOM,
	XTK_TIP_PLACE_LEFT,
	XTK_TIP_PLACE_RIGHT,
	XTK_TIP_PLACE_TOP_RIGHT,
	XTK_TIP_PLACE_TOP_LEFT,
	XTK_TIP_PLACE_BOTTOM_RIGHT,
	XTK_TIP_PLACE_BOTTOM_LEFT,
	XTK_TIP_PLACE_LEFT_TOP,
	XTK_TIP_PLACE_LEFT_BOTTOM,
	XTK_TIP_PLACE_RIGHT_TOP,
	XTK_TIP_PLACE_RIGHT_BOTTOM,
	XTK_TIP_PLACE_CENTER,
} XtkTeachingTipPlacement;

typedef enum XtkTeachingTipTail
{
	XTK_TIP_TAIL_AUTO = 0,
	XTK_TIP_TAIL_VISIBLE,
	XTK_TIP_TAIL_COLLAPSED,
} XtkTeachingTipTail;

typedef enum XtkScrollBarIndicator
{
	XTK_SCROLLBAR_INDICATOR_NONE = 0,
	XTK_SCROLLBAR_INDICATOR_TOUCH,
	XTK_SCROLLBAR_INDICATOR_MOUSE,
} XtkScrollBarIndicator;

typedef enum XtkSortDirection
{
	XTK_SORT_NONE = 0,
	XTK_SORT_ASCENDING,
	XTK_SORT_DESCENDING,
} XtkSortDirection;

typedef enum XtkAppBarMode
{
	XTK_APPBAR_COMPACT = 0,
	XTK_APPBAR_MINIMAL,
	XTK_APPBAR_HIDDEN,
} XtkAppBarMode;

typedef enum XtkLabelPosition
{
	XTK_LABEL_BOTTOM = 0,
	XTK_LABEL_RIGHT,
	XTK_LABEL_COLLAPSED,
} XtkLabelPosition;

typedef enum XtkDialogButton
{
	XTK_DIALOG_BUTTON_NONE,
	XTK_DIALOG_BUTTON_PRIMARY,
	XTK_DIALOG_BUTTON_SECONDARY,
	XTK_DIALOG_BUTTON_CLOSE,
} XtkDialogButton;

typedef enum XtkElementLabel
{
	XTK_ELEMENT_LABEL_DEFAULT = 0,
	XTK_ELEMENT_LABEL_COLLAPSED,
} XtkElementLabel;

typedef enum XtkOverflowButton
{
	XTK_OVERFLOW_BUTTON_AUTO = 0,
	XTK_OVERFLOW_BUTTON_VISIBLE,
	XTK_OVERFLOW_BUTTON_COLLAPSED,
} XtkOverflowButton;

typedef enum XtkTeachingTipCloseReason
{
	XTK_TIP_CLOSE_BUTTON = 0,
	XTK_TIP_CLOSE_LIGHT_DISMISS,
	XTK_TIP_CLOSE_PROGRAMMATIC,
} XtkTeachingTipCloseReason;

typedef enum XtkTabNav
{
	XTK_TAB_NAV_LOCAL = 0,
	XTK_TAB_NAV_CYCLE,
	XTK_TAB_NAV_ONCE,
} XtkTabNav;

typedef enum XtkKeyCode
{
	XTK_KEY_CODE_NONE = 0,
	XTK_KEY_CODE_BACKSPACE,
	XTK_KEY_CODE_TAB,
	XTK_KEY_CODE_ENTER,
	XTK_KEY_CODE_SHIFT,
	XTK_KEY_CODE_CONTROL,
	XTK_KEY_CODE_ALT,
	XTK_KEY_CODE_META,
	XTK_KEY_CODE_CAPS_LOCK,
	XTK_KEY_CODE_ESCAPE,
	XTK_KEY_CODE_SPACE,
	XTK_KEY_CODE_PAGE_UP,
	XTK_KEY_CODE_PAGE_DOWN,
	XTK_KEY_CODE_END,
	XTK_KEY_CODE_HOME,
	XTK_KEY_CODE_LEFT,
	XTK_KEY_CODE_UP,
	XTK_KEY_CODE_RIGHT,
	XTK_KEY_CODE_DOWN,
	XTK_KEY_CODE_INSERT,
	XTK_KEY_CODE_DELETE,
	XTK_KEY_CODE_D0,
	XTK_KEY_CODE_D1,
	XTK_KEY_CODE_D2,
	XTK_KEY_CODE_D3,
	XTK_KEY_CODE_D4,
	XTK_KEY_CODE_D5,
	XTK_KEY_CODE_D6,
	XTK_KEY_CODE_D7,
	XTK_KEY_CODE_D8,
	XTK_KEY_CODE_D9,
	XTK_KEY_CODE_A,
	XTK_KEY_CODE_B,
	XTK_KEY_CODE_C,
	XTK_KEY_CODE_D,
	XTK_KEY_CODE_E,
	XTK_KEY_CODE_F,
	XTK_KEY_CODE_G,
	XTK_KEY_CODE_H,
	XTK_KEY_CODE_I,
	XTK_KEY_CODE_J,
	XTK_KEY_CODE_K,
	XTK_KEY_CODE_L,
	XTK_KEY_CODE_M,
	XTK_KEY_CODE_N,
	XTK_KEY_CODE_O,
	XTK_KEY_CODE_P,
	XTK_KEY_CODE_Q,
	XTK_KEY_CODE_R,
	XTK_KEY_CODE_S,
	XTK_KEY_CODE_T,
	XTK_KEY_CODE_U,
	XTK_KEY_CODE_V,
	XTK_KEY_CODE_W,
	XTK_KEY_CODE_X,
	XTK_KEY_CODE_Y,
	XTK_KEY_CODE_Z,
	XTK_KEY_CODE_NUMPAD0,
	XTK_KEY_CODE_NUMPAD1,
	XTK_KEY_CODE_NUMPAD2,
	XTK_KEY_CODE_NUMPAD3,
	XTK_KEY_CODE_NUMPAD4,
	XTK_KEY_CODE_NUMPAD5,
	XTK_KEY_CODE_NUMPAD6,
	XTK_KEY_CODE_NUMPAD7,
	XTK_KEY_CODE_NUMPAD8,
	XTK_KEY_CODE_NUMPAD9,
	XTK_KEY_CODE_MULTIPLY,
	XTK_KEY_CODE_ADD,
	XTK_KEY_CODE_SUBTRACT,
	XTK_KEY_CODE_DECIMAL,
	XTK_KEY_CODE_DIVIDE,
	XTK_KEY_CODE_F1,
	XTK_KEY_CODE_F2,
	XTK_KEY_CODE_F3,
	XTK_KEY_CODE_F4,
	XTK_KEY_CODE_F5,
	XTK_KEY_CODE_F6,
	XTK_KEY_CODE_F7,
	XTK_KEY_CODE_F8,
	XTK_KEY_CODE_F9,
	XTK_KEY_CODE_F10,
	XTK_KEY_CODE_F11,
	XTK_KEY_CODE_F12,
	XTK_KEY_CODE_MINUS,
	XTK_KEY_CODE_EQUAL,
	XTK_KEY_CODE_BRACKET_LEFT,
	XTK_KEY_CODE_BRACKET_RIGHT,
	XTK_KEY_CODE_BACKSLASH,
	XTK_KEY_CODE_SEMICOLON,
	XTK_KEY_CODE_QUOTE,
	XTK_KEY_CODE_COMMA,
	XTK_KEY_CODE_PERIOD,
	XTK_KEY_CODE_SLASH,
	XTK_KEY_CODE_GRAVE,
} XtkKeyCode;

typedef enum XtkKeyMod
{
	XTK_KEY_MOD_NONE   = 0,
	XTK_KEY_MOD_SHIFT  = 1u << 0,
	XTK_KEY_MOD_CTRL   = 1u << 1,
	XTK_KEY_MOD_ALT    = 1u << 2,
	XTK_KEY_MOD_META   = 1u << 3,
	XTK_KEY_MOD_REPEAT = 1u << 4,
} XtkKeyMod;

static_assert(sizeof(XtkFontWeight) == 4, "XtkFontWeight crosses the ABI as int32");
static_assert(sizeof(XtkTextAlign) == 4, "XtkTextAlign crosses the ABI as int32");
static_assert(sizeof(XtkTextTrim) == 4, "XtkTextTrim crosses the ABI as int32");
static_assert(sizeof(XtkButtonStyle) == 4, "XtkButtonStyle crosses the ABI as int32");
static_assert(sizeof(XtkTickPlacement) == 4, "XtkTickPlacement crosses the ABI as int32");
static_assert(sizeof(XtkSliderSnap) == 4, "XtkSliderSnap crosses the ABI as int32");
static_assert(sizeof(XtkCheckState) == 4, "XtkCheckState crosses the ABI as int32");
static_assert(sizeof(XtkProgressState) == 4, "XtkProgressState crosses the ABI as int32");
static_assert(sizeof(XtkImageStretch) == 4, "XtkImageStretch crosses the ABI as int32");
static_assert(sizeof(XtkBadgeMode) == 4, "XtkBadgeMode crosses the ABI as int32");
static_assert(sizeof(XtkInfoBarSeverity) == 4, "XtkInfoBarSeverity crosses the ABI as int32");
static_assert(sizeof(XtkDialogResult) == 4, "XtkDialogResult crosses the ABI as int32");
static_assert(sizeof(XtkTeachingTipPlacement) == 4, "XtkTeachingTipPlacement crosses the ABI as int32");
static_assert(sizeof(XtkTeachingTipTail) == 4, "XtkTeachingTipTail crosses the ABI as int32");
static_assert(sizeof(XtkScrollBarIndicator) == 4, "XtkScrollBarIndicator crosses the ABI as int32");
static_assert(sizeof(XtkSortDirection) == 4, "XtkSortDirection crosses the ABI as int32");
static_assert(sizeof(XtkAppBarMode) == 4, "XtkAppBarMode crosses the ABI as int32");
static_assert(sizeof(XtkLabelPosition) == 4, "XtkLabelPosition crosses the ABI as int32");
static_assert(sizeof(XtkDialogButton) == 4, "XtkDialogButton crosses the ABI as int32");
static_assert(sizeof(XtkElementLabel) == 4, "XtkElementLabel crosses the ABI as int32");
static_assert(sizeof(XtkOverflowButton) == 4, "XtkOverflowButton crosses the ABI as int32");
static_assert(sizeof(XtkTeachingTipCloseReason) == 4, "XtkTeachingTipCloseReason crosses the ABI as int32");
static_assert(sizeof(XtkTabNav) == 4, "XtkTabNav crosses the ABI as int32");
static_assert(sizeof(XtkKeyCode) == 4, "XtkKeyCode crosses the ABI as int32");
static_assert(sizeof(XtkKeyMod) == 4, "XtkKeyMod crosses the ABI as int32");

#endif
