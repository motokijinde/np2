/*
 * iOS の PC-98 キーボード（PC-98 の画面の下のほうに、透けて重なるように出す。テンキーはなし）
 *
 * ・キーの絵は UIKit で、実際の画面の解像度に合わせて描く（文字がくっきりするように）
 * ・いくつかのキーを同時に押せる
 * ・SHIFT・CTRL・GRPH は、押すとオンになったままになり、ほかのキーを押して離すとオフに戻る
 *   （もう一度押してもオフ）。CAPS・カナはロックで、押すたびにオンとオフが切りかわる
 * 位置はすべて論理座標
 */

#import <UIKit/UIKit.h>
#include	"compiler.h"
#include	"SDL_syswm.h"
#include	"keystat.h"
#include	"vkbd.h"
#include	"vpad.h"

enum {
	KC_STOP		= 0x60,
	KC_COPY		= 0x61,
	KC_F1		= 0x62,
	KC_SHIFT	= 0x70,
	KC_CAPS		= 0x71,
	KC_KANA		= 0x72,
	KC_GRPH		= 0x73,
	KC_CTRL		= 0x74
};

#define	KBD_UNITW	18.25f		/* キーボードの幅（キー 1 個分を 1 とする） */
#define	ROW0_H		0.7f		/* ファンクションキーの段の高さ */
#define	ROW_H		0.9f		/* ほかの段の高さ */
#define	KBD_UNITH	(ROW0_H + (ROW_H * 5))
#define	KEY_GAP		0.08f		/* キーとキーのすき間 */
#define	KBD_VMAX	1.6f		/* 縦長で下が空いているとき、キーを縦に伸ばす倍率の上限 */
#define	KEY_POINTS	40.0f		/* 縦に伸ばすときは、ふつうの段の高さをこれ（画面のポイント）まで */
#define	MAX_FINGER	10

typedef struct {
	float		x;			/* 左端（キー 1 個分を 1 とする） */
	int			row;		/* 段（0 がファンクションキー） */
	float		w;
	int			rows;		/* 何段ぶんの高さか */
	UINT8		code;
	const char	*label;
	const char	*sub;		/* SHIFT を押したときの文字（左上に小さく） */
} VKEY;

static const VKEY s_keys[] = {
	{ 0.0f, 0, 1.0f, 1, KC_STOP, "STOP", NULL},
	{ 1.0f, 0, 1.0f, 1, KC_COPY, "COPY", NULL},
	{ 2.5f, 0, 1.0f, 1, 0x62, "f･1", NULL},
	{ 3.5f, 0, 1.0f, 1, 0x63, "f･2", NULL},
	{ 4.5f, 0, 1.0f, 1, 0x64, "f･3", NULL},
	{ 5.5f, 0, 1.0f, 1, 0x65, "f･4", NULL},
	{ 6.5f, 0, 1.0f, 1, 0x66, "f･5", NULL},
	{ 8.0f, 0, 1.0f, 1, 0x67, "f･6", NULL},
	{ 9.0f, 0, 1.0f, 1, 0x68, "f･7", NULL},
	{10.0f, 0, 1.0f, 1, 0x69, "f･8", NULL},
	{11.0f, 0, 1.0f, 1, 0x6a, "f･9", NULL},
	{12.0f, 0, 1.0f, 1, 0x6b, "f･10", NULL},
	/* vf･1〜vf･5 は f･10 の右に。vf･3〜vf･5 は、右の INS・HOME・R.UP や ← ↓ → と同じ 3 列にそろえる */
	{13.25f, 0, 1.0f, 1, 0x52, "vf･1", NULL},
	{14.25f, 0, 1.0f, 1, 0x53, "vf･2", NULL},
	{15.25f, 0, 1.0f, 1, 0x54, "vf･3", NULL},
	{16.25f, 0, 1.0f, 1, 0x55, "vf･4", NULL},
	{17.25f, 0, 1.0f, 1, 0x56, "vf･5", NULL},

	{ 0.0f, 1, 1.0f, 1, 0x00, "ESC", NULL},
	{ 1.0f, 1, 1.0f, 1, 0x01, "1", "!"},
	{ 2.0f, 1, 1.0f, 1, 0x02, "2", "\""},
	{ 3.0f, 1, 1.0f, 1, 0x03, "3", "#"},
	{ 4.0f, 1, 1.0f, 1, 0x04, "4", "$"},
	{ 5.0f, 1, 1.0f, 1, 0x05, "5", "%"},
	{ 6.0f, 1, 1.0f, 1, 0x06, "6", "&"},
	{ 7.0f, 1, 1.0f, 1, 0x07, "7", "'"},
	{ 8.0f, 1, 1.0f, 1, 0x08, "8", "("},
	{ 9.0f, 1, 1.0f, 1, 0x09, "9", ")"},
	{10.0f, 1, 1.0f, 1, 0x0a, "0", NULL},
	{11.0f, 1, 1.0f, 1, 0x0b, "-", "="},
	{12.0f, 1, 1.0f, 1, 0x0c, "^", "`"},
	{13.0f, 1, 1.0f, 1, 0x0d, "¥", "|"},
	{14.0f, 1, 1.0f, 1, 0x0e, "BS", NULL},

	{ 0.0f, 2, 1.5f, 1, 0x0f, "TAB", NULL},
	{ 1.5f, 2, 1.0f, 1, 0x10, "Q", NULL},
	{ 2.5f, 2, 1.0f, 1, 0x11, "W", NULL},
	{ 3.5f, 2, 1.0f, 1, 0x12, "E", NULL},
	{ 4.5f, 2, 1.0f, 1, 0x13, "R", NULL},
	{ 5.5f, 2, 1.0f, 1, 0x14, "T", NULL},
	{ 6.5f, 2, 1.0f, 1, 0x15, "Y", NULL},
	{ 7.5f, 2, 1.0f, 1, 0x16, "U", NULL},
	{ 8.5f, 2, 1.0f, 1, 0x17, "I", NULL},
	{ 9.5f, 2, 1.0f, 1, 0x18, "O", NULL},
	{10.5f, 2, 1.0f, 1, 0x19, "P", NULL},
	{11.5f, 2, 1.0f, 1, 0x1a, "@", "~"},
	{12.5f, 2, 1.0f, 1, 0x1b, "[", "{"},
	{13.5f, 2, 1.5f, 2, 0x1c, "↵", NULL},

	{ 0.0f, 3, 1.5f, 1, KC_CTRL, "CTRL", NULL},
	{ 1.5f, 3, 1.0f, 1, 0x1d, "A", NULL},
	{ 2.5f, 3, 1.0f, 1, 0x1e, "S", NULL},
	{ 3.5f, 3, 1.0f, 1, 0x1f, "D", NULL},
	{ 4.5f, 3, 1.0f, 1, 0x20, "F", NULL},
	{ 5.5f, 3, 1.0f, 1, 0x21, "G", NULL},
	{ 6.5f, 3, 1.0f, 1, 0x22, "H", NULL},
	{ 7.5f, 3, 1.0f, 1, 0x23, "J", NULL},
	{ 8.5f, 3, 1.0f, 1, 0x24, "K", NULL},
	{ 9.5f, 3, 1.0f, 1, 0x25, "L", NULL},
	{10.5f, 3, 1.0f, 1, 0x26, ";", "+"},
	{11.5f, 3, 1.0f, 1, 0x27, ":", "*"},
	{12.5f, 3, 1.0f, 1, 0x28, "]", "}"},

	{ 0.0f, 4, 2.0f, 1, KC_SHIFT, "SHIFT", NULL},
	{ 2.0f, 4, 1.0f, 1, 0x29, "Z", NULL},
	{ 3.0f, 4, 1.0f, 1, 0x2a, "X", NULL},
	{ 4.0f, 4, 1.0f, 1, 0x2b, "C", NULL},
	{ 5.0f, 4, 1.0f, 1, 0x2c, "V", NULL},
	{ 6.0f, 4, 1.0f, 1, 0x2d, "B", NULL},
	{ 7.0f, 4, 1.0f, 1, 0x2e, "N", NULL},
	{ 8.0f, 4, 1.0f, 1, 0x2f, "M", NULL},
	{ 9.0f, 4, 1.0f, 1, 0x30, ",", "<"},
	{10.0f, 4, 1.0f, 1, 0x31, ".", ">"},
	{11.0f, 4, 1.0f, 1, 0x32, "/", "?"},
	{12.0f, 4, 1.0f, 1, 0x33, "_", NULL},
	{13.0f, 4, 2.0f, 1, KC_SHIFT, "SHIFT", NULL},

	{ 0.0f, 5, 1.5f, 1, KC_CAPS, "CAPS", NULL},
	{ 1.5f, 5, 1.25f, 1, KC_KANA, "カナ", NULL},
	{ 2.75f, 5, 1.25f, 1, KC_GRPH, "GRPH", NULL},
	{ 4.0f, 5, 1.5f, 1, 0x51, "NFER", NULL},
	{ 5.5f, 5, 6.0f, 1, 0x34, "", NULL},
	{11.5f, 5, 1.5f, 1, 0x35, "XFER", NULL},

	/* HOME〜DEL は、下の ← ↓ → と同じ 3 列に 2 段で並べる（Windows のキーボードの Insert・Home・PageUp と同じ形） */
	{15.25f, 1, 1.0f, 1, 0x38, "INS", NULL},
	{16.25f, 1, 1.0f, 1, 0x3e, "HOME", NULL},
	{17.25f, 1, 1.0f, 1, 0x36, "R.UP", NULL},
	{15.25f, 2, 1.0f, 1, 0x39, "DEL", NULL},
	{16.25f, 2, 1.0f, 1, 0x3f, "HELP", NULL},
	{17.25f, 2, 1.0f, 1, 0x37, "R.DN", NULL},
	{16.25f, 4, 1.0f, 1, 0x3a, "↑", NULL},
	{15.25f, 5, 1.0f, 1, 0x3b, "←", NULL},
	{16.25f, 5, 1.0f, 1, 0x3d, "↓", NULL},
	{17.25f, 5, 1.0f, 1, 0x3c, "→", NULL},
};
#define	KEY_COUNT	((int)(sizeof(s_keys) / sizeof(s_keys[0])))

static BOOL			s_shown = FALSE;
static int			s_fingerkey[MAX_FINGER] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1};	/* 指ごとに押しているキー（-1 ならなし） */
static SDL_FingerID	s_fingerid[MAX_FINGER];
static BOOL			s_on[0x80];					/* オンになっている SHIFT・CTRL・GRPH・CAPS・カナ */
static SDL_Texture	*s_tex[2] = {NULL, NULL};	/* ふつうのとき、押したとき */
static SDL_Renderer	*s_texrenderer = NULL;
static int			s_texw = 0;
static int			s_texh = 0;
static float		s_lift = 0;					/* 画面の下の端から持ち上げる高さ（論理座標） */
static float		s_pt = 1;					/* 論理座標 1 あたりの画面のポイント */

static BOOL ismodifier(UINT8 code) {

	return((code == KC_SHIFT) || (code == KC_CTRL) || (code == KC_GRPH));
}

static BOOL islock(UINT8 code) {

	return((code == KC_CAPS) || (code == KC_KANA));
}

/* キーボードの位置と大きさ（論理座標。PC-98 の画面の下のほうに重ねる。縦長のときは PC-98 の画面の下に置く） */
static void kbdrect(int lw, int lh, float *x, float *y, float *w, float *h) {

	float		top, bottom;
	float		k;

	*w = (float)lw;
	*h = (*w * KBD_UNITH) / KBD_UNITW;
	*x = 0;
	*y = (float)lh - *h - s_lift;
	if (vpad_getarea(&top, &bottom)) {
		/* 縦長のときは、空いている高さを使ってキーを縦に伸ばし（横幅はもう広げられないので）、
		 * PC-98 の画面と下のボタンの並びの間の真ん中に置く */
		k = min(KBD_VMAX, KEY_POINTS / ((*w * ROW_H / KBD_UNITW) * s_pt));	/* 小さい画面ほど伸ばす */
		k = min(k, ((bottom - top) * 0.9f) / *h);							/* 空いている高さに入るまで */
		*h *= max(1.0f, k);
		*y = max(top, top + ((bottom - top - *h) / 2));
	}
}

/* iPhone の下の端（ホームバーと丸い角）に下の段がかからないように、持ち上げる高さ（論理座標）
 * 安全領域の下の余白のうち、PC-98 の画面の下の黒い余白で足りない分だけ持ち上げる */
static float getlift(SDL_Renderer *renderer, int lw, int lh) {

	SDL_Window		*win;
	SDL_SysWMinfo	info;
	UIWindow		*uiwin;
	int				ww, wh;
	float			scale;
	float			gap;
	float			inset;

	win = SDL_RenderGetWindow(renderer);
	if (win == NULL) {
		return(0);
	}
	SDL_VERSION(&info.version);
	if (!SDL_GetWindowWMInfo(win, &info)) {
		return(0);
	}
	uiwin = info.info.uikit.window;
	inset = uiwin.safeAreaInsets.bottom;
	SDL_GetWindowSize(win, &ww, &wh);					/* ポイント */
	if ((inset <= 0) || (ww <= 0) || (wh <= 0)) {
		return(0);
	}
	scale = min((float)ww / lw, (float)wh / lh);		/* 論理座標 1 あたりのポイント */
	gap = ((float)wh - (lh * scale)) / 2;
	return(max(0.0f, inset - gap) / scale);
}

/* 論理座標 1 あたりの画面のポイント */
static float getpoints(SDL_Renderer *renderer, int lw, int lh) {

	SDL_Window		*win;
	int				ww, wh;

	win = SDL_RenderGetWindow(renderer);
	if (win == NULL) {
		return(1);
	}
	SDL_GetWindowSize(win, &ww, &wh);
	if ((ww <= 0) || (wh <= 0)) {
		return(1);
	}
	return(min((float)ww / lw, (float)wh / lh));
}

/* キーの位置（キー 1 個分を 1 とする単位） */
static void keyunitrect(const VKEY *k, float *x, float *y, float *w, float *h) {

	*x = k->x;
	*y = (k->row == 0) ? 0 : (ROW0_H + ((k->row - 1) * ROW_H));
	*w = k->w;
	*h = (k->row == 0) ? ROW0_H : (ROW_H * k->rows);
}

/* キーボードの絵をテクスチャにする（pressed なら押したときの色） */
static SDL_Texture *maketexture(SDL_Renderer *renderer, int w, int h, BOOL pressed) {

	CGColorSpaceRef	rgb;
	CGContextRef	ctx;
	SDL_Texture		*tex;
	float			u, v;
	int				i;
	float			x, y, kw, kh;
	CGRect			r;
	UIBezierPath	*path;
	NSString		*str;
	UIFont			*font;
	NSDictionary	*attr;
	CGSize			size;
	NSMutableParagraphStyle	*para;
	NSShadow		*shadow;

	rgb = CGColorSpaceCreateDeviceRGB();
	ctx = CGBitmapContextCreate(NULL, w, h, 8, w * 4, rgb,
							kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big);
	CGColorSpaceRelease(rgb);
	if (ctx == NULL) {
		return(NULL);
	}
	CGContextTranslateCTM(ctx, 0, h);		/* UIKit と同じく、左上を原点にする */
	CGContextScaleCTM(ctx, 1, -1);
	UIGraphicsPushContext(ctx);

	u = (float)w / KBD_UNITW;		/* 横のキー 1 個分 */
	v = (float)h / KBD_UNITH;		/* 縦のキー 1 個分（縦に伸ばしたときは u より大きい） */
	para = [[NSMutableParagraphStyle alloc] init];
	para.alignment = NSTextAlignmentCenter;
	/* 白っぽい画面の上でも読めるように、白い文字のまわりに黒いかげを付ける */
	shadow = [[NSShadow alloc] init];
	shadow.shadowColor = [UIColor colorWithWhite:0.0f alpha:pressed ? 0.0f : 0.9f];
	shadow.shadowOffset = CGSizeZero;
	shadow.shadowBlurRadius = u * 0.06f;
	for (i=0; i<KEY_COUNT; i++) {
		keyunitrect(&s_keys[i], &x, &y, &kw, &kh);
		r = CGRectMake((x + (KEY_GAP / 2)) * u, (y * v) + ((KEY_GAP / 2) * u),
						(kw - KEY_GAP) * u, (kh * v) - (KEY_GAP * u));
		path = [UIBezierPath bezierPathWithRoundedRect:r cornerRadius:u * 0.15f];
		[[UIColor colorWithWhite:(pressed ? 1.0f : 0.1f) alpha:(pressed ? 0.6f : 0.55f)] setFill];
		[path fill];
		[[UIColor colorWithWhite:1.0f alpha:0.5f] setStroke];
		path.lineWidth = MAX(1.0f, u * 0.03f);
		[path stroke];

		str = [NSString stringWithUTF8String:s_keys[i].label];
		font = [UIFont systemFontOfSize:((str.length <= 1) ? (u * 0.42f) : (u * 0.26f))
								weight:UIFontWeightSemibold];
		attr = @{NSFontAttributeName: font,
				NSForegroundColorAttributeName: [UIColor colorWithWhite:(pressed ? 0.0f : 1.0f) alpha:0.85f],
				NSParagraphStyleAttributeName: para,
				NSShadowAttributeName: shadow};
		size = [str sizeWithAttributes:attr];
		[str drawInRect:CGRectMake(r.origin.x, r.origin.y + ((r.size.height - size.height) / 2),
									r.size.width, size.height) withAttributes:attr];
		if (s_keys[i].sub) {
			str = [NSString stringWithUTF8String:s_keys[i].sub];
			font = [UIFont systemFontOfSize:(u * 0.22f) weight:UIFontWeightRegular];
			attr = @{NSFontAttributeName: font,
					NSForegroundColorAttributeName: [UIColor colorWithWhite:(pressed ? 0.0f : 1.0f) alpha:0.6f],
					NSShadowAttributeName: shadow};
			[str drawAtPoint:CGPointMake(r.origin.x + (u * 0.1f), r.origin.y + (u * 0.03f)) withAttributes:attr];
		}
	}

	UIGraphicsPopContext();
	tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h);
	if (tex != NULL) {
		SDL_UpdateTexture(tex, NULL, CGBitmapContextGetData(ctx), w * 4);
		/* UIKit の絵は、アルファを掛けた色になっている */
		SDL_SetTextureBlendMode(tex, SDL_ComposeCustomBlendMode(
					SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
					SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD));
	}
	CGContextRelease(ctx);
	return(tex);
}

/* キーボードの絵を、いまの画面の解像度で用意する */
static BOOL preparetexture(SDL_Renderer *renderer, float kw, float kh) {

	int		outw, outh;
	int		lw, lh;
	float	pps;
	int		w, h;
	int		i;

	if (SDL_GetRendererOutputSize(renderer, &outw, &outh) != 0) {
		return(FALSE);
	}
	SDL_RenderGetLogicalSize(renderer, &lw, &lh);
	if ((lw <= 0) || (lh <= 0)) {
		return(FALSE);
	}
	pps = min((float)outw / lw, (float)outh / lh);		/* 論理座標 1 あたりの実ピクセル */
	w = (int)(kw * pps + 0.5f);
	h = (int)(kh * pps + 0.5f);
	if ((s_tex[0] != NULL) && (s_texrenderer == renderer) && (s_texw == w) && (s_texh == h)) {
		return(TRUE);
	}
	for (i=0; i<2; i++) {
		if (s_tex[i] != NULL) {
			SDL_DestroyTexture(s_tex[i]);
		}
		@autoreleasepool {
			s_tex[i] = maketexture(renderer, w, h, (i != 0));
		}
	}
	s_texrenderer = renderer;
	s_texw = w;
	s_texh = h;
	return((s_tex[0] != NULL) && (s_tex[1] != NULL));
}

static void sendkey(UINT8 code, BOOL down) {

	if (down) {
		keystat_down(&code, 1, NKEYREF_SOFTKBD);
	}
	else {
		keystat_up(&code, 1, NKEYREF_SOFTKBD);
	}
}

/* SHIFT などをオン・オフする（0x80 をつけると、押すたびにオンとオフが切りかわる） */
static void togglekey(UINT8 code) {

	UINT8	data;

	data = code | 0x80;
	keystat_down(&data, 1, NKEYREF_SOFTKBD);
	s_on[code] = !s_on[code];
}

/* SHIFT・CTRL・GRPH をオフに戻す */
static void releasemodifiers(void) {

	if (s_on[KC_SHIFT]) {
		togglekey(KC_SHIFT);
	}
	if (s_on[KC_CTRL]) {
		togglekey(KC_CTRL);
	}
	if (s_on[KC_GRPH]) {
		togglekey(KC_GRPH);
	}
}

static BOOL iskeydown(int key) {

	int		i;

	for (i=0; i<MAX_FINGER; i++) {
		if (s_fingerkey[i] == key) {
			return(TRUE);
		}
	}
	return(FALSE);
}

BOOL vkbd_isshown(void) {

	return(s_shown);
}

void vkbd_show(BOOL show) {

	if (!show) {
		vkbd_releaseall();
	}
	s_shown = show;
}

/* 押しているキーを離し、SHIFT・CTRL・GRPH をオフに戻す（CAPS・カナはそのまま） */
void vkbd_releaseall(void) {

	int		i;

	for (i=0; i<MAX_FINGER; i++) {
		if (s_fingerkey[i] >= 0) {
			if (!ismodifier(s_keys[s_fingerkey[i]].code) && !islock(s_keys[s_fingerkey[i]].code)) {
				sendkey(s_keys[s_fingerkey[i]].code, FALSE);
			}
			s_fingerkey[i] = -1;
		}
	}
	releasemodifiers();
}

/* タッチを受けとる（x, y は論理座標）。キーボードの上なら TRUE */
BOOL vkbd_touch(Uint32 type, SDL_FingerID finger, float x, float y, int lw, int lh) {

	float	kx, ky, kw, kh;
	float	ux, uy, rx, ry, rw, rh;
	float	u;
	int		i;
	int		slot;
	int		key;
	UINT8	code;

	if (type == SDL_FINGERUP) {
		for (slot=0; slot<MAX_FINGER; slot++) {
			if ((s_fingerkey[slot] >= 0) && (s_fingerid[slot] == finger)) {
				break;
			}
		}
		if (slot >= MAX_FINGER) {
			return(FALSE);
		}
		key = s_fingerkey[slot];
		s_fingerkey[slot] = -1;
		code = s_keys[key].code;
		if ((!ismodifier(code)) && (!islock(code))) {
			if (!iskeydown(key)) {
				sendkey(code, FALSE);
			}
			releasemodifiers();
		}
		return(TRUE);
	}
	if (type != SDL_FINGERDOWN) {
		/* 押しているキーの上での指の動きは、ほかに渡さない */
		for (slot=0; slot<MAX_FINGER; slot++) {
			if ((s_fingerkey[slot] >= 0) && (s_fingerid[slot] == finger)) {
				return(TRUE);
			}
		}
		return(FALSE);
	}
	if (!s_shown) {
		return(FALSE);
	}
	kbdrect(lw, lh, &kx, &ky, &kw, &kh);
	if ((x < kx) || (x >= kx + kw) || (y < ky) || (y >= ky + kh)) {
		return(FALSE);
	}
	u = kw / KBD_UNITW;
	ux = (x - kx) / u;
	uy = (y - ky) / (kh / KBD_UNITH);
	key = -1;
	for (i=0; i<KEY_COUNT; i++) {
		keyunitrect(&s_keys[i], &rx, &ry, &rw, &rh);
		if ((ux >= rx) && (ux < rx + rw) && (uy >= ry) && (uy < ry + rh)) {
			key = i;
			break;
		}
	}
	if (key < 0) {
		return(FALSE);			/* キーのないところは、ふつうのタッチとして扱う */
	}
	for (slot=0; slot<MAX_FINGER; slot++) {
		if (s_fingerkey[slot] < 0) {
			break;
		}
	}
	if (slot >= MAX_FINGER) {
		return(TRUE);
	}
	s_fingerkey[slot] = key;
	s_fingerid[slot] = finger;
	code = s_keys[key].code;
	if ((ismodifier(code)) || (islock(code))) {
		togglekey(code);
	}
	else {
		sendkey(code, TRUE);
	}
	return(TRUE);
}

void vkbd_draw(SDL_Renderer *renderer, int lw, int lh) {

	float		kx, ky, kw, kh;
	float		u, v;
	float		x, y, w, h;
	float		sx, sy;
	int			i;
	BOOL		lit;
	SDL_Rect	src;
	SDL_FRect	dst;

	if ((!s_shown) || (lw <= 0) || (lh <= 0)) {
		return;
	}
	s_lift = getlift(renderer, lw, lh);
	s_pt = getpoints(renderer, lw, lh);
	kbdrect(lw, lh, &kx, &ky, &kw, &kh);
	if (!preparetexture(renderer, kw, kh)) {
		return;
	}
	dst.x = kx;
	dst.y = ky;
	dst.w = kw;
	dst.h = kh;
	SDL_RenderCopyF(renderer, s_tex[0], NULL, &dst);

	/* 押しているキーと、オンになっているキーだけ、押したときの絵を重ねる */
	u = kw / KBD_UNITW;
	v = kh / KBD_UNITH;
	sx = (float)s_texw / kw;
	sy = (float)s_texh / kh;
	for (i=0; i<KEY_COUNT; i++) {
		lit = iskeydown(i) || s_on[s_keys[i].code];
		if (!lit) {
			continue;
		}
		keyunitrect(&s_keys[i], &x, &y, &w, &h);
		src.x = (int)(x * u * sx);
		src.y = (int)(y * v * sy);
		src.w = (int)((x + w) * u * sx) - src.x;
		src.h = (int)((y + h) * v * sy) - src.y;
		dst.x = kx + (src.x / sx);
		dst.y = ky + (src.y / sy);
		dst.w = src.w / sx;
		dst.h = src.h / sy;
		SDL_RenderCopyF(renderer, s_tex[1], &src, &dst);
	}
}

