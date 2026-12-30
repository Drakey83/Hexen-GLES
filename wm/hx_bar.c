/* The status bar as one picture: its pieces are put together here and made into textures only when one of them changes.
   Drawing them one over the other in every picture took the 2700G 5 to 9 ms. */
#include "h2stdinc.h"
#include <GL/gl.h>
#include "h2def.h"
#include "ogl_def.h"
#include "hx_tex.h"
void OGL_DrawPatchLitAlpha(int x,int y,float light,float alpha,int lump);
#define TOP 134
#define H (200-TOP)
#define PART 126	/* three textures of 128 x 128, a point more on each side */
#define MAXC 220
typedef struct{int x,y,lump;float light,alpha;}item;
extern int hx_off;	/* speed test: 512, the pieces one by one as before */
static item now[64],old[64];static int nnow,nold=-1,on;
static byte rgb[H*320*3],mask[H*320],was[H*320*3],wasm[H*320];
static struct{unsigned tex;int n,solid;short q[MAXC*4];}part[3];
void HX_BarBegin(void){on=!(hx_off&512);nnow=0;}
void HX_BarForget(void){int i;for(i=0;i<3;i++){if(part[i].tex)glDeleteTextures(1,&part[i].tex);part[i].tex=0;}nold=-1;}
static void single(void){int i;on=0;for(i=0;i<nnow;i++)OGL_DrawPatchLitAlpha(now[i].x,now[i].y,now[i].light,now[i].alpha,now[i].lump);nnow=0;}
int HX_BarAdd(int x,int y,float light,float alpha,int lump){item*p;if(!on||lump<0)return 0;if(nnow==64){single();return 0;}
	p=&now[nnow++];memset(p,0,sizeof*p);p->x=x;p->y=y;p->light=light;p->alpha=alpha;p->lump=lump;return 1;}
/* which columns a piece covers */
static void span(const item*p,int*lo,int*hi){patch_t*a=(patch_t*)W_CacheLumpNum(p->lump,PU_CACHE);int x=p->x-SHORT(a->leftoffset),e=x+SHORT(a->width);if(x<*lo)*lo=x;if(e>*hi)*hi=e;}
static void put(const item*p,int lo,int hi){patch_t*a=(patch_t*)W_CacheLumpNum(p->lump,PU_CACHE);const byte*pal=(const byte*)W_CacheLumpName("PLAYPAL",PU_CACHE);
	int c,w=SHORT(a->width),x=p->x-SHORT(a->leftoffset),y=p->y-SHORT(a->topoffset)-TOP,al=(int)(p->alpha*256+.5f),li=(int)(p->light*256+.5f),i,k;
	a=(patch_t*)W_CacheLumpNum(p->lump,PU_CACHE);
	for(c=0;c<w;c++,x++){column_t*q;if(x<lo||x>=hi)continue;q=(column_t*)((byte*)a+LONG(a->columnofs[c]));
		for(;q->topdelta!=0xff;q=(column_t*)((byte*)q+q->length+4)){const byte*s=(byte*)q+3;for(i=0;i<q->length;i++){int Y=y+q->topdelta+i,o;byte*d;if(Y<0||Y>=H)continue;o=Y*320+x;d=rgb+o*3;
			for(k=0;k<3;k++){int v=pal[s[i]*3+k]*li>>8;d[k]=al>=256?v:d[k]+((v-d[k])*al>>8);}
			if(al>=256)mask[o]=1;}}}}
static int fresh(int i,int shape){int x0=i*PART,w=320-x0<PART?320-x0:PART,x,y,solid=0;unsigned short*b;
	b=(unsigned short*)calloc(128*128,2);if(!b)return 0;
	for(y=0;y<H+2;y++)for(x=0;x<w+2;x++){int X=x0+x-1,Y=y-1,o;const byte*c;X=X<0?0:X>319?319:X;Y=Y<0?0:Y>=H?H-1:Y;o=Y*320+X;if(!mask[o])continue;c=rgb+o*3;b[y*128+x]=(c[0]>>3)<<11|(c[1]>>3)<<6|(c[2]>>3)<<1|1;}
	if(shape)part[i].n=HX_MakeCells(mask,320,x0,w,H,1,320,part[i].q,&solid),part[i].solid=solid;
	if(part[i].tex)glDeleteTextures(1,&part[i].tex);	/* the picture before is done by now: the chip was waited for at the first wall */
	glGenTextures(1,&part[i].tex);OGL_BindTexture(part[i].tex);hx_Tex5551(0,128,128,b);free(b);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
	return part[i].n>=0;}
void HX_BarEnd(void){int i,y,lo=320,hi=0;if(!on)return;
	if(nnow!=nold||memcmp(now,old,nnow*sizeof*now)){
		/* only the columns under the pieces that changed */
		if(nnow!=nold){lo=0;hi=320;}else for(i=0;i<nnow;i++)if(memcmp(&now[i],&old[i],sizeof*now)){span(&now[i],&lo,&hi);span(&old[i],&lo,&hi);}
		if(lo<0)lo=0;if(hi>320)hi=320;if(hi<lo)hi=lo;
		for(y=0;y<H;y++){memset(rgb+(y*320+lo)*3,0,(hi-lo)*3);memset(mask+y*320+lo,0,hi-lo);}for(i=0;i<nnow;i++)put(&now[i],lo,hi);
		for(i=0;i<3;i++){int x0=i?i*PART-1:0,w=(320-x0<PART+2?320-x0:PART+2),same=nold>=0&&part[i].tex,shape=!same;
			for(y=0;y<H&&!shape;y++)shape=memcmp(mask+y*320+x0,wasm+y*320+x0,w)!=0;
			for(y=0;y<H&&same;y++)same=!shape&&!memcmp(rgb+(y*320+x0)*3,was+(y*320+x0)*3,w*3);
			if(!same&&!fresh(i,shape)){HX_BarForget();single();return;}}
		for(y=0;y<H;y++){memcpy(was+(y*320+lo)*3,rgb+(y*320+lo)*3,(hi-lo)*3);memcpy(wasm+y*320+lo,mask+y*320+lo,hi-lo);}memcpy(old,now,sizeof old);nold=nnow;}
	on=0;glColor4f(1,1,1,1);
	for(i=0;i<3;i++)if(part[i].n>0){OGL_BindTexture(part[i].tex);hx_DrawCells(part[i].q,part[i].solid,part[i].n-part[i].solid,(i*PART)<<16,TOP<<16,65536,65536,512,512,512,512);}}
