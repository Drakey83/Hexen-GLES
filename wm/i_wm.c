/* Windows Mobile 5 side of the game: start, window, 3D surface, keys, stylus, clock. */
#include "h2stdinc.h"
#include <windows.h>
#include <aygshell.h>
#include <GL/gl.h>
#include "h2def.h"
#include "r_local.h"
#include "ogl_def.h"
#include "soundst.h"
#include "st_start.h"
#include "hx_tex.h"
#include "hx_keys.h"
typedef void *EGLDisplay,*EGLSurface,*EGLContext,*EGLConfig;
EGLDisplay eglGetDisplay(void*);int eglInitialize(EGLDisplay,int*,int*);int eglChooseConfig(EGLDisplay,const int*,EGLConfig*,int,int*);
EGLSurface eglCreateWindowSurface(EGLDisplay,EGLConfig,HWND,const int*);EGLContext eglCreateContext(EGLDisplay,EGLConfig,EGLContext,const int*);
int eglMakeCurrent(EGLDisplay,EGLSurface,EGLSurface,EGLContext);int eglSwapBuffers(EGLDisplay,EGLSurface);int eglDestroyContext(EGLDisplay,EGLContext);
int eglDestroySurface(EGLDisplay,EGLSurface);int eglTerminate(EGLDisplay);int eglGetError(void);
extern boolean MenuActive,inventory;extern int hx_landscape,hx_panel_w,hx_panel_h;extern void I_ShutdownGraphics(void);extern doomcom_t *doomcom;
int screenWidth=640,screenHeight=480,maxTexSize=256,ratioLimit=0,test3dfx=0,DisplayTicker=0,UpdateState,ticcount;
boolean useexterndriver,mousepresent=1,joystickpresent;
int hx_BenchStart(const char*);void hx_BenchFrame(void);
static HINSTANCE inst;static HWND win;static HMODULE gx;static EGLDisplay dpy;static EGLSurface surf;static EGLContext ctx;static int up;static DWORD t0;static char base[MAX_PATH];

void I_WaitVBL(int n){if(up)Sleep(n*16);}
void I_SetPalette(byte*p){(void)p;}
/* the first pictures of a level, and the first after each change of the speed test: every step at once in the log, so a crash shows where it was */
int hx_steps=0;static struct{const char*n;unsigned t;}part[14];static LARGE_INTEGER pf;	/* and how long each part of a picture takes, for the line every 10 seconds */
void hx_Step(const char*s){static int map=-1,at=-1;static LARGE_INTEGER l;LARGE_INTEGER q;int i;if(gamestate!=GS_LEVEL){at=-1;return;}
	if(!pf.QuadPart)QueryPerformanceFrequency(&pf);QueryPerformanceCounter(&q);if(at>=0)part[at].t+=(unsigned)(q.QuadPart-l.QuadPart);l=q;
	for(i=0;i<13&&part[i].n&&part[i].n!=s&&strcmp(part[i].n,s);i++);part[i].n=s;at=i;
	if(map!=gamemap){map=gamemap;hx_steps=40;}if(hx_steps>0){hx_steps--;printf("step %s\n",s);fflush(stdout);}}
unsigned hx_SoundMs(void);
void hx_PartsReset(void){int i;for(i=0;i<14;i++)part[i].t=0;}
void hx_Parts(int n){int i;static unsigned snd;unsigned m=hx_SoundMs();mobj_t*o=players[consoleplayer].mo;extern int hx_nlights,hx_usedwalls,hx_usedflats;extern unsigned hx_mdlpts,hx_mdlcalls;if(n<1||!pf.QuadPart)return;
	printf("  at %d %d; hundredths of a ms a picture:",o?o->x>>16:0,o?o->y>>16:0);for(i=0;i<14&&part[i].n;i++){printf(" %s %u,",part[i].n,(unsigned)((unsigned long long)part[i].t*100000/pf.QuadPart/n));part[i].t=0;}
	printf(" sound %u; walls %d, floors %d, lights %d",(m-snd)*100/n,hx_usedwalls,hx_usedflats,hx_nlights);snd=m;printf("; models a picture: %u pieces, %u corners",hx_mdlcalls/n,hx_mdlpts/n);hx_mdlpts=hx_mdlcalls=0;
	{SYSTEM_POWER_STATUS_EX p;memset(&p,0,sizeof p);if(GetSystemPowerStatusEx(&p,FALSE))printf("; %s, battery %d%%",p.ACLineStatus==1?"on the cable":"on the battery",p.BatteryLifePercent);}printf("%s\n",demoplayback?"; demo":"");}
/* hexengles.log gets a line every 10 seconds of play: how fast it went, what it drew, what memory is left */
extern int hx_mdlthings,hx_mdltris;
static void speed(DWORD a,DWORD b){static DWORD start,last,slow,swap;static int n,map=-1,things,tris;MEMORYSTATUS m;
	if(gamestate!=GS_LEVEL||MenuActive||paused||map!=gamemap){map=gamestate==GS_LEVEL?gamemap:-1;start=last=b;n=things=tris=0;slow=swap=0;{extern unsigned hx_mdlpts,hx_mdlcalls;int i;hx_mdlpts=hx_mdlcalls=0;for(i=0;i<14;i++)part[i].t=0;}return;}
	n++;swap+=b-a;if(b-last>slow)slow=b-last;last=b;if(hx_mdlthings>things)things=hx_mdlthings;if(hx_mdltris>tris)tris=hx_mdltris;
	if(b-start<10000)return;m.dwLength=sizeof m;GlobalMemoryStatus(&m);
	printf("speed: map %d, %lu.%lu frames a second, slowest %lu ms, waiting for the 3D chip %lu%%; models at most %d, %d triangles; free %lu KB, own %lu KB\n",map,(unsigned long)(n*10000u/(b-start))/10,(unsigned long)(n*10000u/(b-start))%10,
		(unsigned long)slow,(unsigned long)(swap*100/(b-start)),things,tris,(unsigned long)m.dwAvailPhys/1024,(unsigned long)m.dwAvailVirtual/1024);hx_Parts(n);fflush(stdout);
	start=last=GetTickCount();n=things=tris=0;slow=swap=0;}
/* speed test: the 3D picture only as large as the view, in a window of its own beside the status bar's strip; 1: it worked */
/* the log so far onto the card: what is only flushed is lost when the device is reset */
static char logn[MAX_PATH];
void hx_SaveLog(void){WCHAR w[MAX_PATH];HANDLE h;fflush(stdout);freopen(logn,"a",stdout);MultiByteToWideChar(CP_ACP,0,logn,-1,w,MAX_PATH);
	h=CreateFileW(w,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);if(h!=INVALID_HANDLE_VALUE){FlushFileBuffers(h);CloseHandle(h);}}
void I_Update(void){if(up&&UpdateState!=I_NOUPDATE){DWORD a;HX_PatchesReady();hx_Step("swap");a=GetTickCount();eglSwapBuffers(dpy,surf);if(hx_off&128){void hx_WaitChip(void);hx_Step("chip");hx_WaitChip();}hx_Step("game");UpdateState=I_NOUPDATE;speed(a,GetTickCount());hx_BenchFrame();{extern int hx_calls;hx_calls=0;}hx_mdlthings=hx_mdltris=0;}}
int I_GetTime(void){ticcount=(int)((unsigned long long)(GetTickCount()-t0)*35/1000);return ticcount;}
void I_StartupJoystick(void){}
void I_StartFrame(void){}
void I_CheckExternDriver(void){useexterndriver=false;}
void I_NetCmd(void){I_Error("I_NetCmd when not in netgame");}

/* Keys keep HereticGLES's numbers: 193-196 the four buttons, 197/198 the side ones, 134 the pad's middle. */
static int xlate(int vk){
	static const int pad[4]={KEY_LEFTARROW,KEY_UPARROW,KEY_RIGHTARROW,KEY_DOWNARROW};
	if(vk>=VK_LEFT&&vk<=VK_DOWN)return pad[(vk-VK_LEFT+(hx_landscape==2?3:hx_landscape==1?1:0))&3];
	if(vk==195||vk==VK_ESCAPE)return KEY_ESCAPE;
	if(vk==196)return KEY_TAB;
	if(vk==134||vk==VK_RETURN)return hx_PadMiddle();
	return vk;
}
static void post(evtype_t t,int a,int b,int c){event_t e;e.type=t;e.data1=a;e.data2=b;e.data3=c;H2_PostEvent(&e);}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
	static int px,py,held[256],tap;
	switch(m){
	case WM_KEYDOWN:w&=255;if(!w||w==VK_F24)return 0;{int k=hx_KeyCounts(w,1,GetTickCount());static int said;if((w==134||w==VK_RETURN)&&said<16){said++;printf("key %d at %lu: %s\n",(int)w,(unsigned long)GetTickCount(),k?"counts":"left out");}if(!k)return 0;}if(!held[w])held[w]=xlate(w);post(ev_keydown,held[w],0,0);return 0;
	case WM_KEYUP:w&=255;if(!w||w==VK_F24)return 0;if(!hx_KeyCounts(w,0,GetTickCount()))return 0;post(ev_keyup,held[w]?held[w]:xlate(w),0,0);held[w]=0;return 0;
	case WM_LBUTTONDOWN:px=(short)LOWORD(l);py=(short)HIWORD(l);SetCapture(h);
		{int x=hx_landscape==2?py:hx_landscape==1?hx_panel_h-1-py:px,y=hx_landscape==2?hx_panel_w-1-px:hx_landscape==1?px:py;		/* the status bar's four quarters: the four weapons */
		if(gamestate==GS_LEVEL&&!MenuActive&&y>screenHeight*41/50){tap='1'+x*4/screenWidth;post(ev_keydown,tap,0,0);}}return 0;
	case WM_LBUTTONUP:ReleaseCapture();if(tap){post(ev_keyup,tap,0,0);tap=0;}return 0;
	case WM_MOUSEMOVE:if((w&MK_LBUTTON)&&!tap){int x=(short)LOWORD(l),y=(short)HIWORD(l),dx=x-px,dy=y-py;px=x;py=y;
		if(hx_landscape==2){int t=dx;dx=dy;dy=-t;}else if(hx_landscape==1){int t=dx;dx=-dy;dy=t;}post(ev_mouse,0,dx<<3,-dy<<3);}return 0;
	case WM_PAINT:ValidateRect(h,NULL);return 0;
	case WM_ERASEBKGND:return 1;
	case WM_CLOSE:I_Quit();return 0;
	}
	return DefWindowProcW(h,m,w,l);
}
/* The light stays on and the device awake while the game is in front, also when nobody touches it (its demos, on the battery).
   Asking the power manager for the light (SetPowerRequirement) is granted on the X51v and changes nothing: the light goes by its own times under
   ControlPanel\Backlight. So those are made a day long while the game is in front and put back afterwards. The old ones are kept under
   Software\Hexen GLES until then: if the game never got to put them back, the next start still knows them. */
#define KEEP L"Software\\Hexen GLES"
#define DAY 86400
static const WCHAR*const times[]={L"BatteryTimeout",L"ACTimeout"};
static HANDLE light;static HANDLE(WINAPI*pwset)(PVOID,int,ULONG,PVOID,ULONG);static DWORD(WINAPI*pwrel)(HANDLE);
static DWORD(WINAPI*devget)(PVOID,DWORD,int*);static DWORD(WINAPI*devset)(PVOID,DWORD,int);static void(WINAPI*idle)(void);
static int rget(HKEY k,const WCHAR*n,DWORD*v){DWORD t=0,z=4;return RegQueryValueExW(k,n,NULL,&t,(BYTE*)v,&z)==ERROR_SUCCESS&&t==REG_DWORD&&z==4;}
static int rput(HKEY k,const WCHAR*n,DWORD v){return RegSetValueExW(k,n,0,REG_DWORD,(const BYTE*)&v,4)==ERROR_SUCCESS;}
static void tell(const WCHAR*n){HANDLE e=CreateEventW(NULL,FALSE,FALSE,n);if(e){SetEvent(e);CloseHandle(e);}}
static void lighttimes(int on){HKEY b,s;DWORD v,o,how;int i,done=0;
	if(RegOpenKeyExW(HKEY_CURRENT_USER,L"ControlPanel\\Backlight",0,0,&b)!=ERROR_SUCCESS){printf("light: no times to change\n");return;}
	if(RegCreateKeyExW(HKEY_CURRENT_USER,KEEP,0,NULL,0,0,NULL,&s,&how)!=ERROR_SUCCESS){RegCloseKey(b);printf("light: the old times can't be kept, so they stay\n");return;}
	for(i=0;i<2;i++){
		if(on){if(!rget(b,times[i],&v))continue;
			if(v!=DAY){if(!rput(s,times[i],v))continue;o=v;}else if(!rget(s,times[i],&o))continue;	/* never changed without the old one kept */
			if(rput(b,times[i],DAY)){done++;printf("light: %s was %lu\n",i?"on the cable":"on the battery",(unsigned long)o);}}
		else if(rget(s,times[i],&o)&&rput(b,times[i],o)){RegDeleteValueW(s,times[i]);done++;}}
	RegFlushKey(HKEY_CURRENT_USER);RegCloseKey(s);RegCloseKey(b);
	if(done)tell(L"BackLightChangeEvent");printf("light: %d times %s\n",done,on?"made a day":"put back");}
static void listkey(HKEY r,const WCHAR*n){HKEY k;WCHAR a[64];BYTE d[256];DWORD i,an,dn,t;if(RegOpenKeyExW(r,n,0,0,&k)!=ERROR_SUCCESS)return;printf("%ls:",n);
	for(i=0;i<40;i++){an=64;dn=sizeof d;if(RegEnumValueW(k,i,a,&an,NULL,&t,d,&dn)!=ERROR_SUCCESS)break;if(t==REG_DWORD&&dn==4){DWORD v;memcpy(&v,d,4);printf(" %ls %lu,",a,(unsigned long)v);}}
	printf("\n");RegCloseKey(k);}
static void lighton(int on){static int got,is;HMODULE c;
	if(!got){got=1;if((c=GetModuleHandleW(L"coredll.dll"))){pwset=(void*)GetProcAddressW(c,L"SetPowerRequirement");pwrel=(void*)GetProcAddressW(c,L"ReleasePowerRequirement");
			devget=(void*)GetProcAddressW(c,L"GetDevicePower");devset=(void*)GetProcAddressW(c,L"SetDevicePower");}
		if((c=LoadLibraryW(L"aygshell.dll")))idle=(void*)GetProcAddressW(c,L"SHIdleTimerReset");
		listkey(HKEY_CURRENT_USER,L"ControlPanel\\Backlight");listkey(HKEY_CURRENT_USER,L"ControlPanel\\Power");listkey(HKEY_LOCAL_MACHINE,L"System\\CurrentControlSet\\Control\\Power\\Timeouts");}
	if(on==is)return;is=on;lighttimes(on);
	if(on&&!light&&pwset&&pwrel)light=pwset((PVOID)L"BKL1:",0,1,NULL,0);	/* D0, by name */
	else if(!on&&light){pwrel(light);light=NULL;}}
static void awake(void){static DWORD last,t0;static int front=-1,was=-9;DWORD t=GetTickCount(),pid=0;int f,d=-1;HWND w;if(front>=0&&t-last<5000)return;last=t;
	w=GetForegroundWindow();if(w)GetWindowThreadProcessId(w,&pid);f=w==win||pid==GetCurrentProcessId();
	if(f!=front){front=f;t0=t;lighton(f);printf("%s; light asked for: %s\n",f?"in front":"not in front",light?"yes":"no");fflush(stdout);}
	if(!f)return;
	SystemIdleTimerReset();if(idle)idle();tell(L"PowerManager/ActivityTimer/UserActivity");keybd_event(VK_F24,0,KEYEVENTF_KEYUP|4,0);	/* 4: silent. As if touched; proc leaves the key out */
	if(devget&&devget((PVOID)L"BKL1:",1,&d)==ERROR_SUCCESS&&d!=was){printf("light: D%d after %lu s in front\n",d,(unsigned long)(t-t0)/1000);fflush(stdout);was=d;}
	if(d>0&&devset){DWORD r=devset((PVOID)L"BKL1:",1,0);static int said;if(said<5){said++;printf("light: turned on again, answer %lu\n",(unsigned long)r);fflush(stdout);}}}
void I_StartTic(void){MSG m;if(up)awake();while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}}
void I_StartupMouse(void){}

void I_InitGraphics(void){
	static const int at[]={0x3024,5,0x3023,6,0x3022,5,0x3025,16,0x3038};WNDCLASSW c;EGLConfig cf;int n=0,p,a,b;FARPROC f;
	p=M_CheckParm("-orientation");if(p&&p<myargc-1)hx_landscape=atoi(myargv[p+1]);
	memset(&c,0,sizeof c);c.lpfnWndProc=proc;c.hInstance=inst;c.lpszClassName=L"HexenGLES";RegisterClassW(&c);
	hx_panel_w=GetSystemMetrics(SM_CXSCREEN);hx_panel_h=GetSystemMetrics(SM_CYSCREEN);
	if(hx_panel_w>hx_panel_h)hx_landscape=0;		/* the device is turned already */
	screenWidth=hx_landscape?hx_panel_h:hx_panel_w;screenHeight=hx_landscape?hx_panel_w:hx_panel_h;
	win=CreateWindowExW(WS_EX_TOPMOST,L"HexenGLES",L"Hexen GLES",WS_VISIBLE|WS_POPUP,0,0,hx_panel_w,hx_panel_h,NULL,NULL,inst,NULL);
	if(!win)I_Error("no window: %lu",GetLastError());
	SetForegroundWindow(win);SHFullScreen(win,SHFS_HIDETASKBAR|SHFS_HIDESIPBUTTON|SHFS_HIDESTARTICON);MoveWindow(win,0,0,hx_panel_w,hx_panel_h,FALSE);
	gx=LoadLibraryW(L"gx.dll");if(gx&&(f=GetProcAddressW(gx,L"?GXOpenInput@@YAHXZ")))f();
	dpy=eglGetDisplay(NULL);if(!eglInitialize(dpy,&a,&b))I_Error("eglInitialize 0x%x",eglGetError());
	if(!eglChooseConfig(dpy,at,&cf,1,&n)||n<1)I_Error("eglChooseConfig 0x%x",eglGetError());
	surf=eglCreateWindowSurface(dpy,cf,win,NULL);ctx=eglCreateContext(dpy,cf,NULL,NULL);
	if(!surf||!ctx||!eglMakeCurrent(dpy,surf,surf,ctx))I_Error("3D surface 0x%x",eglGetError());
	up=1;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxTexSize);if(maxTexSize>1024||maxTexSize<256)maxTexSize=1024;
	printf("3D: %s, %s, textures to %d, screen %dx%d\n",glGetString(GL_RENDERER),glGetString(GL_VERSION),maxTexSize,screenWidth,screenHeight);
	glViewport(0,0,screenWidth,screenHeight);OGL_InitRenderer();glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
}
void I_ShutdownGraphics(void){FARPROC f;
	lighton(0);
	if(up){up=0;OGL_ResetData();OGL_ResetLumpTexData();eglMakeCurrent(dpy,NULL,NULL,NULL);eglDestroyContext(dpy,ctx);eglDestroySurface(dpy,surf);eglTerminate(dpy);}
	if(gx){if((f=GetProcAddressW(gx,L"?GXCloseInput@@YAHXZ")))f();FreeLibrary(gx);gx=NULL;}
	if(win){SHFullScreen(win,SHFS_SHOWTASKBAR|SHFS_SHOWSIPBUTTON|SHFS_SHOWSTARTICON);DestroyWindow(win);win=NULL;}
}
void I_Init(void){I_StartupMouse();S_Init();S_Start();t0=GetTickCount();}
void I_Shutdown(void){S_ShutDown();I_ShutdownGraphics();}
void I_Error(const char*e,...){char b[512];WCHAR w[512];va_list a;static int in;va_start(a,e);vsnprintf(b,sizeof b,e,a);va_end(a);b[511]=0;
	printf("ERROR: %s\n",b);fflush(stdout);if(!in){in=1;I_Shutdown();}
	MultiByteToWideChar(CP_ACP,0,b,-1,w,512);MessageBoxW(NULL,w,L"Hexen GLES",MB_OK|MB_ICONERROR|MB_TOPMOST|MB_SETFOREGROUND);ExitProcess(1);}
void I_Quit(void){D_QuitNetGame();M_SaveDefaults();I_Shutdown();printf("closed\n");fflush(stdout);ExitProcess(0);}
byte*I_ZoneBase(int*size){static const int mb[]={8,7,6,5};int i;MEMORYSTATUS m;byte*p;m.dwLength=sizeof m;GlobalMemoryStatus(&m);
	printf("memory free: %lu KB\n",(unsigned long)m.dwAvailPhys/1024);
	for(i=0;i<4;i++)if((p=VirtualAlloc(NULL,mb[i]<<20,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE))){*size=mb[i]<<20;printf("game memory: %d MB\n",mb[i]);return p;}
	I_Error("Not enough free memory. Close other programs and try again.");return NULL;}
byte*I_AllocLow(int n){byte*p=malloc(n);if(!p)I_Error("I_AllocLow: out of memory");return p;}
void I_InitNetwork(void){doomcom=calloc(1,sizeof*doomcom);doomcom->id=DOOMCOM_ID;doomcom->numplayers=doomcom->numnodes=1;doomcom->ticdup=1;netgame=false;}

static void full(const char*n,WCHAR*w){MultiByteToWideChar(CP_ACP,0,n,-1,w,MAX_PATH);for(;*w;w++)if(*w=='/')*w='\\';}
int remove(const char*n){WCHAR w[MAX_PATH];full(n,w);return DeleteFileW(w)?0:-1;}
long filelength(int h){DWORD s=GetFileSize((HANDLE)h,NULL);return s==0xffffffff?-1:(long)s;}

int WINAPI WinMain(HINSTANCE h,HINSTANCE prev,LPWSTR cmd,int show){
	static char line[1024];static const char*av[64];WCHAR w[MAX_PATH];char*s;int n=1;
	if((win=FindWindowW(L"HexenGLES",NULL))){SetForegroundWindow(win);return 0;}
	inst=h;GetModuleFileNameW(NULL,w,MAX_PATH);WideCharToMultiByte(CP_ACP,0,w,-1,base,sizeof base,NULL,NULL);
	if((s=strrchr(base,'\\')))s[1]=0;
	snprintf(logn,sizeof logn,"%shexengles.log",base);freopen(logn,"w",stdout);
	av[0]="hexengles";WideCharToMultiByte(CP_ACP,0,cmd,-1,line,sizeof line,NULL,NULL);
	for(s=strtok(line," ");s&&n<63;s=strtok(NULL," "))av[n++]=s;
	{static char lev[8];int k=hx_BenchStart(base);if(k<0){snprintf(lev,sizeof lev,"%d",-k);av[n++]="-warp";av[n++]=lev;av[n++]="-skill";av[n++]="2";}
	else if(k){av[n++]="-warp";av[n++]="4";av[n++]="-skill";av[n++]="3";av[n++]="-class";av[n++]="2";}}
	myargc=n;myargv=av;waddir=base;basePath=base;t0=GetTickCount();
	printf("Hexen GLES, test build; folder %s\n",base);fflush(stdout);
	H2_Main();return 0;
}
