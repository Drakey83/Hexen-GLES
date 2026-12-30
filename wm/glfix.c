/* Desktop OpenGL as HHexen uses it, on the 2700G's OpenGL ES 1.0 (16.16). */
#define HX_GLFIX_INTERNAL
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "GL/gl.h"
void glEnable(GLenum);void glDisable(GLenum);void glDepthMask(GLboolean);void glBlendFunc(GLenum,GLenum);void glMatrixMode(GLenum);void glLoadIdentity(void);
void glTranslatex(GLfixed,GLfixed,GLfixed);void glRotatex(GLfixed,GLfixed,GLfixed,GLfixed);void glScalex(GLfixed,GLfixed,GLfixed);
void glOrthox(GLfixed,GLfixed,GLfixed,GLfixed,GLfixed,GLfixed);void glFrustumx(GLfixed,GLfixed,GLfixed,GLfixed,GLfixed,GLfixed);
void glViewport(GLint,GLint,GLsizei,GLsizei);void glScissor(GLint,GLint,GLsizei,GLsizei);
void glTexImage2D(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*);void glTexParameterx(GLenum,GLenum,GLfixed);
void glAlphaFuncx(GLenum,GLfixed);void glLineWidthx(GLfixed);void glFogx(GLenum,GLfixed);void glFogxv(GLenum,const GLfixed*);
void glVertexPointer(GLint,GLenum,GLsizei,const void*);void glTexCoordPointer(GLint,GLenum,GLsizei,const void*);void glColorPointer(GLint,GLenum,GLsizei,const void*);
void glEnableClientState(GLenum);void glBindTexture(GLenum,GLuint);void glPopMatrix(void);void glDrawArrays(GLenum,GLint,GLsizei);void glPixelStorei(GLenum,GLint);
/* which textures there are, so that all can go when Hexen and Deathkings change places (the 3D context stays) */
#define MAXT 16384
static unsigned char live[MAXT/8];
void hx_GenTextures(GLsizei n,GLuint*t){glGenTextures(n,t);while(n-->0){if(*t<MAXT)live[*t>>3]|=1<<(*t&7);t++;}}
void hx_DeleteTextures(GLsizei n,const GLuint*t){glDeleteTextures(n,t);while(n-->0){if(*t<MAXT)live[*t>>3]&=~(1<<(*t&7));t++;}}
int hx_landscape = 1, hx_panel_w = 480, hx_panel_h = 640;	/* Orientation as in HereticGLES: 0 upright, 1 the pad under the left thumb, 2 under the right */
static GLfixed X(double f){ f*=65536.0; return f>=2147483647.0?0x7fffffff:f<=-2147483648.0?(int)0x80000000:(GLfixed)f; }
#define MAXV 1024
typedef struct { GLfixed p[3],t[2]; GLubyte c[4]; } vtx;
int hx_off,hx_nodraw,hx_small,hx_old,hx_noview;	/* for the speed test (bench_wm.c) */
static vtx v[MAXV*2]; static int n; static GLenum mode; static vtx cur={{0,0,0},{0,0},{255,255,255,255}}; static int ready;
int hx_calls;static unsigned bound;static void pf(void);
static void arrays(void){static int on;if(!on){on=1;glEnableClientState(0x8074);glEnableClientState(0x8078);glEnableClientState(0x8076);}}
void hx_BindTexture(GLenum t,GLuint n){pf();if(t==GL_TEXTURE_2D)bound=n;glBindTexture(t,n);}
void hx_Solid(int);
static GLubyte B(float f){ return f<=0?0:f>=1?255:(GLubyte)(f*255+.5f); }
void hx_TexCoord2f(float s,float t){cur.t[0]=X(s);cur.t[1]=X(t);}
void hx_Color4f(float r,float g,float b,float a){cur.c[0]=B(r);cur.c[1]=B(g);cur.c[2]=B(b);cur.c[3]=B(a);}
void hx_Begin(GLenum m){mode=m;n=0;}
static void flush(GLenum m,int k){
	pf();if(k<=0||hx_nodraw)return;hx_calls++;
	if(!ready){arrays();
		glVertexPointer(3,GL_FIXED,sizeof(vtx),v[0].p);glTexCoordPointer(2,GL_FIXED,sizeof(vtx),v[0].t);glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(vtx),v[0].c);ready=1;}
	glDrawArrays(m,0,k);
}
void glDrawElements(GLenum,GLsizei,GLenum,const void*);
void hx_DrawTris(const void*q,int nv,const unsigned short*ix,int ni){const vtx*a=q;(void)nv;pf();if(hx_nodraw)return;arrays();hx_calls++;
	glVertexPointer(3,GL_FIXED,sizeof(vtx),a[0].p);glTexCoordPointer(2,GL_FIXED,sizeof(vtx),a[0].t);glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(vtx),a[0].c);ready=0;
	glDrawElements(GL_TRIANGLES,ni,0x1403,ix);}
/* small pictures of the status bar and the letters share one texture (HX_Patch in ogl_tex.c): what comes one after the other is drawn in one go */
#define MAXP 96
static vtx pv[MAXP*6];static int np;static unsigned shared;static unsigned short*pmem;static int pnew;
static void pf(void){int k=np;if(!k)return;np=0;if(hx_nodraw)return;hx_calls++;glBindTexture(GL_TEXTURE_2D,shared);arrays();
	glVertexPointer(3,GL_FIXED,sizeof(vtx),pv[0].p);glTexCoordPointer(2,GL_FIXED,sizeof(vtx),pv[0].t);glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(vtx),pv[0].c);ready=0;
	glDrawArrays(GL_TRIANGLES,0,k);glBindTexture(GL_TEXTURE_2D,bound);}
void hx_PatchReset(void){np=pnew=0;free(pmem);pmem=NULL;if(shared)hx_DeleteTextures(1,&shared);shared=0;}
void hx_PatchAdd(int x,int y,int w,int h,int u,int v){static const char q[6][2]={{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}};int i;if(np+6>MAXP*6)pf();
	for(i=0;i<6;i++){vtx*o=&pv[np++];*o=cur;o->p[0]=(x+q[i][0]*w)<<16;o->p[1]=(y+q[i][1]*h)<<16;o->p[2]=0;o->t[0]=(u+q[i][0]*w)*128;o->t[1]=(v+q[i][1]*h)*256;}}	/* of 512 x 256 */
/* kept here and made into a texture between two pictures, a new one each time something was added: the chip may still be drawing with the old one */
int hx_PatchPut(int x,int y,int w,int h,const GLubyte*s){int i,j;if(!pmem&&!(pmem=calloc(512*256,2)))return 0;
	for(j=0;j<h;j++)for(i=0;i<w;i++,s+=4)pmem[(y+j)*512+x+i]=(s[0]>>4)<<12|(s[1]>>4)<<8|(s[2]>>4)<<4|s[3]>>4;
	pnew=1;return 1;}
/* after a picture; 1: what was added can be drawn from now on */
int hx_PatchReady(void){unsigned o=shared;pf();if(!pnew||!pmem)return 0;pnew=0;hx_GenTextures(1,&shared);glBindTexture(GL_TEXTURE_2D,shared);glPixelStorei(0xCF5,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,512,256,0,GL_RGBA,0x8033,pmem);
	glTexParameterx(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameterx(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameterx(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameterx(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
	glBindTexture(GL_TEXTURE_2D,bound);if(o)hx_DeleteTextures(1,&o);return 1;}
/* a picture in rectangles (HX_Cells in ogl_tex.c): the solid ones without blending, so the chip leaves out what is behind them, then those with an edge in them.
   x, y: its corner, sx, sy: a point's size, u, v, du, dv: the same in the texture; all 16.16 */
void hx_DrawCells(const short*q,int solid,int edge,int x,int y,int sx,int sy,int u,int v0,int du,int dv){static vtx b[6*64];static const char o[6][2]={{0,1},{2,1},{2,3},{0,1},{2,3},{0,3}};int g,i,k,n;
	if(cur.c[3]!=255){edge+=solid;solid=0;}
	for(g=0;g<2;g++){int left=g?edge:solid;if(!left)continue;if(hx_off&(g?64:32)){q+=4*left;continue;}hx_Solid(!g);
		while(left>0){n=left<64?left:64;left-=n;
			for(i=0;i<n;i++,q+=4)for(k=0;k<6;k++){vtx*p=&b[6*i+k];int X=q[(int)o[k][0]],Y=q[(int)o[k][1]];*p=cur;p->p[0]=x+X*sx;p->p[1]=y+Y*sy;p->p[2]=0;p->t[0]=u+X*du;p->t[1]=v0+Y*dv;}
			pf();if(hx_nodraw)continue;arrays();hx_calls++;ready=0;glVertexPointer(3,GL_FIXED,sizeof(vtx),b[0].p);glTexCoordPointer(2,GL_FIXED,sizeof(vtx),b[0].t);glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(vtx),b[0].c);glDrawArrays(GL_TRIANGLES,0,6*n);}}
	hx_Solid(0);}
/* speed test: a drawing call without a point in it, right after the swap: it comes back when the chip is done with the picture before */
void hx_WaitChip(void){static vtx z[3];pf();arrays();ready=0;glVertexPointer(3,GL_FIXED,sizeof(vtx),z[0].p);glTexCoordPointer(2,GL_FIXED,sizeof(vtx),z[0].t);glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(vtx),z[0].c);glDrawArrays(GL_TRIANGLES,0,3);}
void hx_AddColor(int r,int g,int b){int k,a[3];a[0]=r;a[1]=g;a[2]=b;for(k=0;k<3;k++){a[k]+=cur.c[k];cur.c[k]=a[k]>255?255:a[k];}}
void hx_GetColor(int*o){o[0]=cur.c[0];o[1]=cur.c[1];o[2]=cur.c[2];}
/* a wall or floor again, with a light's picture over its own (the 2700G does two pictures in one go) */
void glClientActiveTexture(GLenum);void glActiveTexture(GLenum);void glDisableClientState(GLenum);
typedef struct { GLfixed p[3],t[2],l[2]; GLubyte c[4]; } lvtx;
void hx_LitBegin(unsigned tex){pf();glActiveTexture(0x84C1);glBindTexture(GL_TEXTURE_2D,tex);glEnable(GL_TEXTURE_2D);glActiveTexture(0x84C0);glClientActiveTexture(0x84C1);glEnableClientState(0x8078);glClientActiveTexture(0x84C0);}
void hx_DrawLit(const void*q,const unsigned short*ix,int ni){const lvtx*a=q;if(hx_nodraw)return;arrays();hx_calls++;
	glVertexPointer(3,GL_FIXED,sizeof(lvtx),a[0].p);glTexCoordPointer(2,GL_FIXED,sizeof(lvtx),a[0].t);glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(lvtx),a[0].c);
	glClientActiveTexture(0x84C1);glTexCoordPointer(2,GL_FIXED,sizeof(lvtx),a[0].l);glClientActiveTexture(0x84C0);ready=0;glDrawElements(GL_TRIANGLES,ni,0x1403,ix);}
void hx_LitEnd(void){glClientActiveTexture(0x84C1);glDisableClientState(0x8078);glClientActiveTexture(0x84C0);glActiveTexture(0x84C1);glDisable(GL_TEXTURE_2D);glActiveTexture(0x84C0);}
void hx_Vertex3f(float x,float y,float z){
	cur.p[0]=X(x);cur.p[1]=X(y);cur.p[2]=X(z);
	if(mode==GL_QUADS){			/* two triangles: 0 1 2, 0 2 3 */
		if(n%6==3&&n>=3){vtx a=v[n-3],c=v[n-1];v[n]=a;v[n+1]=c;v[n+2]=cur;n+=3;}
		else v[n++]=cur;
		if(n%6==0&&n>MAXV*2-12){flush(GL_TRIANGLES,n);n=0;}
	} else if(n<MAXV*2) v[n++]=cur;
}
void hx_End(void){
	GLenum m=mode;int k=n;
	if(m==GL_QUADS){m=GL_TRIANGLES;k-=k%6;}else if(m==GL_QUAD_STRIP)m=GL_TRIANGLE_STRIP;else if(m==GL_POLYGON)m=GL_TRIANGLE_FAN;
	flush(m,k);n=0;
}
static const GLenum caps[]={GL_TEXTURE_2D,GL_BLEND,GL_ALPHA_TEST,GL_DEPTH_TEST,GL_CULL_FACE,GL_FOG,GL_SCISSOR_TEST};
static struct st{int on[7],dm;GLenum s,d;int vp[4];}st={{0},1,GL_ONE,GL_ZERO,{0}},stk[8];static int sp;
void hx_Enable(GLenum c,int on){int i;for(i=0;i<7;i++)if(caps[i]==c){if(st.on[i]==on)return;pf();st.on[i]=on;break;}if(i==7)return;if(on)glEnable(c);else glDisable(c);}
/* What has no see-through parts is drawn without blending, and only what has holes and hides things behind it is tested for them:
   the 2700G leaves out hidden points by itself, but only of solid things */
void hx_SetOld(int o){hx_Enable(GL_BLEND,1);hx_Enable(GL_ALPHA_TEST,o&1);hx_old=o;}	/* 1: everything blended and tested, 2: the colors not cleared */
void hx_Solid(int on){if(!(hx_old&1))hx_Enable(GL_BLEND,!on);}
void hx_Holes(int on){if(!(hx_old&1))hx_Enable(GL_ALPHA_TEST,on);}
void hx_DepthMask(int m){pf();st.dm=m;glDepthMask(m!=0);}
void hx_BlendFunc(GLenum s,GLenum d){pf();st.s=s;st.d=d;glBlendFunc(s,d);}
void hx_PushAttrib(GLbitfield b){(void)b;if(sp<8)stk[sp]=st;sp++;}
void hx_PopAttrib(void){struct st o;int i;if(sp<=0)return;sp--;if(sp>=8)return;o=stk[sp];
	for(i=0;i<7;i++)hx_Enable(caps[i],o.on[i]);if(o.dm!=st.dm)hx_DepthMask(o.dm);if(o.s!=st.s||o.d!=st.d)hx_BlendFunc(o.s,o.d);
	if(memcmp(o.vp,st.vp,sizeof o.vp)&&o.vp[2])hx_Viewport(o.vp[0],o.vp[1],o.vp[2],o.vp[3]);}
/* everything of the old game out of the 3D chip, and its settings back to what st says at a start; returns how many textures were left over */
void hx_TexThere(unsigned t){if(t<MAXT)live[t>>3]|=1<<(t&7);}
int hx_CleanGL(unsigned keep){GLuint t;int i,k=0;pf();glBindTexture(GL_TEXTURE_2D,0);for(t=1;t<MAXT;t++)if(t!=keep&&live[t>>3]>>(t&7)&1){hx_DeleteTextures(1,&t);k++;}
	for(i=0;i<7;i++)glDisable(caps[i]);glDepthMask(1);glBlendFunc(GL_ONE,GL_ZERO);glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();return k;}
static GLenum mm=GL_MODELVIEW;
void hx_PopMatrix(void){pf();glPopMatrix();}
/* turned round the upright axis and put in its place */
void hx_Place(GLfixed a,int x,int y,int z){pf();glTranslatex(x,y,z);glRotatex(a,0,65536,0);}	/* a: degrees */
void hx_MatrixMode(GLenum m){pf();mm=m;glMatrixMode(m);}
void hx_LoadIdentity(void){pf();glLoadIdentity();	/* the panel stands upright: the picture is turned in the projection */
	if(mm==GL_PROJECTION&&hx_landscape)glRotatex(hx_landscape==2?-(90<<16):(90<<16),0,0,1<<16);}
void hx_Translatef(float x,float y,float z){pf();glTranslatex(X(x),X(y),X(z));}
void hx_Rotatef(float a,float x,float y,float z){glRotatex(X(a),X(x),X(y),X(z));}
void hx_Scalef(float x,float y,float z){pf();glScalex(X(x),X(y),X(z));}
void hx_Ortho(double l,double r,double b,double t,double a,double f){glOrthox(X(l),X(r),X(b),X(t),X(a),X(f));}
void hx_Perspective(double fov,double as,double zn,double zf){double t=zn*tan(fov*3.14159265358979/360.0);glFrustumx(X(-t*as),X(t*as),X(-t),X(t),X(zn),X(zf));}
static void box(int*x,int*y,int*w,int*h){int a=*x,b=*y,c=*w,d=*h;
	if(hx_landscape==2){*x=b;*y=hx_panel_h-a-c;*w=d;*h=c;}else if(hx_landscape==1){*x=hx_panel_w-b-d;*y=a;*w=d;*h=c;}}
void hx_Viewport(int x,int y,int w,int h){pf();st.vp[0]=x;st.vp[1]=y;st.vp[2]=w;st.vp[3]=h;box(&x,&y,&w,&h);if(hx_small){w/=4;h/=4;}glViewport(x,y,w,h);}
void hx_Scissor(int x,int y,int w,int h){pf();box(&x,&y,&w,&h);glScissor(x,y,w,h);}
void hx_AlphaFunc(GLenum f,float r){pf();glAlphaFuncx(f,X(r));}
void hx_LineWidth(float w){glLineWidthx(X(w));}
void hx_Fogi(GLenum p,int a){glFogx(p,p==GL_FOG_MODE?a:a<<16);}
void hx_Fogfv(GLenum p,const float*f){GLfixed q[4];int i;for(i=0;i<4;i++)q[i]=X(f[i]);glFogxv(p,q);}
void hx_TexParameteri(GLenum t,GLenum p,int a){glTexParameterx(t,p,a==GL_CLAMP?GL_CLAMP_TO_EDGE:a);}
/* 24/32-bit pictures become 16-bit: 565, or 4444 with see-through parts */
static void up(int lv,int w,int h,int bpp,const GLubyte*s){
	unsigned short*o=malloc(w*h*2+2);int i;if(!o)return;
	if(bpp==4){for(i=0;i<w*h;i++,s+=4)o[i]=(s[0]>>4)<<12|(s[1]>>4)<<8|(s[2]>>4)<<4|s[3]>>4;glTexImage2D(GL_TEXTURE_2D,lv,GL_RGBA,w,h,0,GL_RGBA,0x8033,o);}
	else{for(i=0;i<w*h;i++,s+=bpp){int g=bpp==1?0:1,b=bpp==1?0:2;o[i]=(s[0]>>3)<<11|(s[g]>>2)<<5|s[b]>>3;}glTexImage2D(GL_TEXTURE_2D,lv,GL_RGB,w,h,0,GL_RGB,0x8363,o);}
	free(o);
}
void hx_Tex5551(int lv,int w,int h,const void*p){glPixelStorei(0xCF5,1);glTexImage2D(GL_TEXTURE_2D,lv,GL_RGBA,w,h,0,GL_RGBA,0x8034,p);}
void hx_Tex565(int w,int h,const void*p){glPixelStorei(0xCF5,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,w,h,0,GL_RGB,0x8363,p);}
static int bppof(GLenum f){return f==GL_RGBA?4:f==GL_RGB?3:1;}
static int p2(int x){int a=1;while(a<x&&a<1024)a<<=1;return a;}
static GLubyte*fit(const GLubyte*s,int w,int h,int b,int W,int H){GLubyte*o=malloc(W*H*b),*d=o;int x,y,k;if(o)for(y=0;y<H;y++)for(x=0;x<W;x++){const GLubyte*q=s+((y*h/H)*w+x*w/W)*b;for(k=0;k<b;k++)*d++=q[k];}return o;}
void hx_TexImage2D(GLenum t,int lv,int in,int w,int h,int bd,GLenum f,GLenum ty,const void*d){
	int b=bppof(f),W=p2(w),H=p2(h);glPixelStorei(0xCF5,1);
	if(W!=w||H!=h){GLubyte*o=fit(d,w,h,b,W,H);if(o){up(lv,W,H,b,o);free(o);}}else up(lv,w,h,b,d);
}
int hx_Build2DMipmaps(GLenum t,int in,int w,int h,GLenum f,GLenum ty,const void*d){
	int b=bppof(f),W=p2(w),H=p2(h),lv=0,x,y,k;GLubyte*a=fit(d,w,h,b,W,H);if(!a)return 1;glPixelStorei(0xCF5,1);
	for(;;){up(lv++,W,H,b,a);if(W==1&&H==1)break;
		{int nw=W>1?W/2:1,nh=H>1?H/2:1,sx=W>1,sy=H>1;GLubyte*o=a;		/* in place: the target never passes the source */
		for(y=0;y<nh;y++)for(x=0;x<nw;x++){const GLubyte*q=a+((y<<sy)*W+(x<<sx))*b;for(k=0;k<b;k++)*o++=(q[k]+q[k+sx*b]+q[k+sy*W*b]+q[k+(sx+sy*W)*b]+2)>>2;}
		W=nw;H=nh;}}
	free(a);return 0;
}
