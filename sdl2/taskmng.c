#include	"compiler.h"
#include	"inputmng.h"
#include	"taskmng.h"
#include	"sdlkbd.h"
#include	"vramhdl.h"
#include	"menubase.h"
#include	"sysmenu.h"
#include	"mousemng.h"
#include	"joymng.h"
#include	"np2.h"
#include	"scrndraw.h"
#if defined(__IPHONEOS__)
#include	"scrnmng.h"
#include	"vpad.h"
#endif


	BOOL	task_avail;


void sighandler(int signo) {

	(void)signo;
	task_avail = FALSE;
}


void taskmng_initialize(void) {

	task_avail = TRUE;
}

void taskmng_exit(void) {

	task_avail = FALSE;
}

#if defined(__IPHONEOS__)
/* メニューの座標（iPad の縦向きなどで PC-98 の画面を上に寄せているときは、その分ずらす） */
static int menuy(int y) {

	SDL_Rect	rect;

	scrnmng_getpicture(&rect);
	return(y - rect.y);
}
#define	MENUY(y)	menuy(y)
#else
#define	MENUY(y)	(y)
#endif

void taskmng_rol(void) {

	SDL_Event	e;

#if defined(__IPHONEOS__)
	if (vpad_needredraw()) {
		scrnmng_redrawvpad();
	}
#endif
	if ((!task_avail) || (!SDL_PollEvent(&e))) {
		return;
	}
#if defined(__IPHONEOS__)
	/* タッチから作られたマウスの操作は、np2 のメニューを開いているときだけ使う（ふだんは画面のボタンで操作する） */
	if ((menuvram == NULL) &&
		(((e.type == SDL_MOUSEMOTION) && (e.motion.which == SDL_TOUCH_MOUSEID)) ||
		(((e.type == SDL_MOUSEBUTTONDOWN) || (e.type == SDL_MOUSEBUTTONUP)) &&
											(e.button.which == SDL_TOUCH_MOUSEID)))) {
		return;
	}
	if (vpad_event(&e)) {
		return;
	}
#endif
	switch(e.type) {
		case SDL_MOUSEMOTION:
			if (menuvram == NULL) {
				mousemng_motion(e.motion.xrel, e.motion.yrel);
			}
			else {
				menubase_moving(e.motion.x, MENUY(e.motion.y), 0);
			}
			break;

		case SDL_MOUSEBUTTONUP:
			if ((menuvram == NULL) && (mousemng_iscaptured())) {
				if (e.button.button == SDL_BUTTON_LEFT) {
					mousemng_button(MOUSEMNG_LEFTBIT, FALSE);
				}
				else if (e.button.button == SDL_BUTTON_RIGHT) {
					mousemng_button(MOUSEMNG_RIGHTBIT, FALSE);
				}
				else if (e.button.button == SDL_BUTTON_MIDDLE) {
					mousemng_toggle();
				}
				break;
			}
			switch(e.button.button) {
				case SDL_BUTTON_MIDDLE:
					if (menuvram == NULL)
					{
						mousemng_toggle();
					}
					break;

				case SDL_BUTTON_LEFT:
					if (menuvram != NULL)
					{
						menubase_moving(e.button.x, MENUY(e.button.y), 2);
					}
					else
					{
						mousemng_setcapture(TRUE);
					}
					break;

				case SDL_BUTTON_RIGHT:
					if (menuvram == NULL)
					{
						sysmenu_menuopen(0, e.button.x, MENUY(e.button.y));
					}
					break;
			}
			break;

		case SDL_MOUSEBUTTONDOWN:
			if ((menuvram == NULL) && (mousemng_iscaptured())) {
				if (e.button.button == SDL_BUTTON_LEFT) {
					mousemng_button(MOUSEMNG_LEFTBIT, TRUE);
				}
				else if (e.button.button == SDL_BUTTON_RIGHT) {
					mousemng_button(MOUSEMNG_RIGHTBIT, TRUE);
				}
				break;
			}
			switch(e.button.button) {
				case SDL_BUTTON_LEFT:
					if (menuvram != NULL)
					{
						menubase_moving(e.button.x, MENUY(e.button.y), 1);
					}
					break;

				case SDL_BUTTON_RIGHT:
					break;
			}
			break;

		case SDL_KEYDOWN:
			if (e.key.keysym.sym == SDLK_F11) {
				if (menuvram == NULL) {
					mousemng_setcapture(FALSE);
					sysmenu_menuopen(0, 0, 0);
				}
				else {
					menubase_close();
				}
			}
			else if ((e.key.keysym.sym == SDLK_F12) && (np2oscfg.F12KEY == 0)) {
				if ((menuvram == NULL) && (!e.key.repeat)) {
					mousemng_toggle();
				}
			}
			else {
				sdlkbd_keydown(e.key.keysym.sym);
			}
			break;

		case SDL_KEYUP:
			if ((e.key.keysym.sym == SDLK_F12) && (np2oscfg.F12KEY == 0)) {
				break;
			}
			sdlkbd_keyup(e.key.keysym.sym);
			break;

		case SDL_CONTROLLERDEVICEADDED:
		case SDL_CONTROLLERDEVICEREMOVED:
		case SDL_CONTROLLERBUTTONDOWN:
		case SDL_CONTROLLERBUTTONUP:
		case SDL_CONTROLLERAXISMOTION:
			joymng_event(&e);
			break;

		case SDL_WINDOWEVENT:
			/* 大きさが変わったら描き直す（止まっている画面だと、前の大きさの絵が引き伸ばされたまま残るので） */
			if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
				scrndraw_redraw();
			}
			break;

#if defined(__IPHONEOS__)
		case SDL_APP_DIDENTERFOREGROUND:
			/* 前に戻ったときも描き直す（裏にいる間に向きが変わると、大きさの知らせは裏で来て、描いても画面に出ないので） */
			scrndraw_redraw();
			break;
#endif

		case SDL_QUIT:
			task_avail = FALSE;
			break;
	}
}

BOOL taskmng_sleep(UINT32 tick) {

	UINT32	base;

	base = GETTICK();
	while((task_avail) && ((GETTICK() - base) < tick)) {
		taskmng_rol();
		SDL_Delay(1);
	}
	return(task_avail);
}

