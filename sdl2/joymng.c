/*
 * ゲームパッド（SDL GameController）の入力
 *
 * ・十字キー／割り当てたボタン → PC-98 のジョイスティック（ポート 1）
 * ・割り当てたボタン → マウスボタン、PC-98 のキー
 * ・左右のスティック → np2oscfg.PADSTICK で選んだ動き
 *   （ジョイスティック／マウス移動／カーソルキー／なし）
 * np2oscfg.PADENABLE が 0 のとき、または np2 のメニューを開いている間は何もしない
 */

#include	"compiler.h"
#include	"np2.h"
#include	"joymng.h"
#include	"keystat.h"
#include	"vramhdl.h"
#include	"menubase.h"

enum {
	STICK_THRESHOLD		= 16000,	/* スティックを方向とみなす傾き */
	MOUSE_DEADZONE		= 6000,		/* マウスにしたスティックの遊び */
	TRIGGER_THRESHOLD	= 16000		/* LT/RT を押したとみなす深さ */
};

static SDL_GameController	*s_pad = NULL;
static UINT8	s_down[JOYMNG_SLOTS];		/* 押しているか */
static UINT8	s_act[JOYMNG_SLOTS];		/* 押したときの割り当て */
static UINT32	s_mousetick = 0;
static float	s_mousex = 0;
static float	s_mousey = 0;
static void		(*s_presshook)(int slot) = NULL;
static UINT8	s_curkey = 0;				/* 押しているカーソルキー */

/* スティックごとの横と縦の軸 */
static const SDL_GameControllerAxis s_axis[2][2] = {
	{SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY},
	{SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY}};

/* カーソルキーのキーコード（上、下、左、右） */
static const UINT8 s_curcode[4] = {0x3a, 0x3d, 0x3b, 0x3c};


static void openpad(void) {

	int		i;

	if (s_pad != NULL) {
		return;
	}
	for (i=0; i<SDL_NumJoysticks(); i++) {
		if (SDL_IsGameController(i)) {
			s_pad = SDL_GameControllerOpen(i);
			if (s_pad != NULL) {
				break;
			}
		}
	}
}

void joymng_initialize(void) {

	int		i;

	for (i=0; i<JOYMNG_SLOTS; i++) {
		s_down[i] = 0;
		s_act[i] = JOYACT_NONE;
	}
	if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) < 0) {
		return;
	}
	openpad();
}

/* ボタンを押した／離した（always なら Use gamepad がオフでも動かす。画面のコントローラー用） */
static void setslot2(int slot, BOOL down, BOOL always) {

	UINT8	act;

	if ((slot < 0) || (slot >= JOYMNG_SLOTS) || (s_down[slot] == (UINT8)down)) {
		return;
	}
	if (down) {
		if (menuvram != NULL) {
			/* メニューを開いている間は PC-98 に送らない（設定画面へ知らせるだけ） */
			if (s_presshook) {
				s_presshook(slot);
			}
			return;
		}
		if ((!np2oscfg.PADENABLE) && (!always)) {
			return;
		}
		act = np2oscfg.PADMAP[slot];
		s_down[slot] = 1;
		s_act[slot] = act;
		if (act < 0x80) {
			keystat_senddata(act);
		}
	}
	else {
		act = s_act[slot];
		s_down[slot] = 0;
		s_act[slot] = JOYACT_NONE;
		if (act < 0x80) {
			keystat_senddata((UINT8)(act | 0x80));
		}
	}
}

static void setslot(int slot, BOOL down) {

	setslot2(slot, down, FALSE);
}

static void updatecursor(BOOL off);

void joymng_releaseall(void) {

	int		i;

	for (i=0; i<JOYMNG_SLOTS; i++) {
		setslot(i, FALSE);
	}
	updatecursor(TRUE);
}

void joymng_event(const SDL_Event *e) {

	switch(e->type) {
		case SDL_CONTROLLERDEVICEADDED:
			openpad();
			break;

		case SDL_CONTROLLERDEVICEREMOVED:
			if ((s_pad != NULL) && (e->cdevice.which ==
					SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(s_pad)))) {
				joymng_releaseall();
				SDL_GameControllerClose(s_pad);
				s_pad = NULL;
				openpad();
			}
			break;

		case SDL_CONTROLLERBUTTONDOWN:
		case SDL_CONTROLLERBUTTONUP:
			if ((s_pad != NULL) && (e->cbutton.which ==
					SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(s_pad)))) {
				setslot(e->cbutton.button, (e->type == SDL_CONTROLLERBUTTONDOWN));
			}
			break;

		case SDL_CONTROLLERAXISMOTION:
			if ((s_pad != NULL) && (e->caxis.which ==
					SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(s_pad)))) {
				if (e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT) {
					setslot(JOYMNG_LT, (e->caxis.value >= TRIGGER_THRESHOLD));
				}
				else if (e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
					setslot(JOYMNG_RT, (e->caxis.value >= TRIGGER_THRESHOLD));
				}
				else {
					updatecursor(FALSE);
				}
			}
			break;
	}
}

static BOOL padactive(void) {

	return((s_pad != NULL) && (np2oscfg.PADENABLE) && (menuvram == NULL));
}

/* スティックを倒している向き（bit0 = 上, bit1 = 下, bit2 = 左, bit3 = 右） */
static UINT8 stickdir(int stick) {

	UINT8	ret;
	int		x;
	int		y;

	ret = 0;
	x = SDL_GameControllerGetAxis(s_pad, s_axis[stick][0]);
	y = SDL_GameControllerGetAxis(s_pad, s_axis[stick][1]);
	if (y <= -STICK_THRESHOLD) {
		ret |= 0x01;
	}
	if (y >= STICK_THRESHOLD) {
		ret |= 0x02;
	}
	if (x <= -STICK_THRESHOLD) {
		ret |= 0x04;
	}
	if (x >= STICK_THRESHOLD) {
		ret |= 0x08;
	}
	return(ret);
}

/* カーソルキーにしたスティックの向きに合わせてキーを押す／離す */
static void updatecursor(BOOL off) {

	UINT8	key;
	UINT8	diff;
	int		i;

	key = 0;
	if ((!off) && (padactive())) {
		for (i=0; i<2; i++) {
			if (np2oscfg.PADSTICK[i] == JOYSTICK_CURSOR) {
				key |= stickdir(i);
			}
		}
	}
	diff = key ^ s_curkey;
	s_curkey = key;
	for (i=0; i<4; i++) {
		if (diff & (1 << i)) {
			keystat_senddata((UINT8)(s_curcode[i] |
										((key & (1 << i)) ? 0 : 0x80)));
		}
	}
}

/* PC-98 のジョイスティックの状態（0 = 押している） */
UINT8 joymng_getstat(void) {

	UINT8	ret;
	int		i;

	ret = 0xff;
	if (menuvram != NULL) {
		return(ret);
	}
	/* ボタン（画面のコントローラーのボタンも、ゲームパッドがなくても効くように） */
	for (i=0; i<JOYMNG_SLOTS; i++) {
		if ((s_down[i]) && (s_act[i] >= JOYACT_UP) && (s_act[i] <= JOYACT_TRG2)) {
			ret &= ~(1 << (s_act[i] - JOYACT_UP));
		}
	}
	if (!padactive()) {
		return(ret);
	}
	for (i=0; i<2; i++) {
		if (np2oscfg.PADSTICK[i] == JOYSTICK_JOY) {
			ret &= ~stickdir(i);
		}
	}
	return(ret);
}

/* スティックの傾きを 1 ミリ秒あたりの移動量にする */
static float stickspeed(int v) {

	float	r;
	int		spd;

	if ((v > -MOUSE_DEADZONE) && (v < MOUSE_DEADZONE)) {
		return(0);
	}
	r = (float)((v < 0) ? (-v - MOUSE_DEADZONE) : (v - MOUSE_DEADZONE))
										/ (float)(32768 - MOUSE_DEADZONE);
	/* 速さ 1〜20。10 で一番倒したとき 1 ミリ秒に 0.5 カウント */
	spd = np2oscfg.PADMSPD;
	if (spd < 1) {
		spd = 1;
	}
	if (spd > JOYMNG_MSPDMAX) {
		spd = JOYMNG_MSPDMAX;
	}
	r = r * r * 0.05f * (float)spd;
	return((v < 0) ? -r : r);
}

/* マウスの移動量とボタン（戻り値: bit7 = 左, bit5 = 右, 0 = 押している） */
UINT8 joymng_getmouse(SINT16 *x, SINT16 *y) {

	UINT8	ret;
	UINT32	now;
	UINT32	dt;
	int		i;
	int		dx;
	int		dy;

	*x = 0;
	*y = 0;
	now = SDL_GetTicks();
	dt = now - s_mousetick;
	s_mousetick = now;
	if (menuvram != NULL) {
		s_mousex = 0;
		s_mousey = 0;
		return(0xff);
	}
	if (dt > 50) {
		dt = 50;
	}
	for (i=0; (i<2) && (padactive()); i++) {
		if (np2oscfg.PADSTICK[i] == JOYSTICK_MOUSE) {
			s_mousex += stickspeed(SDL_GameControllerGetAxis(s_pad,
													s_axis[i][0])) * dt;
			s_mousey += stickspeed(SDL_GameControllerGetAxis(s_pad,
													s_axis[i][1])) * dt;
		}
	}
	dx = (int)s_mousex;
	dy = (int)s_mousey;
	s_mousex -= dx;
	s_mousey -= dy;
	*x = (SINT16)dx;
	*y = (SINT16)dy;

	ret = 0xff;
	for (i=0; i<JOYMNG_SLOTS; i++) {
		if (s_down[i]) {
			if (s_act[i] == JOYACT_MOUSEL) {
				ret &= ~0x80;
			}
			else if (s_act[i] == JOYACT_MOUSER) {
				ret &= ~0x20;
			}
		}
	}
	return(ret);
}

const char *joymng_padname(void) {

	if (s_pad == NULL) {
		return(NULL);
	}
	return(SDL_GameControllerName(s_pad));
}

#if defined(__IPHONEOS__)
/* 画面のコントローラーのボタン（slot はゲームパッドのボタン番号。Gamepad Option の割り当てで動く） */
void joymng_vpadbutton(int slot, BOOL down) {

	setslot2(slot, down, TRUE);
}
#endif

void joymng_setpresshook(void (*hook)(int slot)) {

	s_presshook = hook;
}
