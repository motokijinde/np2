/**
 * @file	winmng.h
 * @brief	iOS のウインドウまわり（安全領域、iPad のウインドウのボタン、iPhone の向き）
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

float winmng_topinset(SDL_Window *window);
float winmng_controlsinset(SDL_Window *window);
float winmng_bottominset(SDL_Window *window);
BOOL winmng_isphone(void);
void winmng_setportrait(BOOL portrait);

#ifdef __cplusplus
}
#endif
