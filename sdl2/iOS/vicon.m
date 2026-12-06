/*
 * iOS の画面のボタンに描く文字と SF Symbols
 * 実際の画面の解像度で UIKit に描かせてテクスチャにし、名前と大きさごとにとっておく
 * 位置と大きさは論理座標
 */

#import <UIKit/UIKit.h>
#include	"compiler.h"
#include	"vicon.h"

enum {
	CACHE_MAX	= 32
};

typedef struct {
	char		name[32];
	BOOL		symbol;
	int			px;				/* 高さ（実ピクセル） */
	int			w;
	int			h;
	SDL_Texture	*tex;
} VICON;

static VICON		s_cache[CACHE_MAX];
static int			s_count = 0;
static SDL_Renderer	*s_renderer = NULL;

/* 白い文字（symbol なら SF Symbols）を、高さ px の絵にする */
static SDL_Texture *maketexture(SDL_Renderer *renderer, const char *name, BOOL symbol, int px,
																int *w, int *h) {

	NSString		*str;
	UIImage			*img;
	UIFont			*font;
	NSDictionary	*attr;
	CGSize			size;
	CGColorSpaceRef	rgb;
	CGContextRef	ctx;
	SDL_Texture		*tex;

	str = [NSString stringWithUTF8String:name];
	img = nil;
	attr = nil;
	if (symbol) {
		img = [UIImage systemImageNamed:str withConfiguration:
				[UIImageSymbolConfiguration configurationWithPointSize:px weight:UIImageSymbolWeightSemibold]];
		if (img == nil) {
			return(NULL);
		}
		img = [img imageWithTintColor:[UIColor whiteColor] renderingMode:UIImageRenderingModeAlwaysOriginal];
		size = img.size;
	}
	else {
		font = [UIFont systemFontOfSize:px weight:UIFontWeightBold];
		attr = @{NSFontAttributeName: font, NSForegroundColorAttributeName: [UIColor whiteColor]};
		size = [str sizeWithAttributes:attr];
	}
	*w = (int)ceilf(size.width);
	*h = (int)ceilf(size.height);
	if ((*w <= 0) || (*h <= 0)) {
		return(NULL);
	}
	rgb = CGColorSpaceCreateDeviceRGB();
	ctx = CGBitmapContextCreate(NULL, *w, *h, 8, *w * 4, rgb,
							kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big);
	CGColorSpaceRelease(rgb);
	if (ctx == NULL) {
		return(NULL);
	}
	CGContextTranslateCTM(ctx, 0, *h);		/* UIKit と同じく、左上を原点にする */
	CGContextScaleCTM(ctx, 1, -1);
	UIGraphicsPushContext(ctx);
	if (img != nil) {
		[img drawInRect:CGRectMake(0, 0, size.width, size.height)];
	}
	else {
		[str drawAtPoint:CGPointZero withAttributes:attr];
	}
	UIGraphicsPopContext();
	tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, *w, *h);
	if (tex != NULL) {
		SDL_UpdateTexture(tex, NULL, CGBitmapContextGetData(ctx), *w * 4);
		/* UIKit の絵は、アルファを掛けた色になっている */
		SDL_SetTextureBlendMode(tex, SDL_ComposeCustomBlendMode(
					SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
					SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD));
	}
	CGContextRelease(ctx);
	return(tex);
}

static VICON *gettexture(SDL_Renderer *renderer, const char *name, BOOL symbol, int px) {

	int		i;
	VICON	*v;

	if (s_renderer != renderer) {
		for (i=0; i<s_count; i++) {
			if (s_cache[i].tex != NULL) {
				SDL_DestroyTexture(s_cache[i].tex);
			}
		}
		s_count = 0;
		s_renderer = renderer;
	}
	for (i=0; i<s_count; i++) {
		v = &s_cache[i];
		if ((v->symbol == symbol) && (v->px == px) && (!strcmp(v->name, name))) {
			return((v->tex != NULL) ? v : NULL);
		}
	}
	if (s_count >= CACHE_MAX) {			/* いっぱいなら一番古いものを捨てる */
		if (s_cache[0].tex != NULL) {
			SDL_DestroyTexture(s_cache[0].tex);
		}
		memmove(&s_cache[0], &s_cache[1], sizeof(s_cache[0]) * (CACHE_MAX - 1));
		s_count--;
	}
	v = &s_cache[s_count++];
	strlcpy(v->name, name, sizeof(v->name));
	v->symbol = symbol;
	v->px = px;
	@autoreleasepool {
		v->tex = maketexture(renderer, name, symbol, px, &v->w, &v->h);
	}
	return((v->tex != NULL) ? v : NULL);
}

/* (cx, cy) を中心に、高さ size くらいの文字か SF Symbols を描く */
void vicon_draw(SDL_Renderer *renderer, const char *name, BOOL symbol,
				float cx, float cy, float size, UINT8 alpha) {

	int			outw, outh;
	int			lw, lh;
	float		pps;
	VICON		*v;
	SDL_FRect	dst;

	if (SDL_GetRendererOutputSize(renderer, &outw, &outh) != 0) {
		return;
	}
	SDL_RenderGetLogicalSize(renderer, &lw, &lh);
	if ((lw <= 0) || (lh <= 0)) {
		return;
	}
	pps = min((float)outw / lw, (float)outh / lh);		/* 論理座標 1 あたりの実ピクセル */
	v = gettexture(renderer, name, symbol, (int)(size * pps + 0.5f));
	if (v == NULL) {
		return;
	}
	dst.w = v->w / pps;
	dst.h = v->h / pps;
	dst.x = cx - (dst.w / 2);
	dst.y = cy - (dst.h / 2);
	SDL_SetTextureColorMod(v->tex, alpha, alpha, alpha);	/* アルファを掛けた色なので、色にも掛ける */
	SDL_SetTextureAlphaMod(v->tex, alpha);
	SDL_RenderCopyF(renderer, v->tex, NULL, &dst);
}
