
typedef struct {
	UINT8	NOWAIT;
	UINT8	DRAW_SKIP;
	UINT8	F12KEY;
	UINT8	resume;
	UINT8	jastsnd;
	UINT8	PADENABLE;
	UINT8	PADMAP[23];		/* JOYMNG_SLOTS */
	UINT8	PADSTICK[2];	/* 左右スティックの動き（JOYSTICK_*） */
	UINT8	PADMSPD;		/* スティックで動かすマウスの速さ 1〜20 */
	UINT8	SCANLINE;		/* 走査線フィルター */
	UINT8	SMOOTH;			/* 拡大したときになめらかにする */
	UINT8	WINSCALE;		/* ウインドウの倍率 1〜2 */
	UINT8	SCANPCT;		/* 走査線の濃さ 0〜100 */
	UINT8	PORTRAIT;		/* iPhone で縦向きにも回す（0 なら横向きだけ） */
} NP2OSCFG;


#if defined(SIZE_QVGA)
enum {
	FULLSCREEN_WIDTH	= 320,
	FULLSCREEN_HEIGHT	= 240
};
#else
enum {
	FULLSCREEN_WIDTH	= 640,
	FULLSCREEN_HEIGHT	= 400
};
#endif

extern	NP2OSCFG	np2oscfg;

extern int np2_main(int argc, char *argv[]);
extern void np2_statsave(int num);
extern void np2_statload(int num);
