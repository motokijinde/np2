/**
 * @file	vpad.h
 * @brief	iOS のタッチ操作（画面に重ねるボタン。マウス・コントローラー・キーボードを切りかえる）
 */

#pragma once

/* 縦長の画面での並び（論理座標。上から時刻の帯・PC-98 の画面・コントローラーかキーボード・メニューと切りかえボタン） */
#define	VPAD_BANDH		60		/* メニューと切りかえボタンの並びの高さ */
#define	VPAD_BELOWMIN	300		/* PC-98 の画面の下にこれだけ空かなければ、いままでどおり画面に重ねる */

BOOL vpad_getarea(float *top, float *bottom);
BOOL vpad_event(const SDL_Event *e);
void vpad_releaseall(void);
UINT8 vpad_getmouse(SINT16 *x, SINT16 *y);
void vpad_draw(SDL_Renderer *renderer);
BOOL vpad_needredraw(void);
