/* A speed test that runs by itself: when bench.txt lies next to the program, level 4 stands still and turns round once, at two places, for each line below,
   each time with something left out, and hexengles.log says how long each part of a picture took. bench.txt is deleted at the start, so it runs once.
   With "play 4" in it there is no test: the game starts in level 4, once. */
#include "h2stdinc.h"
#include <windows.h>
#include <stdio.h>
#include "h2def.h"
#include "r_local.h"
#include "hx_lvl.h"
#include "p_local.h"
extern int hx_small,hx_off,hx_steps,hx_calls,hx_md2dist,hx_frozen;extern boolean MenuActive;void I_Shutdown(void);void hx_PartsReset(void);void hx_Parts(int);void hx_SaveLog(void);
int hx_bench;
#define LEN 3000
#define BAR 1
#define SKY 2
#define THINGS 4
#define WEAPON 8
#define WALLS 16
#define SOLID 32	/* leave out the solid parts of the status bar's pictures, or their edges */
#define EDGE 64
#define CHIP 128	/* wait for the chip right after the swap: "chip" in the log is then its whole time */
#define ALONE (SKY|THINGS|WEAPON|WALLS|CHIP)
#define PIECES 512	/* the status bar piece by piece, as before */
static struct{const char*n;int place,off,light,corona,md2,small,dist;}sg[]={
#define PLACE(p) {"all",p,0,2,1,1,0},{"no moving light",p,0,0,1,1,0},{"no glows",p,0,2,0,1,0},{"far things flat",p,0,2,1,1,0,250},{"all things flat",p,0,2,1,0,0},{"no things",p,THINGS,2,1,1,0},{"no bar",p,BAR,2,1,1,0},{"small picture",p,0,2,1,1,1}
	PLACE(0),PLACE(1)};
static const int at[2][2]={{531,904},{687,1222}};
#define NS (int)(sizeof sg/sizeof*sg)
int hx_BenchStart(const char*base){WCHAR w[MAX_PATH];char s[MAX_PATH];snprintf(s,sizeof s,"%sbench.txt",base);MultiByteToWideChar(CP_ACP,0,s,-1,w,MAX_PATH);if(GetFileAttributesW(w)==0xffffffff)return 0;
	{FILE*f=fopen(s,"r");int k=0;if(f){if(fscanf(f,"play %d",&k)!=1)k=0;fclose(f);}DeleteFileW(w);if(k>=1&&k<=31)return -k;}
	return hx_bench=1;}
/* after every frame */
void hx_BenchFrame(void){static int hist[13];static LARGE_INTEGER lq,qf;LARGE_INTEGER q;static int s=-1,frames,keep[4],calls,wait;static DWORD t0,worst,last;DWORD t=GetTickCount();mobj_t*o=players[consoleplayer].mo;
	if(!hx_bench)return;if(!qf.QuadPart)QueryPerformanceFrequency(&qf);QueryPerformanceCounter(&q);if(gamestate!=GS_LEVEL||!o){t0=0;return;}{static DWORD aw;if(t-aw>5000){aw=t;SystemIdleTimerReset();keybd_event(0,0,4,0);}}	/* nobody touches a button: keep the device and its light on */
	MenuActive=false;players[consoleplayer].cheats|=CF_GODMODE;
	if(s<0){if(!t0)t0=t;if(t-t0<4000)return;keep[0]=hx_dynlight;keep[1]=hx_coronas;keep[2]=hx_md2;keep[3]=hx_md2dist;hx_frozen=1;}
	else{if(wait){if(t-t0<500)return;wait=0;t0=last=t;frames=calls=0;worst=0;lq=q;memset(hist,0,sizeof hist);hx_PartsReset();return;}	/* half a second to settle */
		{int k=(int)((q.QuadPart-lq.QuadPart)*1000/qf.QuadPart/5);lq=q;hist[k<0?0:k>12?12:k]++;}
		frames++;calls+=hx_calls;if(t-last>worst)worst=t-last;last=t;if(t-t0<LEN){o->angle=(angle_t)((t-t0)*(4294967295u/LEN));return;}
		printf("bench %d, place %d, %s: %d frames in %lu ms, %lu.%lu ms each, worst %lu; %d calls\n",s,sg[s].place,sg[s].n,frames,(unsigned long)(t-t0),(unsigned long)((t-t0)*10/frames/10),(unsigned long)((t-t0)*10/frames%10),(unsigned long)worst,calls/frames);{int k;printf("  pictures taking 0-5 ms, 5-10 and so on:");for(k=0;k<13;k++)printf(" %d",hist[k]);printf("\n");}hx_Parts(frames);hx_SaveLog();}
	if(++s>=NS){hx_bench=0;hx_small=hx_off=0;hx_dynlight=keep[0];hx_coronas=keep[1];hx_md2=keep[2];hx_md2dist=keep[3];printf("bench done\n");hx_SaveLog();I_Shutdown();
		MessageBoxW(NULL,L"The speed test is done.\n\nNow run HexenGet once more: it sends the result to the PC.",L"Hexen GLES",MB_OK|MB_TOPMOST|MB_SETFOREGROUND);ExitProcess(0);}
	if(!s||sg[s].place!=sg[s-1].place){const int*a=at[sg[s].place];int ok=P_TeleportMove(o,a[0]*FRACUNIT,a[1]*FRACUNIT);o->z=o->floorz;players[consoleplayer].viewz=o->z+players[consoleplayer].viewheight;printf("place %d: %s\n",sg[s].place,ok?"there":"in the way");}
	printf("part %d, %s\n",s+1,sg[s].n);hx_SaveLog();
	hx_dynlight=sg[s].light;hx_coronas=sg[s].corona;hx_md2=sg[s].md2;hx_small=sg[s].small;hx_md2dist=sg[s].dist?sg[s].dist:keep[3];hx_off=sg[s].off;
	{static char msg[60];snprintf(msg,sizeof msg,"SPEED TEST %d OF %d: PLEASE WAIT",s+1,NS);P_SetMessage(&players[consoleplayer],msg,true);}
	hx_steps=20;wait=1;t0=t;}
