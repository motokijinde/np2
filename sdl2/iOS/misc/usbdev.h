/**
 * @file	usbdev.h
 * @brief	USB アクセス クラスの宣言（iOS 用。USB 機器は使えないので、常に未接続として振る舞う）
 */

#pragma once

/**
 * @brief USB アクセス クラス
 */
class CUsbDev
{
public:
	bool Open(unsigned int vid, unsigned int pid, unsigned int nIndex = 0) { return false; }
	void Close() {}
	int CtrlXfer(int nType, int nRequest, int nValue = 0, int nIndex = 0, void* lpBuffer = NULL, int cbBuffer = 0) { return -1; }
	int WriteBulk(const void* lpBuffer, int cbBuffer) { return -1; }
	int ReadBulk(void* lpBuffer, int cbBuffer) { return -1; }
	bool IsOpened() const { return false; }
};
