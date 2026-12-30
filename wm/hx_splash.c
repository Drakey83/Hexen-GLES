/* The picture while loading: the game's own title page, straight from the game file, before anything else is up, and a bar. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <GL/gl.h>
#include "hx_again.h"
void hx_Tex565(int w,int h,const void*p);	/* glfix.c */
#define PW 512
#define PH 256
static int lump(const char*file,const char*name,unsigned char*to,int want){FILE*f=fopen(file,"rb");unsigned char h[12],d[16*64];int n,o,i,k,got=0;char u[9]={0};if(!f)return 0;strncpy(u,name,8);
#define L4(p) ((p)[0]|(p)[1]<<8|(p)[2]<<16|(int)((unsigned)(p)[3]<<24))
	if(fread(h,1,12,f)==12&&!memcmp(h+1,"WAD",3)){n=L4(h+4);o=L4(h+8);
		if(n>0&&n<20000&&!fseek(f,o,SEEK_SET))for(i=0;i<n&&!got;i+=64){int m=n-i<64?n-i:64;if(fread(d,16,m,f)!=(size_t)m)break;
			for(k=0;k<m;k++)if(!memcmp(d+16*k+8,u,8)){int at=L4(d+16*k),len=L4(d+16*k+4);got=len>=want&&!fseek(f,at,SEEK_SET)&&fread(to,1,want,f)==(size_t)want;if(!got)i=n;break;}}}
	fclose(f);return got;}
static int page(unsigned short*px,const char*dir,int dk){char a[300],b[300];static unsigned char pal[768];unsigned char*t=malloc(64000);int x,y,i,ok;if(!t)return 0;
	snprintf(a,sizeof a,"%shexen.wad",dir);snprintf(b,sizeof b,"%shexdd.wad",dir);
	ok=lump(a,"PLAYPAL",pal,768)&&((dk&&lump(b,"TITLE",t,64000))||lump(a,"TITLE",t,64000));
	if(ok)for(y=0;y<PH;y++){int fy=y*(199*256)/(PH-1),y0=fy>>8,wy=fy&255,y1=y0<199?y0+1:y0;for(x=0;x<PW;x++){int fx=x*(319*256)/(PW-1),x0=fx>>8,wx=fx&255,x1=x0<319?x0+1:x0,c[3];
		const unsigned char*p=pal+3*t[y0*320+x0],*q=pal+3*t[y0*320+x1],*r=pal+3*t[y1*320+x0],*s=pal+3*t[y1*320+x1];
		for(i=0;i<3;i++)c[i]=((p[i]*(256-wx)+q[i]*wx)*(256-wy)+(r[i]*(256-wx)+s[i]*wx)*wy)>>16;
		*px++=(unsigned short)(c[0]>>3<<11|c[1]>>2<<5|c[2]>>3);}}
	free(t);return ok;}
unsigned hx_loadtex;
#define tex hx_loadtex
void hx_LoadOpen(const char*dir,int dk){unsigned short*p=calloc(PW*PH,2);if(!p)return;
	if(page(p,dir,dk)){glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);hx_Tex565(PW,PH,p);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);}
	free(p);}
static void quad(float x,float y,float w,float h){glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2f(x,y);glTexCoord2f(1,0);glVertex2f(x+w,y);glTexCoord2f(1,1);glVertex2f(x+w,y+h);glTexCoord2f(0,1);glVertex2f(x,y+h);glEnd();}
void hx_LoadDraw(int percent){glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,320,200,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
	glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);glDisable(GL_FOG);glDisable(GL_SCISSOR_TEST);glColor4f(1,1,1,1);
	if(tex){glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,tex);quad(0,0,320,200);}
	glDisable(GL_TEXTURE_2D);glColor4f(.13f,.05f,.04f,1);quad(80,190,160,3);if(percent>100)percent=100;if(percent>0){glColor4f(.69f,.09f,.06f,1);quad(80,190,1.6f*percent,3);}glColor4f(1,1,1,1);}
void hx_LoadClose(void){if(tex)glDeleteTextures(1,&tex);tex=0;}
