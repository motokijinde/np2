
#ifdef __cplusplus
extern "C" {
#endif

BOOL vkbd_isshown(void);
void vkbd_show(BOOL show);
void vkbd_releaseall(void);
BOOL vkbd_touch(Uint32 type, SDL_FingerID finger, float x, float y, int lw, int lh);
void vkbd_draw(SDL_Renderer *renderer, int lw, int lh);

#ifdef __cplusplus
}
#endif

