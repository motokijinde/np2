/**
 * @file	main.m
 * @brief	メイン
 */

#include "compiler.h"
#include "../../np2.h"
#include "../../dosio.h"
#include <dlfcn.h>

/**
 * アプリの元の場所を返す
 * ダウンロードしたアプリ（隔離の印つき）を開くと、macOS がアプリだけを別の場所に移して動かす（App Translocation）。
 * そのままだと、アプリと同じフォルダにある ROM ファイルが見つからないので、移される前の場所を macOS に聞く
 * @return アプリのパス
 */
static NSString *GetOriginalBundlePath(void)
{
	NSURL *url = [[NSBundle mainBundle] bundleURL];
	void *handle = dlopen("/System/Library/Frameworks/Security.framework/Security", RTLD_LAZY);
	if (handle != NULL)
	{
		Boolean (*isTranslocated)(CFURLRef, bool *, CFErrorRef *) = dlsym(handle, "SecTranslocateIsTranslocatedURL");
		CFURLRef (*createOriginalPath)(CFURLRef, CFErrorRef *) = dlsym(handle, "SecTranslocateCreateOriginalPathForURL");
		bool translocated = false;
		if ((isTranslocated != NULL) && (createOriginalPath != NULL) &&
			(isTranslocated((__bridge CFURLRef)url, &translocated, NULL)) && (translocated))
		{
			CFURLRef original = createOriginalPath((__bridge CFURLRef)url, NULL);
			if (original != NULL)
			{
				url = CFBridgingRelease(original);
			}
		}
		dlclose(handle);
	}
	return [url path];
}

/**
 * メイン
 * @param[in] argc 引数
 * @param[in] argv 引数
 * @return リザルト コード
 */
int main(int argc, char * argv[])
{
	NSString *pstrBundlePath = GetOriginalBundlePath();
	file_setcd([pstrBundlePath UTF8String]);

	char** q = &argv[1];
	for (int i = 1; i < argc; i++)
	{
		if (strncmp(argv[i], "-psn_", 5) == 0)
		{
		}
		else if (strcasecmp(argv[i], "-NSDocumentRevisionsDebugMode") == 0)
		{
			i++;
		}
		else
		{
			*q++ = argv[i];
		}
	}
	*q = NULL;

	return np2_main((int)(q - argv), argv);
}
