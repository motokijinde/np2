
/* ゲームパッドのボタン番号（0〜20 は SDL_GameControllerButton と同じ、21/22 は LT/RT） */
enum {
	JOYMNG_LT		= 21,
	JOYMNG_RT		= 22,
	JOYMNG_SLOTS	= 23
};

/* ボタンに割り当てる動作。0x00〜0x7f は PC-98 のキーコード */
enum {
	JOYACT_UP		= 0x80,		/* 0x80〜0x87 は joymng_getstat のビット番号 + 0x80 */
	JOYACT_DOWN		= 0x81,
	JOYACT_LEFT		= 0x82,
	JOYACT_RIGHT	= 0x83,
	JOYACT_TRG1R	= 0x84,		/* トリガー 1（連射） */
	JOYACT_TRG2R	= 0x85,
	JOYACT_TRG1		= 0x86,
	JOYACT_TRG2		= 0x87,
	JOYACT_MOUSEL	= 0x90,
	JOYACT_MOUSER	= 0x91,
	JOYACT_NONE		= 0xff
};

/* スティックを倒したときの動き */
enum {
	JOYSTICK_NONE	= 0,
	JOYSTICK_JOY	= 1,		/* PC-98 のジョイスティック */
	JOYSTICK_MOUSE	= 2,
	JOYSTICK_CURSOR	= 3,		/* カーソルキー */
	JOYMNG_MSPDMAX	= 20
};

#ifdef __cplusplus
extern "C" {
#endif

UINT8 joymng_getstat(void);

void joymng_initialize(void);
void joymng_event(const SDL_Event *e);
void joymng_releaseall(void);
UINT8 joymng_getmouse(SINT16 *x, SINT16 *y);
const char *joymng_padname(void);
void joymng_setpresshook(void (*hook)(int slot));
#if defined(__IPHONEOS__)
void joymng_vpadbutton(int slot, BOOL down);
#endif

#ifdef __cplusplus
}
#endif

