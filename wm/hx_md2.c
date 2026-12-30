/* 3D models (MD2, as HereticGLES's useMD2). OpenGLES/md2/hexen.txt, made by tools/xarp_to_ppc.py, says what each state of a thing looks like:
     M model skin                          the model the next lines mean: model.md2 and skin.pvr under OpenGLES/md2/
     S state sprite frame from flags alpha   from: 0-255, the part of the state it starts at (some have two or three frames in one state);
                                           flags: s turns round, y faces the viewer, b bright, g glass, c with holes, w90 its front is at 90 degrees: it gets its back to the wall, tRRGGBB (last) colored; more lines of one state are drawn over each other
     L sprite cut forward left up scale    a flame on it while it is lit: his sprite from the height "cut" up; cut below 0: always lit
   Whatever has no line stays his flat sprite. */
#include "h2stdinc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <GL/gl.h>
#include "h2def.h"
#include "r_local.h"
#include "ogl_def.h"
#include "hx_tex.h"
#include "hx_lvl.h"
const void*hx_flat2[2];	/* tests: these stay sprites */
int hx_md2=1,hx_md2lerp=0,hx_md2light=1,hx_md2dist=700,hx_md2cull=1;	/* dist: farther things stay flat, those taller than 64 from farther on; 0 = never */
typedef struct{short spr,cut;float f,l,u,s;}flame;
typedef struct{int nt;unsigned short*ix;}thinner;
typedef struct{thinner th[2];char name[64],skin[64];int reach,st,nv,nt,nf,fs,sst,holes;unsigned t;byte*b;const byte*fr;unsigned short*ix;short*vi;int*uv;signed char(*nm)[3];flame*fl;int nfl;}model;
typedef struct{short spr,mdl,frm,front;byte from,fl,al,c[3];int next;}ent;enum{SPIN=1,FACE=2,BRIGHT=4,GLASS=8,WALL=16};
static model*md;static ent*en;static int nmd,nen,tried,*head;
typedef struct{int p[3],t[2];byte c[4];}vert;static vert*vb;static int nvb,uvb;	/* this picture's models, one after the other */
static unsigned short*xb;static int nxb,uxb;	/* the triangles of theirs that face the viewer */
typedef struct{model*m;int v,nv,solid,x,nt;}part;static part*pt;static int npt,upt;
typedef struct{int p,n,st,from,up;float ang;}look;static look lk[MAXVISSPRITES];static const vissprite_t*lkend;int hx_mdlthings,hx_mdltris;unsigned hx_mdlpts,hx_mdlcalls;	/* the last two: since the last line of the log */
void hx_Step(const char*);
static int sprnum(const char*q){static int last;int i;if(last<numsprites&&!strncasecmp(sprnames[last],q,4))return last;for(i=0;i<numsprites;i++)if(!strncasecmp(sprnames[i],q,4))return last=i;return -1;}
static void table(void){char s[300],l[300],q[16],f[16];FILE*o;int st,fr,from,al,i,*tail;float a,b,c,d;ent*e;model*m=NULL;tried=1;
	snprintf(s,sizeof s,"%sOpenGLES/md2/hexen.txt",waddir&&*waddir?waddir:"");if(!(o=fopen(s,"r")))return;
	head=malloc(NUMSTATES*sizeof(int));tail=malloc(NUMSTATES*sizeof(int));if(!head||!tail){free(head);free(tail);head=NULL;fclose(o);return;}for(i=0;i<NUMSTATES;i++)head[i]=-1;
	while(fgets(l,sizeof l,o)){
		if(l[0]=='M'){if(!(nmd&31)){model*n=realloc(md,(nmd+32)*sizeof*md);if(!n)break;md=n;}m=&md[nmd];memset(m,0,sizeof*m);if(sscanf(l+1,"%63s %63s",m->name,m->skin)==2)nmd++;else m=NULL;}
		else if(l[0]=='S'&&m){if(sscanf(l+1,"%d %15s %d %d %15s %d",&st,q,&fr,&from,f,&al)<6||st<1||st>=NUMSTATES||fr<0||states[st].sprite!=sprnum(q))continue;
			if(!(nen&255)){e=realloc(en,(nen+256)*sizeof*en);if(!e)break;en=e;}
			e=&en[nen];{unsigned c=0xffffff;char*z=strchr(f,'t');if(z){sscanf(z+1,"%6x",&c);*z=0;}e->c[0]=c>>16;e->c[1]=c>>8;e->c[2]=c;}e->spr=states[st].sprite;e->mdl=m-md;e->frm=fr;e->from=from;e->al=al;e->fl=(strchr(f,'s')?SPIN:0)|(strchr(f,'y')?FACE:0)|(strchr(f,'b')?BRIGHT:0)|(strchr(f,'g')?GLASS:0)|(strchr(f,'w')?WALL:0);e->front=strchr(f,'w')?atoi(strchr(f,'w')+1):0;
			e->next=-1;if(head[st]<0)head[st]=nen;else en[tail[st]].next=nen;tail[st]=nen++;}
		else if(l[0]=='L'&&m){flame*n;if(sscanf(l+1,"%15s %d %f %f %f %f",q,&fr,&a,&b,&c,&d)<6||(i=sprnum(q))<0||!(n=realloc(m->fl,(m->nfl+1)*sizeof*n)))continue;
			m->fl=n;n+=m->nfl++;n->spr=i;n->cut=fr;n->f=a;n->l=b;n->u=c;n->s=d;}}
	free(tail);fclose(o);printf("models: %d looks of things in 3D, %d models\n",nen,nmd);}
int hx_md2thin=250;	/* from here on a model has about two thirds of its triangles, from twice as far under half (tools/thin_models.py); 0: never */
static int rd(const byte*b,int o){int v;memcpy(&v,b+o,4);return v;}
/* thin.bin: HXT1, how many, then for each model its name, where its triangles are, how many in each of the two versions; the triangles as in an .md2 */
static void thin(model*m,const byte*S,int ntv,int nst,int n,const int*h){static byte*t;static int nt;static char tr;char s[400];FILE*f;byte e[12],*q=NULL;int i,j,k,c,at,a[2],tot;
	if(tr<0)return;snprintf(s,sizeof s,"%sOpenGLES/md2/thin.bin",waddir&&*waddir?waddir:"");
	if(!(f=fopen(s,"rb"))){tr=-1;printf("models: no thin.bin, far ones stay as they are\n");return;}
	if(!tr){tr=-1;if(fread(e,1,8,f)==8&&!memcmp(e,"HXT1",4)&&(nt=rd(e,4))>0&&nt<4096&&(t=malloc(76*nt))&&fread(t,76,nt,f)==nt)tr=1;if(tr<0){free(t);t=NULL;fclose(f);printf("models: thin.bin can't be read\n");return;}}
	for(i=0;i<nt&&strncmp((char*)t+76*i,m->name,64);i++);if(i==nt){fclose(f);return;}
	at=rd(t+76*i,64);a[0]=rd(t+76*i,68);a[1]=rd(t+76*i,72);if(a[0]<1||a[1]<1||a[0]>h[8]||a[1]>h[8]){fclose(f);return;}tot=a[0]+a[1];
	if((q=malloc(12*tot))&&!fseek(f,at,SEEK_SET)&&fread(q,12,tot,f)==tot)for(k=0;k<2;k++){const byte*T=q+(k?12*a[0]:0);unsigned short*x=malloc(6*a[k]);if(!x)break;
		for(i=0;i<a[k];i++)for(j=0;j<3;j++){unsigned short v,u,w[2];memcpy(&v,T+12*i+2*j,2);memcpy(&u,T+12*i+6+2*j,2);if(v>=ntv||u>=nst)goto bad;memcpy(w,S+4*u,4);
			{int U=(int)((short)w[0]*65536LL/h[2]),W=(int)((short)w[1]*65536LL/h[3]);for(c=0;c<n;c++)if(m->vi[c]==v&&m->uv[2*c]==U&&m->uv[2*c+1]==W)break;}
			if(c==n)goto bad;x[3*i+j]=c;}
		m->th[k].ix=x;m->th[k].nt=a[k];continue;
		bad:free(x);printf("model %s: its thin version belongs to another one\n",m->name);break;}
	free(q);fclose(f);}
static int load(model*m){char s[400];FILE*f;long k;byte*b;const byte*T,*S,*G;int i,j,c,h[17],n=0,ntv,nst,(*acc)[3];if(m->st)return m->st>0;m->st=-1;
	snprintf(s,sizeof s,"%sOpenGLES/md2/%s.md2",waddir&&*waddir?waddir:"",m->name);if(!(f=fopen(s,"rb")))return 0;
	fseek(f,0,SEEK_END);k=ftell(f);fseek(f,0,SEEK_SET);b=k>68&&k<(8<<20)?malloc(k):NULL;if(!b||(long)fread(b,1,k,f)!=k){free(b);fclose(f);return 0;}fclose(f);
	for(i=0;i<17;i++)h[i]=rd(b,4*i);	/* IDP2 8 sw sh framesize skins verts st tris glcmds frames | offsets: skins st tris frames */
	ntv=h[6];nst=h[7];
	if(h[0]!=0x32504449||h[1]!=8||h[2]<1||h[3]<1||ntv<1||ntv>4096||nst<1||nst>16384||h[8]<1||h[8]>8192||h[10]<1||h[10]>2048||h[4]<40+4*ntv||h[4]>40+4*4096||h[12]<0||h[13]<0||h[14]<0||h[12]+4LL*nst>k||h[13]+12LL*h[8]>k||h[14]+(long long)h[4]*h[10]>k){printf("model %s: not a model this can read\n",m->name);free(b);return 0;}
	S=b+h[12];T=b+h[13];G=b+h[14];m->ix=malloc(h[8]*6);m->vi=malloc(h[8]*6);m->uv=malloc(h[8]*24);acc=calloc(162,sizeof*acc);m->nm=calloc(162,3);
	{int*first=malloc(ntv*sizeof(int)),*nx=malloc(h[8]*3*sizeof(int));if(!m->ix||!m->vi||!m->uv||!acc||!m->nm||!first||!nx){free(first);free(nx);free(acc);free(b);return 0;}
	for(i=0;i<ntv;i++)first[i]=-1;
	for(i=0;i<h[8];i++)for(j=0;j<3;j++){unsigned short v,t;short u,w;int U,W;memcpy(&v,T+12*i+2*j,2);memcpy(&t,T+12*i+6+2*j,2);if(v>=ntv)v=0;if(t>=nst)t=0;
		memcpy(&u,S+4*t,2);memcpy(&w,S+4*t+2,2);U=(int)(u*65536LL/h[2]);W=(int)(w*65536LL/h[3]);
		for(c=first[v];c>=0;c=nx[c])if(m->uv[2*c]==U&&m->uv[2*c+1]==W)break;
		if(c<0){c=n++;m->vi[c]=v;m->uv[2*c]=U;m->uv[2*c+1]=W;nx[c]=first[v];first[v]=c;}
		m->ix[3*i+j]=c;}
	free(first);free(nx);}
	for(i=m->reach=0;i<ntv;i++){float s[6],x,y;const byte*q=G+40+4*i;memcpy(s,G,24);x=fabs(q[0]*s[0]+s[3]);y=fabs(q[1]*s[1]+s[4]);x=x>y?x+y/2:y+x/2;if(x>m->reach)m->reach=(int)x+1;}
	/* which way each of the format's 162 normals points, from the model's own faces */
	for(c=0;c<h[10];c+=h[10]>12?h[10]/12:1){const byte*q=G+(long)c*h[4];float sx[3];memcpy(sx,q,12);for(i=0;i<h[8];i++){float p[3][3],a[3],e[3],r[3],l;const byte*v[3];
		for(j=0;j<3;j++){int z;v[j]=q+40+4*m->vi[m->ix[3*i+j]];for(z=0;z<3;z++)p[j][z]=v[j][z]*sx[z];}
		for(j=0;j<3;j++){a[j]=p[1][j]-p[0][j];e[j]=p[2][j]-p[0][j];}
		r[0]=a[2]*e[1]-a[1]*e[2];r[1]=a[0]*e[2]-a[2]*e[0];r[2]=a[1]*e[0]-a[0]*e[1];l=sqrt(r[0]*r[0]+r[1]*r[1]+r[2]*r[2]);if(l<.0001f)continue;
		for(j=0;j<3;j++)if(v[j][3]<162){acc[v[j][3]][0]+=(int)(r[0]/l*64);acc[v[j][3]][1]+=(int)(r[1]/l*64);acc[v[j][3]][2]+=(int)(r[2]/l*64);}}}
	for(i=0;i<162;i++){float l=sqrt((float)acc[i][0]*acc[i][0]+(float)acc[i][1]*acc[i][1]+(float)acc[i][2]*acc[i][2]);if(l>0)for(j=0;j<3;j++)m->nm[i][j]=(signed char)(acc[i][j]/l*127);}
	thin(m,S,ntv,nst,n,h);
	free(acc);m->b=b;m->fr=G;m->nv=n;m->nt=h[8];m->nf=h[10];m->fs=h[4];
	m->st=1;return 1;}
static int ready(model*m){char n[80];if(!load(m))return 0;if(!m->sst){snprintf(n,sizeof n,"md2/%s",m->skin);m->t=hx_LoadFile(n,GL_LINEAR_MIPMAP_NEAREST,&m->holes,0);m->sst=m->t?1:-1;}return m->sst>0;}
/* flat pictures had no front, so the maps' angles for statues and the like mean nothing: with its back to the nearest wall */
static void backtowall(mobj_t*o,int front){int i;float best=80*80,px=o->x/65536.f,py=o->y/65536.f,bx=0,by=0;
	for(i=0;i<numlines;i++){line_t*l=&lines[i];float ax,ay,dx,dy,u,d;if(l->backsector&&l->backsector->floorheight<o->z+(24<<16)&&l->frontsector->floorheight<o->z+(24<<16))continue;
		if(l->bbox[BOXLEFT]>o->x+(80<<16)||l->bbox[BOXRIGHT]<o->x-(80<<16)||l->bbox[BOXBOTTOM]>o->y+(80<<16)||l->bbox[BOXTOP]<o->y-(80<<16))continue;
		ax=l->v1->x/65536.f;ay=l->v1->y/65536.f;dx=l->dx/65536.f;dy=l->dy/65536.f;d=dx*dx+dy*dy;if(d<64)continue;u=((px-ax)*dx+(py-ay)*dy)/d;u=u<0?0:u>1?1:u;
		ax=px-ax-u*dx;ay=py-ay-u*dy;d=ax*ax+ay*ay;if(d<best&&d>.01f){best=d;bx=ax;by=ay;}}
	if(best<80*80)o->angle=R_PointToAngle2(0,0,(int)(bx*65536),(int)(by*65536))-(angle_t)(front*(4294967296.0/360));}
/* before a level starts: everything this thing will look like */
int HX_ModelsOf(mobj_t*o){int s[7],i,k,n=0;if(!hx_md2)return 0;if(!tried)table();if(!nen)return 0;
	s[0]=o->state?o->state-states:0;s[1]=o->info->seestate;s[2]=o->info->painstate;s[3]=o->info->meleestate;s[4]=o->info->missilestate;s[5]=o->info->deathstate;s[6]=o->info->xdeathstate;
	for(i=0;i<7;i++)if(s[i]>0&&s[i]<NUMSTATES)for(k=head[s[i]];k>=0;k=en[k].next){if(!i&&!n&&en[k].fl&WALL)backtowall(o,en[k].front);if(ready(&md[en[k].mdl])&&!i)n=1;}
	return n;}
static void flames(mobj_t*o,model*m,float ang,int up){int i;float c=cos(ang*(PI/180)),s=sin(ang*(PI/180)),rx=viewsin/65536.f,ry=-viewcos/65536.f;
	for(i=0;i<m->nfl;i++){flame*f=&m->fl[i];if(f->cut>=0&&!(o->frame&FF_FULLBRIGHT))continue;spritedef_t*d=&sprites[f->spr];int l=d->numframes>0?d->spriteframes[((leveltime>>2)+i*2+((unsigned)(size_t)o>>7))%d->numframes].lump[0]:-1;float s0,t0,s1,t1,x,y,z,w,a,b,h,top;
		if(l<0||!(h=HX_Sprite(l,&s0,&t0,&s1,&t1)))continue;top=spritetopoffset[l]/65536.f;b=top-abs(f->cut);if(b<=1)continue;if(b>h)b=h;t1=t0+(t1-t0)*b/h;
		x=o->x/65536.f+c*f->f-s*f->l;y=o->y/65536.f+s*f->f+c*f->l;z=up/65536.f+f->u;a=-(spriteoffset[l]/65536.f)*f->s;w=spritewidth[l]/65536.f*f->s;b*=f->s;
		glColor4f(1,1,1,1);glBegin(GL_QUADS);glTexCoord2f(s0,t0);glVertex3f(x+rx*a,z+b,y+ry*a);glTexCoord2f(s1,t0);glVertex3f(x+rx*(a+w),z+b,y+ry*(a+w));
		glTexCoord2f(s1,t1);glVertex3f(x+rx*(a+w),z,y+ry*(a+w));glTexCoord2f(s0,t1);glVertex3f(x+rx*a,z,y+ry*a);glEnd();}}
/* The driver works a triangle out before it sees that it shows its back: half of a model's never get that far. up: as in look.
   The chip still has the last word, so what is nearly edge-on is left in. */
static int facing(mobj_t*o,const thinner*m,const vert*v,int up,angle_t an){int i,n=0,c=finecosine[an>>ANGLETOFINESHIFT],s=finesine[an>>ANGLETOFINESHIFT],dx=viewx-o->x,dy=viewy-o->y,ex,ey,ez;unsigned short*x;const unsigned short*t=m->ix;
	if(uxb+3*m->nt>nxb){int q=nxb*2>uxb+3*m->nt?nxb*2:uxb+3*m->nt;x=realloc(xb,q*sizeof*x);if(!x)return -1;xb=x;nxb=q;}
	ex=(int)(((long long)dx*c+(long long)dy*s)>>22);ez=(int)(((long long)dy*c-(long long)dx*s)>>22);ey=(viewz-up)>>6;x=xb+uxb;	/* the eye as the model sees it, 1024 to a unit */
	for(i=0;i<m->nt;i++,t+=3){const int*A=v[t[0]].p,*B=v[t[1]].p,*C=v[t[2]].p;int ax=A[0]>>6,ay=A[1]>>6,az=A[2]>>6,bx=(B[0]>>6)-ax,by=(B[1]>>6)-ay,bz=(B[2]>>6)-az,cx=(C[0]>>6)-ax,cy=(C[1]>>6)-ay,cz=(C[2]>>6)-az;
		long long nx=(long long)by*cz-(long long)bz*cy,ny=(long long)bz*cx-(long long)bx*cz,nz=(long long)bx*cy-(long long)by*cx,d=nx*(ex-ax)+ny*(ey-ay)+nz*(ez-az),e=((nx<0?-nx:nx)+(ny<0?-ny:ny)+(nz<0?-nz:nz))*8;
		if(d<-e)continue;x[n++]=t[0];x[n++]=t[1];x[n++]=t[2];}
	uxb+=n;return n/3;}
static int layer(mobj_t*o,vissprite_t*vis,ent*e,ent*e2,int w,angle_t an,int L,const int*add,int al){model*m=&md[e->mdl];const byte*f,*g;float sc[3],tr[3],s2[3],t2[3];int S[3],T[3],S2[3],T2[3],i,j,k,l,cy,sy,nt,n;static unsigned short*newi;static int nnew;
	if(!ready(m)||e->frm>=m->nf)return 0;
	if(uvb+m->nv>nvb){int q=nvb*2>uvb+m->nv?nvb*2:uvb+m->nv;vert*v=realloc(vb,q*sizeof*v);if(!v)return 0;vb=v;nvb=q;}
	if(m->nv>nnew){unsigned short*q=realloc(newi,m->nv*sizeof*q);if(!q)return 0;newi=q;nnew=m->nv;}
	if(upt==npt){part*q=realloc(pt,(npt+32)*sizeof*q);if(!q)return 0;pt=q;npt+=32;}
	f=g=m->fr+(long)e->frm*m->fs;if(e2&&w>0&&e2->frm<m->nf)g=m->fr+(long)e2->frm*m->fs;else w=0;if(f==g)w=0;
	memcpy(sc,f,12);memcpy(tr,f+12,12);memcpy(s2,g,12);memcpy(t2,g+12,12);
	for(k=0;k<3;k++){S[k]=(int)(sc[k]*65536);T[k]=(int)(tr[k]*65536);S2[k]=(int)(s2[k]*65536);T2[k]=(int)(t2[k]*65536);}
	if(e->fl&BRIGHT)L=255;if(e->al<255)al=al*e->al/255;
	cy=finecosine[(ANG45-an)>>ANGLETOFINESHIFT]*90/65536;sy=finesine[(ANG45-an)>>ANGLETOFINESHIFT]*90/65536;	/* light from one side of the world, and from above */
	for(i=0;i<m->nv;i++){const byte*q=f+40+4*m->vi[i];vert*v=&vb[uvb+i];int p[3];
		for(k=0;k<3;k++)p[k]=q[k]*S[k]+T[k];
		if(w){const byte*q2=g+40+4*m->vi[i];for(k=0;k<3;k++)p[k]+=(int)((long long)(q2[k]*S2[k]+T2[k]-p[k])*w>>8);}
		v->p[0]=p[0];v->p[1]=p[2];v->p[2]=p[1];}
	/* then only the corners those triangles use: the driver works out every corner it is given */
	{thinner a;int x=abs((o->x-viewx)>>16),y=abs((o->y-viewy)>>16),d=x>y?x+y/2:y+x/2;a.nt=m->nt;a.ix=m->ix;	/* large ones as if they were nearer */
	if(hx_md2thin){int r=hx_md2thin*(m->reach>40?m->reach:40)/40;if(d>=2*r&&m->th[1].ix)a=m->th[1];else if(d>=r&&m->th[0].ix)a=m->th[0];}
	nt=hx_md2cull?facing(o,&a,vb+uvb,o->z-o->floorclip,an):-1;}if(nt>=0){unsigned short*x=xb+uxb-3*nt;memset(newi,0,m->nv*sizeof*newi);for(i=0;i<3*nt;i++)newi[x[i]]=1;}
	for(i=n=0;i<m->nv;i++){const byte*q=f+40+4*m->vi[i];vert*v=&vb[uvb+n];if(nt>=0&&!newi[i])continue;if(n!=i)memcpy(v->p,vb[uvb+i].p,sizeof v->p);newi[i]=n++;
		v->t[0]=m->uv[2*i];v->t[1]=m->uv[2*i+1];
		l=256;if(hx_md2light&&(vis->lightlevel>=0||m->nfl)&&!(e->fl&BRIGHT)&&q[3]<162){const signed char*n=m->nm[q[3]];l=190+(n[0]*cy+n[1]*sy)/150+n[2]*60/127;if(l<90)l=90;}
		for(j=0;j<3;j++){k=(L*e->c[j]/255+add[j])*l>>8;v->c[j]=k>255?255:k;}v->c[3]=al;}
	if(nt>=0){unsigned short*x=xb+uxb-3*nt;for(i=0;i<3*nt;i++)x[i]=newi[x[i]];}
	pt[upt].m=m;pt[upt].v=uvb;pt[upt].nv=n;pt[upt].x=uxb-3*(nt<0?0:nt);pt[upt].nt=nt;pt[upt++].solid=al==255&&!(e->fl&GLASS);uvb+=n;return 1;}
static int prepare(vissprite_t*vis,look*q){mobj_t*o=vis->hx_thing;int i,k,L,st,at=0,from=-1,nf=256,w=0,nx=-1,n=0,add[3]={0,0,0},al;float ang;angle_t an;ent*e;
	if(!hx_md2||!o||!o->state||o==hx_flat2[0]||o==hx_flat2[1])return 0;if(!tried)table();if(!nen)return 0;
	st=o->state-states;if(st<1||st>=NUMSTATES||head[st]<0||en[head[st]].spr!=o->sprite)return 0;
	if(hx_md2dist&&!hx_flat2[0]){int x=abs((o->x-viewx)>>16),y=abs((o->y-viewy)>>16),h=o->info->height>>16;if(h<spritetopoffset[vis->patch]>>16)h=spritetopoffset[vis->patch]>>16;if((x>y?x+y/2:y+x/2)>hx_md2dist*(h>64?h:64)/64)return 0;}
	if(o->state->tics>0){at=256-o->tics*256/o->state->tics;at=at<0?0:at>255?255:at;}
	for(i=head[st];i>=0;i=en[i].next){k=en[i].from;if(k<=at){if(k>from)from=k;}else if(k<nf)nf=k;}if(from<0)from=en[head[st]].from;
	if(hx_md2lerp&&o->state->tics>0){if(nf<256)nx=st;else if((k=o->state->nextstate)>0&&k<NUMSTATES){nx=k;}if(nf>from)w=(at-from)*256/(nf-from);if(w<0)w=0;if(w>255)w=255;}
	e=&en[head[st]];ang=e->fl&SPIN?((leveltime*2)%360)+(float)((o->x>>16)%360):(e->fl&FACE?(R_PointToAngle(o->x,o->y)+ANG180)>>16:o->angle>>16)*(360.f/65536);
	/* not R_PointToAngle2: it moves viewx, viewy */
	/* the sector's light, by distance as its sprite would have it */
	L=vis->lightlevel;if(L<0){L=255;if(o->frame&FF_FULLBRIGHT&&md[e->mdl].nfl){k=o->subsector->sector->lightlevel;L=k<150?150:k>210?210:k;}}	/* a torch is lit by its flame, not a flame itself */
	else{int d=(int)(((long long)(o->x-viewx)*viewcos+(long long)(o->y-viewy)*viewsin)>>32),r;if(d<0)d=-d;r=L-(d-32)*(255-L)/1024;k=L*L/255+(L-161)/2;if(r<k)r=k;L=r<0?0:r>255?255:r;}
	if(hx_monlight&&vis->lightlevel>=0){glColor4f(0,0,0,1);HX_LightSprite(o->x,o->y,o->z+o->height/2);hx_GetColor(add);}
	al=vis->mobjflags&MF_SHADOW?85:vis->mobjflags&MF_ALTSHADOW?170:255;an=(angle_t)(long long)(ang*(4294967296.f/360));q->p=upt;
	for(i=head[st];i>=0;i=en[i].next)if(en[i].from==from){ent*e2=NULL;
		if(w>0&&nx>=0)for(k=head[nx];k>=0;k=en[k].next)if(en[k].mdl==en[i].mdl&&(nx==st&&nf<256?en[k].from==nf:!en[k].from)){e2=&en[k];break;}
		n+=layer(o,vis,&en[i],e2,w,an,L,add,al);}
	q->st=st;q->from=from;q->up=o->z-o->floorclip;q->ang=ang;return q->n=n;}
/* how far to each side the thing's model reaches: often farther than its flat picture. 0: no model */
int HX_ModelReach(const mobj_t*o){int i,r=0;if(!hx_md2||!nen||!o->state)return 0;i=o->state-states;if(i<1||i>=NUMSTATES)return 0;
	for(i=head[i];i>=0;i=en[i].next)if(en[i].spr==o->sprite&&md[en[i].mdl].st>0&&md[en[i].mdl].reach>r)r=md[en[i].mdl].reach;return r;}
/* before anything is drawn: the corners of every model in view */
void HX_PrepareModels(void){vissprite_t*v;uvb=upt=uxb=0;for(v=vissprites;v<vissprite_p;v++){look*q=&lk[v-vissprites];q->n=0;prepare(v,q);}lkend=vissprite_p;}
int HX_Model(vissprite_t*vis){look*q;mobj_t*o=vis->hx_thing;int i;if(vis<vissprites||vis>=lkend)return 0;q=&lk[vis-vissprites];if(!q->n)return 0;
	hx_Step("models");glPushAttrib(GL_ENABLE_BIT);
	/* only the sides that face the viewer: leaves and robes have another picture on their back, in nearly the same place, and the two would flicker */
	if(hx_md2cull)glEnable(GL_CULL_FACE);else glDisable(GL_CULL_FACE);
	glMatrixMode(GL_MODELVIEW);glPushMatrix();hx_Place((int)(-q->ang*65536),o->x,q->up,o->y);
	for(i=q->p;i<q->p+q->n;i++){part*p=&pt[i];model*m=p->m;OGL_BindTexture(m->t);glDepthMask(p->solid?GL_TRUE:GL_FALSE);if(p->solid){if(m->holes)hx_Holes(1);else hx_Solid(1);}
		if(p->nt)hx_DrawTris(vb+p->v,p->nv,p->nt<0?m->ix:xb+p->x,3*(p->nt<0?m->nt:p->nt));hx_Holes(0);hx_Solid(0);hx_mdltris+=p->nt<0?m->nt:p->nt;hx_mdlpts+=p->nv;hx_mdlcalls++;}
	glPopMatrix();glDepthMask(GL_FALSE);glDisable(GL_CULL_FACE);hx_Step("things");
	for(i=head[q->st];i>=0;i=en[i].next)if(en[i].from==q->from&&md[en[i].mdl].nfl)flames(o,&md[en[i].mdl],q->ang,q->up);
	glPopAttrib();hx_mdlthings++;return 1;}
void HX_FreeModels(void){int i;for(i=0;i<nmd;i++){model*m=&md[i];if(m->sst>0)glDeleteTextures(1,&m->t);m->sst=0;free(m->b);free(m->ix);free(m->vi);free(m->uv);free(m->nm);{int k;for(k=0;k<2;k++){free(m->th[k].ix);m->th[k].ix=NULL;m->th[k].nt=0;}}m->b=NULL;m->ix=NULL;m->vi=NULL;m->uv=NULL;m->nm=NULL;m->st=0;}}
