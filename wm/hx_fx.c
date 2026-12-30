/* What makes it a GLES port, after HereticGLES: his sky boxes, his sprite pages, the glows (haze.pvr) and lights that move. */
#include "h2stdinc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <GL/gl.h>
#include "h2def.h"
#include "p_local.h"
#include "r_local.h"
#include "ogl_def.h"
#include "hx_tex.h"
#include "hx_lvl.h"
extern texture_t**textures;extern boolean DoubleSky;extern fixed_t Sky1ColumnOffset,Sky2ColumnOffset;extern float vx,vy,vz;extern boolean special200;extern int numtextures,numflats,skyflatnum;
int hx_frozen,hx_restart;
int hx_HaveDK(void){char s[300];FILE*f;snprintf(s,sizeof s,"%shexdd.wad",waddir?waddir:"");if(!(f=fopen(s,"rb")))return 0;fclose(f);return 1;}
/* what the pad's middle means now: fire, or OK in the menus, at a question (quit?) and while the items show (uses the item) */
int hx_PadMiddle(void){extern boolean MenuActive,askforquit,inventory;return MenuActive||askforquit||gamestate!=GS_LEVEL||inventory?KEY_ENTER:134;}
int hx_dynlight=2,hx_coronas=1,hx_monlight=1,hx_plrlight=1,hx_maxlights=10,hx_sprpages=1,hx_hisskies=1;	/* HereticGLES's settings and values */
/* ---- skies: Skies/NAME/sky1-6: four sides, above, below ---- */
typedef struct{char name[9];int st;unsigned t[6];}box;static box bx[3];static int nbx;
static box*getbox(const char*n8){char n[9],s[64];int i,k;box*b;memcpy(n,n8,8);n[8]=0;
	for(i=0;i<nbx;i++)if(!strcasecmp(bx[i].name,n))return bx[i].st?&bx[i]:NULL;
	if(nbx==3)return NULL;b=&bx[nbx++];memset(b,0,sizeof*b);strcpy(b->name,n);
	for(k=0;k<6;k++){snprintf(s,sizeof s,"hexen/skies/%s/sky%d",n,k+1);if(!(b->t[k]=hx_LoadFile(s,GL_LINEAR,NULL,1))){if(k)glDeleteTextures(k,b->t);return NULL;}}
	b->st=1;return b;}
static void side(float a,float r,int k){	/* k: 0-3 round the view clockwise, 4 above, 5 below */
	float q=a-(k<4?k:0)*(float)(PI/2),c=cos(q),s=sin(q),x0=r*(c-s),y0=r*(s+c),x1=r*(c+s),y1=r*(s-c);
	glBegin(GL_QUADS);
#define P(u,v,x,h,y) (glTexCoord2f(u,v),glVertex3f(vx+(x),vy+(h),vz+(y)))
	if(k<4){P(0,0,x0,r,y0);P(1,0,x1,r,y1);P(1,1,x1,-r,y1);P(0,1,x0,-r,y0);}
	else if(k==4){P(0,1,x0,r,y0);P(1,1,x1,r,y1);P(1,0,-x0,r,-y0);P(0,0,-x1,r,-y1);}
	else{P(0,0,x0,-r,y0);P(1,0,x1,-r,y1);P(1,1,-x0,-r,-y0);P(0,1,-x1,-r,-y1);}
	glEnd();}
int HX_Sky(void){int two=special200&&!DoubleSky,k,n,flash=0,see=63;box*b;float a;if(!hx_hisskies)return 0;
	b=getbox(textures[two?Sky2Texture:Sky1Texture]->name);
	if(!b&&!two&&(b=getbox(textures[P_GetMapSky1Texture(gamemap)]->name)))flash=1;	/* lightning: his pack has no bright sky, so his dark one is lit up */
	if(!b)return 0;
	a=(two?Sky2ColumnOffset:Sky1ColumnOffset)/65536.f*(float)(2*PI/1024);
	/* the view is 42 degrees wide to each side: looking about level, a side whose middle is over 105 degrees away can't show, nor the top and bottom */
	if(viewpitch<=5&&viewpitch>=-5)for(see=k=0;k<4;k++){angle_t d=(angle_t)(long long)((a-k*(float)(PI/2))*(float)(2147483648.0/PI))-viewangle;if(d<ANG90+ANG45/3||d>(angle_t)-(ANG90+ANG45/3))see|=1<<k;}
	glDepthMask(GL_FALSE);glPushAttrib(GL_ENABLE_BIT);glDisable(GL_CULL_FACE);glDisable(GL_FOG);glDisable(GL_DEPTH_TEST);glColor4f(1,1,1,1);
	hx_Solid(1);for(n=0;n<1+3*flash;n++){if(n==1){hx_Solid(0);glBlendFunc(GL_ONE,GL_ONE);}for(k=0;k<6;k++)if(see>>k&1){glBindTexture(GL_TEXTURE_2D,b->t[k]);side(a,64,k);}}
	glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glPopAttrib();glDepthMask(GL_TRUE);return 1;}
/* ---- sprites: his 12 pages, repacked to 512 square with what belongs together (tools/repack_sprites.py); sprites.idx says where each is ---- */
typedef struct{short pg,x,y,w,h;byte r,g,b,a,cx,cy;char name[8];}rec;static rec*idx;static int nidx,*at,tried;
#define PAGES 128
#define KEEP 40		/* 128 KB each in the 2700G's 16 MB */
static unsigned pt[PAGES];static int pu[PAGES],pbad[PAGES],clk;
static void getidx(void){char s[300];FILE*f;int h[2],i,j=0,k,ok=0;tried=1;snprintf(s,sizeof s,"%sOpenGLES/hexen/sprites.idx",waddir&&*waddir?waddir:"");
	if(!(f=fopen(s,"rb"))){printf("sprites: no pages, drawing them from the game file\n");return;}
	if(fread(h,4,2,f)==2&&h[0]>0&&h[0]<20000&&(idx=malloc(h[0]*sizeof(rec)))&&fread(idx,sizeof(rec),h[0],f)==(size_t)h[0])nidx=h[0];fclose(f);
	if(!nidx||!(at=malloc(numspritelumps*sizeof(int)))){free(idx);idx=NULL;nidx=0;return;}
	for(i=0;i<numspritelumps;i++){at[i]=-1;for(k=0;k<nidx;k++,j=j+1<nidx?j+1:0)if(!strncasecmp(idx[j].name,lumpinfo[firstspritelump+i].name,8)){
		if(idx[j].w==spritewidth[i]>>FRACBITS&&idx[j].pg>=0&&idx[j].pg<PAGES){at[i]=j;ok++;}j=j+1<nidx?j+1:0;break;}}
	printf("sprites: %d of %d from his pages\n",ok,numspritelumps);}
static rec*getrec(int l){if(!tried)getidx();return !at||at[l]<0?NULL:&idx[at[l]];}
int HX_Sprite(int l,float*s0,float*t0,float*s1,float*t1){rec*q;int i,n=0,o=-1;char s[32];if(!hx_sprpages||!(q=getrec(l))||pbad[q->pg])return 0;
	if(!pt[q->pg]){for(i=0;i<PAGES;i++)if(pt[i]){n++;if(o<0||pu[i]<pu[o])o=i;}
		if(n>=KEEP){glDeleteTextures(1,&pt[o]);pt[o]=0;}
		snprintf(s,sizeof s,"hexen/spr/%d",q->pg);if(!(pt[q->pg]=hx_LoadFile(s,GL_LINEAR,NULL,1))){pbad[q->pg]=1;return 0;}}
	pu[q->pg]=++clk;OGL_BindTexture(pt[q->pg]);
	*s0=q->x/512.f;*t0=q->y/512.f;*s1=(q->x+q->w)/512.f;*t1=(q->y+q->h)/512.f;return q->h;}
/* at a level's start: its walls, floors and things, so none is fetched from the card in the middle of a fight */
static int want;void HX_Precache(void){want=1;}	/* the first level is read before the 3D is up: wait for the first frame */
static void hx_precache(void){int i,j,n=0;float f;byte*u=calloc(numtextures+numflats+1,1);thinker_t*th;if(!u)return;
	for(i=0;i<numsides;i++){u[sides[i].toptexture]=u[sides[i].midtexture]=u[sides[i].bottomtexture]=1;}
	for(i=0;i<numsectors;i++){u[numtextures+sectors[i].floorpic]=u[numtextures+sectors[i].ceilingpic]=1;}
	u[0]=0;u[numtextures+skyflatnum]=0;
	for(i=1;i<numtextures;i++)if(u[i])OGL_PrepareTexture(i);
	for(i=0;i<numflats;i++)if(u[numtextures+i])OGL_PrepareFlat(i);
	free(u);
	for(th=thinkercap.next;th!=&thinkercap&&n<KEEP-8;th=th->next)if(th->function==P_MobjThinker){mobj_t*m=(mobj_t*)th;spritedef_t*d;if(m->flags2&MF2_DONTDRAW||(unsigned)m->sprite>=numsprites||(HX_ModelsOf(m)&&!hx_md2dist))continue;d=&sprites[m->sprite];
		for(j=0;j<d->numframes;j++)if(d->spriteframes[j].lump[0]>=0)HX_Sprite(d->spriteframes[j].lump[0],&f,&f,&f,&f);
		for(i=n=0;i<PAGES;i++)n+=pt[i]!=0;}
	printf("level's pictures: %d files, %d KB, %d sprite pages\n",hx_texfiles,hx_texkb,n);}
/* ---- lights ---- */
#define NL 40
hx_light hx_lights[NL];int hx_nlights,hx_nlit;static unsigned haze,pool;static int nohaze;
void HX_FindLights(void){int i,k;if(want){want=0;hx_precache();}hx_nlights=hx_nlit=0;if(!hx_coronas&&!hx_dynlight)return;
	for(i=0;i<numsectors;i++){mobj_t*m;for(m=sectors[i].thinglist;m;m=m->snext){spriteframe_t*f;rec*q;hx_light l;int dx,dy,d,lump;float s,e;
		if(!(m->frame&FF_FULLBRIGHT)||m->flags2&MF2_DONTDRAW||m->player)continue;
		dx=abs((m->x>>16)-(viewx>>16));dy=abs((m->y>>16)-(viewy>>16));d=dx>dy?dx+dy/2:dy+dx/2;if(d>=1536)continue;
		if((unsigned)m->sprite>=numsprites||(m->frame&FF_FRAMEMASK)>=sprites[m->sprite].numframes)continue;
		f=&sprites[m->sprite].spriteframes[m->frame&FF_FRAMEMASK];lump=f->lump[f->rotate?(R_PointToAngle(m->x,m->y)-m->angle+(unsigned)(ANG45/2)*9)>>29:0];
		q=getrec(lump);if(!q||q->a<5)continue;
		e=sqrt(q->w*q->h*q->a/255.f);if(e<4)continue;
		k=(((unsigned)(size_t)m>>5)*37+(leveltime>>1)*101)&63;s=(94+k/8)/100.f;	/* a flame never stands still */
		l.who=m;l.x=m->x;l.y=m->y;l.h=m->z+spritetopoffset[lump]-m->floorclip-(q->cy*q->h<<8);l.d=d;
		l.c[0]=q->r;l.c[1]=q->r>q->b?q->g*7/8:q->g;l.c[2]=q->b;	/* on stone a flame's yellow turns olive: a little redder */
		l.size=(16+1.6f*e)*s;if(l.size>96)l.size=96;
		l.r=(int)((44+3*e)*s*65536);if(l.r>168<<16)l.r=168<<16;l.fade=d<1024?1:(1536-d)/512.f;if(m->flags&(MF_SHADOW|MF_ALTSHADOW))l.fade*=.5f;
		for(k=hx_nlights<NL?hx_nlights++:NL;k>0&&hx_lights[k-1].d>d;k--)if(k<NL)hx_lights[k]=hx_lights[k-1];
		if(k<NL)hx_lights[k]=l;}}
	hx_nlit=hx_dynlight?(hx_nlights<hx_maxlights?hx_nlights:hx_maxlights):0;if(hx_dynlight==1)hx_nlit=hx_nlit<4?hx_nlit:4;
	if(hx_nlit&&hx_nlit<hx_nlights){float a=(hx_lights[hx_nlit].d-hx_lights[hx_nlit-1].d)/64.f;if(a<1)hx_lights[hx_nlit-1].fade*=a;}}	/* the last one in fades, not pops */
unsigned hx_Pool(void){if(!pool){byte*b=malloc(64*64*4),*o=b;int x,y;if(!b)return 0;for(y=0;y<64;y++)for(x=0;x<64;x++){float r=((x-31.5f)*(x-31.5f)+(y-31.5f)*(y-31.5f))/(31*31.f);int v=r>=1?0:(int)((1-r)*(1-r)*255);*o++=v;*o++=v;*o++=v;*o++=255;}
		glGenTextures(1,&pool);glBindTexture(GL_TEXTURE_2D,pool);glTexImage2D(GL_TEXTURE_2D,0,4,64,64,0,GL_RGBA,GL_UNSIGNED_BYTE,b);free(b);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);}
	return pool;}
void HX_LightSprite(int x,int y,int h){int i,k,c[3]={0,0,0};for(i=0;i<hx_nlit;i++){hx_light*q=&hx_lights[i];float a=(q->x-x)/65536.f,b=(q->y-y)/65536.f,d=(q->h-h)/65536.f,r=q->r/65536.f*1.3f;d=a*a+b*b+d*d;if(d>=r*r)continue;
		d=(1-sqrt(d)/r)*q->fade*.7f;for(k=0;k<3;k++)c[k]+=(int)(q->c[k]*d);}
	if(c[0]|c[1]|c[2])hx_AddColor(c[0],c[1],c[2]);}
/* right after its own sprite, far to near: whoever stands in front hides it */
void HX_Corona(const void*who){int i,on=0;float rx=viewsin/65536.f,ry=-viewcos/65536.f;if(!hx_coronas||!hx_nlights||nohaze)return;
	if(!haze&&!(haze=hx_LoadFile("hexen/haze",GL_LINEAR,NULL,1))){nohaze=1;return;}
	for(i=0;i<hx_nlights;i++)if(hx_lights[i].who==who){hx_light*q=&hx_lights[i];float x=q->x/65536.f,h=q->h/65536.f,y=q->y/65536.f,dx=vx-x,dh=vy-h,dy=vz-y,d,s=q->size,f,g;
		if((float)-dx*(viewcos/65536.f)-dy*(viewsin/65536.f)<8)break;
		d=sqrt(dx*dx+dy*dy+dh*dh);if(d<24)break;f=q->fade*(d<120?(d-24)/96:1)*.6f;
		g=s<d/2?s:d/2;x+=dx*g/d;h+=dh*g/d;y+=dy*g/d;s*=(d-g)/d;	/* drawn a little nearer, so the wall behind doesn't cut it */
		if(!on){on=1;OGL_BindTexture(haze);glPushAttrib(GL_ENABLE_BIT);glDisable(GL_CULL_FACE);glDisable(GL_FOG);glBlendFunc(GL_SRC_ALPHA,GL_ONE);}
		glColor4f(q->c[0]/255.f,q->c[1]/255.f,q->c[2]/255.f,f);glBegin(GL_QUADS);
		glTexCoord2f(0,0);glVertex3f(x-rx*s,h+s,y-ry*s);glTexCoord2f(1,0);glVertex3f(x+rx*s,h+s,y+ry*s);glTexCoord2f(1,1);glVertex3f(x+rx*s,h-s,y+ry*s);glTexCoord2f(0,1);glVertex3f(x-rx*s,h-s,y-ry*s);glEnd();break;}
	if(on){glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glPopAttrib();glColor4f(1,1,1,1);}}
void HX_FreePictures(void){int i;hx_texfiles=hx_texkb=0;for(i=0;i<nbx;i++)if(bx[i].st)glDeleteTextures(6,bx[i].t);nbx=0;for(i=0;i<PAGES;i++){if(pt[i])glDeleteTextures(1,&pt[i]);pt[i]=pbad[i]=0;}
	if(haze)glDeleteTextures(1,&haze);if(pool)glDeleteTextures(1,&pool);haze=pool=0;hx_nlights=hx_nlit=0;HX_FreeModels();}
