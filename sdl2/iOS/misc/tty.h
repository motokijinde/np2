/**
 * @file	tty.h
 * @brief	シリアル通信クラスの宣言（iOS 用。シリアル ポートは使えないので、常に未接続として振る舞う）
 */

#pragma once

#include <sys/types.h>

/**
 * @brief シリアル通信
 */
class CTty
{
public:
	bool Open(const char* dev, unsigned int speed = 0, const char* param = NULL) { return false; }
	void Close() {}
	ssize_t Read(void* data_ptr, ssize_t data_size) { return -1; }
	ssize_t Write(const void* data_ptr, ssize_t data_size) { return -1; }
	bool IsOpened() const { return false; }
};
