#include	"compiler.h"
#include	"mousemng.h"
#include	"joymng.h"

static BOOL		s_capture = FALSE;
static SINT16	s_x = 0;
static SINT16	s_y = 0;
static UINT8	s_btn = 0xa0;		/* bit7 = 左, bit5 = 右 (1 = 離している) */


UINT8 mousemng_getstat(SINT16 *x, SINT16 *y, int clear) {

	SINT16	px;
	SINT16	py;
	UINT8	pbtn;

	/* ゲームパッドの右スティックとボタンを足す（キャプチャしていなくても効く） */
	pbtn = joymng_getmouse(&px, &py);
	s_x += px;
	s_y += py;
	*x = s_x;
	*y = s_y;	if (clear) {
		s_x = 0;
		s_y = 0;
	}
	return(s_btn & pbtn);
}

BOOL mousemng_iscaptured(void) {

	return(s_capture);
}

void mousemng_setcapture(BOOL capture) {

	s_capture = capture;
	s_x = 0;
	s_y = 0;
	s_btn = 0xa0;
	SDL_SetRelativeMouseMode(capture ? SDL_TRUE : SDL_FALSE);
}

void mousemng_toggle(void) {

	mousemng_setcapture(!s_capture);
}

void mousemng_motion(int dx, int dy) {

	if (s_capture) {
		s_x += dx;
		s_y += dy;
	}
}

void mousemng_button(UINT8 bit, BOOL down) {

	if (s_capture) {
		if (down) {
			s_btn &= ~bit;
		}
		else {
			s_btn |= bit;
		}
	}
}
