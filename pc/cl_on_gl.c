/* PC only: the 16.16 calls of OpenGL ES 1.0 on desktop OpenGL. */
#include <stdlib.h>
typedef int F;typedef unsigned U;
#define D(x) ((x)/65536.0)
void glTranslated(double,double,double);void glRotated(double,double,double,double);void glScaled(double,double,double);void glOrtho(double,double,double,double,double,double);void glFrustum(double,double,double,double,double,double);
void glTexParameteri(U,U,int);void glAlphaFunc(U,float);void glLineWidth(float);void glFogf(U,float);void glFogi(U,int);void glFogfv(U,const float*);
void glVertexPointer(int,U,int,const void*);void glTexCoordPointer(int,U,int,const void*);void glDrawArrays(U,int,int);void glTexEnvi(U,U,int);void glLoadMatrixd(const double*);
void glTranslatex(F a,F b,F c){glTranslated(D(a),D(b),D(c));}void glRotatex(F a,F x,F y,F z){glRotated(D(a),D(x),D(y),D(z));}void glMultMatrixd(const double*);void glMultMatrixx(const F*m){double d[16];int i;for(i=0;i<16;i++)d[i]=D(m[i]);glMultMatrixd(d);}void glScalex(F a,F b,F c){glScaled(D(a),D(b),D(c));}
void glOrthox(F a,F b,F c,F d,F e,F f){glOrtho(D(a),D(b),D(c),D(d),D(e),D(f));}void glFrustumx(F a,F b,F c,F d,F e,F f){glFrustum(D(a),D(b),D(c),D(d),D(e),D(f));}
void glTexParameterx(U t,U p,F v){glTexParameteri(t,p,v);}void glTexEnvx(U t,U p,F v){glTexEnvi(t,p,v);}void glAlphaFuncx(U f,F v){glAlphaFunc(f,D(v));}void glLineWidthx(F w){glLineWidth(D(w));}
void glFogx(U p,F v){if(p==0xB65)glFogi(p,v);else glFogf(p,D(v));}void glFogxv(U p,const F*v){float q[4];int i;for(i=0;i<4;i++)q[i]=D(v[i]);glFogfv(p,q);}
static const char*vp,*tp[2];static int vs,ts[2],vn,cu,two;static float vb[3*65536],tb[2][2*65536];void glClientActiveTexture(U);void glDisableClientState(U);
void pcVertexPointer(int n,U t,int s,const void*p){vp=p;vs=s?s:4*n;vn=n;}void pcTexCoordPointer(int n,U t,int s,const void*p){tp[cu]=p;ts[cu]=s?s:4*n;if(cu)two=1;}
void pcClientActiveTexture(U t){cu=t-0x84C0;glClientActiveTexture(t);}void pcDisableClientState(U a){if(cu&&a==0x8078)two=0;glDisableClientState(a);}
static void cv(int i){int k,u;const F*a=(const F*)(vp+i*vs);for(k=0;k<3;k++)vb[3*i+k]=k<vn?D(a[k]):0;for(u=0;u<=two;u++){const F*b=(const F*)(tp[u]+i*ts[u]);tb[u][2*i]=D(b[0]);tb[u][2*i+1]=D(b[1]);}}
static void set(void){glVertexPointer(3,0x1406,0,vb);glTexCoordPointer(2,0x1406,0,tb[0]);if(two){glClientActiveTexture(0x84C1);glTexCoordPointer(2,0x1406,0,tb[1]);glClientActiveTexture(0x84C0);}}
void pcDrawArrays(U m,int o,int n){int i;for(i=o;i<o+n;i++)cv(i);set();glDrawArrays(m,o,n);}
void glDrawElements(U,int,U,const void*);
void pcDrawElements(U m,int n,U t,const void*x){const unsigned short*q=x;int i,k=0;for(i=0;i<n;i++)if(q[i]>=k)k=q[i]+1;for(i=0;i<k;i++)cv(i);set();glDrawElements(m,n,t,x);}

void glTexImage2D(U,int,int,int,int,int,U,U,const void*);
static int tw(int x,int y){int r=0,i;for(i=0;i<8;i++)r|=((y>>i&1)<<(2*i))|((x>>i&1)<<(2*i+1));return r;}
/* the 2700G's compressed kind (PVRTC 4 bpp, square) to plain colors, see-through parts too */
static void ends(U q,int hi,int*o){U c=hi?q>>16:q&0xffff;if(c>>15){o[0]=c>>10&31;o[1]=c>>5&31;o[2]=hi?c&31:(c>>1&15)<<1|(c>>4&1);o[3]=15;}
	else{o[0]=(c>>8&15)<<1|(c>>11&1);o[1]=(c>>4&15)<<1|(c>>7&1);o[2]=hi?(c&15)<<1|(c>>3&1):(c>>1&7)<<2|(c>>2&3);o[3]=(c>>12&7)<<1;}}
void pcCompressedTexImage2D(U t,int lv,U f,int w,int h,int bd,int n,const void*d){int W=w<8?8:w,b=W/4,x,y,c;const U*p=d;unsigned char*o=malloc(w*h*4);static const int k[2][4]={{0,3,5,8},{0,4,4,8}};
	for(y=0;y<h;y++)for(x=0;x<w;x++){int bx=((x+W-2)%W)/4,by=((y+W-2)%W)/4,fx=(x+W-2)&3,fy=(y+W-2)&3,me=2*tw(x/4,y/4),m=p[me]>>(2*(4*(y&3)+(x&3)))&3,pn=p[me+1]&1,A[4]={0},B[4]={0},i;
		for(i=0;i<4;i++){U q=p[2*tw((bx+(i&1))%b,(by+(i>>1))%b)+1];int g=((i&1)?fx:4-fx)*((i>>1)?fy:4-fy),a[4],e[4];ends(q,0,a);ends(q,1,e);for(c=0;c<4;c++){A[c]+=g*a[c];B[c]+=g*e[c];}}
		for(c=0;c<4;c++){int v=(A[c]*(8-k[pn][m])+B[c]*k[pn][m])*255/(128*(c==3?15:31));o[(y*w+x)*4+c]=c==3&&f==0x8C00?255:c==3&&pn&&m==2?0:v;	/* 0x8C00 has no see-through parts, on the 2700G too */}}
	glTexImage2D(t,lv,0x1908,w,h,0,0x1908,0x1401,o);free(o);}
