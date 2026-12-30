#ifndef HX_TEX_H
#define HX_TEX_H
extern int hx_textures,hx_texfiles,hx_texkb;
unsigned hx_LoadTexture(const char*name8,int minfilter,int*masked);
unsigned hx_LoadFile(const char*under_OpenGLES,int minfilter,int*masked,int clamp);
void hx_Solid(int on);void hx_Holes(int on);	/* glfix.c */
extern int hx_off;void hx_Step(const char*);int hx_PatchReady(void);void HX_PatchesReady(void);void hx_PatchReset(void);void hx_DrawCells(const short*q,int solid,int edge,int x,int y,int sx,int sy,int u,int v,int du,int dv);
int HX_MakeCells(const unsigned char*m,int stride,int x0,int w,int h,int margin,int all,short*q,int*solid);
int hx_PadMiddle(void);	/* hx_fx.c */
void HX_BarBegin(void);void HX_BarEnd(void);void HX_BarForget(void);int HX_BarAdd(int x,int y,float light,float alpha,int lump);	/* hx_bar.c */
const short*HX_Cells(int lump,int w,int h,int margin,int*solid,int*edge);	/* ogl_tex.c */
void hx_PatchAdd(int x,int y,int w,int h,int u,int v);int hx_PatchPut(int x,int y,int w,int h,const unsigned char*rgba);
void hx_Tex5551(int level,int w,int h,const void*p);
/* songs: Music/hexen/NAME.wav, 11025 Hz mono 16-bit (snd_wm.c) */
int hx_SongOpen(const char*name);void hx_SongPlay(int loop);void hx_SongStop(void);void hx_SongPause(int on);void hx_SongVolume(int v);
#endif
