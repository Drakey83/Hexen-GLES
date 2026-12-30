#ifndef HX_AGAIN_H
#define HX_AGAIN_H
int hx_KeepStart(void);int hx_KeepRestore(void);
void*hx_KeepAlloc(int n);	/* memory the game's own malloc does not know of */
void W_CloseAll(void);	/* w_wad.c */
/* the loading picture (hx_splash.c), drawn by the 3D chip */
void hx_LoadOpen(const char*dir,int dk);void hx_LoadDraw(int percent);void hx_LoadClose(void);
extern unsigned hx_loadtex;	/* its texture: outlives the change */
int hx_CleanGL(unsigned keep);void hx_TexThere(unsigned t);	/* glfix.c */
#endif
