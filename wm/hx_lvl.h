#ifndef HX_LVL_H
#define HX_LVL_H
extern int hx_levels,hx_usedwalls,hx_usedflats,hx_ownwalls;
void HX_LoadLevel(void);void HX_FreeLevel(void);void HX_BeginFrame(void);void HX_DrawFrame(void);void HX_PrepareFrame(void);
int HX_Wall(seg_t*,sector_t*);int HX_Flats(sector_t*);
void hx_DrawTris(const void*,int,const unsigned short*,int);
/* hx_fx.c: his skies and sprite pages, glows, moving lights */
typedef struct{int x,y,h,r,d;byte c[3];float size,fade;const void*who;}hx_light;
extern hx_light hx_lights[];extern int hx_nlights,hx_nlit,hx_dynlight,hx_coronas,hx_monlight,hx_plrlight,hx_maxlights,hx_sprpages,hx_hisskies;
void HX_Precache(void);void HX_FindLights(void);void HX_Corona(const void*thing);int HX_Sky(void);void HX_FreePictures(void);unsigned hx_Pool(void);
int HX_Sprite(int lump,float*s0,float*t0,float*s1,float*t1);void HX_LightSprite(int x,int y,int h);
void hx_AddColor(int r,int g,int b);void hx_GetColor(int*rgb);void hx_LitBegin(unsigned tex);void hx_DrawLit(const void*,const unsigned short*,int);void hx_LitEnd(void);
/* hx_md2.c: 3D models */
extern int hx_md2,hx_md2lerp,hx_md2light,hx_md2dist;int HX_Model(vissprite_t*);void HX_PrepareModels(void);int HX_ModelReach(const mobj_t*);void hx_Place(int a,int x,int y,int z);int HX_ModelsOf(mobj_t*);void HX_FreeModels(void);
#endif
