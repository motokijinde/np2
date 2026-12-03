
/* Device → Keyboard → Gamepad option... の設定画面 */
enum {
	DLGPAD_WIDTH	= 308,
	DLGPAD_HEIGHT	= 200
};

#ifdef __cplusplus
extern "C" {
#endif

int dlgpad_cmd(int msg, MENUID id, long param);

#ifdef __cplusplus
}
#endif

