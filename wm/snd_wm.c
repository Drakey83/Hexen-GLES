#include <windows.h>
#include <mmsystem.h>
#include <string.h>
#include "SDL.h"
#define NB 4
static HWAVEOUT wo;static WAVEHDR hd[NB];static short *mem;static HANDLE ev,th;static volatile int run,paused=1;static CRITICAL_SECTION cs;static SDL_AudioSpec sp;
void SDL_LockAudio(void){if(run)EnterCriticalSection(&cs);}
void SDL_UnlockAudio(void){if(run)LeaveCriticalSection(&cs);}
void SDL_PauseAudio(int p){paused=p;}
/* ---- songs: read ahead by a thread of their own, so a slow card never stops the sounds ---- */
#include <stdio.h>
#include "hx_tex.h"
extern const char*waddir;
#define RING 32768	/* 3 s at 11025 Hz */
static short ring[RING];static volatile unsigned rd,wr;static volatile int playing,loop,hold;static int vol=8;static FILE*song;static long at0,len,pos;static HANDLE rth;static CRITICAL_SECTION rs;static int rinit;
static volatile int over;
static DWORD WINAPI reader(void*a){(void)a;while(!over){int did=0;EnterCriticalSection(&rs);
		if(song&&playing==1&&RING-(wr-rd)>=4096){unsigned o=wr&(RING-1);long n=4096;if(n>RING-(long)o)n=RING-o;if(n>(len-pos)/2)n=(len-pos)/2;
			if(n<=0){if(loop&&len>=2){pos=0;fseek(song,at0,SEEK_SET);did=1;}else playing=2;}
			else if((n=(long)fread(ring+o,2,n,song))>0){pos+=n*2;wr+=n;did=1;}else playing=2;}
		LeaveCriticalSection(&rs);if(!did)Sleep(100);}
	return 0;}
int hx_SongOpen(const char*n){char s[300];unsigned char h[12],c[8];FILE*f;long k;
	if(!run)return 0;if(!rinit){InitializeCriticalSection(&rs);rinit=1;rth=CreateThread(NULL,0,reader,NULL,0,NULL);}
	hx_SongStop();_snprintf(s,sizeof s,"%sMusic/hexen/%s.wav",waddir?waddir:"",n);s[sizeof s-1]=0;if(!(f=fopen(s,"rb"))){printf("no song %s\n",s);return 0;}
	if(fread(h,1,12,f)!=12||memcmp(h,"RIFF",4)||memcmp(h+8,"WAVE",4))goto bad;
	for(;;){if(fread(c,1,8,f)!=8)goto bad;k=c[4]|c[5]<<8|c[6]<<16|(long)c[7]<<24;if(k<0)goto bad;
		if(!memcmp(c,"fmt ",4)){unsigned char q[16];if(k<16||fread(q,1,16,f)!=16||q[0]!=1||q[2]!=1||(q[4]|q[5]<<8)!=11025||q[14]!=16)goto bad;fseek(f,k-16+(k&1),SEEK_CUR);}
		else if(!memcmp(c,"data",4))break;else fseek(f,k+(k&1),SEEK_CUR);}
	EnterCriticalSection(&rs);song=f;at0=ftell(f);len=k&~1;pos=0;rd=wr=0;playing=0;LeaveCriticalSection(&rs);return 1;
bad:	printf("song %s is not 11025 Hz mono 16-bit\n",s);fclose(f);return 0;}
void hx_SongPlay(int l){loop=l;hold=0;playing=1;}
void hx_SongStop(void){FILE*f;if(!rinit)return;EnterCriticalSection(&cs);playing=0;EnterCriticalSection(&rs);f=song;song=NULL;rd=wr=0;LeaveCriticalSection(&rs);LeaveCriticalSection(&cs);if(f)fclose(f);}
void hx_SongPause(int on){hold=on;}
void hx_SongVolume(int v){vol=v;}
static void addsong(short*o,int frames){int i,s,k=vol*17;unsigned r=rd,n=wr-r;if(!playing||hold||!vol)return;if((int)n>frames)n=frames;
	for(i=0;i<(int)n;i++,o+=2){int a,b;s=ring[(r+i)&(RING-1)]*k>>8;a=o[0]+s;b=o[1]+s;o[0]=a>32767?32767:a<-32768?-32768:a;o[1]=b>32767?32767:b<-32768?-32768:b;}
	rd=r+n;}
static DWORD WINAPI feed(void*a){int i;(void)a;
	while(run){for(i=0;i<NB&&run;i++)if(hd[i].dwFlags&WHDR_DONE){
			if(paused)memset(hd[i].lpData,0,sp.size);else{EnterCriticalSection(&cs);sp.callback(sp.userdata,(Uint8*)hd[i].lpData,sp.size);addsong((short*)hd[i].lpData,sp.size/4);LeaveCriticalSection(&cs);}
			hd[i].dwFlags&=~WHDR_DONE;waveOutWrite(wo,&hd[i],sizeof hd[i]);}
		WaitForSingleObject(ev,100);}
	return 0;}
int SDL_OpenAudio(SDL_AudioSpec*d,SDL_AudioSpec*o){WAVEFORMATEX f;int i;
	sp=*d;sp.format=AUDIO_S16SYS;sp.size=sp.samples*sp.channels*2;
	memset(&f,0,sizeof f);f.wFormatTag=WAVE_FORMAT_PCM;f.nChannels=sp.channels;f.nSamplesPerSec=sp.freq;f.wBitsPerSample=16;f.nBlockAlign=sp.channels*2;f.nAvgBytesPerSec=sp.freq*f.nBlockAlign;
	ev=CreateEventW(NULL,FALSE,FALSE,NULL);if(waveOutOpen(&wo,WAVE_MAPPER,&f,(DWORD)ev,0,CALLBACK_EVENT)!=MMSYSERR_NOERROR)return -1;
	InitializeCriticalSection(&cs);mem=LocalAlloc(LPTR,sp.size*NB);if(!mem){waveOutClose(wo);return -1;}
	for(i=0;i<NB;i++){memset(&hd[i],0,sizeof hd[i]);hd[i].lpData=(char*)mem+i*sp.size;hd[i].dwBufferLength=sp.size;waveOutPrepareHeader(wo,&hd[i],sizeof hd[i]);hd[i].dwFlags|=WHDR_DONE;}
	run=1;th=CreateThread(NULL,0,feed,NULL,0,NULL);SetThreadPriority(th,THREAD_PRIORITY_ABOVE_NORMAL);if(o)*o=sp;return 0;}
unsigned hx_SoundMs(void){FILETIME c,e,k,u;if(!run||!GetThreadTimes(th,&c,&e,&k,&u))return 0;return(k.dwLowDateTime+u.dwLowDateTime)/10000;}	/* for the speed test */
void SDL_CloseAudio(void){int i;if(!run)return;run=0;SetEvent(ev);WaitForSingleObject(th,2000);waveOutReset(wo);
	for(i=0;i<NB;i++)waveOutUnprepareHeader(wo,&hd[i],sizeof hd[i]);waveOutClose(wo);CloseHandle(th);CloseHandle(ev);LocalFree(mem);
	if(rinit){over=1;WaitForSingleObject(rth,3000);CloseHandle(rth);if(song)fclose(song);song=NULL;DeleteCriticalSection(&rs);rinit=0;over=0;}DeleteCriticalSection(&cs);}
