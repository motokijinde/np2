/**
 * @file	newdiskdlg.h
 * @brief	Interface of the new disk dialog (macOS)
 */

#pragma once

enum {
	NEWDISK_HDI		= 0,
	NEWDISK_NHD,
	NEWDISK_D88
};

typedef struct {
	UINT	kind;			/*!< NEWDISK_xxx */
	UINT	hddtype;		/*!< HDI: newdisk_hdi() に渡す種類 */
	UINT	hddsize;		/*!< NHD: 容量 (MB) */
	UINT8	fdtype;			/*!< D88: newdisk_fdd() に渡す種類 */
	char	label[64];		/*!< D88: ディスク名 (UTF-8, Shift-JIS で 16 バイト以内) */
} NEWDISKPARAM;

#ifdef __cplusplus
extern "C" {
#endif

BOOL newdiskdlg_select(char *path, int size, NEWDISKPARAM *param);

#ifdef __cplusplus
}
#endif
