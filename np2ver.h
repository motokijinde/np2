/**
 * @file	np2ver.h
 * @brief	The version
 */

#define	NP2VER_CORE			"ver.0.86"

// #define	NP2VER_WIN9X
// #define	NP2VER_MACOSX
// #define	NP2VER_X11
/* Apple シリコン対応の改変版の番号（元の ver.0.86 の後ろに付けて About に表示する） */
#if defined(__IPHONEOS__)
/* iOS 版は App Store の番号（sdl2/iOS/np2sdl2-make-Info.plist の CFBundleShortVersionString）とそろえる */
#define	NP2VER_SDL2			" iOS 0.1"
#else
#define	NP2VER_SDL2			" applesilicon 0.04"
#endif

