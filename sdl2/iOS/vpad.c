/*
 * iOS のタッチ操作（画面に重ねるスティックとボタン）
 *
 * ・右上（縦長のときは右下）に並べた 3 つのボタン（マウス・ゲームパッド・キーボードの絵）で操作のしかたを選ぶ。選んでいるボタンは明るくする
 * ・マウスのとき
 *   画面の左半分をさわると、さわったところにスティックが出る（ぷにこん方式）
 *   上のボタンの並び（TOP_BAND より上）ではスティックを出さない
 *   スティックでマウスを動かす。外まで引っぱると、つまみが指についてきて伸び、マウスはもっと速くなる
 *   動かさずに短くタップすると左クリック。右半分をさわっている間は右ボタンを押す（さわったところに丸を出す）
 * ・コントローラーのとき
 *   左下に十字キー、右側に A・B・X・Y・LB・RB・BACK・START のボタンを出す
 *   十字キーは、さわった指の中心からの向きで上下左右（ななめも）を押す。指をすべらせると向きが変わる
 *   どのボタンも、つないだゲームパッドと同じく Gamepad Option の割り当てで動く（joymng_vpadbutton）
 * ・キーボードのとき
 *   PC-98 の画面の下のほうにキーボードを透けて重ねる（vkbd.m）。メニューと 3 つのボタンだけを出し、スティックもマウスも使わない
 * ・左上（縦長のときは左下）にメニュー
 * np2 のメニューを開いている間は、表示も操作もしない
 * 位置はすべて PC-98 の画面（論理座標）で、640x400 のときの値を基準にする
 * 縦向きのように縦長のときは、上に PC-98 の画面、いちばん下にメニューと切りかえボタン、その間の真ん中にコントローラーを置く
 * （並びと数は 640x400 のときのまま。小さい画面では指で押せるよう、横向きのときの大きさまで大きくする）
 */

#include	"compiler.h"
#include	"np2.h"
#include	"joymng.h"
#include	"vramhdl.h"
#include	"menubase.h"
#include	"sysmenu.h"
#include	"vpad.h"
#include	"vkbd.h"
#include	"vicon.h"
#include	"scrnmng.h"
#include	"winmng.h"

enum {
	BTN_A = 0,			/* ここから BTN_START までがコントローラーのボタン */
	BTN_B,
	BTN_X,
	BTN_Y,
	BTN_LB,
	BTN_RB,
	BTN_BACK,
	BTN_START,
	BTN_MENU,
	BTN_MOUSE,			/* ここから BTN_KEYBOARD までが、操作のしかたを選ぶボタン（MODE_ と同じ並び） */
	BTN_PAD,
	BTN_KEYBOARD,
	BTN_COUNT
};

enum {
	MODE_MOUSE = 0,
	MODE_PAD,
	MODE_KEYBOARD
};

enum {
	BASE_WIDTH		= 640,
	BASE_HEIGHT		= 400,
	STICK_RADIUS	= 50,		/* スティックを一番倒したときの指の距離 */
	KNOB_RADIUS		= 22,
	TOP_BAND		= VPAD_BANDH,	/* これより上ではスティックを出さない（上のボタンを押しやすくする） */
	PAD_TOP			= 176,		/* コントローラーのボタンの並びの上の端（LB・RB） */
	PAD_BOTTOM		= 388,		/* コントローラーのボタンの並びの下の端（BACK・START） */
	PAD_MIDX		= 510,		/* 縦長で大きくするとき、BACK・START を広げる基準の横の位置 */
	REDRAW_INTERVAL	= 16,		/* スティックを動かしたときに描き直す間隔（ミリ秒） */
	TAP_TIME		= 200,		/* これより短くさわって離したらタップ（ミリ秒） */
	CLICK_TIME		= 80,		/* タップしたときにマウスの左ボタンを押しておく長さ（ミリ秒） */
	DPAD_X			= 80,		/* 十字キーの中心（A・B・X・Y と左右対称） */
	DPAD_Y			= 300,
	DPAD_ARM		= 66,		/* 中心から腕の先までの長さ */
	DPAD_HALF		= 22,		/* 腕の太さの半分 */
	DPAD_DEAD		= 8			/* 中心のこの範囲では、どこも押さない */
};

#define	DPAD_DIAG		0.414f	/* 十字キーで、ななめとみなす範囲（tan 22.5 度。8 方向に分ける） */
#define	MOUSE_DEADZONE	0.15f	/* スティックの遊び */
#define	HIT_MARGIN		1.3f	/* ボタンの当たり判定を絵より少し大きくする */
#define	HIT_MARGIN_SMALL	2.0f	/* 小さいボタンは当たり判定をもっと大きくする */
#define	SMALL_RADIUS	20		/* これより小さいボタンを「小さいボタン」とする */
#define	STICK_POINTS	80.0f	/* マウスの速さの基準にするスティックの半径（画面のポイント。iPad Air 2 での大きさ） */
#define	PUNI_MAX		3.0f	/* スティックを引っぱれる長さ（半径の何倍か）。マウスの速さもこの倍まで上がる */
#define	BAND_POINTS		22.0f	/* 縦長のとき、下のボタンの半径をこれ（画面のポイント）より小さくしない */
#define	PAD_POINTS		30.0f	/* 縦長のとき、A・B・X・Y の半径をこれ（画面のポイント）まで大きくする */
#define	PAD_KMAX		1.9f	/* 縦長のとき、コントローラーを大きくする倍率の上限（左右のボタンがぶつからない） */

typedef struct {
	int			x;
	int			y;
	int			r;
	int			slot;		/* ゲームパッドのボタン番号（-1 ならコントローラーのボタンではない） */
	const char	*label;
	UINT8		color[3];
} VPADBTN;

/* コントローラーのボタンは、ゲームパッドと同じ並び（右に A・B・X・Y のひし形、その上に LB・RB） */
static const VPADBTN s_btn[BTN_COUNT] = {
	{560, 344, 23, SDL_CONTROLLER_BUTTON_A,				"A",	{ 60, 180,  75}},
	{604, 300, 23, SDL_CONTROLLER_BUTTON_B,				"B",	{220,  60,  60}},
	{516, 300, 23, SDL_CONTROLLER_BUTTON_X,				"X",	{ 60, 110, 220}},
	{560, 256, 23, SDL_CONTROLLER_BUTTON_Y,				"Y",	{230, 190,  40}},
	{500, 196, 20, SDL_CONTROLLER_BUTTON_LEFTSHOULDER,	"LB",	{255, 255, 255}},
	{612, 196, 20, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,	"RB",	{255, 255, 255}},
	{390, 372, 16, SDL_CONTROLLER_BUTTON_BACK,			"BACK",	{255, 255, 255}},
	{440, 372, 16, SDL_CONTROLLER_BUTTON_START,			"START",{255, 255, 255}},
	{ 28,  28, 18, -1, NULL, {255, 255, 255}},
	{508,  28, 18, -1, "computermouse", {255, 255, 255}},
	{560,  28, 18, -1, "gamecontroller", {255, 255, 255}},
	{612,  28, 18, -1, "keyboard", {255, 255, 255}}};

/* 十字キーの向き（上、下、左、右）に対応するゲームパッドのボタン */
static const int s_dpad[4] = {
	SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN,
	SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT};

static SDL_Renderer	*s_renderer = NULL;
static BOOL			s_btndown[BTN_COUNT];
static SDL_FingerID	s_btnfinger[BTN_COUNT];
static BOOL			s_stickon = FALSE;
static SDL_FingerID	s_stickfinger;
static float		s_cx, s_cy;			/* スティックの中心 */
static float		s_sx, s_sy;			/* 指の位置 */
static UINT32		s_sticktick;		/* スティックをさわった時刻 */
static UINT32		s_clickend = 0;		/* タップのクリックを離す時刻 */
static BOOL			s_righton = FALSE;	/* 右半分をさわっているか */
static SDL_FingerID	s_rightfinger;
static UINT32		s_rclickend = 0;	/* 短いタップでも右ボタンを CLICK_TIME は押しておく */
static float		s_rx, s_ry;			/* 右半分をさわったところ */
static BOOL			s_rdrawn = FALSE;	/* 右半分の丸を描いたか（消すときに描き直すため） */
static UINT32		s_mousetick = 0;
static float		s_mousex = 0;
static float		s_mousey = 0;
static BOOL			s_dirty = FALSE;
static UINT32		s_drawtick = 0;
static int			s_mode = MODE_MOUSE;
static UINT8		s_dpaddown = 0;		/* 押している十字キー（bit0 = 上, bit1 = 下, bit2 = 左, bit3 = 右） */
static BOOL			s_dpadon = FALSE;	/* 十字キーをさわっているか */
static SDL_FingerID	s_dpadfinger;
static float		s_px, s_py;			/* 十字キーをさわっている指の位置 */


static BOOL isactive(void) {

	return((s_renderer != NULL) && (menuvram == NULL));
}

/* 論理座標の大きさと、640x400 を基準にした倍率 */
static BOOL getscale(int *lw, int *lh, float *scale) {

	if (s_renderer == NULL) {
		return(FALSE);
	}
	SDL_RenderGetLogicalSize(s_renderer, lw, lh);
	if ((*lw <= 0) || (*lh <= 0)) {
		return(FALSE);
	}
	*scale = min((float)*lw / BASE_WIDTH, (float)*lh / BASE_HEIGHT);
	return(TRUE);
}

/* タッチの位置を論理座標にする
 * （SDL が、黒い余白を除いた PC-98 の画面に対する 0〜1 にしてくれている。余白は端に寄せられる） */
static BOOL tological(float nx, float ny, float *x, float *y) {

	int		lw, lh;

	if (s_renderer == NULL) {
		return(FALSE);
	}
	SDL_RenderGetLogicalSize(s_renderer, &lw, &lh);
	if ((lw <= 0) || (lh <= 0)) {
		return(FALSE);
	}
	*x = nx * lw;
	*y = ny * lh;
	return(TRUE);
}

/* 縦長のときの並び（論理座標）
 * top・bottom はコントローラーとキーボードを置く場所（PC-98 の画面の下の端から、下のボタンの並びの上の端まで）
 * padk・bandk は、コントローラーと下のボタンを大きくする倍率（小さい画面でも指で押せる大きさにする。並びと数は変えない）
 * 縦長でなければ FALSE */
static BOOL getportrait(float *top, float *bottom, float *padk, float *bandk) {

	SDL_Rect	pict;
	SDL_Window	*win;
	int			lw, lh;
	int			ww, wh;
	float		scale;
	float		inset;
	float		pt;
	float		land;
	float		k;

	*padk = 1;
	*bandk = 1;
	if (!getscale(&lw, &lh, &scale)) {
		return(FALSE);
	}
	scrnmng_getpicture(&pict);
	*top = (float)(pict.y + pict.h);
	if (((float)lh - *top) < VPAD_BELOWMIN) {
		return(FALSE);
	}
	inset = 0;
	pt = 1;
	land = 1;
	win = SDL_RenderGetWindow(s_renderer);
	if (win != NULL) {
		SDL_GetWindowSize(win, &ww, &wh);
		if (ww > 0) {
			inset = winmng_bottominset(win) * lw / ww;		/* ホームバーの分 */
			pt = (float)ww / lw;							/* 論理座標 1 あたりのポイント */
			land = min((float)wh / BASE_WIDTH, (float)ww / BASE_HEIGHT);	/* 横向きにしたときの、論理座標 1 あたりのポイント */
		}
	}
	*bandk = max(1.0f, BAND_POINTS / (s_btn[BTN_MENU].r * scale * pt));
	*bottom = (float)lh - inset - (TOP_BAND * scale * *bandk);
	k = min(PAD_KMAX, PAD_POINTS / (s_btn[BTN_A].r * scale * pt));
	k = min(k, land / (scale * pt));									/* 横向きのときより大きくしない */
	k = min(k, (*bottom - *top) / ((PAD_BOTTOM - PAD_TOP) * scale));	/* 置く場所に入りきる大きさまで */
	*padk = max(1.0f, k);
	return(TRUE);
}

BOOL vpad_getarea(float *top, float *bottom) {

	float	padk, bandk;

	return(getportrait(top, bottom, &padk, &bandk));
}

/* 640x400 を基準にした位置を、論理座標にする（band なら下のボタンの並び）
 * 縦長のときは大きくするので、左のものは左の端、右のものは右の端を基準に広げる
 * 真ん中のもの（BACK・START）は、右のボタンのかたまりにぶつからないよう PAD_MIDX を基準に広げる */
static void basepos(float bx, float by, BOOL band, float *x, float *y, float *k) {

	int		lw, lh;
	float	scale;
	float	top, bottom;
	float	padk, bandk;
	SDL_Rect	pict;

	*x = 0;
	*y = 0;
	*k = 1;
	if (!getscale(&lw, &lh, &scale)) {
		return;
	}
	if (!getportrait(&top, &bottom, &padk, &bandk)) {
		/* PC-98 の画面に重ねる（ウインドウのボタンをよけて下げているときは、その分下げる） */
		scrnmng_getpicture(&pict);
		*x = pict.x + (bx * pict.w / BASE_WIDTH);
		*y = pict.y + (by * pict.h / BASE_HEIGHT);
		return;
	}
	*k = (band) ? bandk : padk;
	if (bx < (BASE_WIDTH / 4)) {
		bx = bx * *k;
	}
	else if (bx > (BASE_WIDTH * 3 / 4)) {
		bx = BASE_WIDTH - ((BASE_WIDTH - bx) * *k);
	}
	else {
		bx = PAD_MIDX + ((bx - PAD_MIDX) * *k);
	}
	*x = bx * lw / BASE_WIDTH;
	if (band) {
		*y = bottom + (by * scale * *k);		/* いちばん下 */
	}
	else {
		/* PC-98 の画面と下のボタンの並びの間の真ん中に置く */
		*y = top + (((bottom - top) - ((PAD_BOTTOM - PAD_TOP) * scale * *k)) / 2) + ((by - PAD_TOP) * scale * *k);
	}
}

/* スティックを出してよい高さか（メニューと切りかえボタンの並びでは出さない。縦長のときは並びが下にある） */
static BOOL stickarea(float y) {

	int		lw, lh;
	float	scale;
	float	top, bottom;
	SDL_Rect	pict;

	if (!getscale(&lw, &lh, &scale)) {
		return(FALSE);
	}
	if (!vpad_getarea(&top, &bottom)) {
		scrnmng_getpicture(&pict);
		return(y >= (pict.y + ((float)TOP_BAND * pict.h / BASE_HEIGHT)));
	}
	return(y < bottom);		/* 下のボタンの並びより上 */
}

/* ボタンの中心と半径（論理座標） */
static void btnpos(int i, float *x, float *y, float *r) {

	int		lw, lh;
	float	scale;
	float	k;

	if (!getscale(&lw, &lh, &scale)) {
		*x = 0;
		*y = 0;
		*r = 0;
		return;
	}
	basepos((float)s_btn[i].x, (float)s_btn[i].y, (i >= BTN_MENU), x, y, &k);
	*r = s_btn[i].r * scale * k;
}

/* 右半分の丸を出しているか（短いタップでも右ボタンを押している間は出す） */
static BOOL rightvisible(void) {

	return((s_mode == MODE_MOUSE) &&
			((s_righton) || ((SINT32)(s_rclickend - SDL_GetTicks()) > 0)));
}

/* ボタンを出しているか（キーボードのときは、メニューと操作のしかたを選ぶボタンだけ。
 * コントローラーのボタンはコントローラーのときだけ） */
static BOOL btnvisible(int i) {

	if (vkbd_isshown()) {
		return(i >= BTN_MENU);		/* メニューと、操作のしかたを選ぶボタン */
	}
	return((s_btn[i].slot < 0) || (s_mode == MODE_PAD));
}

/* さわったボタン（なければ -1。当たり判定が重なるときは、指に一番近いボタン） */
static int hitbutton(float x, float y) {

	int		i;
	int		ret;
	float	bx, by, br;
	float	d;
	float	best;

	ret = -1;
	best = 0;
	for (i=0; i<BTN_COUNT; i++) {
		if (!btnvisible(i)) {
			continue;
		}
		btnpos(i, &bx, &by, &br);
		br *= (s_btn[i].r < SMALL_RADIUS) ? HIT_MARGIN_SMALL : HIT_MARGIN;
		d = SDL_sqrtf(((x - bx) * (x - bx)) + ((y - by) * (y - by))) / br;
		if ((d <= 1) && ((ret < 0) || (d < best))) {
			ret = i;
			best = d;
		}
	}
	return(ret);
}

/* マウスの速さの倍率（スティックの丸の大きさに合わせる）
 * 丸は PC-98 の画面に合わせた大きさなので、iPhone では小さく映り、少し指を動かすだけで一番倒したことになる
 * そこで、指を同じ距離だけ動かしたときに、どの端末でも同じくらいマウスが動くように、丸が小さいほど遅くする */
static float stickspeedscale(void) {

	SDL_Window	*win;
	int			ww, wh;
	int			lw, lh;
	float		scale;
	float		pp;

	if (!getscale(&lw, &lh, &scale)) {
		return(1);
	}
	win = SDL_RenderGetWindow(s_renderer);
	if (win == NULL) {
		return(1);
	}
	SDL_GetWindowSize(win, &ww, &wh);			/* ポイント */
	if ((ww <= 0) || (wh <= 0)) {
		return(1);
	}
	pp = min((float)ww / lw, (float)wh / lh);	/* 論理座標 1 あたりのポイント */
	return((STICK_RADIUS * scale * pp) / STICK_POINTS);
}

/* スティックの傾き（半径を 1 とする。外まで引っぱったときは PUNI_MAX まで） */
static float stickvec(float *vx, float *vy) {

	int		lw, lh;
	float	scale;
	float	len;

	*vx = 0;
	*vy = 0;
	if ((!s_stickon) || (!getscale(&lw, &lh, &scale))) {
		return(0);
	}
	*vx = (s_sx - s_cx) / (STICK_RADIUS * scale);
	*vy = (s_sy - s_cy) / (STICK_RADIUS * scale);
	len = SDL_sqrtf((*vx * *vx) + (*vy * *vy));
	if (len > PUNI_MAX) {
		*vx *= PUNI_MAX / len;
		*vy *= PUNI_MAX / len;
		len = PUNI_MAX;
	}
	return(len);
}

/* 十字キーの中心と、640x400 を基準にした倍率 */
static BOOL dpadpos(float *cx, float *cy, float *scale) {

	int		lw, lh;
	float	k;

	if (!getscale(&lw, &lh, scale)) {
		return(FALSE);
	}
	basepos((float)DPAD_X, (float)DPAD_Y, FALSE, cx, cy, &k);
	*scale *= k;
	return(TRUE);
}

/* 十字キーの当たり判定（ほかのボタンと同じく、絵より少し大きくする） */
static BOOL hitdpad(float x, float y) {

	float	cx, cy;
	float	scale;

	if (!dpadpos(&cx, &cy, &scale)) {
		return(FALSE);
	}
	return(SDL_sqrtf(((x - cx) * (x - cx)) + ((y - cy) * (y - cy))) <=
															(DPAD_ARM * scale * HIT_MARGIN));
}

/* 十字キーで押している向き（bit0 = 上, bit1 = 下, bit2 = 左, bit3 = 右） */
static UINT8 dpaddir(void) {

	UINT8	ret;
	float	cx, cy;
	float	scale;
	float	vx, vy;

	if ((!s_dpadon) || (!dpadpos(&cx, &cy, &scale))) {
		return(0);
	}
	vx = s_px - cx;
	vy = s_py - cy;
	if (SDL_sqrtf((vx * vx) + (vy * vy)) < (DPAD_DEAD * scale)) {
		return(0);
	}
	ret = 0;
	if ((vy < 0) && (-vy > (SDL_fabsf(vx) * DPAD_DIAG))) {
		ret |= 0x01;
	}
	if ((vy > 0) && (vy > (SDL_fabsf(vx) * DPAD_DIAG))) {
		ret |= 0x02;
	}
	if ((vx < 0) && (-vx > (SDL_fabsf(vy) * DPAD_DIAG))) {
		ret |= 0x04;
	}
	if ((vx > 0) && (vx > (SDL_fabsf(vy) * DPAD_DIAG))) {
		ret |= 0x08;
	}
	return(ret);
}

/* コントローラーのとき、十字キーをさわっている向きに合わせてボタンを押す／離す（off なら全部離す） */
static void updatedpad(BOOL off) {

	UINT8	dir;
	UINT8	diff;
	int		i;

	dir = 0;
	if ((!off) && (s_mode == MODE_PAD)) {
		dir = dpaddir();
	}
	diff = dir ^ s_dpaddown;
	s_dpaddown = dir;
	if (diff) {
		s_dirty = TRUE;
	}
	for (i=0; i<4; i++) {
		if (diff & (1 << i)) {
			joymng_vpadbutton(s_dpad[i], (dir & (1 << i)) ? TRUE : FALSE);
		}
	}
}

/* ボタンを押した／離した（コントローラーのボタンなら、ゲームパッドのボタンとして送る） */
static void setbtn(int i, BOOL down) {

	s_btndown[i] = down;
	if (s_btn[i].slot >= 0) {
		joymng_vpadbutton(s_btn[i].slot, down);
	}
	s_dirty = TRUE;
}

void vpad_releaseall(void) {

	int		i;

	for (i=0; i<BTN_COUNT; i++) {
		if (s_btndown[i]) {
			setbtn(i, FALSE);
		}
	}
	s_stickon = FALSE;
	s_righton = FALSE;
	s_dpadon = FALSE;
	updatedpad(TRUE);
	vkbd_releaseall();
	s_dirty = TRUE;
}

/* 押して離したときに動くボタン */
static void btnaction(int i) {

	switch(i) {
		case BTN_MENU:
			vpad_releaseall();
			sysmenu_menuopen(0, 0, 0);
			break;

		case BTN_MOUSE:
		case BTN_PAD:
		case BTN_KEYBOARD:
			/* 選んでいるボタンをもう一度押したときは、何もしない */
			if (s_mode != (i - BTN_MOUSE)) {
				vpad_releaseall();
				s_mode = i - BTN_MOUSE;
				vkbd_show(s_mode == MODE_KEYBOARD);
			}
			break;
	}
}

/* 指の操作（指の操作なら TRUE） */
BOOL vpad_event(const SDL_Event *e) {

	float	x, y;
	float	vx, vy;
	int		lw, lh;
	float	scale;
	int		i;

	if ((e->type != SDL_FINGERDOWN) && (e->type != SDL_FINGERUP) &&
		(e->type != SDL_FINGERMOTION)) {
		return(FALSE);
	}
	if ((!tological(e->tfinger.x, e->tfinger.y, &x, &y)) ||
		(!getscale(&lw, &lh, &scale))) {
		return(TRUE);
	}
	/* 下のキーボード */
	if ((menuvram == NULL) && (vkbd_touch(e->type, e->tfinger.fingerId, x, y, lw, lh))) {
		if (e->type != SDL_FINGERMOTION) {
			s_dirty = TRUE;		/* 押したキーの色を変える */
		}
		return(TRUE);
	}
	if (!isactive()) {
		if ((s_stickon) || (s_righton) || (s_dpadon) || (s_dpaddown)) {
			vpad_releaseall();
		}
		for (i=0; i<BTN_COUNT; i++) {
			if (s_btndown[i]) {
				vpad_releaseall();
				break;
			}
		}
		return(TRUE);
	}
	switch(e->type) {
		case SDL_FINGERDOWN:
			i = hitbutton(x, y);
			if (i >= 0) {
				if (!s_btndown[i]) {
					s_btnfinger[i] = e->tfinger.fingerId;
					setbtn(i, TRUE);
				}
			}
			else if (vkbd_isshown()) {
				/* キーボードを出しているときは、スティックもマウスも使わない */
			}
			else if ((s_mode == MODE_PAD) && (!s_dpadon) && (hitdpad(x, y))) {
				s_dpadon = TRUE;
				s_dpadfinger = e->tfinger.fingerId;
				s_px = x;
				s_py = y;
				updatedpad(FALSE);
			}
			else if ((s_mode == MODE_MOUSE) && (!s_stickon) && (x < (lw / 2)) &&
					(stickarea(y))) {
				s_stickon = TRUE;
				s_stickfinger = e->tfinger.fingerId;
				s_cx = x;
				s_cy = y;
				s_sx = x;
				s_sy = y;
				s_sticktick = SDL_GetTicks();
				s_dirty = TRUE;
			}
			else if ((s_mode == MODE_MOUSE) && (!s_righton) && (x >= (lw / 2)) &&
					(stickarea(y))) {
				s_righton = TRUE;
				s_rightfinger = e->tfinger.fingerId;
				s_rclickend = SDL_GetTicks() + CLICK_TIME;
				s_rx = x;
				s_ry = y;
				s_dirty = TRUE;
			}
			break;

		case SDL_FINGERMOTION:
			if ((s_stickon) && (s_stickfinger == e->tfinger.fingerId)) {
				s_sx = x;
				s_sy = y;
				s_dirty = TRUE;
			}
			if ((s_dpadon) && (s_dpadfinger == e->tfinger.fingerId)) {
				s_px = x;
				s_py = y;
				updatedpad(FALSE);
			}
			break;

		case SDL_FINGERUP:
			if ((s_stickon) && (s_stickfinger == e->tfinger.fingerId)) {
				/* マウスのとき、動かさずに短くタップしたら左クリック */
				if ((s_mode == MODE_MOUSE) &&
					((SDL_GetTicks() - s_sticktick) < TAP_TIME) &&
					(stickvec(&vx, &vy) < MOUSE_DEADZONE)) {
					s_clickend = SDL_GetTicks() + CLICK_TIME;
				}
				s_stickon = FALSE;
				s_dirty = TRUE;
			}
			if ((s_dpadon) && (s_dpadfinger == e->tfinger.fingerId)) {
				s_dpadon = FALSE;
				updatedpad(TRUE);
			}
			if ((s_righton) && (s_rightfinger == e->tfinger.fingerId)) {
				s_righton = FALSE;
				s_dirty = TRUE;
			}
			for (i=0; i<BTN_COUNT; i++) {
				if ((s_btndown[i]) && (s_btnfinger[i] == e->tfinger.fingerId)) {
					setbtn(i, FALSE);
					btnaction(i);
				}
			}
			break;
	}
	return(TRUE);
}

/* スティックの傾きを 1 ミリ秒あたりの移動量にする */
/* 一番倒したときはゲームパッドの右スティックと同じ速さ。途中はゲームパッドより速めにする */
static float stickspeed(float v) {

	float	r;
	int		spd;

	if ((v > -MOUSE_DEADZONE) && (v < MOUSE_DEADZONE)) {
		return(0);
	}
	r = ((v < 0) ? (-v - MOUSE_DEADZONE) : (v - MOUSE_DEADZONE)) / (1 - MOUSE_DEADZONE);
	spd = np2oscfg.PADMSPD;
	if (spd < 1) {
		spd = 1;
	}
	if (spd > JOYMNG_MSPDMAX) {
		spd = JOYMNG_MSPDMAX;
	}
	r = r * r * (3 - (2 * r));		/* 少しだけは遅く、途中から速く（半分倒して 50%） */
	r = r * 0.05f * (float)spd;
	return((v < 0) ? -r : r);
}

/* マウスの移動量とボタン（戻り値: bit7 = 左, bit5 = 右, 0 = 押している） */
UINT8 vpad_getmouse(SINT16 *x, SINT16 *y) {

	UINT8	ret;
	UINT32	now;
	UINT32	dt;
	float	vx, vy;
	float	len;
	float	boost;
	float	sp;
	int		dx, dy;

	*x = 0;
	*y = 0;
	now = SDL_GetTicks();
	dt = now - s_mousetick;
	s_mousetick = now;
	if (!isactive()) {
		s_mousex = 0;
		s_mousey = 0;
		return(0xff);
	}
	if (dt > 50) {
		dt = 50;
	}
	/* 丸の中は今までどおり。外まで引っぱったら、その長さの分だけ速くする */
	len = stickvec(&vx, &vy);
	boost = 1;
	if (len > 1) {
		vx /= len;
		vy /= len;
		boost = len;
	}
	/* 丸の中は丸の大きさに合わせた速さ。外まで引っぱるほど倍率を 1 に近づけ、一番引っぱったときは端末によらず同じ速さにする */
	sp = stickspeedscale();
	if (len > 1) {
		sp += (1 - sp) * (len - 1) / (PUNI_MAX - 1);
	}
	boost *= sp;
	s_mousex += stickspeed(vx) * boost * dt;
	s_mousey += stickspeed(vy) * boost * dt;
	dx = (int)s_mousex;
	dy = (int)s_mousey;
	s_mousex -= dx;
	s_mousey -= dy;
	*x = (SINT16)dx;
	*y = (SINT16)dy;

	ret = 0xff;
	if ((SINT32)(s_clickend - now) > 0) {
		ret &= ~0x80;
	}
	if ((s_righton) || ((SINT32)(s_rclickend - now) > 0)) {
		ret &= ~0x20;
	}
	return(ret);
}


/* ---- 描画 */

static void fillcirclergb(float cx, float cy, float r, const UINT8 *rgb, UINT8 alpha) {

	enum {
		SEGMENTS = 32
	};
	SDL_Vertex	v[SEGMENTS + 1];
	int			idx[SEGMENTS * 3];
	int			i;
	float		t;

	for (i=0; i<=SEGMENTS; i++) {
		v[i].color.r = rgb[0];
		v[i].color.g = rgb[1];
		v[i].color.b = rgb[2];
		v[i].color.a = alpha;
		v[i].tex_coord.x = 0;
		v[i].tex_coord.y = 0;
	}
	v[0].position.x = cx;
	v[0].position.y = cy;
	for (i=0; i<SEGMENTS; i++) {
		t = (float)i * 2 * (float)M_PI / SEGMENTS;
		v[i + 1].position.x = cx + (r * SDL_cosf(t));
		v[i + 1].position.y = cy + (r * SDL_sinf(t));
		idx[(i * 3) + 0] = 0;
		idx[(i * 3) + 1] = i + 1;
		idx[(i * 3) + 2] = ((i + 1) % SEGMENTS) + 1;
	}
	SDL_RenderGeometry(s_renderer, NULL, v, SEGMENTS + 1, idx, SEGMENTS * 3);
}

static void fillcircle(float cx, float cy, float r, UINT8 alpha) {

	static const UINT8 white[3] = {255, 255, 255};

	fillcirclergb(cx, cy, r, white, alpha);
}

/* 伸びたつまみの絵（中心 (cx, cy) 半径 r0 の丸と、つまみ (kx, ky) 半径 r1 の丸をつないだ形） */
/* 重ねて描くと半透明が濃くなるので、ひとつの図形にして描く */
static void fillpuni(float cx, float cy, float r0, float kx, float ky, float r1, UINT8 alpha) {

	enum {
		HALF = 16				/* 半円の分割数 */
	};
	SDL_Vertex	v[(HALF + 1) * 2 + 1];
	int			idx[(HALF + 1) * 2 * 3];
	int			n;
	int			i;
	float		dist;
	float		a;
	float		t;

	dist = SDL_sqrtf(((kx - cx) * (kx - cx)) + ((ky - cy) * (ky - cy)));
	if (dist <= (r1 - r0)) {	/* 中心の丸がつまみに隠れるほど近いときは、つまみだけ */
		fillcircle(kx, ky, r1, alpha);
		return;
	}
	a = SDL_atan2f(ky - cy, kx - cx);
	n = (HALF + 1) * 2;
	for (i=0; i<=n; i++) {
		v[i].color.r = 255;
		v[i].color.g = 255;
		v[i].color.b = 255;
		v[i].color.a = alpha;
		v[i].tex_coord.x = 0;
		v[i].tex_coord.y = 0;
	}
	/* 0 番は 2 つの丸の間の点（ここから扇形に三角形を並べる） */
	v[0].position.x = (cx + kx) / 2;
	v[0].position.y = (cy + ky) / 2;
	for (i=0; i<=HALF; i++) {
		/* つまみ側は進む向きの半円、中心側はその反対の半円 */
		t = a - ((float)M_PI / 2) + ((float)i * (float)M_PI / HALF);
		v[i + 1].position.x = kx + (r1 * SDL_cosf(t));
		v[i + 1].position.y = ky + (r1 * SDL_sinf(t));
		t += (float)M_PI;
		v[i + HALF + 2].position.x = cx + (r0 * SDL_cosf(t));
		v[i + HALF + 2].position.y = cy + (r0 * SDL_sinf(t));
	}
	for (i=0; i<n; i++) {
		idx[(i * 3) + 0] = 0;
		idx[(i * 3) + 1] = i + 1;
		idx[(i * 3) + 2] = ((i + 1) % n) + 1;
	}
	SDL_RenderGeometry(s_renderer, NULL, v, n + 1, idx, n * 3);
}

static void fillrect(float x, float y, float w, float h) {

	SDL_FRect	rect;

	rect.x = x;
	rect.y = y;
	rect.w = w;
	rect.h = h;
	SDL_RenderFillRectF(s_renderer, &rect);
}

/* 十字キーの絵（押している腕を明るくする） */
static void drawdpad(void) {

	static const char *arrow[4] = {
		"arrowtriangle.up.fill", "arrowtriangle.down.fill",
		"arrowtriangle.left.fill", "arrowtriangle.right.fill"};
	float	cx, cy;
	float	scale;
	float	a, w, m;
	float	ax[4], ay[4];
	int		i;

	if (!dpadpos(&cx, &cy, &scale)) {
		return;
	}
	a = DPAD_ARM * scale;
	w = DPAD_HALF * scale;
	m = (a + w) / 2;				/* 腕のまん中 */
	ax[0] = cx;		ay[0] = cy - m;
	ax[1] = cx;		ay[1] = cy + m;
	ax[2] = cx - m;	ay[2] = cy;
	ax[3] = cx + m;	ay[3] = cy;
	SDL_SetRenderDrawColor(s_renderer, 255, 255, 255, 110);
	fillrect(cx - w, cy - w, w * 2, w * 2);
	for (i=0; i<4; i++) {
		SDL_SetRenderDrawColor(s_renderer, 255, 255, 255, (UINT8)((s_dpaddown & (1 << i)) ? 200 : 110));
		if (i < 2) {
			fillrect(cx - w, (i == 0) ? cy - a : cy + w, w * 2, a - w);
		}
		else {
			fillrect((i == 2) ? cx - a : cx + w, cy - w, a - w, w * 2);
		}
		vicon_draw(s_renderer, arrow[i], TRUE, ax[i], ay[i], w * 0.8f,
					(UINT8)((s_dpaddown & (1 << i)) ? 255 : 210));
	}
}

/* メニュー（横線 3 本）の絵 */
static void drawmenuicon(float cx, float cy, float s) {

	int		i;

	for (i=-1; i<=1; i++) {
		fillrect(cx - (8 * s), cy + (i * 6 * s) - s, 16 * s, 2 * s);
	}
}

void vpad_draw(SDL_Renderer *renderer) {

	int		lw, lh;
	float	scale;
	int		i;
	float	x, y, r;
	float	vx, vy;
	float	len;
	float	r1;
	BOOL	sel;

	s_renderer = renderer;
	s_dirty = FALSE;
	s_drawtick = SDL_GetTicks();
	s_rdrawn = FALSE;
	if ((menuvram != NULL) || (!getscale(&lw, &lh, &scale))) {
		return;
	}
	vkbd_draw(renderer, lw, lh);		/* ボタンより下に描く */
	SDL_SetRenderDrawBlendMode(s_renderer, SDL_BLENDMODE_BLEND);
	for (i=0; i<BTN_COUNT; i++) {
		if (!btnvisible(i)) {
			continue;
		}
		btnpos(i, &x, &y, &r);
		if (s_btn[i].slot >= 0) {
			/* コントローラーのボタン（色つきの丸に文字） */
			fillcirclergb(x, y, r, s_btn[i].color, (UINT8)((s_btndown[i]) ? 200 : 110));
			vicon_draw(s_renderer, s_btn[i].label, FALSE, x, y,
						r * ((strlen(s_btn[i].label) <= 1) ? 1.0f : (strlen(s_btn[i].label) <= 2) ? 0.8f : 0.5f),
						(UINT8)((s_btndown[i]) ? 255 : 210));
			continue;
		}
		if (i == BTN_MENU) {
			fillcircle(x, y, r, (UINT8)((s_btndown[i]) ? 120 : 50));
			SDL_SetRenderDrawColor(s_renderer, 255, 255, 255, 190);
			drawmenuicon(x, y, r / s_btn[BTN_MENU].r);
		}
		else {
			/* 操作のしかたを選ぶボタン（選んでいるものを明るくする） */
			sel = (s_mode == (i - BTN_MOUSE));
			fillcircle(x, y, r, (UINT8)((s_btndown[i]) ? 170 : (sel) ? 140 : 50));
			vicon_draw(s_renderer, s_btn[i].label, TRUE, x, y, r * 0.9f, (UINT8)((sel) ? 255 : 150));
		}
	}
	if ((s_mode == MODE_PAD) && (!vkbd_isshown())) {
		drawdpad();
	}
	if (rightvisible()) {
		fillcircle(s_rx, s_ry, STICK_RADIUS * scale, 40);
		s_rdrawn = TRUE;
	}
	if (s_stickon) {
		fillcircle(s_cx, s_cy, STICK_RADIUS * scale, 40);
		/* 引っぱるほど中心側が細くなる */
		len = stickvec(&vx, &vy);
		r1 = KNOB_RADIUS * scale;
		fillpuni(s_cx, s_cy, r1 * max(0.3f, 0.7f - (0.15f * len)),
				s_cx + (vx * STICK_RADIUS * scale), s_cy + (vy * STICK_RADIUS * scale),
				r1, 120);
	}
	SDL_SetRenderDrawBlendMode(s_renderer, SDL_BLENDMODE_NONE);
	SDL_SetRenderDrawColor(s_renderer, 0, 0, 0, 255);
}

/* スティックやボタンの絵が変わって、描き直す頃合いか */
BOOL vpad_needredraw(void) {

	return(((s_dirty) || ((s_rdrawn) && (!rightvisible()))) &&
			((SDL_GetTicks() - s_drawtick) >= REDRAW_INTERVAL));
}
