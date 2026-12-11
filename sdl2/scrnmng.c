#include	"compiler.h"
// #include	<sys/time.h>
// #include	<signal.h>
// #include	<unistd.h>
#include	"scrnmng.h"
#include	"scrndraw.h"
#include	"vramhdl.h"
#include	"menubase.h"
#include	"np2.h"
#include	<math.h>
#if defined(__IPHONEOS__)
#include	"vpad.h"
#include	"winmng.h"
#endif

static SDL_Window *s_sdlWindow;
#if defined(__IPHONEOS__)
static SDL_Rect s_pict = {0, 0, 640, 400};		/* PC-98 の画面を描く場所（論理座標） */
#define	PICTDST		(&s_pict)
static void fitlogical(void);
#else
#define	PICTDST		NULL
#endif
static SDL_Renderer *s_renderer;
static SDL_Texture *s_texture;
static SDL_Surface *s_surface;
static SDL_Texture *s_scanline;		/* 走査線を重ねるための半透明の絵 */
static int s_scanlineh;				/* s_scanline を作ったときの表示の高さ（実ピクセル） */
static int s_scanlinepct;			/* s_scanline を作ったときの濃さ */
static SDL_Texture *s_prescale;		/* なめらか表示のために、整数倍まで拡大した絵 */
static int s_prew, s_preh;			/* s_prescale の大きさ */

typedef struct {
	BOOL		enable;
	int			width;
	int			height;
	int			bpp;
	SDL_Surface	*surface;
	VRAMHDL		vram;
} SCRNMNG;

typedef struct {
	int		width;
	int		height;
} SCRNSTAT;

static const char app_name[] = "Neko Project II";

static	SCRNMNG		scrnmng;
static	SCRNSTAT	scrnstat;
static	SCRNSURF	scrnsurf;

typedef struct {
	int		xalign;
	int		yalign;
	int		width;
	int		height;
	int		srcpos;
	int		dstpos;
} DRAWRECT;

static BRESULT calcdrawrect(SDL_Surface *surface,
								DRAWRECT *dr, VRAMHDL s, const RECT_T *rt) {

	int		pos;

	dr->xalign = surface->format->BytesPerPixel;
	dr->yalign = surface->pitch;
	dr->srcpos = 0;
	dr->dstpos = 0;
	dr->width = min(scrnmng.width, s->width);
	dr->height = min(scrnmng.height, s->height);
	if (rt) {
		pos = max(rt->left, 0);
		dr->srcpos += pos;
		dr->dstpos += pos * dr->xalign;
		dr->width = min(rt->right, dr->width) - pos;

		pos = max(rt->top, 0);
		dr->srcpos += pos * s->width;
		dr->dstpos += pos * dr->yalign;
		dr->height = min(rt->bottom, dr->height) - pos;
	}
	if ((dr->width <= 0) || (dr->height <= 0)) {
		return(FAILURE);
	}
	return(SUCCESS);
}


static int winscale(void) {

	return((np2oscfg.WINSCALE >= 2) ? 2 : 1);
}

void scrnmng_initialize(void) {

	scrnstat.width = 640;
	scrnstat.height = 400;
}

BOOL scrnmng_isfullscreen(void) {

	return((s_sdlWindow != NULL) &&
			(SDL_GetWindowFlags(s_sdlWindow) & SDL_WINDOW_FULLSCREEN) ? TRUE : FALSE);
}

void scrnmng_setfullscreen(BOOL fullscreen) {

	if (s_sdlWindow != NULL) {
		SDL_SetWindowFullscreen(s_sdlWindow, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
	}
}

BRESULT scrnmng_create(int width, int height) {

	SDL_Surface		*surface;
	SDL_PixelFormat	*fmt;
	BOOL			r;

	if (SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_TIMER) < 0) {
		fprintf(stderr, "Error: SDL_Init: %s\n", SDL_GetError());
		return(FAILURE);
	}
#if defined(__IPHONEOS__)
	winmng_setportrait(np2oscfg.PORTRAIT);		/* iPhone の向き（作る前に決めておく） */
#endif
	s_sdlWindow = SDL_CreateWindow(app_name, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
									width * winscale(), height * winscale(), SDL_WINDOW_ALLOW_HIGHDPI);
	s_renderer = SDL_CreateRenderer(s_sdlWindow, -1, 0);
	SDL_RenderSetLogicalSize(s_renderer, width, height);
	scrnmng.width = width;
	scrnmng.height = height;
	s_texture = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STATIC, width, height);
	s_surface = SDL_CreateRGBSurface(SDL_SWSURFACE, width, height, 16, 0xf800, 0x07e0, 0x001f, 0);

	surface = s_surface;
	r = FALSE;
	fmt = surface->format;
#if defined(SUPPORT_8BPP)
	if (fmt->BitsPerPixel == 8) {
		r = TRUE;
	}
#endif
#if defined(SUPPORT_16BPP)
	if ((fmt->BitsPerPixel == 16) && (fmt->Rmask == 0xf800) &&
		(fmt->Gmask == 0x07e0) && (fmt->Bmask == 0x001f)) {
		r = TRUE;
	}
#endif
#if defined(SUPPORT_24BPP)
	if (fmt->BitsPerPixel == 24) {
		r = TRUE;
	}
#endif
#if defined(SUPPORT_32BPP)
	if (fmt->BitsPerPixel == 32) {
		r = TRUE;
	}
#endif
#if defined(SCREEN_BPP)
	if (fmt->BitsPerPixel != SCREEN_BPP) {
		r = FALSE;
	}
#endif
	if (r) {
		scrnmng.enable = TRUE;
		scrnmng.width = width;
		scrnmng.height = height;
		scrnmng.bpp = fmt->BitsPerPixel;
		return(SUCCESS);
	}
	else {
		fprintf(stderr, "Error: Bad screen mode");
		return(FAILURE);
	}
}

void scrnmng_destroy(void) {

	scrnmng.enable = FALSE;
}

RGB16 scrnmng_makepal16(RGB32 pal32) {

	RGB16	ret;

	ret = (pal32.p.r & 0xf8) << 8;
#if defined(SIZE_QVGA)
	ret += (pal32.p.g & 0xfc) << (3 + 16);
#else
	ret += (pal32.p.g & 0xfc) << 3;
#endif
	ret += pal32.p.b >> 3;
	return(ret);
}

void scrnmng_setwidth(int posx, int width) {

	scrnstat.width = width;
}

void scrnmng_setheight(int posy, int height) {

	scrnstat.height = height;
}

const SCRNSURF *scrnmng_surflock(void) {

	SDL_Surface	*surface;

	if (scrnmng.vram == NULL) {
		surface = s_surface;
		if (surface == NULL) {
			return(NULL);
		}
		SDL_LockSurface(surface);
		scrnmng.surface = surface;
		scrnsurf.ptr = (UINT8 *)surface->pixels;
		scrnsurf.xalign = surface->format->BytesPerPixel;
		scrnsurf.yalign = surface->pitch;
		scrnsurf.bpp = surface->format->BitsPerPixel;
	}
	else {
		scrnsurf.ptr = scrnmng.vram->ptr;
		scrnsurf.xalign = scrnmng.vram->xalign;
		scrnsurf.yalign = scrnmng.vram->yalign;
		scrnsurf.bpp = scrnmng.vram->bpp;
	}
	scrnsurf.width = min(scrnstat.width, 640);
	scrnsurf.height = min(scrnstat.height, 400);
	scrnsurf.extend = 0;
	return(&scrnsurf);
}

static void draw_onmenu(void) {

	RECT_T		rt;
	SDL_Surface	*surface;
	DRAWRECT	dr;
const UINT8		*p;
	UINT8		*q;
const UINT8		*a;
	int			salign;
	int			dalign;
	int			x;

	rt.left = 0;
	rt.top = 0;
	rt.right = min(scrnstat.width, 640);
	rt.bottom = min(scrnstat.height, 400);
#if defined(SIZE_QVGA)
	rt.right >>= 1;
	rt.bottom >>= 1;
#endif

	surface = s_surface;
	if (surface == NULL) {
		return;
	}
	SDL_LockSurface(surface);
	if (calcdrawrect(surface, &dr, menuvram, &rt) == SUCCESS) {
		switch(scrnmng.bpp) {
#if defined(SUPPORT_16BPP)
			case 16:
				p = scrnmng.vram->ptr + (dr.srcpos * 2);
				q = (UINT8 *)surface->pixels + dr.dstpos;
				a = menuvram->alpha + dr.srcpos;
				salign = menuvram->width;
				dalign = dr.yalign - (dr.width * dr.xalign);
				do {
					x = 0;
					do {
						if (a[x] == 0) {
							*(UINT16 *)q = *(UINT16 *)(p + (x * 2));
						}
						q += dr.xalign;
					} while(++x < dr.width);
					p += salign * 2;
					q += dalign;
					a += salign;
				} while(--dr.height);
				break;
#endif
#if defined(SUPPORT_24BPP)
			case 24:
				p = scrnmng.vram->ptr + (dr.srcpos * 3);
				q = (UINT8 *)surface->pixels + dr.dstpos;
				a = menuvram->alpha + dr.srcpos;
				salign = menuvram->width;
				dalign = dr.yalign - (dr.width * dr.xalign);
				do {
					x = 0;
					do {
						if (a[x] == 0) {
							q[0] = p[x*3+0];
							q[1] = p[x*3+1];
							q[2] = p[x*3+2];
						}
						q += dr.xalign;
					} while(++x < dr.width);
					p += salign * 3;
					q += dalign;
					a += salign;
				} while(--dr.height);
				break;
#endif
#if defined(SUPPORT_32BPP)
			case 32:
				p = scrnmng.vram->ptr + (dr.srcpos * 4);
				q = (UINT8 *)surface->pixels + dr.dstpos;
				a = menuvram->alpha + dr.srcpos;
				salign = menuvram->width;
				dalign = dr.yalign - (dr.width * dr.xalign);
				do {
					x = 0;
					do {
						if (a[x] == 0) {
							*(UINT32 *)q = *(UINT32 *)(p + (x * 4));
						}
						q += dr.xalign;
					} while(++x < dr.width);
					p += salign * 4;
					q += dalign;
					a += salign;
				} while(--dr.height);
				break;
#endif
		}
	}
	SDL_UnlockSurface(surface);

	SDL_UpdateTexture(s_texture, NULL, surface->pixels, surface->pitch);
#if defined(__IPHONEOS__)
	fitlogical();
#endif
	SDL_RenderClear(s_renderer);
	SDL_RenderCopy(s_renderer, s_texture, NULL, PICTDST);	/* メニューの表示中は、走査線と同じく Smooth もかけない（文字をくっきり見せる） */
	SDL_RenderPresent(s_renderer);
}

// ウインドウを設定の倍率（x1・x2）の大きさにする
void scrnmng_setwinscale(void) {

	int		ww, wh;

	if ((s_sdlWindow == NULL) || (scrnmng_isfullscreen())) {
		return;
	}
	SDL_GetWindowSize(s_sdlWindow, &ww, &wh);
	if ((ww == (scrnmng.width * winscale())) && (wh == (scrnmng.height * winscale()))) {
		return;
	}
	SDL_SetWindowSize(s_sdlWindow, scrnmng.width * winscale(), scrnmng.height * winscale());
	SDL_SetWindowPosition(s_sdlWindow, SDL_WINDOWPOS_CENTERED_DISPLAY(SDL_GetWindowDisplayIndex(s_sdlWindow)),
									SDL_WINDOWPOS_CENTERED_DISPLAY(SDL_GetWindowDisplayIndex(s_sdlWindow)));
}

#if defined(__IPHONEOS__)
// 論理画面の大きさと、PC-98 の画面を描く場所を、ウインドウの形に合わせる
// ・ふつうは 640x400 で、SDL が縦横比を保って真ん中に出す
// ・縦向きのように 16:10 より十分に縦長なら、論理画面を縦に伸ばして PC-98 の画面を上に寄せ、
//   下の空いたところに画面のボタンやキーボードを置けるようにする（上は時刻の帯などの安全領域をよける）
// ・iPad のウインドウ表示では、左上のウインドウのボタンに重ならないよう、PC-98 の画面をその分下げる
static void fitlogical(void) {

	int		ww, wh;
	int		lw, lh;
	int		cw, ch;
	int		h, top;
	float	ctrl;

	lw = scrnmng.width;
	lh = scrnmng.height;
	top = 0;
	SDL_GetWindowSize(s_sdlWindow, &ww, &wh);			/* ポイント */
	if ((ww > 0) && (wh > 0)) {
		ctrl = winmng_controlsinset(s_sdlWindow);		/* ウインドウのボタンの分 */
		if ((wh * lw) > (ww * lh)) {
			h = (lw * wh) / ww;
			top = (int)((((winmng_topinset(s_sdlWindow) + ctrl) * lw) / ww) + 0.99f);	/* 時刻の帯とウインドウのボタンの下 */
			if (h >= (lh + top + VPAD_BELOWMIN)) {
				lh = h;
				ctrl = 0;		/* もうよけている */
			}
			else {
				top = 0;		/* 少しだけ縦長なら、いままでどおり真ん中に出す */
			}
		}
		if ((ctrl > 0) && (wh > ctrl)) {
			/* 論理画面を上に伸ばして、PC-98 の画面の上の端がウインドウのボタンより下に来るようにする
			 * （幅で大きさが決まるときは ctrl * lw / ww、高さで決まるときは伸ばした分だけ縮むので ctrl * lh / (wh - ctrl)。
			 *   どちらで決まっても足りるよう、大きいほうにする） */
			top = (int)(max((ctrl * lw) / ww, (ctrl * lh) / (wh - ctrl)) + 0.99f);
			lh += top;
		}
	}
	SDL_RenderGetLogicalSize(s_renderer, &cw, &ch);
	if ((cw != lw) || (ch != lh)) {
		SDL_RenderSetLogicalSize(s_renderer, lw, lh);
	}
	s_pict.x = 0;
	s_pict.y = top;
	s_pict.w = scrnmng.width;
	s_pict.h = scrnmng.height;
}

// PC-98 の画面を描いている場所（論理座標）
void scrnmng_getpicture(SDL_Rect *rect) {

	*rect = s_pict;
}
#endif

// 縦横比を保って拡大したときの、画面の大きさ（実ピクセル）
static BRESULT getviewsize(int *vw, int *vh) {

	int		outw, outh;

	if (SDL_GetRendererOutputSize(s_renderer, &outw, &outh) != 0) {
		return(FAILURE);
	}
	if ((outw * scrnmng.height) < (outh * scrnmng.width)) {
		*vw = outw;
		*vh = (outw * scrnmng.height) / scrnmng.width;
	}
	else {
		*vw = (outh * scrnmng.width) / scrnmng.height;
		*vh = outh;
	}
	return(SUCCESS);
}

// 走査線を実際に描くか（オンでも、濃さが 0 か、2 倍より小さい表示なら描かない）
static BOOL isscanlinevisible(int vh) {

	return((np2oscfg.SCANLINE) && (np2oscfg.SCANPCT > 0) && (vh >= (scrnmng.height * 2)));
}

// PC-98 の画面を描く
// Smooth がオンのときはシャープ・バイリニア：整数倍まではドットのまま拡大して、端数だけなめらかにする
// 走査線を描くときは、縦は混ぜずに横だけなめらかにする（走査線がにじまないように）
static void drawpicture(void) {

	int		vw, vh;
	int		pw, ph;

#if defined(__IPHONEOS__)
	fitlogical();
#endif

	if ((!np2oscfg.SMOOTH) || (getviewsize(&vw, &vh) != SUCCESS)) {
		SDL_RenderCopy(s_renderer, s_texture, NULL, PICTDST);
		return;
	}
	pw = scrnmng.width * max(1, vw / scrnmng.width);
	if (isscanlinevisible(vh)) {
		ph = vh;
	}
	else {
		ph = scrnmng.height * max(1, vh / scrnmng.height);
	}
	if ((pw == vw) && (ph == vh)) {
		SDL_RenderCopy(s_renderer, s_texture, NULL, PICTDST);	/* ちょうど整数倍なら、ドットのままでよい */
		return;
	}
	if ((s_prescale == NULL) || (s_prew != pw) || (s_preh != ph)) {
		if (s_prescale) {
			SDL_DestroyTexture(s_prescale);
		}
		s_prescale = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_ARGB8888,
										SDL_TEXTUREACCESS_TARGET, pw, ph);
		if (s_prescale == NULL) {
			SDL_RenderCopy(s_renderer, s_texture, NULL, PICTDST);
			return;
		}
		SDL_SetTextureScaleMode(s_prescale, SDL_ScaleModeLinear);
		s_prew = pw;
		s_preh = ph;
	}
	SDL_SetRenderTarget(s_renderer, s_prescale);
	SDL_RenderCopy(s_renderer, s_texture, NULL, NULL);		/* ドットのまま整数倍に */
	SDL_SetRenderTarget(s_renderer, NULL);
	SDL_RenderCopy(s_renderer, s_prescale, NULL, PICTDST);		/* 端数だけなめらかに */
}

// 走査線の暗さの積分（1 ラインの中で、上 1/4 がいちばん明るく、下 3/4 がいちばん暗い波）
static float scanlinearea(float t) {

	return((t / 2.0f) - (sinf(2.0f * (float)M_PI * (t - 0.25f)) / (4.0f * (float)M_PI)));
}

// 走査線：表示されている実ピクセルの 1 行ずつに、その行がかかる部分の平均の暗さをつける
// （ふんわりした明暗にして、2.7 倍のような半端な倍率でも線の太さのばらつきを目立たなくする）
static void drawscanline(void) {

	int		vw, vh;
	int		y;
	float	t0, t1, a;
	UINT32	*pixels;
	int		pitch;
	int		pct;

	pct = min(np2oscfg.SCANPCT, 100);
	if ((getviewsize(&vw, &vh) != SUCCESS) || (!isscanlinevisible(vh))) {
		return;
	}
	if ((s_scanline == NULL) || (s_scanlineh != vh) || (s_scanlinepct != pct)) {
		if (s_scanline) {
			SDL_DestroyTexture(s_scanline);
		}
		s_scanline = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_ARGB8888,
										SDL_TEXTUREACCESS_STREAMING, 1, vh);
		if (s_scanline == NULL) {
			return;
		}
		SDL_SetTextureBlendMode(s_scanline, SDL_BLENDMODE_BLEND);
		SDL_SetTextureScaleMode(s_scanline, SDL_ScaleModeNearest);
		if (SDL_LockTexture(s_scanline, NULL, (void **)&pixels, &pitch) != 0) {
			return;
		}
		for (y = 0; y < vh; y++) {
			t0 = ((float)y * scrnmng.height) / vh;
			t1 = ((float)(y + 1) * scrnmng.height) / vh;
			a = (scanlinearea(t1) - scanlinearea(t0)) / (t1 - t0);
			*(UINT32 *)((UINT8 *)pixels + (y * pitch)) = ((UINT32)(a * pct * 255 / 100) & 0xff) << 24;
		}
		SDL_UnlockTexture(s_scanline);
		s_scanlineh = vh;
		s_scanlinepct = pct;
	}
	SDL_RenderCopy(s_renderer, s_scanline, NULL, PICTDST);
}

void scrnmng_surfunlock(const SCRNSURF *surf) {

	SDL_Surface	*surface;

	if (surf) {
		if (scrnmng.vram == NULL) {
			if (scrnmng.surface != NULL) {
				surface = scrnmng.surface;
				scrnmng.surface = NULL;
				SDL_UnlockSurface(surface);

				SDL_UpdateTexture(s_texture, NULL, surface->pixels, surface->pitch);
				SDL_RenderClear(s_renderer);
				drawpicture();
				if (np2oscfg.SCANLINE) {
					drawscanline();
				}
#if defined(__IPHONEOS__)
				vpad_draw(s_renderer);
#endif
				SDL_RenderPresent(s_renderer);
			}
		}
		else {
			if (menuvram) {
				draw_onmenu();
			}
		}
	}
}

#if defined(__IPHONEOS__)
// 画面のボタンの絵が変わったとき、PC-98 の画面は前のまま描き直す（止まっている画面でもスティックが動いて見えるように）
void scrnmng_redrawvpad(void) {

	if ((s_renderer == NULL) || (s_texture == NULL) || (scrnmng.vram != NULL)) {
		return;
	}
	SDL_RenderClear(s_renderer);
	drawpicture();
	if (np2oscfg.SCANLINE) {
		drawscanline();
	}
	vpad_draw(s_renderer);
	SDL_RenderPresent(s_renderer);
}
#endif


// ----

BRESULT scrnmng_entermenu(SCRNMENU *smenu) {

	if (smenu == NULL) {
		goto smem_err;
	}
	vram_destroy(scrnmng.vram);
	scrnmng.vram = vram_create(scrnmng.width, scrnmng.height, FALSE,
																scrnmng.bpp);
	if (scrnmng.vram == NULL) {
		goto smem_err;
	}
	scrndraw_redraw();
	smenu->width = scrnmng.width;
	smenu->height = scrnmng.height;
	smenu->bpp = (scrnmng.bpp == 32)?24:scrnmng.bpp;
	return(SUCCESS);

smem_err:
	return(FAILURE);
}

void scrnmng_leavemenu(void) {

	VRAM_RELEASE(scrnmng.vram);
	scrndraw_redraw();		/* メニューの表示中は走査線を描かないので、閉じたらすぐ描き直して走査線を戻す */
}

void scrnmng_menudraw(const RECT_T *rct) {

	SDL_Surface	*surface;
	DRAWRECT	dr;
const UINT8		*p;
const UINT8		*q;
	UINT8		*r;
	UINT8		*a;
	int			salign;
	int			dalign;
	int			x;

	if ((!scrnmng.enable) && (menuvram == NULL)) {
		return;
	}
	surface = s_surface;
	if (surface == NULL) {
		return;
	}
	SDL_LockSurface(surface);
	if (calcdrawrect(surface, &dr, menuvram, rct) == SUCCESS) {
		switch(scrnmng.bpp) {
#if defined(SUPPORT_16BPP)
			case 16:
				p = scrnmng.vram->ptr + (dr.srcpos * 2);
				q = menuvram->ptr + (dr.srcpos * 2);
				r = (UINT8 *)surface->pixels + dr.dstpos;
				a = menuvram->alpha + dr.srcpos;
				salign = menuvram->width;
				dalign = dr.yalign - (dr.width * dr.xalign);
				do {
					x = 0;
					do {
						if (a[x]) {
							if (a[x] & 2) {
								*(UINT16 *)r = *(UINT16 *)(q + (x * 2));
							}
							else {
								a[x] = 0;
								*(UINT16 *)r = *(UINT16 *)(p + (x * 2));
							}
						}
						r += dr.xalign;
					} while(++x < dr.width);
					p += salign * 2;
					q += salign * 2;
					r += dalign;
					a += salign;
				} while(--dr.height);
				break;
#endif
#if defined(SUPPORT_24BPP)
			case 24:
				p = scrnmng.vram->ptr + (dr.srcpos * 3);
				q = menuvram->ptr + (dr.srcpos * 3);
				r = (UINT8 *)surface->pixels + dr.dstpos;
				a = menuvram->alpha + dr.srcpos;
				salign = menuvram->width;
				dalign = dr.yalign - (dr.width * dr.xalign);
				do {
					x = 0;
					do {
						if (a[x]) {
							if (a[x] & 2) {
								r[RGB24_B] = q[x*3+0];
								r[RGB24_G] = q[x*3+1];
								r[RGB24_R] = q[x*3+2];
							}
							else {
								a[x] = 0;
								r[0] = p[x*3+0];
								r[1] = p[x*3+1];
								r[2] = p[x*3+2];
							}
						}
						r += dr.xalign;
					} while(++x < dr.width);
					p += salign * 3;
					q += salign * 3;
					r += dalign;
					a += salign;
				} while(--dr.height);
				break;
#endif
#if defined(SUPPORT_32BPP)
			case 32:
				p = scrnmng.vram->ptr + (dr.srcpos * 4);
				q = menuvram->ptr + (dr.srcpos * 3);
				r = (UINT8 *)surface->pixels + dr.dstpos;
				a = menuvram->alpha + dr.srcpos;
				salign = menuvram->width;
				dalign = dr.yalign - (dr.width * dr.xalign);
				do {
					x = 0;
					do {
						if (a[x]) {
							if (a[x] & 2) {
								((RGB32 *)r)->p.b = q[x*3+0];
								((RGB32 *)r)->p.g = q[x*3+1];
								((RGB32 *)r)->p.r = q[x*3+2];
							//	((RGB32 *)r)->p.e = 0;
							}
							else {
								a[x] = 0;
								*(UINT32 *)r = *(UINT32 *)(p + (x * 4));
							}
						}
						r += dr.xalign;
					} while(++x < dr.width);
					p += salign * 4;
					q += salign * 3;
					r += dalign;
					a += salign;
				} while(--dr.height);
				break;
#endif
		}
	}
	SDL_UnlockSurface(surface);

	SDL_UpdateTexture(s_texture, NULL, surface->pixels, surface->pitch);
#if defined(__IPHONEOS__)
	fitlogical();
#endif
	SDL_RenderClear(s_renderer);
	SDL_RenderCopy(s_renderer, s_texture, NULL, PICTDST);	/* メニューの表示中は、走査線と同じく Smooth もかけない（文字をくっきり見せる） */
	SDL_RenderPresent(s_renderer);
}

