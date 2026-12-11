/*
 *	@file	main.m
 */

#import "compiler.h"
#include "../np2.h"
#include "../dosio.h"

int SDL_main(int argc, char *argv[])
{
	NSArray *paths;
	NSString *DocumentsDirPath;

	paths = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES);
	DocumentsDirPath = [paths objectAtIndex:0];

	/* ホームバーを目立たなくし、画面の下の端のタッチがシステムのジェスチャーに取られにくくする */
	SDL_SetHint(SDL_HINT_IOS_HIDE_HOME_INDICATOR, "2");

	/* 横向きも縦向きも使う（SDL はウインドウが横長だと横向きだけにするので、はっきり頼む）
	 * iPhone は設定の「Landscape only」で決め直す（winmng_setportrait） */
	SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight Portrait PortraitUpsideDown");

	NSString *current = [DocumentsDirPath stringByAppendingString:@"/"];
	file_setcd([current UTF8String]);

	/* フリーフォント DotGothic16 から作った PC-98 フォントを、書類フォルダに無ければ入れる
	 * np2 は FONT.ROM などが無いときだけ font.tmp を読むので、本物のフォントを持っている人はそちらが使われる */
	NSString *fonttmp = [DocumentsDirPath stringByAppendingPathComponent:@"font.tmp"];
	NSString *bundlefont = [[NSBundle mainBundle] pathForResource:@"font" ofType:@"tmp"];
	if ((bundlefont != nil) && (![[NSFileManager defaultManager] fileExistsAtPath:fonttmp])) {
		[[NSFileManager defaultManager] copyItemAtPath:bundlefont toPath:fonttmp error:nil];
	}

	return np2_main(argc, argv);
}
