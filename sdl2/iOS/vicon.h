/**
 * @file	vicon.h
 * @brief	iOS の画面のボタンに描く文字と SF Symbols（UIKit で描いてテクスチャにする）
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

void vicon_draw(SDL_Renderer *renderer, const char *name, BOOL symbol,
				float cx, float cy, float size, UINT8 alpha);

#ifdef __cplusplus
}
#endif
