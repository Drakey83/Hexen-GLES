/* The game's installer for Windows Mobile: fetches the game from the PC (tools/serve_game.py) over the network into <card>\Games\HexenGLES,
   checks every file, fetches only what changed the next time, and sends hexengles.log back. Writes nowhere else.
   With -DTEST it builds on Linux against a folder that stands in for the device. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SUB "Games"
#define DIRNAME "HexenGLES"
#ifndef PORT
#define PORT 8017
#endif
typedef unsigned u32;
static void say(const char*a,const char*b);	/* the two lines on the screen */
static int ask(const char*q);static void tell(const char*q);static int stop;
#ifdef TEST
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <dirent.h>
typedef int SOCK;typedef FILE*HF;
#define closesock close
static const char*troot;
static void full(const char*p,char*o){char*q;snprintf(o,600,"%s%s",troot,p);for(q=o;*q;q++)if(*q=='\\')*q='/';}
static HF fopenw(const char*p){char b[600];full(p,b);return fopen(b,"wb");}static HF fopenr(const char*p){char b[600];full(p,b);return fopen(b,"rb");}
static int fput(HF f,const void*b,int n){return fwrite(b,1,n,f)==(size_t)n;}static int fgetb(HF f,void*b,int n){return fread(b,1,n,f);}static int fdone(HF f){return !fclose(f);}
static int isdir(const char*p){char b[600];struct stat s;full(p,b);return !stat(b,&s)&&S_ISDIR(s.st_mode);}
static long fsize(const char*p){char b[600];struct stat s;full(p,b);return stat(b,&s)||S_ISDIR(s.st_mode)?-1:(long)s.st_size;}
static int mkd(const char*p){char b[600];full(p,b);return isdir(p)||!mkdir(b,0777);}
static int del(const char*p){char b[600];full(p,b);return !unlink(b);}static int ren(const char*a,const char*c){char b[600],d[600];full(a,b);full(c,d);return !rename(b,d);}
static void awake(void){}static u32 freekb(const char*p){return 3000000;}
#else
#include <winsock2.h>
#include <windows.h>
typedef SOCKET SOCK;typedef HANDLE HF;
#define closesock closesocket
static void wide(const char*p,WCHAR*w){MultiByteToWideChar(CP_UTF8,0,p,-1,w,MAX_PATH);w[MAX_PATH-1]=0;}
static HF fopenw(const char*p){WCHAR w[MAX_PATH];HANDLE h;wide(p,w);h=CreateFileW(w,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);return h==INVALID_HANDLE_VALUE?NULL:h;}
static HF fopenr(const char*p){WCHAR w[MAX_PATH];HANDLE h;wide(p,w);h=CreateFileW(w,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);return h==INVALID_HANDLE_VALUE?NULL:h;}
static int fput(HF f,const void*b,int n){DWORD d;return WriteFile(f,b,n,&d,NULL)&&d==(DWORD)n;}
static int fgetb(HF f,void*b,int n){DWORD d;return ReadFile(f,b,n,&d,NULL)?(int)d:-1;}
static int fdone(HF f){FlushFileBuffers(f);return CloseHandle(f);}	/* flushing a file opened to read fails, and does not matter */
static DWORD attr(const char*p){WCHAR w[MAX_PATH];wide(p,w);return GetFileAttributesW(w);}
static int isdir(const char*p){DWORD a=attr(p);return a!=0xffffffff&&a&FILE_ATTRIBUTE_DIRECTORY;}
static long fsize(const char*p){HF f;DWORD s;if(isdir(p)||!(f=fopenr(p)))return -1;s=GetFileSize(f,NULL);CloseHandle(f);return(long)s;}
static int mkd(const char*p){WCHAR w[MAX_PATH];wide(p,w);return isdir(p)||CreateDirectoryW(w,NULL);}
static int del(const char*p){WCHAR w[MAX_PATH];wide(p,w);return DeleteFileW(w);}
static int ren(const char*a,const char*b){WCHAR w[MAX_PATH],x[MAX_PATH];wide(a,w);wide(b,x);return MoveFileW(w,x);}
static void awake(void){SystemIdleTimerReset();}
static u32 freekb(const char*p){WCHAR w[MAX_PATH];ULARGE_INTEGER a,b,c;wide(p,w);return GetDiskFreeSpaceExW(w,&a,&b,&c)?(u32)(a.QuadPart>>10):0;}
#endif
static const char*hosts[]={HOSTS,NULL};static const char*host;static char why[200];
static u32 crct[256];static u32 crc(u32 c,const unsigned char*b,int n){c=~c;while(n--)c=crct[(c^*b++)&255]^c>>8;return ~c;}
static void crcinit(void){u32 i,j,c;for(i=0;i<256;i++){c=i;for(j=0;j<8;j++)c=c&1?0xedb88320^c>>1:c>>1;crct[i]=c;}}
static SOCK dial(const char*h){struct sockaddr_in a;SOCK s=socket(AF_INET,SOCK_STREAM,0);fd_set w;struct timeval t;int ms=20000;
	memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_port=htons(PORT);a.sin_addr.s_addr=inet_addr(h);
#ifdef TEST
	{struct timeval v={20,0};setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&v,sizeof v);}(void)w;(void)t;(void)ms;
	if(connect(s,(void*)&a,sizeof a)){close(s);return -1;}
#else
	{u_long on=1,off=0;fd_set e;ioctlsocket(s,FIONBIO,&on);connect(s,(void*)&a,sizeof a);FD_ZERO(&w);FD_SET(s,&w);FD_ZERO(&e);FD_SET(s,&e);t.tv_sec=6;t.tv_usec=0;
		if(select(0,NULL,&w,&e,&t)<1||!FD_ISSET(s,&w)){closesocket(s);return -1;}ioctlsocket(s,FIONBIO,&off);}	/* no waiting for minutes when the PC is not there */
	(void)ms;
#endif
	return s;}
/* reads with a limit on waiting, so that a lost network ends in a message */
static int rd(SOCK s,char*b,int n){fd_set r;struct timeval t;FD_ZERO(&r);FD_SET(s,&r);t.tv_sec=20;t.tv_usec=0;if(select((int)s+1,&r,NULL,NULL,&t)<1)return -1;return recv(s,b,n,0);}
static int sendall(SOCK s,const char*b,int n){while(n>0){int k=send(s,b,n,0);if(k<=0)return 0;b+=k;n-=k;}return 1;}
/* one request; the answer's length, or -1; what came with the header is in b, *got of it */
static long request(SOCK*so,const char*what,const char*path,const char*body,int blen,char*b,int cap,int*got){char q[900],u[700],*e;int n=0,k,i,j=0;long len;SOCK s;
	for(i=0;path[i]&&j<690;i++){unsigned char c=path[i];if(c=='\\')c='/';if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||strchr("/._-",c))u[j++]=c;else j+=sprintf(u+j,"%%%02X",c);}u[j]=0;
	if((s=dial(host))==(SOCK)-1)return -1;k=sprintf(q,"%s %s HTTP/1.0\r\nHost: %s\r\nContent-Length: %d\r\n\r\n",what,u,host,blen);
	if(!sendall(s,q,k)||(blen&&!sendall(s,body,blen)))goto bad;
	for(;;){k=rd(s,b+n,cap-1-n);if(k<=0)goto bad;n+=k;b[n]=0;if((e=strstr(b,"\r\n\r\n")))break;if(n>=cap-1)goto bad;}
	if(strncmp(b,"HTTP/1.",7)||atoi(b+9)!=200)goto bad;{char*l=strstr(b,"Content-Length: ");if(!l||l>e)goto bad;len=atol(l+16);}
	e+=4;*got=n-(int)(e-b);memmove(b,e,*got);*so=s;return len;
bad:closesock(s);return -1;}
static char*text(const char*path,long*len){static char h[4096];SOCK s;int g;long n=request(&s,"GET",path,NULL,0,h,sizeof h,&g),k;char*b;
	if(n<0||n>4000000||!(b=malloc(n+1))){if(n>=0)closesock(s);return NULL;}if(g>n)g=n;memcpy(b,h,g);k=g;
	while(k<n){int r=rd(s,b+k,n-k);if(r<=0){closesock(s);free(b);return NULL;}k+=r;}closesock(s);b[n]=0;*len=n;return b;}
static unsigned char buf[32768];
static int filecrc(const char*p,u32*c,long*n){HF f=fopenr(p);int k;*c=0;*n=0;if(!f)return 0;while((k=fgetb(f,buf,sizeof buf))>0){*c=crc(*c,buf,k);*n+=k;}fdone(f);return k==0;}
/* one file: written next to its place, read back from the card and compared, then put in its place */
static int fetch(const char*rel,const char*dst,long size,u32 want){char p[600],u[600];SOCK s;int g,k;long n,t=0,rn;u32 c;HF f;
	snprintf(p,sizeof p,"%s.part",dst);snprintf(u,sizeof u,"/f/%s",rel);n=request(&s,"GET",u,NULL,0,(char*)buf,sizeof buf,&g);
	if(n!=size){if(n>=0)closesock(s);strcpy(why,"The connection to the PC broke.");return 0;}
	if(!(f=fopenw(p))){closesock(s);snprintf(why,sizeof why,"Cannot write to the card: %s",rel);return 0;}
	for(k=g,g=1;;k=rd(s,(char*)buf,sizeof buf),g=0){if(k>0&&t+k>n)k=n-t;if(k<0||(k==0&&!g&&t<n)){	/* g: only the header has come yet */
			strcpy(why,"The connection to the PC broke.");break;}
		if(k&&!fput(f,buf,k)){snprintf(why,sizeof why,"Writing to the card failed: %s",rel);t=-1;break;}t+=k;if(t>=n)break;awake();}
	closesock(s);if(!fdone(f)||t!=n){del(p);if(!*why)snprintf(why,sizeof why,"Writing to the card failed: %s",rel);return 0;}
	if(!filecrc(p,&c,&rn)||rn!=size||c!=want){del(p);snprintf(why,sizeof why,"What the card holds is not what was sent: %s",rel);return 0;}
	if(fsize(dst)>=0&&!del(dst)){snprintf(why,sizeof why,"Cannot replace %s. Is the game still running?",rel);return 0;}
	if(!ren(p,dst)){snprintf(why,sizeof why,"Cannot name %s",rel);return 0;}return 1;}
static void sendlog(const char*dir){char p[600],a[600];HF f;long n;int k,g;char*b;static char h[2048];SOCK s;snprintf(p,sizeof p,"%s\\hexengles.log",dir);n=fsize(p);if(n<=0||n>2000000||!(b=malloc(n)))return;
	if((f=fopenr(p))){k=fgetb(f,b,n);fdone(f);snprintf(a,sizeof a,"/log");if(k>0&&request(&s,"POST",a,b,k,h,sizeof h,&g)>=0)closesock(s);}free(b);}
/* 1 when all is there and right. card: "\CF Card" */
static int install(const char*card){static char good[4096];int k=0;char dir[300],dst[600],inst[600],*l=NULL,*o=NULL,*p,*e;long len,ol=0;int n=0,i,tot=0,done=0,had;double need=0,got=0;HF f;static char a[200],b[200];
	crcinit();say("Looking for the PC...","");for(i=0;hosts[i];i++){host=hosts[i];if((l=text("/list",&len)))break;}
	if(!l){strcpy(why,"The PC was not found. Is Wi-Fi on, and is the PC still offering the game?");return 0;}
	snprintf(dir,sizeof dir,"%s\\" SUB "\\" DIRNAME,card);had=isdir(dir);
	if(!mkd(dir)){snprintf(why,sizeof why,"Cannot make the folder %s",dir);return 0;}sendlog(dir);
	snprintf(inst,sizeof inst,"%s\\installed.txt",dir);{long s=fsize(inst);if(s>0&&s<4000000&&(o=malloc(s+2))&&(f=fopenr(inst))){int k=fgetb(f,o+1,s);fdone(f);o[0]='\n';o[1+(k>0?k:0)]=0;}(void)ol;}
	/* list: "size crc path\n" */
	memset(good,0,sizeof good);for(i=0;i<2;i++){for(p=l,k=0;*p&&!stop&&k<(int)sizeof good;p=e+1,k++){long size;u32 c;char rel[400],line[460],*q;int same;if(!(e=strchr(p,'\n')))break;*e=0;
			if(sscanf(p,"%ld %x %399[^\n]",&size,&c,rel)!=3||strstr(rel,"..")||rel[0]=='/'||strchr(rel,':')){strcpy(why,"The PC's list is not right.");goto no;}
			snprintf(dst,sizeof dst,"%s\\%s",dir,rel);for(q=dst;*q;q++)if(*q=='/')*q='\\';
			snprintf(line,sizeof line,"\n%s\n",p);*e='\n';if(i)same=good[k];
			else{same=fsize(dst)==size;if(same&&!(o&&strstr(o,line))){u32 h;long z;say("Checking what is there already...",rel);same=filecrc(dst,&h,&z)&&z==size&&h==c;}good[k]=same;}	/* a copy that was cut off goes on */
			if(!i){if(!same){need+=size;tot++;}continue;}if(same)continue;
			for(q=dst+strlen(dir)+1;(q=strchr(q,'\\'));q++){*q=0;if(!mkd(dst)){snprintf(why,sizeof why,"Cannot make the folder %s",dst);goto no;}*q='\\';}
			snprintf(a,sizeof a,"Copying and checking: %d of %d files",done+1,tot);snprintf(b,sizeof b,"%d of %d MB",(int)(got/1048576),(int)(need/1048576+.5));say(a,b);
			for(n=0;n<3&&!stop;n++){*why=0;if(fetch(rel,dst,size,c))break;}if(n==3||stop)goto no;
			got+=size;done++;}
		if(!i&&tot&&freekb(dir)<need/1024+2048){snprintf(why,sizeof why,"The card has too little room: %d MB are needed.",(int)(need/1048576)+2);goto no;}}
	if(stop)goto no;
	if(tot){if(!(f=fopenw(inst))||!fput(f,l,len)|!fdone(f)){strcpy(why,"Cannot write installed.txt");goto no;}}
	if(k>=(int)sizeof good){strcpy(why,"Too many files.");goto no;}
	free(l);free(o);snprintf(a,sizeof a,tot?"Done: %d files copied and checked.":"Everything is up to date.",tot);say(a,dir);(void)had;return 1;
no:	if(stop&&!*why)strcpy(why,"Stopped.");free(l);free(o);return 0;}
#ifdef TEST
static void say(const char*a,const char*b){static char l[200];if(strcmp(l,a)){strncpy(l,a,199);if(!strstr(a,"checking")||strstr(a," 1 of")||strstr(a,"00 of"))printf("%s | %s\n",a,b);}}
int main(int c,char**v){troot=v[1];if(!install("\\CF Card")){printf("FAILED: %s\n",why);return 1;}return 0;}
#else
static HWND win;static char l1[200],l2[200];static HINSTANCE hi;static HFONT font;
static void pump(void){MSG m;while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}}
static void say(const char*a,const char*b){strncpy(l1,a,199);strncpy(l2,b,199);InvalidateRect(win,NULL,TRUE);UpdateWindow(win);pump();}
static int box(const char*q,int f){WCHAR w[600];MultiByteToWideChar(CP_UTF8,0,q,-1,w,600);w[599]=0;return MessageBoxW(win,w,L"Hexen GLES",f|MB_SETFOREGROUND);}
static int ask(const char*q){return box(q,MB_YESNO|MB_ICONQUESTION)==IDYES;}static void tell(const char*q){box(q,MB_OK);}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
	if(m==WM_PAINT){PAINTSTRUCT p;RECT r;WCHAR t[600];char s[500];HDC d=BeginPaint(h,&p);GetClientRect(h,&r);r.left+=12;r.right-=12;r.top+=30;snprintf(s,sizeof s,"Hexen GLES\n\n%s\n\n%s\n\nPlease leave the card in.",l1,l2);
		MultiByteToWideChar(CP_UTF8,0,s,-1,t,600);DrawTextW(d,t,-1,&r,DT_WORDBREAK|DT_LEFT|DT_NOPREFIX);EndPaint(h,&p);return 0;}
	if(m==WM_CLOSE){if(ask("Stop copying?"))stop=1;return 0;}
	return DefWindowProcW(h,m,w,l);}
/* the card whose Games folder has a GLES game in it; else the first with a Games folder */
static int find(char*out){WIN32_FIND_DATAW d,g;WCHAR q[MAX_PATH];HANDLE h=FindFirstFileW(L"\\*",&d),k;int best=0;if(h==INVALID_HANDLE_VALUE)return 0;
	do{int v=0;if(!(d.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)||!(d.dwFileAttributes&FILE_ATTRIBUTE_TEMPORARY))continue;	/* a card, not a folder */
		_snwprintf(q,MAX_PATH,L"\\%s\\" L"Games" L"\\*",d.cFileName);k=FindFirstFileW(q,&g);if(k==INVALID_HANDLE_VALUE){_snwprintf(q,MAX_PATH,L"\\%s\\Games",d.cFileName);if(GetFileAttributesW(q)==0xffffffff)continue;v=1;}
		else{v=1;do{WCHAR n[MAX_PATH];wcscpy(n,g.cFileName);_wcslwr(n);if(wcsstr(n,L"gles"))v=3;}while(FindNextFileW(k,&g));FindClose(k);}
		if(v==1&&wcsstr(d.cFileName,L"CF"))v=2;
		if(v>best){best=v;out[0]='\\';WideCharToMultiByte(CP_UTF8,0,d.cFileName,-1,out+1,250,NULL,NULL);}
	}while(FindNextFileW(h,&d));FindClose(h);return best;}
int WINAPI WinMain(HINSTANCE h,HINSTANCE prev,LPWSTR cmd,int show){WNDCLASSW c;WSADATA ws;char card[260],q[500],dir[300];int ok;(void)font;hi=h;
	memset(&c,0,sizeof c);c.lpfnWndProc=proc;c.hInstance=h;c.lpszClassName=L"HexenGet";c.hbrBackground=(HBRUSH)GetStockObject(WHITE_BRUSH);RegisterClassW(&c);
	win=CreateWindowExW(0,L"HexenGet",L"Hexen GLES",WS_VISIBLE|WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,NULL,NULL,h,NULL);WSAStartup(MAKEWORD(1,1),&ws);
	if(!find(card)){tell("No card with a Games folder was found. Nothing was changed.");return 0;}
	snprintf(dir,sizeof dir,"%s\\" SUB "\\" DIRNAME,card);
	snprintf(q,sizeof q,isdir(dir)?"%s is there already. Bring it up to date?\n\nOnly the game's own files in it are replaced.":"Put the game in %s?\n\nThe card has %d MB free; the game needs about 150.",dir,(int)(freekb(card)/1024));
	if(!ask(q))return 0;
	ok=install(card);if(!ok){snprintf(q,sizeof q,"%s\n\nRun this again to go on where it stopped.",why);tell(q);return 0;}
	snprintf(q,sizeof q,"%s\n\nStart the game now?",l1);if(ask(q)){char e[400];WCHAR w[MAX_PATH];PROCESS_INFORMATION pi;snprintf(e,sizeof e,"%s\\HexenGLES.exe",dir);wide(e,w);
		if(!CreateProcessW(w,NULL,NULL,NULL,FALSE,0,NULL,NULL,NULL,&pi))tell("The game did not start.");}
	return 0;}
#endif
