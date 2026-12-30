/* Wall and floor textures from OpenGLES/hexen/NAME.pvr, in HereticGLES's two kinds; the game file's own when one is missing. */
#include "h2stdinc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <GL/gl.h>
#include "h2def.h"
#include "hx_tex.h"
void glCompressedTexImage2D(GLenum,GLint,GLenum,GLsizei,GLsizei,GLint,GLsizei,const void*);
int hx_textures=1,hx_texfiles,hx_texkb;static int nopvrtc;extern GLuint curtex;
static unsigned hx_no(const char*n,int w){if(w>1)printf("picture %s: not loaded (%d)\n",n,w);return 0;}
unsigned hx_LoadFile(const char*n,int minfilter,int*masked,int clamp){char s[300];FILE*f;int h[11],i,w,g,left,pv,holes=0;byte*b,*p;GLuint t;
	snprintf(s,sizeof s,"%sOpenGLES/%s.pvr",waddir&&*waddir?waddir:"",n);
	if(!(f=fopen(s,"rb")))return hx_no(n,1);
	if(fread(h,1,44,f)!=44||h[0]!=44||h[1]<1||h[2]<1||h[1]>1024||h[2]>1024||h[3]<0||h[3]>10||h[5]<1||h[5]>(1<<21)){fclose(f);return hx_no(n,2);}
	pv=(h[4]&0xff)==0x19;if((!pv&&(h[4]&0xff)!=0x11)||(pv&&(nopvrtc||h[1]!=h[2]))){fclose(f);return hx_no(n,3);}
	b=malloc(h[5]);if(!b||fread(b,1,h[5],f)!=(size_t)h[5]){free(b);fclose(f);return hx_no(n,4);}
	fclose(f);glGenTextures(1,&t);curtex=0;glBindTexture(GL_TEXTURE_2D,t);while(glGetError());
	for(i=0,p=b,left=h[5],w=h[2],g=h[1];i<=h[3];i++){int k=pv?(w<8?8:w)*(g<8?8:g)/2:w*g*2;if(k>left)break;
		if(pv)glCompressedTexImage2D(GL_TEXTURE_2D,i,h[10]||h[4]&0x8000?0x8C02:0x8C00,w,g,0,k,p);
		else hx_Tex5551(i,w,g,p);		/* 0x8C02 is the kind with see-through parts: 0x8C00 drops them */
		p+=k;left-=k;if(w>1)w/=2;if(g>1)g/=2;}
	if(pv)holes=h[10]!=0;else{const unsigned short*q=(const unsigned short*)b;for(i=h[1]*h[2]-1;i>=0;i--)if(!(q[i]&1)){holes=1;break;}}
	free(b);
	if((i=glGetError())){printf("texture %s: 3D error 0x%x%s\n",n,i,pv?", using the game file's textures instead":"");if(pv)nopvrtc=1;glDeleteTextures(1,&t);return hx_no(n,5);}
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,minfilter);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
	if(clamp){glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);}
	if(masked)*masked=holes;hx_texfiles++;hx_texkb+=h[5]>>10;return t;}
unsigned hx_LoadTexture(const char*n8,int minfilter,int*masked){char n[16]="hexen/";int i;
	if(!hx_textures)return 0;
	for(i=0;i<8&&n8[i];i++)n[6+i]=toupper((unsigned char)n8[i]);n[6+i]=0;return hx_LoadFile(n,minfilter,masked,0);}
