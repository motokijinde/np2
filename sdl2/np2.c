#include "compiler.h"
#include	"strres.h"
#include	"np2.h"
#include	"dosio.h"
#include	"commng.h"
#include	"fontmng.h"
#include	"inputmng.h"
#include	"scrnmng.h"
#include	"soundmng.h"
#include	"sysmng.h"
#include	"taskmng.h"
#include	"sdlkbd.h"
#include	"ini.h"
#include	"pccore.h"
#include	"statsave.h"
#include	"iocore.h"
#include	"scrndraw.h"
#include	"s98.h"
#include	"fdd/diskdrv.h"
#include	"timing.h"
#include	"keystat.h"
#include	"vramhdl.h"
#include	"menubase.h"
#include	"sysmenu.h"
#include	"joymng.h"


		NP2OSCFG	np2oscfg = {0, 0, 0, 0, 0,
					1,
					{	/* A, B, X, Y */
						JOYACT_TRG1, JOYACT_TRG2, JOYACT_TRG1R, JOYACT_TRG2R,
						/* Back = ESC, Guide, Start = RETURN, L3, R3 */
						0x00, JOYACT_NONE, 0x1c, JOYACT_NONE, JOYACT_NONE,
						/* LB = マウス左, RB = マウス右 */
						JOYACT_MOUSEL, JOYACT_MOUSER,
						/* 十字キー */
						JOYACT_UP, JOYACT_DOWN, JOYACT_LEFT, JOYACT_RIGHT,
						/* Misc, Paddle 1〜4, Touchpad */
						JOYACT_NONE, JOYACT_NONE, JOYACT_NONE, JOYACT_NONE,
						JOYACT_NONE, JOYACT_NONE,
						/* LT, RT */
						JOYACT_NONE, JOYACT_NONE},
					/* 左 = ジョイスティック, 右 = マウス */
					{JOYSTICK_JOY, JOYSTICK_MOUSE},
					5, 0, 0, 1, 50, 0};
static	UINT		framecnt;
static	UINT		waitcnt;
static	UINT		framemax = 1;

static void usage(const char *progname) {

	printf("Usage: %s [options]\n", progname);
	printf("\t--help   [-h]       : print this message\n");
}


// ---- resume

static void getstatfilename(char *path, const char *ext, int size)
{
	char filename[32];
	sprintf(filename, "np2sdl2.%s", ext);

	file_cpyname(path, file_getcd(filename), size);
}

static int flagsave(const char *ext) {

	int		ret;
	char	path[MAX_PATH];

	getstatfilename(path, ext, sizeof(path));
	ret = statsave_save(path);
	if (ret) {
		file_delete(path);
	}
	return(ret);
}

static void flagdelete(const char *ext) {

	char	path[MAX_PATH];

	getstatfilename(path, ext, sizeof(path));
	file_delete(path);
}

#if defined(__IPHONEOS__)
/* iOS ではアプリを自分で終了しないうえ、裏に回ったまま止められることがあるので、
 * 裏に回るときにレジュームの状態を保存する（終了するときの保存には来ない） */
static int SDLCALL appevent(void *userdata, SDL_Event *e) {

	if ((e->type == SDL_APP_WILLENTERBACKGROUND) && (np2oscfg.resume)) {
		flagsave(str_sav);
	}
	(void)userdata;
	return(1);
}
#endif

static int flagload(const char *ext, const char *title, BOOL force) {

	int		ret;
	int		id;
	char	path[MAX_PATH];
	char	buf[1024];
	char	buf2[1024 + 256];

	getstatfilename(path, ext, sizeof(path));
	id = DID_YES;
	ret = statsave_check(path, buf, sizeof(buf));
	if (ret & (~STATFLAG_DISKCHG)) {
		menumbox("Couldn't restart", title, MBOX_OK | MBOX_ICONSTOP);
		id = DID_NO;
	}
	else if ((!force) && (ret & STATFLAG_DISKCHG)) {
		SPRINTF(buf2, "Conflict!\n\n%s\nContinue?", buf);
		id = menumbox(buf2, title, MBOX_YESNOCAN | MBOX_ICONQUESTION);
	}
	if (id == DID_YES) {
		statsave_load(path);
	}
	return(id);
}

// ステートセーブ（メニューの Stat から使う。ファイル名は .s00〜.s09）
static void getstatext(char *ext, int num) {

	sprintf(ext, "s%02d", num);
}

// いったん np2sdl2.tmp に書いて、うまくいったときだけスロットのファイルと差し替える
// （失敗しても前のセーブが消えないように）
void np2_statsave(int num) {

	char	ext[4];
	char	path[MAX_PATH];
	char	tmp[MAX_PATH];

	getstatext(ext, num);
	getstatfilename(path, ext, sizeof(path));
	getstatfilename(tmp, "tmp", sizeof(tmp));
	if ((statsave_save(tmp) != STATFLAG_SUCCESS) || (rename(tmp, path) != 0)) {
		file_delete(tmp);
		menumbox("Couldn't save", "Status Save", MBOX_OK | MBOX_ICONSTOP);
	}
}

void np2_statload(int num) {

	char	ext[4];

	getstatext(ext, num);
	flagload(ext, "Status Load", TRUE);
}


// ---- proc

#define	framereset(cnt)		framecnt = 0

static void processwait(UINT cnt) {

	if (timing_getcount() >= cnt) {
		timing_setcount(0);
		framereset(cnt);
	}
	else {
		taskmng_sleep(1);
	}
}

int np2_main(int argc, char *argv[]) {

	int		pos;
	char	*p;
	int		id;
	char	path[MAX_PATH];

	pos = 1;
	while(pos < argc) {
		p = argv[pos++];
		if ((!milstr_cmp(p, "-h")) || (!milstr_cmp(p, "--help"))) {
			usage(argv[0]);
			goto np2main_err1;
		}
		else {
			printf("error command: %s\n", p);
			goto np2main_err1;
		}
	}

#if defined(__IPHONEOS__)
	/* iOS ではレジュームの初期値をオンにする（アプリを自分で終了せず、裏に回ったまま止められることもあるため）
	 * np2.cfg に e_resume があれば、そちらが優先 */
	np2oscfg.resume = 1;
#endif
	initload();

	TRACEINIT();

	if (fontmng_init() != SUCCESS) {
		goto np2main_err2;
	}
	sdlkbd_initialize();
	inputmng_init();
	keystat_initialize();

	if (sysmenu_create() != SUCCESS) {
		goto np2main_err3;
	}

	scrnmng_initialize();
	joymng_initialize();
	if (scrnmng_create(FULLSCREEN_WIDTH, FULLSCREEN_HEIGHT) != SUCCESS) {
		goto np2main_err4;
	}

	soundmng_initialize();
	commng_initialize();
	sysmng_initialize();
	taskmng_initialize();
	pccore_init();
	S98_init();

	scrndraw_redraw();
	pccore_reset();

	if (np2oscfg.resume) {
		getstatfilename(path, str_sav, sizeof(path));
		if (file_attr(path) != -1) {		/* 保存ファイルがないとき（初めて使うときなど）は、普通に起動する */
			id = flagload(str_sav, str_resume, FALSE);
#if !defined(__IPHONEOS__)		/* iOS ではやめると黒い画面のまま残るので、キャンセルは No（最初から起動）と同じにする */
			if (id == DID_CANCEL) {
				goto np2main_err5;
			}
#endif
		}
	}

#if defined(__IPHONEOS__)
	SDL_AddEventWatch(appevent, NULL);
#endif
	while(taskmng_isavail()) {
		taskmng_rol();
		if (np2oscfg.NOWAIT) {
			pccore_exec(framecnt == 0);
			if (np2oscfg.DRAW_SKIP) {			// nowait frame skip
				framecnt++;
				if (framecnt >= np2oscfg.DRAW_SKIP) {
					processwait(0);
				}
			}
			else {							// nowait auto skip
				framecnt = 1;
				if (timing_getcount()) {
					processwait(0);
				}
			}
		}
		else if (np2oscfg.DRAW_SKIP) {		// frame skip
			if (framecnt < np2oscfg.DRAW_SKIP) {
				pccore_exec(framecnt == 0);
				framecnt++;
			}
			else {
				processwait(np2oscfg.DRAW_SKIP);
			}
		}
		else {								// auto skip
			if (!waitcnt) {
				UINT cnt;
				pccore_exec(framecnt == 0);
				framecnt++;
				cnt = timing_getcount();
				if (framecnt > cnt) {
					waitcnt = framecnt;
					if (framemax > 1) {
						framemax--;
					}
				}
				else if (framecnt >= framemax) {
					if (framemax < 12) {
						framemax++;
					}
					if (cnt >= 12) {
						timing_reset();
					}
					else {
						timing_setcount(cnt - framecnt);
					}
					framereset(0);
				}
			}
			else {
				processwait(waitcnt);
				waitcnt = framecnt;
			}
		}
	}

	pccore_cfgupdate();
	if (np2oscfg.resume) {
		flagsave(str_sav);
	}
	else {
		flagdelete(str_sav);
	}
	pccore_term();
	S98_trash();
	soundmng_deinitialize();

	sysmng_deinitialize();

	scrnmng_destroy();
	sysmenu_destroy();
	TRACETERM();
	SDL_Quit();
	return(SUCCESS);

np2main_err5:
	pccore_term();
	S98_trash();
	soundmng_deinitialize();

np2main_err4:
	scrnmng_destroy();

np2main_err3:
	sysmenu_destroy();

np2main_err2:
	TRACETERM();
	SDL_Quit();

np2main_err1:
	return(FAILURE);
}

