/*
 * iOS のウインドウまわり
 *
 * ・安全領域の上の余白（時刻の帯やカメラの切り欠き）と下の余白（ホームバー）
 * ・iPad のウインドウ表示で、左上のウインドウのボタンをよける高さ
 * ・iPhone を横向きだけにするか（iPad は縦横どちらも自由のまま）
 */

#import <UIKit/UIKit.h>
#include "compiler.h"
#include "SDL_syswm.h"
#include "winmng.h"

static UIWindow *getuiwindow(SDL_Window *window) {

	SDL_SysWMinfo	info;

	if (window == NULL) {
		return(nil);
	}
	SDL_VERSION(&info.version);
	if (!SDL_GetWindowWMInfo(window, &info)) {
		return(nil);
	}
	return(info.info.uikit.window);
}

/* 安全領域の上の余白（ポイント） */
float winmng_topinset(SDL_Window *window) {

	UIWindow	*uiwin;

	uiwin = getuiwindow(window);
	if (uiwin == nil) {
		return(0);
	}
	return((float)uiwin.safeAreaInsets.top);
}

/* iPad のウインドウ表示で、左上のウインドウのボタンをよけるために、安全領域の上の余白に足す高さ（ポイント）
 * （iOS 26 から。全画面のときは 0。ウインドウのボタンがない iPhone は見ない。
 *   iPhone では、角の丸みやカメラの切り欠きの分も入ってしまうため） */
float winmng_controlsinset(SDL_Window *window) {

	UIWindow	*uiwin;
	id			region;
	float		top;

	if (winmng_isphone()) {
		return(0);
	}
	uiwin = getuiwindow(window);
	if (uiwin == nil) {
		return(0);
	}
	if (@available(iOS 26.0, *)) {
		/* iPadOS 15 で起動できなくならないよう、名前で探す */
		region = [NSClassFromString(@"UIViewLayoutRegion") safeAreaLayoutRegionWithCornerAdaptation:UIViewLayoutRegionAdaptivityAxisVertical];
		top = (float)[uiwin edgeInsetsForLayoutRegion:region].top;
		return(max(0.0f, top - (float)uiwin.safeAreaInsets.top));
	}
	return(0);
}

/* 安全領域の下の余白（ホームバー。ポイント） */
float winmng_bottominset(SDL_Window *window) {

	UIWindow	*uiwin;

	uiwin = getuiwindow(window);
	if (uiwin == nil) {
		return(0);
	}
	return((float)uiwin.safeAreaInsets.bottom);
}

static UIWindowScene *getscene(void) {

	for (UIScene *scene in [[UIApplication sharedApplication] connectedScenes]) {
		if ([scene isKindOfClass:[UIWindowScene class]]) {
			return((UIWindowScene *)scene);
		}
	}
	return(nil);
}

/* iPhone か（iPad ではない） */
BOOL winmng_isphone(void) {

	return([UIDevice currentDevice].userInterfaceIdiom == UIUserInterfaceIdiomPhone);
}

/* iPhone で縦向きにも回すか（FALSE なら横向きだけ） */
void winmng_setportrait(BOOL portrait) {

	UIViewController	*vc;

	if (!winmng_isphone()) {
		return;
	}
	SDL_SetHint(SDL_HINT_ORIENTATIONS, (portrait) ? "LandscapeLeft LandscapeRight Portrait" : "LandscapeLeft LandscapeRight");
	/* SDL は向きを聞かれるたびにヒントを読むので、聞き直してもらう */
	vc = getscene().keyWindow.rootViewController;
	if (vc == nil) {
		return;		/* まだウインドウがない（起動したとき） */
	}
	if (@available(iOS 16.0, *)) {
		[vc setNeedsUpdateOfSupportedInterfaceOrientations];
	}
	else {
		[UIViewController attemptRotationToDeviceOrientation];
	}
}
