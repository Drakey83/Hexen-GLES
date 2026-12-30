/* Runs the same game and glfix.c on the PC, with no window: Mesa's OpenGL ES 1.
   HX_KEYS="tic:key[+hold],..."  HX_SHOTS="tic,tic,..."  HX_END=tic  HX_OUT=folder.  Time is counted, not measured. */
#include "h2stdinc.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <GL/gl.h>
#include "h2def.h"
#include "r_local.h"
#include "ogl_def.h"
#include "p_local.h"
#include "soundst.h"
#include "st_start.h"
#include "SDL.h"
#include "hx_lvl.h"
#include "hx_tex.h"
#include "hx_dk.h"
#include "hx_again.h"
#include <sys/mman.h>
int hx_loadsteps;static int loading,round_;static void* E[4];
#include <sys/stat.h>
int hx_SongOpen(const char*n){printf("song %s\n",n);return 1;}void hx_SongPlay(int l){}void hx_SongStop(void){}void hx_SongPause(int o){}void hx_SongVolume(int v){}
typedef void *P;
P eglGetPlatformDisplay(int,P,const void*);int eglInitialize(P,int*,int*);int eglBindAPI(unsigned);int eglChooseConfig(P,const int*,P*,int,int*);
int eglDestroyContext(P,P);P eglCreatePbufferSurface(P,P,const int*);P eglCreateContext(P,P,P,const int*);int eglMakeCurrent(P,P,P,P);int eglGetError(void);
#undef glReadPixels
void glReadPixels(int,int,int,int,unsigned,unsigned,void*);void glFinish(void);
extern int hx_landscape,hx_panel_w,hx_panel_h;extern boolean MenuActive;extern doomcom_t *doomcom;void I_ShutdownGraphics(void);
int screenWidth,screenHeight,maxTexSize=1024,ratioLimit,test3dfx,DisplayTicker,UpdateState,ticcount;boolean useexterndriver,mousepresent=1,joystickpresent;
static int up,calls,now,frames;static struct timespec w0;
static int prev=-1;static int shot(int t){char*s=getenv("HX_SHOTS");while(s&&*s){{int q=atoi(s);if(q>prev&&q<=t){prev=t;return 1;}}s=strchr(s,',');if(s)s++;}return 0;}
/* HX_FILL=1: how many screens full of points each part of a picture draws */
void glGenQueries(int,unsigned*);void glBeginQuery(unsigned,unsigned);void glEndQuery(unsigned);void glGetQueryObjectuiv(unsigned,unsigned,unsigned*);
void hx_Step(const char*s){static unsigned q;static const char*at;static struct{const char*n;double t;}p[14];static int on=-1,fr;unsigned v;int i;if(on<0)on=getenv("HX_FILL")!=NULL;if(!on||gamestate!=GS_LEVEL)return;
	if(!q)glGenQueries(1,&q);if(at){glEndQuery(0x8914);glGetQueryObjectuiv(q,0x8866,&v);for(i=0;i<13&&p[i].n&&p[i].n!=at;i++);p[i].n=at;p[i].t+=v/307200.0;}
	if(!strcmp(s,"game")&&++fr==8){printf("fill:");for(i=0;i<14&&p[i].n;i++)printf(" %s %.2f",p[i].n,p[i].t/fr),p[i].t=0;printf("; at %d %d, lights %d\n",players[0].mo->x>>16,players[0].mo->y>>16,hx_nlights);fr=0;}
	at=s;glBeginQuery(0x8914,q);}
void I_WaitVBL(int n){(void)n;}
void I_SetPalette(byte*p){(void)p;}
extern int hx_mdlthings,hx_mdltris;static int most;
static void save(int t){unsigned char*b=malloc(hx_panel_w*hx_panel_h*4);char n[300];FILE*f;int x,y;glFinish();glReadPixels(0,0,hx_panel_w,hx_panel_h,GL_RGBA,GL_UNSIGNED_BYTE,b);
	snprintf(n,sizeof n,"%s/shot%05d.ppm",getenv("HX_OUT")?getenv("HX_OUT"):".",t+10000*round_);f=fopen(n,"wb");fprintf(f,"P6 %d %d 255\n",screenWidth,screenHeight);
	for(y=0;y<screenHeight;y++)for(x=0;x<screenWidth;x++){int px=x,py=screenHeight-1-y;if(hx_landscape==2){px=screenHeight-1-y;py=hx_panel_h-1-x;}else if(hx_landscape==1){px=y;py=x;}
		fwrite(b+(py*hx_panel_w+px)*4,1,3,f);}
	fclose(f);free(b);printf("[shot %d, frame %d, gl error 0x%x, map %d, state %d; walls %d, floors %d, own %d; texture files %d, %d KB; in 3D %d things, %d triangles]\n",t,frames,glGetError(),gamemap,gamestate,hx_usedwalls,hx_usedflats,hx_ownwalls,hx_texfiles,hx_texkb,hx_mdlthings,hx_mdltris);}
void I_Update(void){static int last=-1;if(!up)return;hx_Step("swap");{extern int hx_calls;static int most;HX_PatchesReady();if(hx_calls>most)printf("calls: %d at tic %d\n",most=hx_calls,now);hx_calls=0;}frames++;if(now!=last&&shot(now)){last=now;save(now);}if(hx_mdltris>most)most=hx_mdltris;hx_mdlthings=hx_mdltris=0;UpdateState=I_NOUPDATE;hx_Step("game");}
int I_GetTime(void){if(++calls>=3){calls=0;now++;}ticcount=now;if(getenv("HX_END")&&now>=atoi(getenv("HX_END")))I_Quit();return ticcount;}
void I_StartupJoystick(void){}void I_StartFrame(void){}void I_CheckExternDriver(void){}void I_NetCmd(void){I_Error("I_NetCmd");}
/* HX_AT="x,y,angle": stand there from tic 15 on */
static void at_(const char*w){int x,y,a=0;mobj_t*p=players[0].mo;if(sscanf(w,"%d,%d,%d",&x,&y,&a)<2)return;P_TeleportMove(p,x<<16,y<<16);p->z=p->floorz;p->angle=a*(ANG45/45);players[0].viewheight=48<<16;}
/* HX_NEAR="WLTR": at tic 15 stand in front of the first such thing; "SKY": in the largest place under the sky, looking level */
static void near_(const char*w){int i,k,n=0,sky=!strcmp(w,"SKY");mobj_t*m,*p=players[0].mo;int want=getenv("HX_NTH")?atoi(getenv("HX_NTH")):0;
	for(i=0;i<numsectors;i++){sector_t*s=&sectors[i];if(sky&&s->ceilingpic==skyflatnum&&s->linecount>8&&n++==want&&P_TeleportMove(p,s->soundorg.x,s->soundorg.y))goto ok;
		if(!sky)for(m=s->thinglist;m;m=m->snext)if(!strncasecmp(sprnames[m->sprite],w,4)&&n++>=want)for(k=0;k<16;k++){angle_t a=k*0x10000000u;int d=getenv("HX_DIST")?atoi(getenv("HX_DIST")):110,x=m->x+d*finecosine[a>>ANGLETOFINESHIFT],y=m->y+d*finesine[a>>ANGLETOFINESHIFT];
			subsector_t*q=R_PointInSubsector(x,y);if(abs(q->sector->floorheight-m->z)>(110<<16)||q->sector->ceilingheight-q->sector->floorheight<(64<<16)||!P_CheckPosition(p,x,y)||!P_TeleportMove(p,x,y))continue;
			p->z=p->floorz;if(!P_CheckSight(p,m))continue;p->angle=a+ANG180;players[0].lookdir=(int)(((m->z+m->height/2-p->z-(48<<16))>>16)*110/d);goto ok2;}}
	printf("near: no %s\n",w);return;
ok:	if(getenv("HX_ANG"))p->angle=atoi(getenv("HX_ANG"))*(ANG45/45);
ok2:	p->z=p->floorz;players[0].viewheight=48<<16;printf("near: %s at %d %d\n",w,p->x>>16,p->y>>16);}
/* HX_GAL="state,state,...": one picture each: the 3D model and the flat sprite, from the front and turned */
extern const void*hx_flat2[2];
static void gallery(void){static mobj_t*g[4];static int k=-1,t0;static char*s;player_t*p=&players[0];int i,st,d,h;extern fixed_t*spritetopoffset;
	if(!s)s=getenv("HX_GAL");if(now<t0+4)return;if(k>=0){if(k<9999)save(k);s=strchr(s,',');if(!s||!s[1])I_Quit();s++;}
	if(k<0){int a,j,q,best=0,bx=0,by=0;angle_t ba=0;for(i=0;i<numsectors;i++){sector_t*z=&sectors[i];z->lightlevel=255;z->special=0;
			for(a=0;a<16;a++){angle_t b=a*0x10000000u;int c=finecosine[b>>ANGLETOFINESHIFT],n=finesine[b>>ANGLETOFINESHIFT],ok=1;if(z->ceilingheight-z->floorheight<(150<<16))break;	/* somewhere flat and wide */
				for(j=0;j<=6&&ok;j++)for(q=-1;q<=1;q++)if(R_PointInSubsector(z->soundorg.x+j*70*c-q*j*32*n,z->soundorg.y+j*70*n+q*j*32*c)->sector->floorheight!=z->floorheight)break;else ok++;
				if(ok>best&&P_TeleportMove(p->mo,z->soundorg.x,z->soundorg.y)){best=ok;bx=z->soundorg.x;by=z->soundorg.y;ba=b;}}}
		P_TeleportMove(p->mo,bx,by);p->mo->angle=ba;p->mo->z=p->mo->floorz;p->viewheight=48<<16;printf("gallery: %d of 21\n",best);}
	for(i=0;i<NUMPSPRITES;i++)p->psprites[i].state=NULL;
	st=atoi(s);if(st<1||st>=NUMSTATES)I_Quit();k=st;t0=now;
	h=70;if(strchr(s,':')&&(!strchr(s,',')||strchr(s,':')<strchr(s,',')))h=atoi(strchr(s,':')+1);d=h<25?60:h*24/10;if(d>230)d=230;p->lookdir=0;p->mo->momx=p->mo->momy=0;p->cheats|=CF_GODMODE;
	for(i=0;i<4;i++){angle_t a=p->mo->angle;int c=finecosine[a>>ANGLETOFINESHIFT],n=finesine[a>>ANGLETOFINESHIFT],o=(3-2*i)*d*20/100,x=p->mo->x+d*c-o*n,y=p->mo->y+d*n+o*c;
		if(g[i])P_RemoveMobj(g[i]);g[i]=P_SpawnMobj(x,y,ONFLOORZ,MT_ZBARREL);g[i]->flags=MF_NOBLOCKMAP|MF_NOGRAVITY;g[i]->flags2=0;{spriteframe_t*f=&sprites[states[st].sprite].spriteframes[states[st].frame&FF_FRAMEMASK];int q=48-(spritetopoffset[f->lump[0]]>>16)+h/2;g[i]->z=p->mo->floorz+(q<<16)*(h<64);}g[i]->state=&states[st];g[i]->sprite=states[st].sprite;g[i]->frame=states[st].frame;g[i]->tics=-1;g[i]->angle=a+ANG180+(i&2?ANG45+ANG45/2:0);if(getenv("HX_ROUND"))g[i]->angle=R_PointToAngle2(x,y,p->mo->x,p->mo->y)+i*ANG90;}
	if(!getenv("HX_ROUND")){hx_flat2[0]=g[1];hx_flat2[1]=g[3];}	/* HX_ROUND=1: the model four times, turned 0, 90, 180, 270 */}
void I_StartTic(void){static int done[256],sent[256],nd;if(getenv("HX_GAL")&&now>=20&&gamestate==GS_LEVEL){gallery();return;}if(now>=15&&gamestate==GS_LEVEL&&!nd){nd=1;if(getenv("HX_NEAR"))near_(getenv("HX_NEAR"));if(getenv("HX_AT"))at_(getenv("HX_AT"));}if(getenv("HX_LOOK")&&gamestate==GS_LEVEL)players[0].lookdir=atoi(getenv("HX_LOOK"));char*s=getenv(round_>1?"HX_KEYS3":round_?"HX_KEYS2":"HX_KEYS");int i=0;
	while(s&&*s&&i<128){int t,k,h=3;char*q;t=strtol(s,&q,0);k=strtol(q+1,&q,0);if(*q=='+')h=strtol(q+1,&q,0);
		if(now>=t&&!done[i]){event_t e={ev_keydown,k,0,0};if(k==134)k=hx_PadMiddle();e.data1=sent[i]=k;done[i]=1;H2_PostEvent(&e);}
		if(now>=t+h&&done[i]==1){event_t e={ev_keyup,sent[i],0,0};done[i]=2;H2_PostEvent(&e);}
		i++;s=strchr(q,',');if(s)s++;}}
static void gfxup(void){int loadme=0;int at[]={0x3033,1,0x3040,8,0x3024,8,0x3023,8,0x3022,8,0x3021,8,0x3025,16,0x3038},n=0,a,b,pb[]={0x3057,480,0x3056,640,0x3038},ca[]={0x3038};P d,c,s,x;
	char*o=getenv("HX_ORIENT");{extern int mipmapping;if(getenv("HX_MIP"))mipmapping=atoi(getenv("HX_MIP"));}{extern int hx_md2cull;if(getenv("HX_CULL"))hx_md2cull=atoi(getenv("HX_CULL"));}{extern int hx_md2thin;if(getenv("HX_THIN"))hx_md2thin=atoi(getenv("HX_THIN"));}if(getenv("HX_LEVELS"))hx_levels=atoi(getenv("HX_LEVELS"));if(getenv("HX_TEX"))hx_textures=atoi(getenv("HX_TEX"));if(o)hx_landscape=atoi(o);screenWidth=hx_landscape?640:480;screenHeight=hx_landscape?480:640;
	d=eglGetPlatformDisplay(0x31DD,0,0);if(!eglInitialize(d,&a,&b))I_Error("egl 0x%x",eglGetError());eglBindAPI(0x30A2);eglChooseConfig(d,at,&c,1,&n);if(!n)I_Error("no config");
	s=eglCreatePbufferSurface(d,c,pb);x=eglCreateContext(d,c,0,ca);printf("surface %p context %p err 0x%x\n",s,x,eglGetError());if(!eglMakeCurrent(d,s,s,x))I_Error("current 0x%x",eglGetError());
	E[0]=d;E[1]=s;E[2]=c;E[3]=x;glViewport(0,0,screenWidth,screenHeight);(void)loadme;}
void I_InitGraphics(void){char*o=getenv("HX_ORIENT");hx_landscape=o?atoi(o):hx_landscape;printf("loading steps: %d\n",hx_loadsteps);loading=0;hx_LoadClose();
	up=1;printf("3D: %s, %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));glViewport(0,0,screenWidth,screenHeight);OGL_InitRenderer();{void hx_SetOld(int);if(getenv("HX_OLD"))hx_SetOld(atoi(getenv("HX_OLD")));}glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
void I_ShutdownGraphics(void){if(up){up=0;OGL_ResetData();OGL_ResetLumpTexData();}}
void I_Init(void){S_Init();S_Start();}
void I_Shutdown(void){S_ShutDown();I_ShutdownGraphics();}
void I_Error(const char*e,...){va_list a;va_start(a,e);printf("ERROR: ");vprintf(e,a);printf("\n");va_end(a);fflush(stdout);_exit(1);}
void hx_Loading(void){hx_loadsteps++;if(loading){int l=hx_landscape;hx_landscape=screenWidth==640;hx_LoadDraw(hx_loadsteps*100/54);if(getenv("HX_LOADSHOT")&&hx_loadsteps==atoi(getenv("HX_LOADSHOT")))save(9000);hx_landscape=l;}}
void hx_MakeDir(const char*p){mkdir(p,0777);}
static byte*zone;static void begin(int dk);void*hx_KeepAlloc(int n){void*p=mmap(0,n,3,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);return p==MAP_FAILED?0:p;}
void I_Quit(void){printf("end: tic %d, %d frames, at most %d model triangles\n",now,frames,most);
	if(hx_restart){void*k[4];int dk=!hx_dk,r=round_+1,i;printf("start again: %s\n",dk?"Deathkings":"Hexen");M_SaveDefaults();hx_LoadOpen(waddir,dk);glViewport(0,0,screenWidth,screenHeight);hx_LoadDraw(0);save(8000);S_ShutDown();I_ShutdownGraphics();printf("textures left over: %d\n",hx_CleanGL(hx_loadtex));W_CloseAll();unsigned tx=hx_loadtex;free(zone);for(i=0;i<4;i++)k[i]=E[i];
		if(hx_KeepRestore()){for(i=0;i<4;i++)E[i]=k[i];hx_loadtex=tx;hx_TexThere(tx);round_=r;begin(dk);}}
	fflush(stdout);_exit(0);}
byte*I_ZoneBase(int*size){*size=8<<20;return zone=malloc(*size);}
byte*I_AllocLow(int n){return malloc(n);}
void I_InitNetwork(void){doomcom=calloc(1,sizeof*doomcom);doomcom->id=DOOMCOM_ID;doomcom->numplayers=doomcom->numnodes=1;doomcom->ticdup=1;netgame=false;}
int SDL_OpenAudio(SDL_AudioSpec*d,SDL_AudioSpec*o){return -1;}void SDL_CloseAudio(void){}void SDL_PauseAudio(int p){}void SDL_LockAudio(void){}void SDL_UnlockAudio(void){}
static void begin(int dk){static char b[300],s[300];static const char*av[2]={"hexen","-dk"};char*o=getenv("HX_ORIENT");
	if(!myargc){myargc=1+dk;myargv=av;}else dk=M_CheckParm("-dk")!=0;
	snprintf(b,sizeof b,"%s/",getenv("HX_BASE")?getenv("HX_BASE"):"wad");waddir=b;snprintf(s,sizeof s,"%s/",getenv("HX_OUT")?getenv("HX_OUT"):".");basePath=s;
	if(o)hx_landscape=atoi(o);if(!E[0])gfxup();else{screenWidth=hx_landscape?640:480;screenHeight=hx_landscape?480:640;glViewport(0,0,screenWidth,screenHeight);}if(!hx_loadtex)hx_LoadOpen(b,dk);loading=1;H2_Main();}
int main(int c,char**v){setvbuf(stdout,NULL,_IOLBF,0);hx_KeepStart();myargc=c;myargv=(const char**)v;begin(0);return 0;}
