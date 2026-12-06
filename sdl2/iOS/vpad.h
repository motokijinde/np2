/**
 * @file	vpad.h
 * @brief	iOS のタッチ操作（画面に重ねるボタン。マウス・コントローラー・キーボードを切りかえる）
 */

#pragma once

BOOL vpad_event(const SDL_Event *e);
void vpad_releaseall(void);
UINT8 vpad_getmouse(SINT16 *x, SINT16 *y);
void vpad_draw(SDL_Renderer *renderer);
BOOL vpad_needredraw(void);
