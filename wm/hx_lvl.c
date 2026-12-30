/* Draws the levels from the converted files (OpenGLES/hexen/mapNN.wal, .flr), as HereticGLES does.
   The game's own code still decides what is in view; a wall whose sector moved goes back to its drawing. */
#include "h2stdinc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <GL/gl.h>
#include "h2def.h"
#include "r_local.h"
#include "ogl_def.h"
#include "ogl_rl.h"
extern GLuint curtex;extern int skyhemispheres,firstflat;extern boolean special200;extern float vpitch;
#ifndef SKYHEMI_LOWER
#define SKYHEMI_LOWER 1
#define SKYHEMI_UPPER 2
#endif
#include "hx_lvl.h"
#include "hx_tex.h"
#include "hx_dk.h"
typedef struct{int x1,y1,x2,y2,top,bot,u1,v1,u2,v2;int next,seen;byte kind,light;}wpart;
typedef struct{int first;byte n,ok;}wline;
typedef struct{byte mode;short n;int box[4],at;}piece;	/* at: n floor points, then n ceiling points */
typedef struct{int x,y,u,v;}pt;
typedef struct{int first,n,f,c,seen,next[2];}wsec;
typedef struct{int p[3],t[2];byte c[4];}vert;
int hx_levels=1,hx_usedwalls,hx_usedflats,hx_ownwalls;
static wpart*wp;static wline*wl;static piece*pc;static pt*pts;static wsec*ws;static int*so;
static int nwp,npc,npt,up,frame;
#define NTEX 4096
static int wh[NTEX],fh[2][NTEX],used[NTEX],nused;static byte isused[NTEX];
static byte*fb,*fe,*fp;static int bad;
static int ri(void){int v;if(fp+4>fe){bad=1;return 0;}memcpy(&v,fp,4);fp+=4;return v;}
static byte*slurp(const char*ext,int*n){char s[300];FILE*f;byte*b;long k;snprintf(s,sizeof s,"%sOpenGLES/hexen/map%02d.%s",waddir&&*waddir?waddir:"",gamemap,ext);
	f=fopen(s,"rb");if(!f)return NULL;fseek(f,0,SEEK_END);k=ftell(f);fseek(f,0,SEEK_SET);b=malloc(k+4);if(b&&(long)fread(b,1,k,f)!=k){free(b);b=NULL;}fclose(f);*n=k;return b;}
void HX_FreeLevel(void){free(wp);free(wl);free(pc);free(pts);free(ws);free(so);wp=0;wl=0;pc=0;pts=0;ws=0;so=0;up=0;}
static int near1(int a,int b){a-=b;return a<0x11000&&a>-0x11000;}
static int same(int a,int b){a-=b;return a<0x2000&&a>-0x2000;}
/* does the file's line draw just what the game would, with the sectors where they are now? */
static int checkline(int i){line_t*l=&lines[i];wline*w=&wl[i];int s,k,need,got;sector_t*F,*B;side_t*sd;
	if(l->sidenum[0]<0)return 0;
	for(k=0;k<w->n;k++){wpart*p=&wp[w->first+k];int a=near1(p->x1,l->v1->x)&&near1(p->y1,l->v1->y)&&near1(p->x2,l->v2->x)&&near1(p->y2,l->v2->y);
		int b=near1(p->x1,l->v2->x)&&near1(p->y1,l->v2->y)&&near1(p->x2,l->v1->x)&&near1(p->y2,l->v1->y);if(!a&&!b)return 0;}
	for(s=0;s<2;s++){if(l->sidenum[s]<0)continue;sd=&sides[l->sidenum[s]];F=s?l->backsector:l->frontsector;B=s?l->frontsector:l->backsector;need=got=0;if(!F)return 0;
		if(!B){if(sd->midtexture)need=1;}
		else{if(sd->midtexture)return 0;
			if(B->ceilingheight<F->ceilingheight&&!(F->ceilingpic==skyflatnum&&B->ceilingpic==skyflatnum)){if(!sd->toptexture)return 0;need|=2;}
			if(B->floorheight>F->floorheight&&!(F->floorpic==skyflatnum&&B->floorpic==skyflatnum)){if(!sd->bottomtexture)return 0;need|=4;}}
		for(k=0;k<w->n;k++){wpart*p=&wp[w->first+k];int t=p->kind&127;if((p->kind>>7)!=s)continue;
			if(t==0){if(B||!same(p->top,F->ceilingheight)||!same(p->bot,F->floorheight))return 0;}
			else if(!B)return 0;
			else if(t==1){if(!same(p->top,F->ceilingheight)||!same(p->bot,B->ceilingheight))return 0;}
			else if(t==2){if(!same(p->top,B->floorheight)||!same(p->bot,F->floorheight))return 0;}
			else return 0;
			got|=1<<t;}
		if((need&got)!=need)return 0;}
	return 1;}
void HX_LoadLevel(void){int n,i,j,k,m,ok=0;byte*q;HX_FreeLevel();if(!hx_levels)return;
	if(hx_dk){printf("levels: Deathkings map%02d, drawing it from the game file\n",gamemap);return;}	/* the prepared files are the main game's: maps 33 to 38 are in both */
	fb=slurp("wal",&n);if(!fb){printf("levels: no map%02d.wal, drawing it from the game file\n",gamemap);return;}
	fp=fb;fe=fb+n;bad=0;
	if(ri()!=numlines)goto no;
	nwp=(n-4-8*numlines)/49;if(nwp<0||n!=4+8*numlines+49*nwp)goto no;
	wl=calloc(numlines,sizeof*wl);wp=calloc(nwp+1,sizeof*wp);if(!wl||!wp)goto no;
	for(i=k=0;i<numlines;i++){ri();m=ri();if(bad||m<0||m>15||k+m>nwp)goto no;wl[i].first=k;wl[i].n=m;
		for(j=0;j<m;j++,k++){wpart*p=&wp[k];p->x1=-ri();p->top=ri();p->y1=ri();p->x2=-ri();p->bot=ri();p->y2=ri();p->u1=ri();p->v1=ri();p->u2=ri();p->v2=ri();ri();ri();p->kind=fp<fe?*fp:0;fp++;}}
	free(fb);fb=slurp("flr",&n);if(!fb)goto no;fp=fb;fe=fb+n;
	if(ri()!=numsectors)goto no;
	ws=calloc(numsectors,sizeof*ws);if(!ws)goto no;
	for(q=fp,m=0;m<2;m++){fp=q;npc=npt=0;	/* count, then read */
		for(i=0;i<numsectors;i++){int c=ri();ri();ri();if(bad||c<0||c>5000)goto no;ws[i].first=npc;ws[i].n=c;ws[i].f=sectors[i].floorheight;ws[i].c=sectors[i].ceilingheight;
			for(j=0;j<c;j++){int md=ri(),v=ri(),b[4];for(k=0;k<4;k++)b[k]=ri();if(bad||md<4||md>6||v<3||v>2000||fe-fp<72*v)goto no;
				if(m){piece*p=&pc[npc];p->mode=md;p->n=v;p->at=npt;
					for(k=0;k<2*v;k++){pt*t=&pts[npt+k];int*f=(int*)fp;t->x=-f[0];t->y=f[2];t->u=f[3];t->v=f[4];fp+=36;
						if(!k){p->box[0]=p->box[1]=t->x;p->box[2]=p->box[3]=t->y;}
						if(t->x<p->box[0])p->box[0]=t->x;if(t->x>p->box[1])p->box[1]=t->x;if(t->y<p->box[2])p->box[2]=t->y;if(t->y>p->box[3])p->box[3]=t->y;}}
				else fp+=72*v;
				npc++;npt+=2*v;}}
		if(!m){pc=calloc(npc+1,sizeof*pc);pts=malloc((npt+1)*sizeof*pts);if(!pc||!pts)goto no;}}
	so=malloc(numsides*2*sizeof(int));if(!so)goto no;
	for(i=0;i<numsides;i++){so[2*i]=sides[i].textureoffset;so[2*i+1]=sides[i].rowoffset;}
	for(i=0;i<numlines;i++)ok+=wl[i].ok=checkline(i);
	free(fb);fb=0;up=1;frame=0;
	printf("levels: map%02d from its files: %d of %d lines, %d wall parts, %d floor pieces, %d KB\n",gamemap,ok,numlines,nwp,npc,(int)((nwp*sizeof*wp+npc*sizeof*pc+npt*sizeof*pts+numlines*sizeof*wl+numsectors*sizeof*ws+numsides*8)>>10));
	return;
no:	printf("levels: map%02d's files don't fit this game file\n",gamemap);free(fb);fb=0;HX_FreeLevel();}
static int cull,vl[2][2];
static void use(int t){if(!isused[t]){isused[t]=1;used[nused++]=t;wh[t]=fh[0][t]=fh[1][t]=-1;}}
void HX_BeginFrame(void){int i,d;for(i=0;i<nused;i++)isused[used[i]]=0;nused=0;frame++;hx_usedwalls=hx_usedflats=hx_ownwalls=0;
	/* inward normals of the view's left and right edges, 60 degrees off to each side; looking far up or down shows more */
	cull=viewpitch<20&&viewpitch>-20;
	for(i=0;i<2;i++){angle_t a=viewangle+(i?-(ANG45+ANG45/3):(ANG45+ANG45/3));d=i?1:-1;vl[i][0]=-d*(finesine[a>>ANGLETOFINESHIFT]>>4);vl[i][1]=d*(finecosine[a>>ANGLETOFINESHIFT]>>4);}}
static int inview(const int*b){int i;if(!cull)return 1;
	for(i=0;i<2;i++){int X=vl[i][0]>0?b[1]:b[0],Y=vl[i][1]>0?b[3]:b[2];if((long long)(X-viewx)*vl[i][0]+(long long)(Y-viewy)*vl[i][1]<0)return 0;}
	return 1;}
static int moved(sector_t*s){wsec*w=&ws[s-sectors];return s->floorheight!=w->f||s->ceilingheight!=w->c;}
int HX_Wall(seg_t*seg,sector_t*F){line_t*l=seg->linedef;int i=l-lines,k,s,si=seg->sidedef-sides;wline*w;sector_t*B=seg->backsector;side_t*sd=seg->sidedef;
	if(!up)return 0;
	w=&wl[i];
	if(!w->ok||moved(F)||(B&&moved(B))||so[2*si]!=sd->textureoffset||so[2*si+1]!=sd->rowoffset){hx_ownwalls++;return 0;}
	/* facing away? */
	if((long long)(seg->v1->y-seg->v2->y)*(seg->v1->x-viewx)+(long long)(seg->v2->x-seg->v1->x)*(seg->v1->y-viewy)<=0)return 1;
	l->flags|=ML_MAPPED;
	s=l->sidenum[1]>=0&&si==l->sidenum[1]&&si!=l->sidenum[0];
	for(k=0;k<w->n;k++){wpart*p=&wp[w->first+k];int t;if((p->kind>>7)!=s||p->seen==frame)continue;p->seen=frame;
		t=p->kind&127;t=OGL_PrepareTexture(t==0?sd->midtexture:t==1?sd->toptexture:sd->bottomtexture);if(t<=0||t>=NTEX)continue;
		use(t);p->light=F->lightlevel>255?255:F->lightlevel<0?0:F->lightlevel;p->next=wh[t];wh[t]=w->first+k;hx_usedwalls++;}
	if(!B||B->ceilingheight<=B->floorheight||B->ceilingheight<=F->floorheight||B->floorheight>=F->ceilingheight)
		C_AddViewRelSeg(FIX2FLT(seg->v1->x),FIX2FLT(seg->v1->y),FIX2FLT(seg->v2->x),FIX2FLT(seg->v2->y));
	return 1;}
int HX_Flats(sector_t*s){wsec*w;int k,t;if(!up)return 0;w=&ws[s-sectors];if(!w->n)return 0;
	if(s->floorpic==skyflatnum){skyhemispheres|=SKYHEMI_LOWER;if(s->special==200)special200=true;}
	if(s->ceilingpic==skyflatnum){skyhemispheres|=SKYHEMI_UPPER;if(s->special==200)special200=true;}
	if(w->seen==frame)return 1;w->seen=frame;
	for(k=0;k<2;k++){int pic=k?s->ceilingpic:s->floorpic;if(pic==skyflatnum||(k?viewz>=s->ceilingheight:viewz<=s->floorheight))continue;
		t=OGL_PrepareFlat(pic);if(t<=0||t>=NTEX)continue;use(t);w->next[k]=fh[k][t];fh[k][t]=s-sectors;}
	return 1;}
/* ---- what is in view, a texture at a time ---- */
typedef struct{int p[3],t[2],l[2];byte c[4];}lvert;
typedef struct{unsigned t;int v,i,nv,ni;}batch;	/* corners v to v+nv, whose numbers i to i+ni count from v */
typedef struct{char*v;unsigned short*ix;batch*b;int size,cv,ci,cb,nv,ni,nb;}store;static store S0={0,0,0,sizeof(vert)},S1={0,0,0,sizeof(lvert)},*S;static unsigned tex;static batch*B;
static int more(void*p,int*c,int n,int sz){void*q;int k=*c?*c:1024;if(n<=*c)return 1;while(k<n)k*=2;if(!(q=realloc(*(void**)p,(size_t)k*sz)))return 0;*(void**)p=q;*c=k;return 1;}
static void begin(store*s){S=s;s->nv=s->ni=s->nb=0;B=NULL;}
static void close_(void){B=NULL;}
/* room for v corners and i numbers with the texture tex; the number of the first corner, or -1 */
static int room(int v,int i){if(B&&(B->nv+v>1536||B->ni+i>4608))B=NULL;if(!more(&S->v,&S->cv,S->nv+v,S->size)||!more(&S->ix,&S->ci,S->ni+i,2))return -1;
	if(!B){if(!more(&S->b,&S->cb,S->nb+1,sizeof(batch)))return -1;B=&S->b[S->nb++];B->t=tex;B->v=S->nv;B->i=S->ni;B->nv=B->ni=0;}return B->nv;}
static void I(int k){S->ix[S->ni++]=k;B->ni++;}
static int torch,xl;
static void color(vert*o,int l){int d,r,m;
	d=(int)(((long long)(o->p[0]-viewx)*viewcos+(long long)(o->p[2]-viewy)*viewsin)>>32);if(d<0)d=-d;
	r=l-(d-32)*(255-l)/1024;m=l*l/255+(l-161)/2;if(r<m)r=m;r+=xl;
	if(torch){m=(1024-d)*torch*255/(512*15);if(r<m)r=m;}
	if(r<0)r=0;if(r>255)r=255;o->c[0]=o->c[1]=o->c[2]=r;o->c[3]=255;}
static void V(int x,int h,int y,int u,int v,int l){vert*o=(vert*)S->v+S->nv++;B->nv++;o->p[0]=x;o->p[1]=h;o->p[2]=y;o->t[0]=u;o->t[1]=v;color(o,l);}
static void flat(sector_t*s,int ceil){wsec*w=&ws[s-sectors];int k,j,h=ceil?s->ceilingheight+(s->skyfix<<FRACBITS):s->floorheight,ou=0,ov=0,l=s->lightlevel;
	if(!ceil){ou=(int)(s->flatoffx*1024);ov=-(int)(s->flatoffy*1024);}
	for(k=0;k<w->n;k++){piece*p=&pc[w->first+k];pt*t=&pts[p->at+(ceil?p->n:0)];int b;if(!inview(p->box)||(b=room(p->n,3*p->n))<0)continue;
		for(j=0;j<p->n;j++)V(t[j].x,h,t[j].y,t[j].u+ou,t[j].v+ov,l);
		if(p->mode==4)for(j=0;j+2<p->n;j+=3){I(b+j);I(b+j+1);I(b+j+2);}
		else for(j=2;j<p->n;j++){I(p->mode==6?b:b+j-2);I(b+j-1);I(b+j);}
		hx_usedflats++;}}
/* ---- moving lights: what is near one is drawn again, its own picture times the light's ---- */
static int litn;
/* a little nearer to the eye than the wall itself, in the same place on the screen: cut pieces would flicker otherwise */
static void L(int x,int h,int y,int u,int v,int s,int t,const byte*c){lvert*o=(lvert*)S->v+S->nv++;B->nv++;o->p[0]=x-((x-viewx)>>8);o->p[1]=h-((h-viewz)>>8);o->p[2]=y-((y-viewy)>>8);o->t[0]=u;o->t[1]=v;o->l[0]=s;o->l[1]=t;memcpy(o->c,c,4);}
static void tint(const hx_light*q,float dist,byte*c){int k,a=(int)((1-dist/(q->r/65536.f))*q->fade*256);for(k=0;k<3;k++)c[k]=q->c[k]*a>>8;c[3]=255;litn++;}
static void litwall(wpart*p){int i;for(i=0;i<hx_nlit;i++){hx_light*q=&hx_lights[i];float dx,dy,len,lx,ly,d,e,a,r,s0,s1,t0,t1;byte c[4];int b;
	if(q->h-q->r>p->top||q->h+q->r<p->bot||(p->x1<p->x2?p->x1:p->x2)>q->x+q->r||(p->x1>p->x2?p->x1:p->x2)<q->x-q->r||(p->y1<p->y2?p->y1:p->y2)>q->y+q->r||(p->y1>p->y2?p->y1:p->y2)<q->y-q->r)continue;
	dx=(p->x2-p->x1)/65536.f;dy=(p->y2-p->y1)/65536.f;len=sqrt(dx*dx+dy*dy);if(len<1)continue;dx/=len;dy/=len;lx=(q->x-p->x1)/65536.f;ly=(q->y-p->y1)/65536.f;
	d=dx*ly-dy*lx;e=dx*((viewy-p->y1)/65536.f)-dy*((viewx-p->x1)/65536.f);if(e<0)d=-d;r=q->r/65536.f;if(d<-1||d>=r)continue;if(d<0)d=0;
	a=dx*lx+dy*ly;tint(q,d,c);r=sqrt(r*r-d*d);if(a+r<0||a-r>len)continue;
	s0=.5f-a/(2*r);s1=s0+len/(2*r);t0=.5f+(q->h-p->top)/65536.f/(2*r);t1=.5f+(q->h-p->bot)/65536.f/(2*r);
#define Q(v) (int)((v)*65536.f)
	{float f0=0,f1=1,g0=0,g1=1;int x1,x2,y1,y2,u1,u2,h1,h2,v1,v2;	/* only the part of the wall the light reaches: the rest costs the chip as much and stays as it is */
	if(s0<0)f0=-s0/(s1-s0);if(s1>1)f1=(1-s0)/(s1-s0);if(t0<0)g0=-t0/(t1-t0);if(t1>1)g1=(1-t0)/(t1-t0);if(f0>=f1||g0>=g1||t1<=t0)continue;
#define MIX(a,b,f) ((a)+(int)(((b)-(a))*(f)))
	x1=MIX(p->x1,p->x2,f0);x2=MIX(p->x1,p->x2,f1);y1=MIX(p->y1,p->y2,f0);y2=MIX(p->y1,p->y2,f1);u1=MIX(p->u1,p->u2,f0);u2=MIX(p->u1,p->u2,f1);
	h1=MIX(p->top,p->bot,g0);h2=MIX(p->top,p->bot,g1);v1=MIX(p->v1,p->v2,g0);v2=MIX(p->v1,p->v2,g1);d=s1-s0;s1=s0+d*f1;s0+=d*f0;d=t1-t0;t1=t0+d*g1;t0+=d*g0;
	if((b=room(4,6))<0)continue;
	L(x1,h2,y1,u1,v2,Q(s0),Q(t1),c);L(x1,h1,y1,u1,v1,Q(s0),Q(t0),c);L(x2,h1,y2,u2,v1,Q(s1),Q(t0),c);L(x2,h2,y2,u2,v2,Q(s1),Q(t1),c);}
	I(b);I(b+1);I(b+2);I(b);I(b+2);I(b+3);}}
/* a triangle of a floor, cut to the square the light reaches */
typedef struct{int x,y,u,v;}fv;
static int cut(fv*a,int n,int ax,int side,int lim){fv o[10];int i,k=0;	/* side 1: keep what is below lim */
	for(i=0;i<n;i++){fv*p=&a[i],*q=&a[(i+1)%n];int d0=(ax?p->y:p->x)-lim,d1=(ax?q->y:q->x)-lim;if(side){d0=-d0;d1=-d1;}
		if(d0>=0)o[k++]=*p;
		if((d0>=0)!=(d1>=0)){int f=(int)(((long long)d0<<16)/((long long)d0-d1));fv*w=&o[k++];w->x=p->x+(int)((long long)(q->x-p->x)*f>>16);w->y=p->y+(int)((long long)(q->y-p->y)*f>>16);w->u=p->u+(int)((long long)(q->u-p->u)*f>>16);w->v=p->v+(int)((long long)(q->v-p->v)*f>>16);}}
	memcpy(a,o,k*sizeof*o);return k;}
static void littri(const pt*a,const pt*b,const pt*c,int h,int ou,int ov,const hx_light*q,int R,float m,const byte*col){fv t[10];int n=3,i,base;const pt*w[3];w[0]=a;w[1]=b;w[2]=c;
#define OUT(f,op) (a->f op&&b->f op&&c->f op)
	if(OUT(x,>=q->x+R)||OUT(x,<=q->x-R)||OUT(y,>=q->y+R)||OUT(y,<=q->y-R))return;
	for(i=0;i<3;i++){t[i].x=w[i]->x;t[i].y=w[i]->y;t[i].u=w[i]->u+ou;t[i].v=w[i]->v+ov;}
	n=cut(t,n,0,0,q->x-R);if(n>2)n=cut(t,n,0,1,q->x+R);if(n>2)n=cut(t,n,1,0,q->y-R);if(n>2)n=cut(t,n,1,1,q->y+R);if(n<3)return;
	if((base=room(n,3*n))<0)return;
	for(i=0;i<n;i++)L(t[i].x,h,t[i].y,t[i].u,t[i].v,(int)((t[i].x-q->x)*m)+32768,(int)((t[i].y-q->y)*m)+32768,col);
	for(i=2;i<n;i++){I(base);I(base+i-1);I(base+i);}}
static void litflat(sector_t*s,int ceil){wsec*w=&ws[s-sectors];int i,k,j,h=ceil?s->ceilingheight+(s->skyfix<<FRACBITS):s->floorheight,ou=0,ov=0;
	if(!ceil){ou=(int)(s->flatoffx*1024);ov=-(int)(s->flatoffy*1024);}
	for(i=0;i<hx_nlit;i++){hx_light*q=&hx_lights[i];int d=ceil?h-q->h:q->h-h;float r,m;byte c[4];if(d<-(8<<16)||d>=q->r)continue;if(d<0)d=0;
		r=q->r/65536.f;m=d/65536.f;r=sqrt(r*r-m*m);tint(q,m,c);m=1/(2*r);
		for(k=0;k<w->n;k++){piece*p=&pc[w->first+k];pt*t=&pts[p->at+(ceil?p->n:0)];int b;
			if(p->box[0]>q->x+q->r||p->box[1]<q->x-q->r||p->box[2]>q->y+q->r||p->box[3]<q->y-q->r||!inview(p->box))continue;
			{int R=(int)(r*65536);if(p->box[0]<q->x-R||p->box[1]>q->x+R||p->box[2]<q->y-R||p->box[3]>q->y+R){
				if(p->mode==4)for(j=0;j+2<p->n;j+=3)littri(&t[j],&t[j+1],&t[j+2],h,ou,ov,q,R,m,c);
				else for(j=2;j<p->n;j++)littri(&t[p->mode==6?0:j-2],&t[j-1],&t[j],h,ou,ov,q,R,m,c);
				continue;}}
			if((b=room(p->n,3*p->n))<0)continue;
			for(j=0;j<p->n;j++)L(t[j].x,h,t[j].y,t[j].u+ou,t[j].v+ov,(int)((t[j].x-q->x)*m)+32768,(int)((t[j].y-q->y)*m)+32768,c);
			if(p->mode==4)for(j=0;j+2<p->n;j+=3){I(b+j);I(b+j+1);I(b+j+2);}
			else for(j=2;j<p->n;j++){I(p->mode==6?b:b+j-2);I(b+j-1);I(b+j);}}}}
static void litpass(void){int i;if(!S1.nb)return;glPushAttrib(GL_ENABLE_BIT);glDisable(GL_FOG);glDepthMask(GL_FALSE);glDepthFunc(GL_LEQUAL);glBlendFunc(GL_ONE,GL_ONE);hx_LitBegin(hx_Pool());
	for(i=0;i<S1.nb;i++){batch*b=&S1.b[i];glBindTexture(GL_TEXTURE_2D,b->t);hx_DrawLit((lvert*)S1.v+b->v,S1.ix+b->i,b->ni);}
	hx_LitEnd();glDepthFunc(GL_LESS);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_TRUE);glPopAttrib();}
void HX_PrepareFrame(void){int i,k,c;if(!up)return;
	torch=viewplayer->fixedcolormap?16-viewplayer->fixedcolormap:0;xl=extralight*16;begin(&S0);
	for(i=0;i<nused;i++){int t=used[i];tex=t;
		for(k=wh[t];k>=0;k=wp[k].next){wpart*p=&wp[k];int b,l=p->light;if((b=room(4,6))<0)continue;
			V(p->x1,p->bot,p->y1,p->u1,p->v2,l);V(p->x1,p->top,p->y1,p->u1,p->v1,l);V(p->x2,p->top,p->y2,p->u2,p->v1,l);V(p->x2,p->bot,p->y2,p->u2,p->v2,l);
			I(b);I(b+1);I(b+2);I(b);I(b+2);I(b+3);}
		for(c=0;c<2;c++)for(k=fh[c][t];k>=0;k=ws[k].next[c])flat(&sectors[k],c);
		close_();}
	begin(&S1);litn=0;
	if(hx_nlit)for(i=0;i<nused;i++){int t=used[i];tex=t;for(k=wh[t];k>=0;k=wp[k].next)litwall(&wp[k]);
		for(c=0;c<2;c++)for(k=fh[c][t];k>=0;k=ws[k].next[c])litflat(&sectors[k],c);
		close_();}}
void HX_DrawFrame(void){int i;if(!up)return;
	glDisable(GL_CULL_FACE);hx_Solid(1);
	for(i=0;i<S0.nb;i++){batch*b=&S0.b[i];glBindTexture(GL_TEXTURE_2D,b->t);hx_DrawTris((vert*)S0.v+b->v,b->nv,S0.ix+b->i,b->ni);}
	hx_Solid(0);
	if(hx_nlit){hx_Step("lights");litpass();}
	curtex=0;
	glEnable(GL_CULL_FACE);}
