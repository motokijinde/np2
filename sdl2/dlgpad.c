/*
 * ゲームパッドの設定画面
 * Buttons タブ: 左上にパッドの絵、左下にボタンの一覧、右に割り当て先の一覧を出す。
 *               パッドのボタンを押すと、そのボタンが選ばれる
 * Sticks タブ : 左右のスティックの動きとマウスの速さ
 */

#include	"compiler.h"
#include	"strres.h"
#include	"np2.h"
#include	"sysmng.h"
#include	"joymng.h"
#include	"vramhdl.h"
#include	"menubase.h"
#include	"menustr.h"
#include	"dlgpad.h"

enum {
	DID_TAB	= DID_USER,
	DID_PIC,
	DID_BTNLIST,
	DID_ACTLIST,
	DID_PADNAME,
	DID_RAPID,
	DID_ENABLE,
	DID_LNONE,			/* 左スティック（JOYSTICK_* の順に並べる） */
	DID_LJOY,
	DID_LMOUSE,
	DID_LCURSOR,
	DID_RNONE,			/* 右スティック */
	DID_RJOY,
	DID_RMOUSE,
	DID_RCURSOR,
	DID_MSPD,
	DID_MSPDSTR
};

enum {
	PIC_WIDTH	= 140,
	PIC_HEIGHT	= 76
};

static const OEMCHAR str_enable[] = OEMTEXT("Use gamepad");
static const OEMCHAR str_nopad[] = OEMTEXT("(no gamepad)");
static const OEMCHAR str_rapid[] = OEMTEXT("Rapid fire");
static const OEMCHAR str_buttons[] = OEMTEXT("Buttons");
static const OEMCHAR str_sticks[] = OEMTEXT("Sticks");
static const OEMCHAR str_lstick[] = OEMTEXT("Left stick");
static const OEMCHAR str_rstick[] = OEMTEXT("Right stick");
static const OEMCHAR str_none[] = OEMTEXT("None");
static const OEMCHAR str_joy[] = OEMTEXT("Joystick");
static const OEMCHAR str_mouse[] = OEMTEXT("Mouse");
static const OEMCHAR str_cursor[] = OEMTEXT("Cursor keys");
static const OEMCHAR str_mspd[] = OEMTEXT("Mouse speed");
static const OEMCHAR str_slow[] = OEMTEXT("Slow");
static const OEMCHAR str_fast[] = OEMTEXT("Fast");

/* タブの外 */
static const MENUPRM res_pad0[] = {
			{DLGTYPE_TABLIST,	DID_TAB,		0,
				NULL,									  4,   3, 300, 172},
			{DLGTYPE_CHECK,		DID_ENABLE,		MENU_TABSTOP,
				str_enable,								  6, 182, 120,  11},
			{DLGTYPE_BUTTON,	DID_OK,			MENU_TABSTOP,
				mstr_ok,								186, 180,  56,  15},
			{DLGTYPE_BUTTON,	DID_CANCEL,		MENU_TABSTOP,
				mstr_cancel,							246, 180,  56,  15}};

/* Buttons タブ */
static const MENUPRM res_pad1[] = {
			{DLGTYPE_VRAM,		DID_PIC,		0,
				NULL,									 10,  24, PIC_WIDTH, PIC_HEIGHT},
			{DLGTYPE_LIST,		DID_BTNLIST,	MENU_TABSTOP,
				NULL,									 10, 104, 140,  66},
			{DLGTYPE_LIST,		DID_ACTLIST,	MENU_TABSTOP,
				NULL,									156,  24, 144, 116},
			{DLGTYPE_CHECK,		DID_RAPID,		MENU_TABSTOP,
				str_rapid,								156, 144, 144,  11},
			{DLGTYPE_LTEXT,		DID_PADNAME,	0,
				NULL,									156, 159, 144,  11}};

/* Sticks タブ */
static const MENUPRM res_pad2[] = {
			{DLGTYPE_FRAME,		DID_STATIC,		0,
				str_lstick,								 12,  26, 136,  76},
			{DLGTYPE_RADIO,		DID_LNONE,		MENU_TABSTOP,
				str_none,								 22,  42, 116,  11},
			{DLGTYPE_RADIO,		DID_LJOY,		0,
				str_joy,								 22,  56, 116,  11},
			{DLGTYPE_RADIO,		DID_LMOUSE,		0,
				str_mouse,								 22,  70, 116,  11},
			{DLGTYPE_RADIO,		DID_LCURSOR,	0,
				str_cursor,								 22,  84, 116,  11},
			{DLGTYPE_FRAME,		DID_STATIC,		0,
				str_rstick,								160,  26, 136,  76},
			{DLGTYPE_RADIO,		DID_RNONE,		MENU_TABSTOP,
				str_none,								170,  42, 116,  11},
			{DLGTYPE_RADIO,		DID_RJOY,		0,
				str_joy,								170,  56, 116,  11},
			{DLGTYPE_RADIO,		DID_RMOUSE,		0,
				str_mouse,								170,  70, 116,  11},
			{DLGTYPE_RADIO,		DID_RCURSOR,	0,
				str_cursor,								170,  84, 116,  11},
			{DLGTYPE_FRAME,		DID_STATIC,		0,
				str_mspd,								 12, 112, 284,  44},
			{DLGTYPE_LTEXT,		DID_STATIC,		0,
				str_slow,								 22, 132,  30,  11},
			{DLGTYPE_SLIDER,	DID_MSPD,		MSS_BOTH | MENU_TABSTOP,
				(void *)SLIDERPOS(1, JOYMNG_MSPDMAX),	 56, 133, 160,  11},
			{DLGTYPE_LTEXT,		DID_STATIC,		0,
				str_fast,								222, 132,  30,  11},
			{DLGTYPE_RTEXT,		DID_MSPDSTR,	0,
				NULL,									258, 132,  24,  11}};

typedef struct {
const OEMCHAR	*tab;
const MENUPRM	*prm;
	UINT		count;
} TABLISTS;

static const TABLISTS s_tab[] = {
		{str_buttons,	res_pad1, NELEMENTS(res_pad1)},
		{str_sticks,	res_pad2, NELEMENTS(res_pad2)}};

/* ボタン名（joymng のボタン番号順） */
static const OEMCHAR *const s_slotname[JOYMNG_SLOTS] = {
	OEMTEXT("A"), OEMTEXT("B"), OEMTEXT("X"), OEMTEXT("Y"),
	OEMTEXT("Back"), OEMTEXT("Guide"), OEMTEXT("Start"),
	OEMTEXT("L3"), OEMTEXT("R3"), OEMTEXT("LB"), OEMTEXT("RB"),
	OEMTEXT("Up"), OEMTEXT("Down"), OEMTEXT("Left"), OEMTEXT("Right"),
	OEMTEXT("Misc"), OEMTEXT("Paddle 1"), OEMTEXT("Paddle 2"),
	OEMTEXT("Paddle 3"), OEMTEXT("Paddle 4"), OEMTEXT("Touchpad"),
	OEMTEXT("LT"), OEMTEXT("RT")};

/* 一覧に並べる順番 */
static const UINT8 s_order[JOYMNG_SLOTS] = {
	11, 12, 13, 14, 0, 1, 2, 3, 9, 10, JOYMNG_LT, JOYMNG_RT, 7, 8,
	4, 6, 5, 15, 16, 17, 18, 19, 20};

typedef struct {
	UINT8			act;
const OEMCHAR		*name;
} PADACT;

static const PADACT s_act[] = {
	{JOYACT_NONE,	OEMTEXT("(none)")},
	{JOYACT_UP,		OEMTEXT("Joy Up")},
	{JOYACT_DOWN,	OEMTEXT("Joy Down")},
	{JOYACT_LEFT,	OEMTEXT("Joy Left")},
	{JOYACT_RIGHT,	OEMTEXT("Joy Right")},
	{JOYACT_TRG1,	OEMTEXT("Joy Trigger 1")},
	{JOYACT_TRG2,	OEMTEXT("Joy Trigger 2")},
	{JOYACT_MOUSEL,	OEMTEXT("Mouse Left")},
	{JOYACT_MOUSER,	OEMTEXT("Mouse Right")},
	{0x00, OEMTEXT("Key ESC")},		{0x1c, OEMTEXT("Key RETURN")},
	{0x34, OEMTEXT("Key SPACE")},	{0x0f, OEMTEXT("Key TAB")},
	{0x0e, OEMTEXT("Key BS")},		{0x35, OEMTEXT("Key XFER")},
	{0x51, OEMTEXT("Key NFER")},	{0x70, OEMTEXT("Key SHIFT")},
	{0x74, OEMTEXT("Key CTRL")},	{0x73, OEMTEXT("Key GRPH")},
	{0x71, OEMTEXT("Key CAPS")},	{0x72, OEMTEXT("Key KANA")},
	{0x60, OEMTEXT("Key STOP")},	{0x61, OEMTEXT("Key COPY")},
	{0x3a, OEMTEXT("Key Up")},		{0x3d, OEMTEXT("Key Down")},
	{0x3b, OEMTEXT("Key Left")},	{0x3c, OEMTEXT("Key Right")},
	{0x36, OEMTEXT("Key ROLL UP")},	{0x37, OEMTEXT("Key ROLL DOWN")},
	{0x38, OEMTEXT("Key INS")},		{0x39, OEMTEXT("Key DEL")},
	{0x3e, OEMTEXT("Key HOME")},	{0x3f, OEMTEXT("Key HELP")},
	{0x62, OEMTEXT("Key F1")},		{0x63, OEMTEXT("Key F2")},
	{0x64, OEMTEXT("Key F3")},		{0x65, OEMTEXT("Key F4")},
	{0x66, OEMTEXT("Key F5")},		{0x67, OEMTEXT("Key F6")},
	{0x68, OEMTEXT("Key F7")},		{0x69, OEMTEXT("Key F8")},
	{0x6a, OEMTEXT("Key F9")},		{0x6b, OEMTEXT("Key F10")},
	{0x52, OEMTEXT("Key VF1")},		{0x53, OEMTEXT("Key VF2")},
	{0x54, OEMTEXT("Key VF3")},		{0x55, OEMTEXT("Key VF4")},
	{0x56, OEMTEXT("Key VF5")},
	{0x1d, OEMTEXT("Key A")},	{0x2d, OEMTEXT("Key B")},	{0x2b, OEMTEXT("Key C")},
	{0x1f, OEMTEXT("Key D")},	{0x12, OEMTEXT("Key E")},	{0x20, OEMTEXT("Key F")},
	{0x21, OEMTEXT("Key G")},	{0x22, OEMTEXT("Key H")},	{0x17, OEMTEXT("Key I")},
	{0x23, OEMTEXT("Key J")},	{0x24, OEMTEXT("Key K")},	{0x25, OEMTEXT("Key L")},
	{0x2f, OEMTEXT("Key M")},	{0x2e, OEMTEXT("Key N")},	{0x18, OEMTEXT("Key O")},
	{0x19, OEMTEXT("Key P")},	{0x10, OEMTEXT("Key Q")},	{0x13, OEMTEXT("Key R")},
	{0x1e, OEMTEXT("Key S")},	{0x14, OEMTEXT("Key T")},	{0x16, OEMTEXT("Key U")},
	{0x2c, OEMTEXT("Key V")},	{0x11, OEMTEXT("Key W")},	{0x2a, OEMTEXT("Key X")},
	{0x15, OEMTEXT("Key Y")},	{0x29, OEMTEXT("Key Z")},
	{0x01, OEMTEXT("Key 1")},	{0x02, OEMTEXT("Key 2")},	{0x03, OEMTEXT("Key 3")},
	{0x04, OEMTEXT("Key 4")},	{0x05, OEMTEXT("Key 5")},	{0x06, OEMTEXT("Key 6")},
	{0x07, OEMTEXT("Key 7")},	{0x08, OEMTEXT("Key 8")},	{0x09, OEMTEXT("Key 9")},
	{0x0a, OEMTEXT("Key 0")},
	{0x0b, OEMTEXT("Key -")},	{0x0c, OEMTEXT("Key ^")},	{0x0d, OEMTEXT("Key \\")},
	{0x1a, OEMTEXT("Key @")},	{0x1b, OEMTEXT("Key [")},	{0x28, OEMTEXT("Key ]")},
	{0x26, OEMTEXT("Key ;")},	{0x27, OEMTEXT("Key :")},	{0x30, OEMTEXT("Key ,")},
	{0x31, OEMTEXT("Key .")},	{0x32, OEMTEXT("Key /")},	{0x33, OEMTEXT("Key _")},
	{0x4e, OEMTEXT("Ten 0")},	{0x4a, OEMTEXT("Ten 1")},	{0x4b, OEMTEXT("Ten 2")},
	{0x4c, OEMTEXT("Ten 3")},	{0x46, OEMTEXT("Ten 4")},	{0x47, OEMTEXT("Ten 5")},
	{0x48, OEMTEXT("Ten 6")},	{0x42, OEMTEXT("Ten 7")},	{0x43, OEMTEXT("Ten 8")},
	{0x44, OEMTEXT("Ten 9")},	{0x40, OEMTEXT("Ten -")},	{0x41, OEMTEXT("Ten /")},
	{0x45, OEMTEXT("Ten *")},	{0x49, OEMTEXT("Ten +")},	{0x4d, OEMTEXT("Ten =")},
	{0x4f, OEMTEXT("Ten ,")},	{0x50, OEMTEXT("Ten .")}};

/*
 * 絵の部品
 * type 0 = 角丸の四角 (x0, y0)-(x1, y1)、角の半径 r
 * type 1 = 丸 中心 (x0, y0)、半径 r
 * hide = 1 の部品は選んだときだけ出す（背面のパドルなど）
 */
typedef struct {
	UINT8	type;
	UINT8	x0;
	UINT8	y0;
	UINT8	x1;
	UINT8	y1;
	UINT8	r;
	UINT8	hide;
	UINT32	col;
} PADSHAPE;

enum {
	COL_LINE	= 0x202428,		/* 輪郭 */
	COL_BODY	= 0xe4e6ea,		/* 本体 */
	COL_SHADE	= 0xc8cbd0,		/* 本体の下側の影 */
	COL_DARK	= 0x3a3e44,		/* 十字キーなど */
	COL_MID		= 0x5a5f66,		/* 肩ボタンなど */
	COL_SELECT	= 0xff3d7f		/* 選んでいる部品のふち */
};

static const PADSHAPE s_shape[JOYMNG_SLOTS] = {
	{1, 102, 39,   0,  0, 4, 0, 0x3cb043},		/* A（緑） */
	{1, 111, 30,   0,  0, 4, 0, 0xe0403a},		/* B（赤） */
	{1,  93, 30,   0,  0, 4, 0, 0x3a7be0},		/* X（青） */
	{1, 102, 21,   0,  0, 4, 0, 0xf0c030},		/* Y（黄） */
	{0,  57, 24,  64, 28, 2, 0, COL_MID},		/* Back */
	{1,  70, 17,   0,  0, 4, 0, 0x9aa0a8},		/* Guide */
	{0,  76, 24,  83, 28, 2, 0, COL_MID},		/* Start */
	{1,  54, 45,   0,  0, 7, 0, COL_MID},		/* L3 */
	{1,  86, 45,   0,  0, 7, 0, COL_MID},		/* R3 */
	{0,  27,  9,  47, 17, 3, 0, COL_MID},		/* LB */
	{0,  93,  9, 113, 17, 3, 0, COL_MID},		/* RB */
	{0,  35, 20,  42, 27, 0, 0, COL_DARK},		/* Up */
	{0,  35, 34,  42, 41, 0, 0, COL_DARK},		/* Down */
	{0,  28, 27,  35, 34, 0, 0, COL_DARK},		/* Left */
	{0,  42, 27,  49, 34, 0, 0, COL_DARK},		/* Right */
	{0,  67, 31,  73, 34, 1, 0, COL_MID},		/* Misc */
	{0, 100, 57, 108, 62, 1, 1, COL_DARK},		/* Paddle 1 */
	{0,  32, 57,  40, 62, 1, 1, COL_DARK},		/* Paddle 2 */
	{0, 104, 64, 112, 69, 1, 1, COL_DARK},		/* Paddle 3 */
	{0,  28, 64,  36, 69, 1, 1, COL_DARK},		/* Paddle 4 */
	{0,  63, 37,  77, 42, 1, 1, COL_DARK},		/* Touchpad */
	{0,  29,  5,  43, 12, 3, 0, 0x9aa0a8},		/* LT（明るめの灰色で LB と見分ける） */
	{0,  97,  5, 111, 12, 3, 0, 0x9aa0a8}};		/* RT */

/* 持ち手（中心と半径）。左側だけ持ち、右側は左右反転して描く */
static const UINT8 s_grip[][3] = {
	{34, 40, 13}, {33, 45, 12}, {31, 50, 12}, {30, 55, 11}, {29, 59, 10}};

static VRAMHDL	s_pic = NULL;
static UINT8	s_map[JOYMNG_SLOTS];
static int		s_sel = 0;			/* ボタン一覧で選んでいる位置 */


// ---- 絵

static void fillrect(int x0, int y0, int x1, int y1, UINT32 col) {

	RECT_T	r;

	/* 絵の外にはみ出す分は切る */
	if (x0 < 0) x0 = 0;
	if (y0 < 0) y0 = 0;
	if (x1 > PIC_WIDTH) x1 = PIC_WIDTH;
	if (y1 > PIC_HEIGHT) y1 = PIC_HEIGHT;
	if ((x0 >= x1) || (y0 >= y1)) {
		return;
	}
	r.left = x0;
	r.top = y0;
	r.right = x1;
	r.bottom = y1;
	vram_filldat(s_pic, &r, col);
}

static void fillcircle(int cx, int cy, int rad, UINT32 col) {

	int		dx;
	int		dy;

	for (dy=-rad; dy<=rad; dy++) {
		dx = rad;
		while ((dx * dx) + (dy * dy) > (rad * rad) + rad) {
			dx--;
		}
		fillrect(cx - dx, cy + dy, cx + dx + 1, cy + dy + 1, col);
	}
}

/* 角丸の四角。右下の (x1, y1) は含まない */
static void fillrrect(int x0, int y0, int x1, int y1, int rad, UINT32 col) {

	if (rad <= 0) {
		fillrect(x0, y0, x1, y1, col);
		return;
	}
	fillrect(x0 + rad, y0, x1 - rad, y1, col);
	fillrect(x0, y0 + rad, x1, y1 - rad, col);
	fillcircle(x0 + rad, y0 + rad, rad, col);
	fillcircle(x1 - rad - 1, y0 + rad, rad, col);
	fillcircle(x0 + rad, y1 - rad - 1, rad, col);
	fillcircle(x1 - rad - 1, y1 - rad - 1, rad, col);
}

/* 部品を g ドット太らせて描く（g = 1 で輪郭、2 で選択のふち） */
static void drawshape(const PADSHAPE *s, int g, UINT32 col) {

	if (s->type == 0) {
		fillrrect(s->x0 - g, s->y0 - g, s->x1 + g, s->y1 + g,
											(s->r) ? (s->r + g) : 0, col);
	}
	else {
		fillcircle(s->x0, s->y0, s->r + g, col);
	}
}

/* 本体（左右の持ち手と真ん中）を g ドット太らせて描く */
static void drawbody(int g, UINT32 col) {

	int		i;

	fillrrect(22 - g, 14 - g, 118 + g, 47 + g, 10 + g, col);
	for (i=0; i<(int)NELEMENTS(s_grip); i++) {
		fillcircle(s_grip[i][0], s_grip[i][1], s_grip[i][2] + g, col);
		fillcircle(PIC_WIDTH - s_grip[i][0], s_grip[i][1], s_grip[i][2] + g, col);
	}
}

static void drawpic(void) {

static const UINT8 s_shoulder[4] = {JOYMNG_LT, JOYMNG_RT, 9, 10};
	int		i;
	int		j;
	int		sel;
const PADSHAPE	*s;

	if (s_pic == NULL) {
		return;
	}
	sel = s_order[s_sel];
	vram_filldat(s_pic, NULL, menucolor[MVC_STATIC]);

	/* 奥にある LT/RT → LB/RB → 本体の順に重ねる */
	for (j=0; j<4; j++) {
		i = s_shoulder[j];
		{
			s = &s_shape[i];
			if (i == sel) {
				drawshape(s, 2, COL_SELECT);
			}
			drawshape(s, 1, COL_LINE);
			drawshape(s, 0, s->col);
		}
	}

	/* 本体。下半分に少し影をつける */
	drawbody(1, COL_LINE);
	drawbody(0, COL_SHADE);
	fillrrect(23, 15, 117, 40, 9, COL_BODY);
	for (i=0; i<2; i++) {
		fillcircle(34 + i * 72, 38, 12, COL_BODY);
	}

	/* 十字キーの土台 */
	fillrect(34, 19, 43, 42, COL_LINE);
	fillrect(27, 26, 50, 35, COL_LINE);
	fillrect(35, 27, 42, 34, COL_DARK);

	/* ボタン類 */
	for (i=0; i<JOYMNG_SLOTS; i++) {
		s = &s_shape[i];
		if ((i == JOYMNG_LT) || (i == JOYMNG_RT) || (i == 9) || (i == 10)) {
			continue;
		}
		if ((s->hide) && (i != sel)) {
			continue;
		}
		if (i == sel) {
			drawshape(s, 2, COL_SELECT);
		}
		/* 十字キーは土台の輪郭を使う */
		if ((i < 11) || (i > 14)) {
			drawshape(s, 1, COL_LINE);
		}
		drawshape(s, 0, s->col);
	}
	/* 十字キーを選んだら、ふちの上から十字キー全体を描き直す */
	if ((sel >= 11) && (sel <= 14)) {
		fillrect(35, 20, 42, 41, COL_DARK);
		fillrect(28, 27, 49, 34, COL_DARK);
	}

	/* スティックの頭 */
	fillcircle(54, 45, 4, COL_DARK);
	fillcircle(86, 45, 4, COL_DARK);

	menudlg_setvram(DID_PIC, s_pic);
}

// ---- 一覧

/* 連射つきのトリガーは連射なしに直す（連射は Rapid fire のチェックで見せる） */
static UINT8 norapid(UINT8 act) {

	if (act == JOYACT_TRG1R) {
		return(JOYACT_TRG1);
	}
	if (act == JOYACT_TRG2R) {
		return(JOYACT_TRG2);
	}
	return(act);
}

/* 連射にできる割り当てなら、連射つきの値を返す（できなければ 0） */
static UINT8 rapidact(UINT8 act) {

	act = norapid(act);
	if (act == JOYACT_TRG1) {
		return(JOYACT_TRG1R);
	}
	if (act == JOYACT_TRG2) {
		return(JOYACT_TRG2R);
	}
	return(0);
}

static int actindex(UINT8 act) {

	int		i;

	act = norapid(act);
	for (i=0; i<(int)NELEMENTS(s_act); i++) {
		if (s_act[i].act == act) {
			return(i);
		}
	}
	return(0);
}

static void setbtnitem(int pos) {

	ITEMEXPRM	prm;
	OEMCHAR		work[64];
	int			slot;

	slot = s_order[pos];
	milstr_ncpy(work, s_slotname[slot], NELEMENTS(work));
	milstr_ncat(work, OEMTEXT(" : "), NELEMENTS(work));
	milstr_ncat(work, s_act[actindex(s_map[slot])].name, NELEMENTS(work));
	prm.pos = (UINT16)pos;
	prm.icon = MICON_NULL;
	prm.str = work;
	menudlg_itemsetex(DID_BTNLIST, &prm);
}

/* 選んでいるボタンの割り当てに合わせて Rapid fire のチェックを出す */
static void setrapid(void) {

	UINT8	act;

	act = s_map[s_order[s_sel]];
	menudlg_setenable(DID_RAPID, (rapidact(act) != 0));
	menudlg_setval(DID_RAPID, (rapidact(act) == act));
}

/* ボタンを選んだ */
static void selectbtn(int pos) {

	int		a;

	if ((pos < 0) || (pos >= JOYMNG_SLOTS)) {
		return;
	}
	s_sel = pos;
	a = actindex(s_map[s_order[pos]]);
	menudlg_setval(DID_ACTLIST, a);
	menudlg_setlistpos(DID_ACTLIST, a);
	setrapid();
	drawpic();
}

/* パッドのボタンが押された（設定画面を開いている間だけ呼ばれる） */
static void onpress(int slot) {

	int		i;

	for (i=0; i<JOYMNG_SLOTS; i++) {
		if (s_order[i] == slot) {
			menudlg_setval(DID_BTNLIST, i);
			menudlg_setlistpos(DID_BTNLIST, i);
			selectbtn(i);
			break;
		}
	}
}

// ---- タブ・スティック

static void setpage(UINT page) {

	UINT	i;

	for (i=0; i<NELEMENTS(s_tab); i++) {
		menudlg_disppagehidden((MENUID)(i + 1), (i != page));
	}
}

static void setmspdstr(int val) {

	OEMCHAR	buf[16];

	OEMSPRINTF(buf, str_d, val);
	menudlg_settext(DID_MSPDSTR, buf);
}

/* ラジオボタンで選んでいるスティックの動き（base = DID_LNONE か DID_RNONE） */
static UINT8 getstick(MENUID base) {

	UINT8	i;

	for (i=0; i<4; i++) {
		if (menudlg_getval((MENUID)(base + i))) {
			return(i);
		}
	}
	return(JOYSTICK_NONE);
}

static void setstick(MENUID base, UINT8 mode) {

	if (mode > JOYSTICK_CURSOR) {
		mode = JOYSTICK_NONE;
	}
	menudlg_setval((MENUID)(base + mode), TRUE);
}

static void dlginit(void) {

	UINT		i;
const TABLISTS	*tl;
const char		*name;
	int			spd;

	for (i=0; i<JOYMNG_SLOTS; i++) {
		s_map[i] = np2oscfg.PADMAP[i];
	}
	s_pic = vram_create(PIC_WIDTH, PIC_HEIGHT, FALSE, menubase.bpp);
	menudlg_appends(res_pad0, NELEMENTS(res_pad0));
	tl = s_tab;
	for (i=0; i<NELEMENTS(s_tab); i++, tl++) {
		menudlg_setpage((MENUID)(i + 1));
		menudlg_itemappend(DID_TAB, (OEMCHAR *)tl->tab);
		menudlg_appends(tl->prm, tl->count);
	}
	menudlg_setpage(0);
	for (i=0; i<JOYMNG_SLOTS; i++) {
		menudlg_itemappend(DID_BTNLIST, NULL);
		setbtnitem(i);
	}
	for (i=0; i<NELEMENTS(s_act); i++) {
		menudlg_itemappend(DID_ACTLIST, s_act[i].name);
	}
	name = joymng_padname();
	menudlg_settext(DID_PADNAME, (name != NULL) ? name : str_nopad);
	menudlg_setval(DID_ENABLE, np2oscfg.PADENABLE);
	menudlg_setval(DID_BTNLIST, 0);
	selectbtn(0);

	setstick(DID_LNONE, np2oscfg.PADSTICK[0]);
	setstick(DID_RNONE, np2oscfg.PADSTICK[1]);
	spd = np2oscfg.PADMSPD;
	if (spd < 1) {
		spd = 1;
	}
	if (spd > JOYMNG_MSPDMAX) {
		spd = JOYMNG_MSPDMAX;
	}
	menudlg_setval(DID_MSPD, spd);
	setmspdstr(spd);

	menudlg_setval(DID_TAB, 0);
	setpage(0);
	joymng_setpresshook(onpress);
}

static void dlgupdate(void) {

	int		i;
	UINT8	enable;
	UINT8	val;

	/* 押しっぱなしのキーを離してから切り替える */
	joymng_releaseall();
	enable = (UINT8)(menudlg_getval(DID_ENABLE) ? 1 : 0);
	if (np2oscfg.PADENABLE != enable) {
		np2oscfg.PADENABLE = enable;
		sysmng_update(SYS_UPDATEOSCFG);
	}
	for (i=0; i<JOYMNG_SLOTS; i++) {
		if (np2oscfg.PADMAP[i] != s_map[i]) {
			np2oscfg.PADMAP[i] = s_map[i];
			sysmng_update(SYS_UPDATEOSCFG);
		}
	}
	for (i=0; i<2; i++) {
		val = getstick((i == 0) ? DID_LNONE : DID_RNONE);
		if (np2oscfg.PADSTICK[i] != val) {
			np2oscfg.PADSTICK[i] = val;
			sysmng_update(SYS_UPDATEOSCFG);
		}
	}
	val = (UINT8)menudlg_getval(DID_MSPD);
	if (np2oscfg.PADMSPD != val) {
		np2oscfg.PADMSPD = val;
		sysmng_update(SYS_UPDATEOSCFG);
	}
}

int dlgpad_cmd(int msg, MENUID id, long param) {

	int		a;
	UINT8	act;

	switch(msg) {
		case DLGMSG_CREATE:
			dlginit();
			break;

		case DLGMSG_COMMAND:
			switch(id) {
				case DID_OK:
					dlgupdate();
					menubase_close();
					break;

				case DID_CANCEL:
					menubase_close();
					break;

				case DID_TAB:
					setpage(menudlg_getval(DID_TAB));
					break;

				case DID_MSPD:
					setmspdstr((int)menudlg_getval(DID_MSPD));
					break;

				case DID_BTNLIST:
					selectbtn((int)menudlg_getval(DID_BTNLIST));
					break;

				case DID_ACTLIST:
					a = (int)menudlg_getval(DID_ACTLIST);
					if ((a >= 0) && (a < (int)NELEMENTS(s_act))) {
						/* 連射のチェックはそのまま引き継ぐ */
						act = s_act[a].act;
						if ((menudlg_getval(DID_RAPID)) && (rapidact(act))) {
							act = rapidact(act);
						}
						s_map[s_order[s_sel]] = act;
						setbtnitem(s_sel);
						setrapid();
					}
					break;

				case DID_RAPID:
					act = s_map[s_order[s_sel]];
					if (rapidact(act)) {
						s_map[s_order[s_sel]] = (menudlg_getval(DID_RAPID)) ?
												rapidact(act) : norapid(act);
					}
					break;
			}
			break;

		case DLGMSG_CLOSE:
			menubase_close();
			break;

		case DLGMSG_DESTROY:
			joymng_setpresshook(NULL);
			menudlg_setvram(DID_PIC, NULL);
			VRAM_RELEASE(s_pic);
			break;
	}
	(void)param;
	return(0);
}
