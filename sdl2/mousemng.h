
#ifdef __cplusplus
extern "C" {
#endif

enum {
	MOUSEMNG_LEFTBIT	= 0x80,
	MOUSEMNG_RIGHTBIT	= 0x20
};

UINT8 mousemng_getstat(SINT16 *x, SINT16 *y, int clear);
BOOL mousemng_iscaptured(void);
void mousemng_setcapture(BOOL capture);
void mousemng_toggle(void);
void mousemng_motion(int dx, int dy);
void mousemng_button(UINT8 bit, BOOL down);

#ifdef __cplusplus
}
#endif

