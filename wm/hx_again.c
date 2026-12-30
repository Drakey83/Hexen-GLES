/* Hexen and Deathkings change places inside one running program: its variables are put back to what they were at the start and the
   game begins again, while the window and the 3D surface stay. (Two programs one after the other let the taskbar and a black screen through.) */
#include <stdlib.h>
#include "hx_again.h"
#ifdef _WIN32_WCE
extern char d0[] __asm__("__data_start__"),d1[] __asm__("__data_end__"),b0[] __asm__("__bss_start__"),b1[] __asm__("__bss_end__");
#else
extern char d0[] __asm__("__data_start"),d1[] __asm__("_edata"),b0[] __asm__("__bss_start"),b1[] __asm__("_end");
#endif
#define PG 4096
#define RAW __attribute__((noinline,no_sanitize_address,no_sanitize_undefined))
static char*volatile kept;static volatile int pages;
RAW static void cp(volatile char*to,const volatile char*from,int n){
	if(!(((unsigned long)to|(unsigned long)from)&3))for(;n>=4;n-=4,to+=4,from+=4)*(volatile int*)to=*(const volatile int*)from;
	while(n-->0)*to++=*from++;}
RAW static int used(const volatile char*p,int n){while(n-->0)if(*p++)return 1;return 0;}
RAW static void zero(volatile char*p,int n){while(n>0&&((unsigned long)p&3)){*p++=0;n--;}for(;n>=4;n-=4,p+=4)*(volatile int*)p=0;while(n-->0)*p++=0;}
/* at the very start; what is all zero then (nearly everything) is not copied, only marked */
RAW int hx_KeepStart(void){int nd=d1-d0,nb=b1-b0,np=(nb+PG-1)/PG,i,k=0;char*m;kept=(char*)1;pages=1;
	for(i=0;i<np;i++)k+=used(b0+i*PG,i<np-1?PG:nb-i*PG);
	if(!(m=hx_KeepAlloc(((np+3)&~3)+((nd+3)&~3)+(k+1)*PG))){kept=0;return 0;}
	kept=m;pages=np;cp(m+((np+3)&~3),d0,nd);
	{char*q=m+((np+3)&~3)+((nd+3)&~3);for(i=0;i<np;i++){int n=i<np-1?PG:nb-i*PG;if((m[i]=used(b0+i*PG,n))){cp(q,b0+i*PG,n);q+=PG;}}}
	return 1;}
/* only what lies on the stack survives this */
RAW int hx_KeepRestore(void){char*m=kept;int nd=d1-d0,nb=b1-b0,np=pages,i;char*q;if(!m)return 0;q=m+((np+3)&~3)+((nd+3)&~3);
	cp(d0,m+((np+3)&~3),nd);for(i=0;i<np;i++){int n=i<np-1?PG:nb-i*PG;if(m[i]){cp(b0+i*PG,q,n);q+=PG;}else zero(b0+i*PG,n);}return 1;}
