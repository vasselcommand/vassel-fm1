/* SPDX-License-Identifier: MPL-2.0 */
/* VASSEL: the music and the sounds. Integer only, so it can move to the FM-1.
 * There is no clock and no beat: every wait, swell and gap is drawn at random. */
#include <stdint.h>
#include "tables.h"
typedef int16_t i16; typedef int32_t i32; typedef uint32_t u32; typedef uint8_t u8; typedef uint16_t u16;
#ifndef POOL
#define POOL
#endif
#ifndef SAFE
#define SAFE()              /* the audio interrupt may come at any moment: what it reads is made ready first */
#endif
#define BLK 256
#define TPS 43                       /* ticks a second */
#undef CL
#define CL(v,a,b) ((v)<(a)?(a):(v)>(b)?(b):(v))
static u32 rs=1; static inline u32 rn(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
static inline i32 rnd(i32 n){return n<=0?0:(i32)(((rn()>>16)*(u32)n)>>16);}
static i32 rr(i32 a,i32 b){return a+rnd(b-a+1);}
static inline i32 sn(u32 p){return SN[(p>>22)&1023];}          /* 32-bit phase */
static u32 incof(i32 n){n=CL(n,0,127);return INC[n%12]>>(10-n/12);}
static u32 cents(u32 i,i32 c){return i+(i32)(i>>12)*((c*303)>>7);}

enum{CRYO,DERIVA,NAVE,SUPER,ABISMO,SIREN,RET,NW};       /* the seven chapters, in the order of the story */
/* ---- state the panel and the picture share ---- */
static struct{i32 world,next,sw;i32 music,life,anom,busy,view;i32 jp,jdir,hold,seq;i32 scale,voice,len,room,breath,arp,rec,sleep,oct,play,air,deep,ren;}S;                              /* deep: the bottom has been reached. ren: how it ends */
static i32 run=0;                    /* 0..1024: how awake the place is; PLAY takes it up and down */
static u32 T;                        /* ticks since power-on */
static i32 chord,chordt,jrest;
static i32 desy,bend;                /* CRN-4: the place out of step, and how far its pitch has slipped (cents) */
static i32 anomE;                    /* 0..1000, what the anomaly is now */
static i32 brth=700,brtht=700,brthh; /* the common breath, 0..1000 */
static i32 pend=-1;                   /* the chapter that is about to begin */
static i32 duck=32767,duckt=32767,mast=0,mastt=32767;

static const i16 CH[NW][5][5]={
 {{37,49,56,61,68},{40,52,56,63,71},{42,49,57,64,68},{45,52,56,61,71},{47,54,59,66,68}},
 {{35,47,54,61,66},{43,50,57,61,66},{40,47,54,57,62},{42,49,52,59,64},{45,52,57,59,66}},
 {{38,45,53,57,64},{41,48,57,60,67},{43,50,53,59,64},{36,43,52,59,62},{45,52,55,60,64}},
 {{45,52,59,64,68},{40,52,56,63,66},{42,49,57,61,68},{47,54,59,63,66},{49,56,59,64,71}},
 {{40,47,54,59,67},{36,43,52,59,66},{33,45,52,59,60},{41,48,52,57,64},{38,45,54,59,64}},
 {{40,48,56,60,68},{42,50,58,62,66},{38,46,54,58,66},{44,52,56,64,72},{36,44,52,60,64}},
 {{38,45,54,62,69},{45,52,57,64,73},{47,54,59,62,69},{43,50,59,62,66},{42,50,57,62,66}}};
/* C sharp minor, B minor, D dorian, A lydian, E minor, whole tones, D major: pitch classes, bit 0 is C */
static const u16 SC[NW]={0xB5A,0xAD6,0x6B5,0xB5A,0xAD5,0x555,0xAD6};
/* a road through the five chords of each place, for the keys */
static const u8 PR[NW][8]={{0,3,1,4,0,2,3,4},{0,1,4,3,0,2,1,4},{0,2,3,1,0,4,2,3},{0,3,2,1,0,4,3,1},{0,1,2,4,0,3,2,4},{0,2,1,3,0,4,2,1},{0,1,2,3,0,4,3,1}};
static i32 inscale(i32 n){i32 pc=((n%12)+12)%12;u16 m=SC[S.world];if(S.world==ABISMO&&chord==3)m=(m&~64)|32;return m>>pc&1;}
static i32 inchord(i32 n){for(i32 i=0;i<5;i++)if((CH[S.world][chord][i]-n)%12==0)return 1;return 0;}
static i32 snap(i32 n){for(i32 d=0;d<4;d++){if(inscale(n-d))return n-d;if(inscale(n+d))return n+d;}return n;}
static i32 snapc(i32 n){for(i32 d=0;d<7;d++){if(inchord(n-d))return n-d;if(inchord(n+d))return n+d;}return n;}
static i32 step(i32 n,i32 s){i32 d=s<0?-1:1;while(s){n+=d;if(inscale(n))s-=d;}return n;}

static const u8 LO[NW]={64,66,53,62,45,57,50},HI[NW]={91,86,76,86,69,79,81};
static i32 wgof(void){static const i16 WG[NW]={256,176,470,256,215,480,800};return S.world==RET&&S.ren?210:WG[S.world];}   /* each place's own level, taken where a sound starts */
/* ---- lights: the picture shows each note where it sounds ---- */
#define NL 10
static struct{i32 x,y,age,kind;}L[NL];static i32 li;
static void light(i32 n,i32 pan,i32 k){L[li].x=20+pan*200/256;L[li].y=CL(220-(n-36)*4,24,216);L[li].age=1;L[li].kind=k;li=(li+1)%NL;}

/* ---- pads ---- */
typedef struct{u32 a,b;i32 n,nx,amp,tgt,hold,wait,dr,pan,cur;}pad_t; 
/* two layers: when the chapter changes, the old one goes on sounding, as it was, under the new one, and only then thins out */
typedef struct{pad_t p[5];i32 w,k,wg,f1,f2,bp[4],lp[4],lpf[4],cut;}lay_t;static lay_t LA[2]={{.f1=2000,.f2=5000,.cut=6000},{.f1=2000,.f2=5000,.cut=6000}};static i32 la;
#define PD LA[la].p
static i32 xh,xt;                       /* ticks the old chapter still holds; ticks until the change is over */
/* ---- single notes and small sounds ---- */
enum{I_GLASS,I_FELT,I_WATER,I_LIRA,I_CAEL,I_MAREK,I_ARI,I_SIREN,I_NYX,I_BUBBLE,I_DUST,I_STEP,I_CLICK,I_CALL,I_AIR,I_SCRIB,I_CHOIR,I_BOW,I_KEY,I_WHIST,I_SERVO,I_ICE,I_CRACK,I_HORN,I_GLINT,I_LAP,I_VOX,I_VOX2,I_WHISP,I_GUST,I_SWELL,I_RADIO,I_PLUNGE,NI};
typedef struct{i16 ratio,idx,idxs;i32 att,dec;i16 noise,nc,vib,crush,send,lev,glide,slide,wave;}ins_t;
static const ins_t IN[NI]={
/*          ratio idx  sus   att   dec  noise   nc  vib cr send  lev glide */
[I_GLASS] ={ 896,1100,110,   45, 3600,    0,    0,  2, 0, 230, 150,   0},
[I_FELT]  ={ 256,1700,200,   10, 2300,   10, 2500,  0, 0, 150, 185,   0},
[I_WATER] ={ 512, 700, 90,  130, 4200,    0,    0,  6, 0, 235, 170, -20},
[I_LIRA]  ={ 707, 420,300, 1100, 5200,    0,    0,  5, 0, 220, 150,   0},
[I_CAEL]  ={ 256,2300,300,   70, 3200,    0,    0,  4, 0, 110, 250, -60},
[I_MAREK] ={ 256,   0,  0,   14, 2300,    0,    0,  0, 0, 245, 78,   0},
[I_ARI]   ={ 361,1700,120,    7, 3400,   16, 6000,  0, 0, 200, 120,   0},
[I_SIREN] ={ 256, 900,500,  420, 3300,    6, 9000, 12, 0, 240, 150, -40},
[I_NYX]   ={ 259,2600,900,    9,  420,   20, 9000,  0, 5, 190,  70,   0},
[I_BUBBLE]={ 256,   0,  0,    9,   95,    0,    0,  0, 0, 150, 110, 900},
[I_DUST]  ={ 256,   0,  0,    3,   60,  256,-9000,  0, 0, 200,  60,   0},
[I_STEP]  ={ 256,   0,  0,    9,  110,  256,  900,  0, 0, 120, 210,   0},
[I_CLICK] ={ 256,   0,  0,    2,   30,  256, 9000,  0, 0,  90,  60,   0},
[I_CALL]  ={ 512, 300,200, 1500, 4200,   10, 1200,  9, 0, 250, 230, 160},
[I_AIR]   ={ 256,   0,  0, 1600, 2600,  256, 3000,  0, 0, 200, 110,   0},
[I_SCRIB] ={ 256,   0,  0,   30,  120,  256,-7000,  0, 0,  90,  40,   0},
[I_CHOIR] ={ 512,1200,900,  900, 4600,    0,    0, 10, 0, 245, 160,   0},
[I_BOW]   ={ 768, 420,260,  950, 5600,    0,    0,  4, 0, 256, 120,   0},
[I_KEY]   ={3584, 420,  0,    6, 2500,    0,    0,  0, 0,  70, 190,   0},
[I_WHIST] ={ 256,   0,  0, 1700, 2600,    0,    0,  3, 0, 256,  24,   0, 5},
[I_SERVO] ={ 512,1500,700,  110,  240,    0,    0,  0, 0,  50,  50,   0, 26},
[I_ICE]   ={ 707,2300,  0,    4, 4300,    0,    0,  0, 0, 250, 170,   0},
[I_CRACK] ={ 256,   0,  0,    3,  210,    0,    0,  0, 0, 256, 120,   0,-420},
[I_HORN]  ={ 256,1700,1000,  640, 3600,   6, 5000,  4, 0, 220, 190, -25},
[I_GLINT] ={1024, 300,  0,   35, 1900,    0,    0,  0, 0, 256,  62,   0},
[I_LAP]   ={ 256,   0,  0,  520,  900,  256, 1300,  0, 0, 170, 120,   0},
[I_VOX]   ={ 256,   0,  0,   75,  430,    0,    0, 14, 0, 210, 150, -70, 0, 5},
[I_VOX2]  ={ 256,   0,  0,  110,  360,    0,    0, 11, 0, 210, 150,  45, 0, 6},
[I_WHISP] ={ 256,   0,  0,   55,   90,  256,-11000, 0, 0, 230,  60,   0},
[I_GUST]  ={ 256,   0,  0, 1900, 2300,  256, 1500,  0, 0, 200, 170,   0},      /* wind over the ice */
[I_SWELL] ={ 256,   0,  0, 1300, 2100,  256, 3900,  0, 0,  90, 330,   0},      /* one wave, coming and breaking */
[I_RADIO] ={ 259,2600,2600,  12,  170,  110, 9000,  0, 7, 120,  90,   0},      /* a radio looking for someone */
[I_PLUNGE]={ 256,   0,  0,   14, 1500,  256, 2600,  0, 0, 160, 420,   0}};     /* going under */
typedef struct{u32 p,m;u32 inc;i32 env,env0,pk,up,dec,att,idx,gl,n,lp,hs,hc,pan,lev,ins,on,vp,sl,wg;}voc_t;
#define NV 16
static voc_t V[NV];static i32 vcap=NV;        /* fewer at once when the chip is busy */
static i32 coef(i32 ms){i32 c=47500/(ms<1?1:ms);return CL(c,1,30000);}
static i32 slip;                        /* cents: a note that starts in the wrong place and slides home */
static void note(i32 ins,i32 n,i32 vel,i32 pan){      /* vel and pan 0..256 */
  voc_t*v=0;i32 lo=1<<30;
  for(i32 i=0;i<vcap;i++){if(!V[i].on){v=&V[i];break;}i32 e=V[i].up?1<<29:V[i].env*V[i].lev>>8;if(e<lo){lo=e;v=&V[i];}}
  const ins_t*d=&IN[ins];
  v->on=0;SAFE();v->ins=ins;v->wg=wgof();v->up=1;v->env=v->env0=0;v->att=coef(d->att);v->n=n;v->inc=cents(incof(n),rr(-3,3)+(anomE*rr(-14,14)>>10));
  v->p=v->m=0;v->idx=d->idx;v->gl=d->glide+slip;v->lp=0;v->hc=0;v->pan=CL(pan,20,236);v->lev=d->lev*vel>>8;v->vp=rn();v->sl=d->slide<0?d->slide*rr(8,13)/10:d->slide*rr(-3,3);
  i32 dc=d->dec;if(ins<I_NYX||(ins>=I_CHOIR&&ins<=I_KEY)||(ins>=I_ICE&&ins!=I_CRACK&&ins!=I_LAP&&ins<I_WHISP))dc=dc*(180-n)/110;
  v->dec=coef(dc);SAFE();v->on=1;}
static void keydec(i32 len){(void)len;}

/* ---- things that will sound later ---- */
#define NQ 40
static struct{u32 t;i16 ins,n,vel,pan,kind,on;}Q[NQ];
static void later(i32 dt,i32 ins,i32 n,i32 vel,i32 pan,i32 kind){for(i32 i=0;i<NQ;i++)if(!Q[i].on){Q[i].t=T+dt;Q[i].ins=ins;Q[i].n=n;Q[i].vel=vel;Q[i].pan=pan;Q[i].kind=kind;Q[i].on=1;return;}}

/* ---- the memory of Thalassa: every phrase that sounded anywhere ---- */
#define NM 12
typedef struct{i32 n,src,user,back;i16 nt[6],gap[6];}mot_t; static mot_t M[NM];static i32 mi,mc;
static mot_t cur;static u32 curt;
static void keep(mot_t*m){                            /* the player's phrases are never pushed out by the world's own */
  i32 k=mi;if(!m->user)for(i32 j=0;j<NM&&M[k].user&&M[k].back<3;j++)k=(k+1)%NM;
  M[k]=*m;mi=(k+1)%NM;if(mc<NM)mc++;}
static i32 returned;                                  /* set when the planet gives a phrase back */
static i32 pick(i32 user){i32 b=-1,bs=-1;for(i32 i=0;i<NM;i++)if(M[i].n&&(!user||M[i].user)){i32 s=rnd(100)+(M[i].user?70:0)+(M[i].src!=S.world?40:0)-M[i].back*45;if(s>bs){bs=s;b=i;}}return b;}
static i32 recall(i32 user,i32 ins,i32 vel){
  i32 k=pick(user);if(k<0)return 0;mot_t*m=&M[k];m->back++;
  i32 deep=S.world==ABISMO?S.jp>>8:S.world==RET?24:60;                     /* 0..255: how much it has changed */
  i32 st=128+rr(40,110)+deep/2,at=8,tr=rnd(256)<deep?-12:0;
  for(i32 i=0;i<m->n;i++){i32 n=m->nt[i]+tr;while(n<LO[S.world]-4)n+=12;while(n>HI[S.world]+3)n-=12;
    if(rnd(400)<deep+(anomE>>2))n+=rr(-4,4);
    n=snap(n);at+=i?CL(m->gap[i]*st>>7,14,240):0;
    later(at,ins,n,vel*(256-i*16)>>8,rr(50,206),3);}
  returned=m->user?2:1;return 1;}

static i32 worldins(void){i32 a=rnd(4);switch(S.world){
  case CRYO:return I_ICE;case DERIVA:return I_BOW;case NAVE:return a>1?I_FELT:a?I_KEY:I_FELT;case SUPER:return a>1?I_GLINT:I_HORN;
  case ABISMO:return a>1?I_WATER:a?I_WATER:I_CHOIR;case SIREN:return a&1?I_VOX:I_VOX2;}return S.ren?(a>1?I_WATER:I_CHOIR):I_FELT;}
/* the signal: five notes that go through the whole story, always the same drawing in the scale of the place */
static const signed char SIG[5]={0,4,-2,3,-4};
static i32 signal(i32 at,i32 ins,i32 base,i32 vel,i32 g0,i32 g1,i32 n5){i32 n=snapc(base);for(i32 i=0;i<n5;i++){if(i)n=step(n,SIG[i]);later(at,ins,n,vel*(256-i*12)>>8,60+i*34,3);at+=rr(g0,g1);}return at;}
static i32 recsrc(i32 src){for(i32 i=0;i<NM;i++)if(M[i].n&&M[i].src==src)return i;return -1;}
static void playmot(i32 k,i32 at,i32 ins,i32 vel,i32 st){mot_t*m=&M[k];for(i32 i=0;i<m->n;i++){i32 n=m->nt[i];while(n<LO[S.world]-4)n+=12;while(n>HI[S.world]+3)n-=12;at+=i?CL(m->gap[i]*st>>7,10,220):0;later(at,ins,snap(n),vel*(256-i*16)>>8,rr(60,196),3);}}

/* each place has its own height and its own pace */
static void phrase(void){
  static const i16 g0[NW]={65,64,17,45,40,5,34},g1[NW]={210,170,58,130,125,19,110};static const u8 n0[NW]={1,1,3,2,2,4,2},n1[NW]={4,3,6,4,4,6,4};
  static i32 last=66;i32 w=S.world,in=worldins();
  if(w==RET){if(rnd(100)<78&&recall(0,in,190))return;signal(6,in,S.ren?62:57,150,50,130,rr(2,4));return;}
  if(w==ABISMO&&mc>2&&rnd(100)<62){recall(0,rnd(3)?I_WATER:I_CHOIR,185);return;}
  if(S.rec&&rnd(100)<45&&recall(1,in,160))return;
  if(w!=CRYO&&mc>3&&rnd(100)<(w==NAVE?30:16)){recall(0,in,175);return;}
  mot_t m={0};m.n=rr(n0[w],n1[w]);m.src=w;i32 n=snapc(CL(last+rr(-5,5),LO[w],HI[w])),at=6,dir=rnd(2)?1:-1;
  for(i32 i=0;i<m.n;i++){m.nt[i]=n;m.gap[i]=i?rr(g0[w],g1[w])+(rnd(4)==0?(w==SIREN?rr(18,46):rr(20,70)):0):0;at+=m.gap[i];
    i32 p=w==NAVE||w==SIREN?rr(100,160):rr(40,216);later(at,in,n-(in==I_HORN?12:0),w==NAVE?rr(90,200):w==SIREN?rr(60,210):rr(110,205),p,0);
    if(w==NAVE&&i==m.n-1&&rnd(2))later(at+rr(1,4),in,snapc(n-rr(5,9)),rr(70,120),p,-1);
    if(w==SIREN){if(rnd(3)==0)later(at+rr(2,9),I_VOX2,n-4,rr(40,90),256-p,-1);in=worldins();}                  /* she speaks without words, and answers herself in thirds that do not fit */
    if(w==CRYO&&rnd(3)==0)later(at+rr(1,5),I_ICE,step(n,rr(3,6)),rr(30,80),256-p,-1);
    i32 q=w==DERIVA||w==CRYO?dir*rr(2,4):w==NAVE||w==SIREN?(rnd(3)?dir*rr(1,2):-dir*rr(1,3)):dir*rr(1,w==SUPER?3:2);if(rnd(3)==0)dir=-dir;
    n=step(n,q);if(n<LO[w])n=step(n,4);if(n>HI[w])n=step(n,-4);}
  last=n;keep(&m);}

/* pads: none under the ice; hollow; reeds; strings; the voice */
enum{P_NONE=-1,P_HOLLOW,P_REED,P_VOICE,P_STRING};
static i32 padk(void){static const signed char k[NW]={P_NONE,P_HOLLOW,P_REED,P_STRING,P_VOICE,P_VOICE,P_REED};return S.world==RET&&S.ren?P_VOICE:k[S.world];}
static void setchord(i32 c){static const u8 c0[NW]={30,34,14,26,24,16,22},c1[NW]={60,66,25,48,44,34,46};i32 w=S.world,k=padk();chord=c;chordt=TPS*rr(c0[w],c1[w]);
  for(i32 i=0;i<5;i++){i32 n=CH[w][c][i];
    if(k<0)n=0;
    else if(k==P_HOLLOW){if(i==0)n+=24;else if(n<59)n+=12;if(i==4)n+=12;n-=12;}   /* wide and hollow */
    else if(k==P_REED){if(i==2||i==4||(w==RET&&i==1))n=0;}
    else if(k==P_STRING){if(i==0)n+=12;}
    else if(w==SIREN){if(i==0||i==3)n=0;}
    else if(i==4)n-=12;
    PD[i].nx=n;PD[i].wait=rr(0,TPS*(k==P_REED?2:6))+i*(k==P_REED?8:24);if(!n){PD[i].tgt=0;if(k<0)PD[i].nx=0;}}
  if(w==NAVE){i32 t=rr(20,50);for(i32 i=0;i<5;i++)if(i<3||rnd(3)){later(t,I_KEY,CH[w][c][i]+(i<2?12:0),130-i*10,110+i*9,i>1?0:-1);t+=rr(9,30);}}
  if(w==ABISMO||(w==RET&&S.ren))later(rr(20,120),I_CAEL,CH[w][c][0]<36?CH[w][c][0]+12:CH[w][c][0],240,128,-1);
  if(w==SUPER)later(rr(40,160),I_HORN,CH[w][c][1],150,128,1);}

/* ---- the small sounds of each place ---- */
static void life(void){i32 r=rnd(100),p=rr(30,226),a=anomE/8,k,t=0;
  switch(S.world){
  case CRYO:                                            /* ice: long cracks that fall, drops, steps, wind outside */
    if(r<44){later(1,I_CRACK,rr(88,104),rr(110,256),p,-1);if(rnd(3)==0)later(rr(4,20),I_CRACK,rr(92,108),rr(60,130),256-p,-1);}
    else if(r<60){k=rr(1,4);while(k--)later(t+=rr(9,40),I_BUBBLE,rr(88,96),rr(80,160),p,-1);}
    else if(r<76){k=rr(3,6);for(i32 i=0;i<k;i++)later(t+=rr(19,29),I_STEP,60,rr(90,150),p+i*5,-1);}
    else if(S.air)later(1,I_GUST,60,rr(110,220),p,-1);else later(1,I_CLICK,60,rr(90,180),p,-1);break;
  case DERIVA:                                          /* a radio in the dark, and nothing else */
    if(r<50){k=rr(4,13);i32 f=rr(56,94);while(k--)later(t+=rr(1,9),I_RADIO,f+=rr(-4,4),rr(60,220),p,-1);}
    else if(r<78)later(1,I_WHIST,rr(84,104),rr(150,256),p,-1);
    else {k=rr(3,8);while(k--)later(t+=rr(2,14),I_DUST,60,rr(60,170),p+rr(-20,20),-1);}break;
  case NAVE:                                            /* a machine someone lives in */
    if(r<34){k=rr(3,7);for(i32 i=0;i<k;i++)later(t+=rr(17,24),I_STEP,60,rr(100,170)-i*8,p+i*rr(3,8),-1);}
    else if(r<58){later(1,I_SERVO,rr(43,58),rr(120,220),p,-1);if(rnd(2))later(rr(14,36),I_SERVO,rr(43,58),rr(80,170),p,-1);}
    else if(r<84){k=rr(2,6);while(k--)later(t+=rr(3,22),I_CLICK,60,rr(120,240),p+rr(-9,9),-1);}
    else later(1,I_SCRIB,60,rr(90,190),p,-1);break;
  case SUPER:                                           /* the open sea: waves, a horn far off, light on the water */
    if(r<56){if(S.air){later(1,I_SWELL,60,rr(100,230),p,-1);if(rnd(2))later(rr(60,140),I_SWELL,60,rr(70,170),256-p,-1);}else later(1,I_LAP,60,rr(60,120),p,-1);}
    else if(r<84){k=rr(3,8);while(k--)later(t+=rr(3,20),I_GLINT,snapc(rr(76,95)),rr(30,110),p=CL(p+rr(-24,24),24,232),k&1?0:-1);}
    else later(1,I_HORN,snapc(rr(38,47)),rr(130,210),p,2);break;
  case ABISMO:                                          /* under water: bubbles, and something very large that calls */
    if(r<58){i32 b=rr(60,80);k=rr(4,14);while(k--)later(t+=rr(2,9),I_BUBBLE,b+=rr(-1,4),rr(90,210),p+=rr(-9,9),-1);}
    else later(1,I_CALL,snapc(rr(34,53)),rr(150,240),p,2);break;
  case SIREN:                                           /* only mouths */
    if(r<56){k=rr(4,12);while(k--)later(t+=rr(3,13),I_WHISP,60,rr(90,256),p=CL(p+rr(-30,30),20,236),-1);}
    else if(r<80){k=rr(2,5);i32 n=snap(rr(56,72));while(k--){later(t+=rr(4,16),k&1?I_VOX:I_VOX2,n,rr(40,110),p,-1);n=step(n,rr(-2,2));}}
    else later(1,I_CHOIR,snapc(rr(60,72)),rr(60,120),p,1);break;
  case RET:                                             /* a piano in an empty room; or the water, alive */
    if(S.ren){if(r<50)later(1,I_CALL,snapc(rr(45,57)),rr(70,140),p,2);else{k=rr(3,9);while(k--)later(t+=rr(3,14),I_BUBBLE,rr(66,84),rr(60,130),p,-1);}}
    else if(r<40)later(1,I_CLICK,60,rr(50,110),p,-1);break;}}

/* ---- audio ---- */
static i32 mL[BLK],mR[BLK],sL[BLK],sR[BLK];
static const u16 DL[8]={887,1061,1277,1451,1627,1823,2039,2251};
static i16 DB[12416] POOL;static i32 dp[8],dg[8],dlp[8],dst[8],rvL,rvR;static u32 rmod;
static i32 damp=17000,wet=256,dgt[8],dampt=17000,wett=256;   /* the room turns into the next one, it does not jump */
static void room(i32 r){static const float rt[10]={1.6f,5.5f,12.5f,10.0f,17.0f,0.7f,2.2f,8.5f,5.0f,3.2f};static const i16 dm[10]={17000,17000,17000,29000,25000,13000,20000,10500,24000,18000},wt[10]={210,256,256,300,290,100,110,256,270,170};if(r>2)r=3+S.world;dampt=dm[r];wett=wt[r];for(i32 i=0;i<8;i++){float x=6.9f*DL[i]/(22050*rt[r]);dgt[i]=(i32)(32767/(1+x+x*x/2+x*x*x/6));}}
static i32 nA[4],nB[4],bedA,bedB,bedCut=300,bedCutT=300,bedH;
static inline i32 to_(i32 a,i32 t,i32 k){return a+(t-a)/k+(t>a)-(t<a);}

static void vocrun(voc_t*v,i32 lg,i32 mg){
  const ins_t*d=&IN[v->ins];i32 gl=(256-v->pan)*v->lev>>8,gr=v->pan*v->lev>>8,g=(v->ins>=I_BUBBLE&&v->ins<=I_SCRIB)||v->ins==I_WHIST||v->ins==I_SERVO||v->ins==I_CRACK||v->ins==I_LAP||v->ins>=I_WHISP?lg:mg;
  gl=(gl*g>>4)*v->wg>>12;gr=(gr*g>>4)*v->wg>>12;
  for(i32 b=0;b<BLK;b+=64){
    v->env0=v->env;
    if(v->up){v->env+=(34000-v->env)*v->att>>15;if(v->env>32000)v->up=0;}
    else v->env-=((v->env*v->dec)>>15)+1;
    if(v->env<40&&!v->up){v->on=0;v->env=0;}
    v->idx+=((d->idxs-v->idx)*(i32)CL(v->dec*3,1,9000))>>15;
    u32 inc=v->inc;v->vp+=20000000u+(v->n<<16);
    if(v->sl)v->inc+=(i32)(v->inc>>16)*v->sl;
    if(bend)inc=cents(inc,bend);if(d->vib)inc=cents(inc,sn(v->vp)*d->vib>>15);
    if(v->gl){inc=cents(inc,v->gl);v->gl-=v->gl/(d->glide>200?14:40)+(v->gl>0?1:-1);if(d->glide>200)v->inc+=v->inc>>8;}
    u32 mi_=(inc>>8)*d->ratio;i32 e=v->env0<<8,de=((v->env-v->env0)<<8)/64;
    if(!d->noise&&!d->crush){i32 sd=d->send;i32 gl2=gl*sd>>8,gr2=gr*sd>>8,ix=v->idx;u32 p=v->p,m=v->m;const i16*wv=d->wave?WT+(d->wave-1)*513:0;
      for(i32 i=b;i<b+64;i++){e+=de;i32 o;if(wv){u32 x=p>>23;o=wv[x]+(((wv[x+1]-wv[x])*(i32)((p>>8)&32767))>>15);}else o=ix?sn(p+((u32)(sn(m)*ix)<<3)):sn(p);o=o*(e>>11)>>12;p+=inc;m+=mi_;mL[i]+=o*gl>>9;mR[i]+=o*gr>>9;sL[i]+=o*gl2>>9;sR[i]+=o*gr2>>9;}
      v->p=p;v->m=m;continue;}
    for(i32 i=b;i<b+64;i++){
      i32 o=0;e+=de;
      if(d->noise<256){o=sn(v->p+((u32)(sn(v->m)*v->idx)<<3));v->p+=inc;v->m+=mi_;}
      if(d->noise){i32 w=(i32)(rn()>>17)-16384,c=d->nc<0?-d->nc:d->nc;v->lp+=((w-v->lp)*c)>>15;i32 q=d->nc<0?w-v->lp:v->lp*(c<1500?5:c<4000?3:1);o=o*(256-d->noise)/256+(q*d->noise>>8);}
      if(d->crush){if(++v->hc>=d->crush){v->hc=0;v->hs=o&~2047;}o=v->hs;}
      o=o*(e>>11)>>12;                                  /* env 0..32767 -> 12 bit */
      i32 l=o*gl>>9,r=o*gr>>9;
      mL[i]+=l;mR[i]+=r;sL[i]+=l*d->send>>8;sR[i]+=r*d->send>>8;}}}

/* pads. Deriva: hollow, high, coming and going. The ship: reeds on a tired tape. Thalassa: one voice that slides, with a mouth */
static void padlay(lay_t*Y,i32 now,i32 mg){
  static i32 pl[BLK],pr[BLK],wow,wowt;i32 w_=Y->k<0?0:Y->k,on=0;
  if(now){if(!rnd(40))wowt=rr(-900,900);wow+=(wowt-wow)/60;}
  for(i32 k=0;k<5;k++){pad_t*p=&Y->p[k];if(!now&&!xh)p->tgt=0;on|=p->amp>=8||p->tgt>0;}
  if(!on&&!now)return;
  for(i32 i=0;i<BLK;i++)pl[i]=pr[i]=0;
  const i16*w=WT+w_*513;i32 bd=S.breath==0?160:S.breath==1?420:760;
  i32 bg=(1000-bd+(bd*brth/1000))*mg>>8;bg=bg*Y->wg>>8;
  for(i32 k=0;k<5;k++){pad_t*p=&Y->p[k];if(!p->n)continue;i32 a0=p->amp;p->amp+=(p->tgt-p->amp)/(!now?(pend<0?620:36):p->tgt<p->amp?(w_==1?150:260):xt?200:w_==0?620:w_==1?220:w_==3?560:420);if(p->amp>p->tgt)p->amp--;i32 a1=p->amp;if(a0<8&&a1<8)continue;
    i32 dt=(w_==1?7+k:w_==2?9+k*2:w_==3?8+k*3:2+k)+(anomE*(6+k*3)>>10),n=p->cur>>8,ct=(p->cur&255)*100>>8,dr=bend+p->dr/64+ct+(w_==1?wow/64:0);u32 ia=cents(incof(n),dr+dt),ib=cents(incof(n),dr-dt);
    i32 A=a0<<8,dA=((a1-a0)<<8)/BLK,gl=256-p->pan,gr=p->pan;
    for(i32 i=0;i<BLK;i++){u32 x=p->a>>23,y=p->b>>23;i32 fa=(p->a>>8)&32767,fb=(p->b>>8)&32767;
      i32 oa=w[x]+(((w[x+1]-w[x])*fa)>>15),ob=w[y]+(((w[y+1]-w[y])*fb)>>15);p->a+=ia;p->b+=ib;A+=dA;i32 am=A>>8;
      pl[i]+=((oa*gl+ob*gr)>>9)*am>>15;pr[i]+=((ob*gl+oa*gr)>>9)*am>>15;}}
  if(now){i32 cT=w_==0?15000:w_==1?6000:w_==3?8200+brth*5:Y->w==ABISMO?6100-(S.jp>>4)*9/8:8200;cT=cT*(600+brth/2)/1000+anomE;cT=CL(cT,900,20000);Y->cut+=(cT-Y->cut)>>5;
    if(w_==2){Y->f1+=((i32)(1300+brth*22/10)-Y->f1)>>6;Y->f2+=((i32)(4000+brth*4-(S.jp>>5))-Y->f2)>>6;}}
  i32 sd=w_==0?0:w_==1?2:1,f1=Y->f1,f2=Y->f2,cut=Y->cut,*bp=Y->bp,*lp=Y->lp,*pf=Y->lpf;
  for(i32 i=0;i<BLK;i++){i32 l=pl[i],r=pr[i];
    if(w_==2){i32 h=(l>>1)-lp[0]-(bp[0]>>2);bp[0]+=h*f1>>15;lp[0]+=bp[0]*f1>>15;h=(r>>1)-lp[1]-(bp[1]>>2);bp[1]+=h*f1>>15;lp[1]+=bp[1]*f1>>15;
      h=(l>>1)-lp[2]-(bp[2]>>2);bp[2]+=h*f2>>15;lp[2]+=bp[2]*f2>>15;h=(r>>1)-lp[3]-(bp[3]>>2);bp[3]+=h*f2>>15;lp[3]+=bp[3]*f2>>15;
      l=(l>>2)+bp[0]+(bp[2]>>1);r=(r>>2)+bp[1]+(bp[3]>>1);}
    pf[0]+=((l-pf[0])*cut)>>15;pf[1]+=((pf[0]-pf[1])*cut)>>15;pf[2]+=((r-pf[2])*cut)>>15;pf[3]+=((pf[2]-pf[3])*cut)>>15;
    l=pf[1]*bg/1000;r=pf[3]*bg/1000;mL[i]+=w_?l:l>>1;mR[i]+=w_?r:r>>1;sL[i]+=l>>sd;sR[i]+=r>>sd;}}

static i16 OUT[BLK*2];
static void render(void){
  static i32 ms,ls;ms+=((S.music*256*16/80)-ms)/8;ls+=((S.life*256*16/60)-ls)/8;i32 mg=ms>>4,lg=ls>>4,tg=mg*150>>8;
  for(i32 i=0;i<BLK;i++)mL[i]=mR[i]=sL[i]=sR[i]=0;
  for(i32 l=0;l<2;l++)padlay(&LA[l],l==la,mg);
  /* starlight: four thin tones that fade in and out on their own. Under the ice they are the 142 Hz of the base and what it wakes */
  {static struct{u32 p;i32 n,a,t,w,g,c;}st[4];static const u8 lo[NW]={0,76,0,88,0,79,88},hi[NW]={0,90,0,103,0,95,103},ic_[4]={49,65,73,82};static const i16 am[NW]={400,900,0,560,0,420,500};i32 w=S.world,A0=am[w];if(w==RET&&!S.ren)A0=260;if(w==CRYO)A0=A0*(110+(S.jp>>8)*3/2)>>8;
   for(i32 k=0;k<4;k++){if(st[k].w!=w&&(st[k].a||st[k].t)){if(!xh)st[k].t=0;}else if(!rnd(w==CRYO?520:900)||(xt&&!rnd(260)&&!st[k].t))st[k].t=A0&&run>600&&st[k].t==0?rr(A0*3/10,k&&w==CRYO?A0/3:A0):0;if((!A0&&!xh)||run<300)st[k].t=0;
     i32 a0=st[k].a;st[k].a+=(st[k].t*16-st[k].a)/500+(st[k].t*16>st[k].a?1:st[k].a>0?-1:0);if(st[k].a<20&&!st[k].t){st[k].n=w==CRYO?ic_[k]:A0?snapc(rr(lo[w],hi[w])):90;st[k].a=0;st[k].w=w;st[k].g=wgof();st[k].c=w==CRYO?42+k*2:k*3-4;}if(!a0&&!st[k].a)continue;
     u32 ic=cents(incof(st[k].n),st[k].c);i32 A=a0<<8,dA=(st[k].a-a0)*256/BLK;for(i32 i=0;i<BLK;i++){st[k].p+=ic;A+=dA;i32 o=((sn(st[k].p)*(A>>12)>>15)*mg>>8)*st[k].g>>8;if(k&1){mL[i]+=o>>1;sL[i]+=o;}else{mR[i]+=o>>1;sR[i]+=o;}}}}
  for(i32 i=0;i<NV;i++)if(V[i].on)vocrun(&V[i],lg*170>>8,tg);
  /* beds: the air of the place */
  static const i16 A_[NW]={60,0,250,240,220,0,0},B_[NW]={30,26,8,44,24,10,14};static i32 airg;i32 at_=S.air==0?0:S.air==1?90:256;airg+=(at_*16-airg)/90+(at_*16>airg?1:airg>0?-1:0);
  i32 sf=S.world==ABISMO?CL(150-(S.jp>>8),24,256):256,ag=((airg>>4)*run>>10)*sf>>8;                 /* surf at the surface, still below */
  i32 ga=A_[S.world]*lg>>8,gb=(B_[S.world]+anomE/40)*lg>>8;if(S.world==SUPER)ga=ga*(90+(S.jp>>8))>>8;ga=ga*ag>>8;gb=gb*ag>>8;
  static i32 sA,sB;{i32 g=wgof(),k=xt?420:24;sA=to_(sA,ga*g>>4,k);sB=to_(sB,gb*g>>4,k);}
  static const u8 dn[NW]={25,35,38,33,28,35,35};static const i16 hq[NW]={20,0,256,0,128,70,0};
  static struct{u32 p0,p1,h0,h1;i32 g,w,wg,two;}HU[2];{HU[la].w=S.world;HU[la].wg=wgof();}
  for(i32 q=0;q<2;q++){i32 w=HU[q].w;HU[q].h0=incof(dn[w])*2;HU[q].two=w==NAVE||w==CRYO;HU[q].h1=(HU[q].two?cents(incof(w==NAVE?49:37),42):0)*2;i32 t=q==la||xh?((lg*hq[w]>>8)*run>>10)*HU[q].wg>>4:0;HU[q].g=to_(HU[q].g,t,q!=la&&pend>=0?36:xt?420:24);}
  static i32 bl,br;i32 bc=CL(bedCut*2,200,2600),b1=(sA>>4)*bedA/1000,b2=sB*bedB/1000;
  for(i32 i=0;i<BLK;i+=2){u32 r=rn();i32 a=(i32)(r&32767)-16384,b=(i32)(r>>17)-16384;
    nA[0]+=((a-nA[0])*bc)>>15;nA[1]+=((nA[0]-nA[1])*bc)>>15;nA[2]+=((b-nA[2])*bc)>>15;nA[3]+=((nA[2]-nA[3])*bc)>>15;
    nB[0]+=((a-nB[0])*12500)>>15;nB[1]+=((nB[0]-nB[1])*5000)>>15;nB[2]+=((b-nB[2])*12500)>>15;nB[3]+=((nB[2]-nB[3])*5000)>>15;
    i32 h=0;for(i32 q=0;q<2;q++)if(HU[q].g>15){HU[q].p0+=HU[q].h0;HU[q].p1+=HU[q].h1;h+=((sn(HU[q].p0)*3+(HU[q].two?sn(HU[q].p1):0))>>7)*(HU[q].g>>4)>>8;}
    i32 l=(nA[1]*b1>>6)*181/256+((nB[0]-nB[1])*b2>>12)*181/256+h,q=(nA[3]*b1>>6)*181/256+((nB[2]-nB[3])*b2>>12)*181/256+h;
    mL[i]+=(bl+l)>>1;mR[i]+=(br+q)>>1;mL[i+1]+=l;mR[i+1]+=q;sL[i]+=l>>3;sR[i]+=q>>3;sL[i+1]+=l>>3;sR[i+1]+=q>>3;bl=l;br=q;}
  /* room, at half rate */
  damp=to_(damp,dampt,300);wet=to_(wet,wett,300);for(i32 i=0;i<8;i++)dg[i]=dg[i]?to_(dg[i],dgt[i],300):dgt[i];
  rmod+=9000000u;i32 md=(sn(rmod)+32768)>>13,o0=0;
  for(i32 i=0;i<BLK;i+=2){
    i32 x=((sL[i]+sL[i+1])>>3)*wet>>7,y=((sR[i]+sR[i+1])>>3)*wet>>7,o[8],s=0;o0=0;
    for(i32 k=0;k<8;k++){i32 q=dp[k]-((k&3)==1?md:0);if(q<0)q+=DL[k];i32 v=DB[o0+q];dlp[k]+=((v-dlp[k])*damp)>>15;o[k]=dlp[k]*dg[k]/32768;s+=o[k];o0+=DL[k];}
    s>>=2;o0=0;
    for(i32 k=0;k<8;k++){i32 v=o[(k+1)&7]-s+((k&1)?y:x);DB[o0+dp[k]]=CL(v,-32767,32767);if(++dp[k]>=DL[k])dp[k]=0;o0+=DL[k];}
    i32 l=o[0]-o[2]+o[4]-o[6]+(o[1]>>1),r=o[1]-o[3]+o[5]-o[7]+(o[0]>>1);
    mL[i]+=(rvL+l)>>1;mR[i]+=(rvR+r)>>1;mL[i+1]+=l;mR[i+1]+=r;rvL=l;rvR=r;}
  /* out: slow fades and a soft ceiling */
  i32 g0=duck;duck+=(duckt-duck)/90;
  mast+=(mastt-mast)/(mastt?70:900)+(mast<mastt);if(mast>32767)mast=32767;
  static i32 qt,gate=32767;{i32 on=S.play;for(i32 i=0;i<NV;i++)on|=V[i].on;qt=on?0:qt<9999?qt+1:qt;}      /* stopped, and the last echo gone: true silence */
  if(qt>700)gate-=gate/60+(gate>0);else gate=32767-(32767-gate)*3/4;
  i32 g=((g0+duck)>>2)*(mast>>2)>>12;g=(g>>1)*(gate>>1)>>13;
  static i32 gp;i32 dg_=(g-gp)/BLK;
  static i32 muf=32767,mA[2],mB[2];{i32 t=S.world==ABISMO?8200-(S.jp>>4)*5/4:32767;muf=to_(muf,t,xt?300:10);}i32 mc_=muf>>3,un_=muf<31000;     /* the abyss is heard through water */
  for(i32 i=0;i<BLK;i++){gp+=dg_;for(i32 c=0;c<2;c++){static i32 dc[2];i32 z=c?mR[i]:mL[i];if(un_){mA[c]+=((z-mA[c])>>3)*mc_>>9;mB[c]+=((mA[c]-mB[c])>>3)*mc_>>9;z=mB[c];}else mA[c]=mB[c]=z;dc[c]+=(z*256-dc[c])>>10;i32 v=((z-dc[c]/256)*(gp>>4)>>11);i32 q=CL(v,-60000,60000);
      i32 a=q<0?-q:q;if(a>16000){a=16000+(a-16000)*16000/(16000+(a-16000));}OUT[2*i+c]=q<0?-a:a;}}
  gp=g;}
