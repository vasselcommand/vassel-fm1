/* SPDX-License-Identifier: MPL-2.0 */
/* VASSEL: what happens. Events, the crew, the journey, the panel. */
#include "words.h"
static const char*const WN_[NW]={"CRYO-7","DERIVA","VASSEL_01","SUPERFICIE","ABISMO","SIREN","¿RETORNO?"};
static const char*const WM[NW]={"VOX ALIENA, SED INTERNA","ITER NOSTRUM EST","CADENTIUM NON EST REFUGIUM","ASTROS SUPRA, ABYSSUS INFRA","FORMA SEQUITUR PRESSURAM","SIMUL ORDO ET CHAOS","IGNIS IN TENEBRIS NASCITUR"};   /* the mottos of the story */
static const char*wname(i32 w){return w==RET&&S.ren?"¿RENACER?":WN_[w];}
static i32 news;                      /* something to keep for ever: the last chapter is open */
static void mode(i32 i);
static void entrance(void);
static u32 DT;                       /* the place's own time: it slows down and stops with PLAY */
/* ---- messages ---- */
static struct{const char*s;u32 t;i32 si;}LG[7];static i32 lgn;static const char*msg;static i32 msgt,msgs;
static void say(const char*s,i32 si){msg=s;msgt=TPS*(si?11:8);msgs=si;for(i32 i=6;i;i--)LG[i]=LG[i-1];LG[0].s=s;LG[0].t=T;LG[0].si=si;if(lgn<7)lgn++;}
static const char*const SI[NW][4]={
 {"NO TE VAYAS. TODAVÍA ESTAMOS CONSTRUYENDO EL ECO.","ESTÁS DENTRO DEL PLANO INCORRECTO","FUISTE SINTONIZADA","AHORA ERES PARTE DEL CANAL"},
 {"EL MAR DESPIERTA ANTES DE TOCARSE","QUEMARSE ES RECORDAR CÓMO SE CAE","CADA CAPA, UNA PIEL DE MIEDO","ENTRO. NO SOY YO."},
 {"SOY NAVE. SOY VOZ. SOY CAÍDA.","NO ES SEÑAL. ES SINCRONIZACIÓN.","EL UMBRAL NO ES DISTANCIA. ES DECISIÓN.","LÍMITES EN RECONFIGURACIÓN"},
 {"UMBRAL ATMOSFÉRICO CRUZADO","FRECUENCIA BASAL DETECTADA","COMUNICACIÓN RECURSIVA INICIADA","PREPARE ANCLAJE DE ÓRBITA SUAVE"},
 {"EL OCÉANO RECUERDA MÁS DE LO QUE CONTIENE","THALASSA RECONOCE PRESENCIA","PUNTO DE FUSIÓN ALCANZADO","INICIA TRADUCCIÓN INVERSA"},
 {"SOY NAVE. SOY VOZ. SOY CAÍDA.","TRANSFERENCIA DE PERCEPCIÓN INICIADA","EL OCÉANO RECUERDA MÁS DE LO QUE CONTIENE","ENTRO. NO SOY YO."},
 {"ESTE CANAL PERMANECE ABIERTO","LA TRIPULACIÓN NO SE SELECCIONA. SE ENCUENTRA.","EL ECO YA ESTÁ COMPLETO","EL UMBRAL NO ES DISTANCIA. ES DECISIÓN."}};
static const char*const EV[NW][7]={
 {"UNA VOZ SIN BOCA","EL PASILLO ESTE SE HA AFINADO","LA GRABADORA SE ENCIENDE SOLA","ARI SUEÑA CON CRISTALES","EL TONO RESPONDE","UN GLIFO QUE NO DEBERÍA ESTAR AHÍ",0},
 {"SIREN DESPIERTA","NYX PASA CERCA. NO TRANSMITE.","PHAROS ASOMA TRAS EL PLANETA","TRANSMISIÓN CERO","POLVO DE XENOLITOS SOBRE EL CASCO","MAREK ESCUCHA EL VACÍO",0},
 {"SIREN HABLA SIN SINTAXIS","LIRA MIRA LA SUPERFICIE. NO PARPADEA.","MAREK DEJA QUE EL PANEL SUENE SOLO","ARI ESCUCHA EL CASCO","CAEL ESCRIBE SIN MIRAR","TODOS SUEÑAN LO MISMO","SE ABRE UN CANAL. NADIE LO AUTORIZÓ."},
 {"SIREN CUENTA LA ALTURA","UNA COLUMNA DE LUZ SALE DEL AGUA","EL MAR NO GIRA. SUSPIRA.","EL AGUA ESCRIBE","NYX ROZA LA SUPERFICIE","NADIE DA ÓRDENES. NADIE LAS ESPERA.",0},
 {"SIREN TRADUCE","CIUDADES DE AGUA, ENCENDIDAS DESDE DENTRO","NYX DESCIENDE. OMITE EL REGISTRO.","LA BOCA DE UMBRA","EL ORIGEN DE LA SEÑAL","THALASSA DEVUELVE LO QUE OYÓ",0},
 {"SIREN SE PIENSA","SIREN CANTA LA SEÑAL","TE DEVUELVE TU PROPIA VOZ","EL SILENCIO TAMBIÉN ES ELLA","TODAS LAS VOCES A LA VEZ","NO RESPONDE. ESCUCHA.",0},
 {"QUEDA UNA VOZ EN EL CANAL","LA SEÑAL, OTRA VEZ","ESTO LO TOCASTE TÚ","EL HIELO, DESDE AQUÍ","NO HAY REGRESO. PERO ESTO NO ES PÉRDIDA.","LAS LUCES DE LA NAVE, APAGADAS",0}};
static const u8 SGE[NW]={4,3,6,3,4,1,1};    /* the event in which the signal is heard, in each chapter */
static i32 ev=-1,evt,evl,evw,evr,sigd,card;    /* the event on now, its age and length, the wait to the next */
static i32 evk(void){if(ev<0)return 0;i32 a=evt*256/90,b=(evl-evt)*256/110;a=a<b?a:b;return CL(a,0,256);}

/* ---- the crew ---- */
typedef struct{i32 x,fl,tx,tfl,st,wait,sleep,step;}who_t;static who_t C[4];  /* 0 Lira 1 Marek 2 Ari 3 Cael */
static const u8 HOME[4][2]={{40,0},{88,0},{172,0},{60,1}};
#define LAD 120
static i32 hour(void){return S.jp*24/65536;}
static void go(i32 i,i32 x,i32 f){C[i].tx=x;C[i].tfl=f;C[i].wait=0;}
#define GONE (S.deep&&!S.seq)           /* after the abyss: one bed is empty. When the story is told again he is there again */
/* every chapter opens with a sound of its own, so that nobody has to read where they are */
static void entrance(void){i32 t=14;switch(S.world){
  case CRYO:later(t,I_CRACK,100,256,60,-1);later(t+3,I_CRACK,93,230,190,-1);later(t+9,I_ICE,snapc(76),230,128,1);later(t+30,I_GUST,60,256,90,-1);break;
  case DERIVA:for(i32 i=0;i<9;i++)later(t+=rr(3,12),I_RADIO,rr(60,92),rr(120,250),rr(60,196),-1);later(t+10,I_WHIST,96,256,128,-1);break;
  case NAVE:later(t,I_PLUNGE,60,90,128,-1);for(i32 i=0;i<4;i++)later(t+26+i*rr(17,23),I_STEP,60,190-i*25,50+i*30,-1);for(i32 i=0;i<4;i++)later(t+100+i*4,I_FELT,CH[NAVE][chord][i]+12,170,128,i?-1:0);break;
  case SUPER:later(t,I_SWELL,60,256,70,-1);later(t+70,I_SWELL,60,220,190,-1);later(t+40,I_HORN,45,256,128,2);later(t+150,I_HORN,40,230,128,2);break;
  case ABISMO:later(t,I_PLUNGE,60,256,128,-1);for(i32 i=0;i<16;i++)later(t+=rr(2,8),I_BUBBLE,60+i+rr(-3,5),rr(120,230),rr(40,216),-1);later(60,I_CALL,40,256,128,2);break;
  case SIREN:for(i32 i=0;i<8;i++)later(t+=rr(3,9),I_WHISP,60,256,i&1?40:216,-1);later(t+8,I_VOX,64,240,90,1);later(t+16,I_VOX2,60,220,166,-1);later(t+34,I_VOX,68,230,128,-1);break;
  case RET:later(t+10,S.ren?I_WATER:I_FELT,62,220,128,0);if(S.ren)later(t+30,I_CHOIR,57,200,128,1);break;}}
static void crew(void){
  i32 h=hour(),night=h<6||h>=22||(ev==5&&S.world==NAVE);
  for(i32 i=0;i<4;i++){who_t*c=&C[i];
    i32 bx=150+(i&1)*42;
    if(night&&GONE&&i==2){c->tx=34;c->tfl=0;}            /* since the abyss, Ari does not sleep */
    else if(night){c->tx=bx;c->tfl=1;}
    else if(c->sleep){c->sleep=0;go(i,HOME[i][0],HOME[i][1]);}
    else if(!c->wait&&c->x>>8==c->tx&&c->fl==c->tfl*256){c->wait=TPS*rr(9,45);}
    else if(c->wait&&!--c->wait&&ev<0){i32 r=rnd(10);if(r<5)go(i,HOME[i][0]+rr(-10,10),HOME[i][1]);else if(r<7)go(i,rr(28,100),rnd(2));else go(i,rr(140,212),rnd(2));}
    i32 want=c->fl==c->tfl*256?c->tx:LAD;i32 X=c->x>>8;
    if(c->fl!=c->tfl*256&&(X==LAD||(c->fl&255))){c->fl+=c->tfl*256>c->fl?4:-4;c->st=3;}
    else if(X!=want){i32 d=want>X?1:-1;c->x+=d*52;c->step+=52;c->st=d>0?1:2;if(((c->x>>8)-want)*d>=0)c->x=want<<8;}
    else{c->st=0;c->sleep=night&&!(GONE&&i==2)&&c->tfl==1&&X==bx;}}}

static void start(i32 e){
  ev=e;evt=0;evl=TPS*rr(17,24);const char*s=EV[S.world][e];i32 at=TPS,w=S.world;if(e==SGE[w])sigd=1;
  if(w==NAVE&&e==4&&GONE)s="EL CUADERNO DE CAEL SIGUE ABIERTO";
  say(s,0);
  if(e==0){evl=TPS*20;i32 n=snapc(rr(62,70));for(i32 i=0;i<7;i++){later(at,w==CRYO||w==SIREN||w==RET?(i&1?I_VOX2:I_VOX):I_SIREN,n,rr(90,150),rr(60,196),1);at+=w==SIREN?rr(8,40):rr(18,64);n=step(n,(i&1)?-1:rr(1,3));}return;}
  if(w==CRYO)switch(e){
    case 1:evl=TPS*24;{i32 n=snapc(64);for(i32 i=0;i<9;i++){later(at,I_ARI,n,rr(70,150),40+i*20,1);at+=rr(30,90);n=step(n,i%3?1:-2);}}break;
    case 2:evl=TPS*24;later(at,I_CLICK,60,220,120,-1);for(i32 i=0;i<12;i++){later(at+=rr(5,40),i%3?I_WHISP:I_VOX,i%3?60:snap(57),rr(70,190),rr(90,166),-1);}later(at+30,I_CLICK,60,200,120,-1);break;
    case 3:evl=TPS*30;for(i32 i=0;i<12;i++){i32 n=snapc(rr(68,92));later(at,I_ICE,n,rr(60,150),rr(36,220),0);later(at+rr(3,12),I_GLINT,n+12,rr(40,90),rr(36,220),-1);at+=rr(28,86);}break;
    case 4:evl=TPS*30;at=signal(at,I_ICE,64,210,48,96,5);signal(at+60,I_CHOIR,52,130,60,110,5);break;
    case 5:evl=TPS*22;for(i32 i=0;i<4;i++){later(at,I_ARI,snapc(49+i*5),190,128,2);later(at+2,I_ICE,snapc(73+i*4),80,128,-1);at+=rr(70,140);}break;}
  if(w==DERIVA)switch(e){
    case 1:{i32 n=snap(88);evl=TPS*18;for(i32 i=0;i<26;i++){later(at,I_NYX,rnd(5)?n:step(n,rr(-2,2)),70-(i<13?13-i:i-13)*4,20+i*8,-1);at+=rr(5,34);}break;}
    case 2:evl=TPS*30;for(i32 i=0;i<4;i++){later(at,I_LIRA,snapc(54+i*7),170,60+i*45,1);at+=rr(70,150);}break;
    case 3:evl=TPS*32;at=signal(at,I_CALL,47,210,60,120,5);signal(at+40,I_BOW,71,120,50,110,5);break;
    case 4:for(i32 i=0;i<34;i++){later(at,I_DUST,60,rr(60,190),rr(30,226),-1);if(!rnd(5))later(at,I_GLASS,snapc(rr(80,92)),rr(30,70),rr(30,226),0);at+=rr(3,30);}break;
    case 5:for(i32 i=0;i<4;i++){i32 p=rr(60,196),n=snapc(rr(74,86));later(at,I_MAREK,n,170,p,1);later(at+rr(50,80),I_MAREK,n,46,256-p,1);at+=rr(110,230);}break;}
  if(w==NAVE)switch(e){
    case 1:evl=TPS*26;go(0,30,0);for(i32 i=0;i<4;i++){later(at,I_LIRA,snapc(57+i*4),190,70,0);at+=rr(80,170);}break;
    case 2:evl=TPS*26;go(1,92,0);{i32 n=69;for(i32 i=0;i<13;i++){later(at,rnd(4)?I_GLASS:I_MAREK,n=snap(CL(n+rr(-5,5),60,84)),rr(70,150),rr(60,130),0);at+=rr(16,70);}}break;
    case 3:evl=TPS*24;go(2,214,0);for(i32 i=0;i<6;i++){later(at,I_ARI,snapc(rr(45,60)),rr(110,190),190,1);at+=rr(60,140);}break;
    case 4:evl=TPS*24;if(!GONE){go(3,44,1);for(i32 i=0;i<24;i++){later(at,I_SCRIB,60,rr(100,250),70,-1);at+=rnd(5)?rr(5,14):rr(40,90);}}later(TPS*6,I_CAEL,snapc(50),190,80,0);later(TPS*13,I_CAEL,snapc(53),190,80,0);break;
    case 5:evl=TPS*48;at=TPS*8;for(i32 r=0;r<4;r++){i32 n=snapc(64);for(i32 i=0;i<4;i++){later(at,r<3?I_FELT:I_CHOIR,n,150-r*14,40+r*56,0);at+=rr(30,62);n=step(n,i==1?-1:2);}at+=rr(50,90);}break;
    case 6:evl=TPS*26;for(i32 i=0;i<9;i++){later(at,I_NYX,snap(rr(74,93)),rr(30,70),rr(40,216),1);at+=rr(5,40);}signal(at,I_SIREN,62,170,44,88,5);break;}
  if(w==SUPER)switch(e){
    case 1:evl=TPS*32;for(i32 i=0;i<5;i++){later(at,I_LIRA,CH[w][chord][i]+(i?0:12),180,60+i*34,1);later(at+rr(10,40),I_GLINT,snapc(80+i*3),80,rr(40,216),0);at+=rr(50,110);}break;
    case 2:evl=TPS*30;for(i32 i=0;i<3;i++){later(at,I_HORN,snapc(52+i*5),200,80+i*48,2);later(at+30,I_LAP,60,200,128,-1);at+=rr(170,260);}break;
    case 3:evl=TPS*34;at=signal(at,I_GLINT,81,210,34,70,5);signal(at+50,I_HORN,57,200,56,104,5);break;
    case 4:evl=TPS*22;{i32 n=snap(86);for(i32 i=0;i<20;i++){later(at,I_NYX,step(n,rr(-2,2)),64-i*2,240-i*11,-1);if(i%6==3)later(at,I_LAP,60,150,240-i*11,-1);at+=rr(6,32);}}break;
    case 5:evl=TPS*26;for(i32 i=0;i<3;i++){later(at,I_FELT,snapc(60+i*4),110,128,0);at+=rr(150,260);}break;}
  if(w==ABISMO)switch(e){
    case 1:evl=TPS*34;for(i32 i=0;i<11;i++){later(at,rnd(3)?I_WATER:I_CHOIR,snapc(rr(59,83)),rr(80,170),rr(40,216),0);at+=rr(30,90);}break;
    case 2:evl=TPS*28;{i32 g=5;for(i32 i=0;i<22;i++){later(at,I_NYX,snap(88-i),80-i*3,128,-1);at+=g+=rr(0,5);}}break;
    case 3:evl=TPS*26;break;
    case 4:evl=TPS*36;at=signal(at,I_CHOIR,59,240,56,100,5);signal(at-60,I_CALL,40,220,60,110,5);break;
    case 5:evl=TPS*28;recall(0,I_CHOIR,230);break;}
  if(w==SIREN)switch(e){
    case 1:evl=TPS*32;at=signal(at,I_VOX,64,230,30,70,5);at=signal(at+30,I_VOX2,60,170,24,60,5);signal(at,I_CHOIR,52,170,50,90,5);break;
    case 2:evl=TPS*26;if(!recall(1,I_VOX,230))recall(0,I_VOX,230);break;
    case 3:evl=TPS*24;break;
    case 4:evl=TPS*28;for(i32 i=0;i<26;i++){later(at,rnd(3)?I_VOX:rnd(2)?I_VOX2:I_CHOIR,snapc(rr(52,80)),70+(i<13?i:26-i)*9,rr(30,226),i%3?-1:1);at+=rr(5,38);}break;
    case 5:evl=TPS*22;for(i32 i=0;i<4;i++){later(at,I_SIREN,snapc(58+i*4),150,128,1);at+=rr(90,170);}break;}
  if(w==RET)switch(e){
    case 1:evl=TPS*36;at=signal(at,S.ren?I_WATER:I_FELT,62,210,56,110,5);if(S.ren)signal(at,I_CHOIR,57,200,56,100,5);break;
    case 2:evl=TPS*30;recall(1,S.ren?I_CHOIR:I_FELT,220);break;
    case 3:evl=TPS*28;{i32 k=recsrc(CRYO);if(k>=0)playmot(k,at,I_ICE,60,200);else signal(at,I_ICE,69,70,60,120,5);}later(TPS*14,I_CRACK,96,120,60,-1);break;
    case 4:evl=TPS*30;for(i32 i=0;i<5;i++){later(at,S.ren?I_CHOIR:I_LIRA,CH[w][chord][i]+(i?0:12),190,50+i*38,1);at+=rr(50,120);}break;
    case 5:evl=TPS*24;for(i32 i=0;i<3;i++){later(at,I_KEY,snapc(57+i*5),130,128,0);at+=rr(140,240);}break;}}

/* ---- the panel ---- */
static i32 fast=0,idle=9999,page,ro=-1,rot_,nap,napt,held_,fade=256;static u32 kmask;static i32 latch[8],ln_,latt;
static const char*rol,*rov;static char rob[24];
static void show(const char*l,const char*v){rol=l;rov=v;rot_=TPS*3;}
static char*num(char*p,i32 v){if(v<0){*p++='-';v=-v;}char t[12];i32 n=0;do t[n++]='0'+v%10;while(v/=10);while(n)*p++=t[--n];*p=0;return p;}
static i32 camt,camn,camu;         /* the story's camera: time to the next cut, how many so far, and how long the player keeps it */
static i32 real,since=9999;           /* ticks this chapter has really lasted; ticks since the player moved the journey */
static i32 st,known;                  /* the time inside the chapter; how much the player has played */
static const u16 DUR[NW]={270,300,360,300,420,280,330};   /* story mode: seconds a chapter, 38 minutes in all */
static void swap_(i32 w){
  lay_t*Y=&LA[la^1];for(i32 i=0;i<5;i++){pad_t*p=&Y->p[i];p->n=p->nx=p->amp=p->tgt=p->hold=p->wait=p->cur=0;}SAFE();S.world=w;la^=1;xh=TPS*rr(7,10);xt=TPS*30;S.ren=w==RET&&known>=24;Y->w=w;Y->k=padk();Y->wg=wgof();room(S.room);st=0;real=0;since=9999;sigd=0;card=TPS*8;rot_=0;if(S.seq){S.view=0;camn=0;camt=TPS*rr(26,40);camu=0;}
  S.jp=S.seq?(w==NAVE?21000:400):w==DERIVA?30000:w==NAVE?21000+rnd(16000):w==ABISMO?12000:w==SIREN?56000:20000;S.jdir=1;ev=-1;evw=TPS*rr(16,26);for(i32 i=0;i<NQ;i++)Q[i].on=0;setchord(rnd(5));for(i32 i=0;i<5;i++)if(PD[i].wait)PD[i].wait=PD[i].wait/6+1;jrest=TPS*rr(2,5);if(S.play)entrance();
  for(i32 i=0;i<4;i++){C[i].x=HOME[i][0]<<8;C[i].fl=HOME[i][1]*256;C[i].wait=0;C[i].tx=HOME[i][0];C[i].tfl=HOME[i][1];C[i].sleep=0;}}
static void travel(i32 w,i32 d){w=((w%NW)+NW)%NW;
  if(w==RET&&!S.deep){if(d<0)w=SIREN;else{show("¿RETORNO?","CERRADO");msg="ANTES HAY QUE TOCAR FONDO";msgt=TPS*6;msgs=0;return;}}
  if(pend<0&&S.play&&(S.world==CRYO||S.world==RET))for(i32 i=0;i<4;i++)later(1+i*rr(5,11),i<3||S.world==CRYO?worldins():I_FELT,CH[S.world][chord][i+1]+(S.world==CRYO?12:0),88-i*7,60+i*45,1);   /* the two with long silences leave a chord behind */
  pend=w;show("CAPÍTULO",wname(w));}

static void sound_(i32 n,i32 vel,i32 p);
static void remember(i32 n){if(known<9999)known++;if(cur.n<6){cur.gap[cur.n]=cur.n?T-curt:0;cur.nt[cur.n++]=n;curt=T;}}
static i32 keyins(void){static const i16 ki[7]={-1,I_LIRA,I_CAEL,I_MAREK,I_ARI,I_SIREN,I_NYX};return S.voice?ki[S.voice]:worldins();}
/* ENV: how long the note just started will last */
static void lenfix(i32 n){for(i32 i=NV-1;i>=0;i--)if(V[i].on&&V[i].n==n&&V[i].up){if(S.len==0)V[i].dec=CL(V[i].dec*3,1,9000);if(S.len==2)V[i].dec=V[i].dec*2/5+1;break;}}
/* PROGRESION: a lower key is one of the five chords of the place, in three heights; any upper key is the next step of its road. The whole place follows */
static void prog(i32 up,i32 wh,i32 vel){static i32 pi;i32 c,h,ins=keyins(),top=0;if(up){c=PR[S.world][pi++&7];h=wh/6;}else{c=wh%5;h=wh/5;}
  if(S.play){setchord(c);for(i32 i=0;i<5;i++)PD[i].wait=PD[i].wait/4+1;chordt=TPS*rr(26,44);}else chord=c;
  static const u8 inv[4]={0,3,15,31};for(i32 i=0;i<5;i++){if(i==0&&ins!=I_CAEL&&h<3&&ins!=I_FELT&&ins!=I_KEY&&ins!=I_ARI)continue;i32 n=CH[S.world][c][i]+((inv[h>3?3:h]>>i&1)?12:0)+S.oct*12;if(ins==I_CAEL||ins==I_HORN)n-=n>52?12:0;n=CL(n,30,100);later(1+i*rr(0,3),ins,n,vel*(i==4?170:135)>>8,60+i*34,4);top=n;}
  remember(top);rob[0]=0;{char*p=rob;const char*q=tr("ACORDE ");while(*q)*p++=*q++;*p++='1'+c;*p++='/';*p++='5';*p=0;}show("PROGRESIÓN",rob);}
static void playkey(i32 k,i32 vel){
  i32 n=53+k,pc=n%12,blk=(0x54A>>pc)&1,wh=0;           /* the upper keys; wh: lower keys to the left */
  for(i32 i=0;i<k;i++)if(!((0x54A>>((53+i)%12))&1))wh++;
  if(S.scale==3){prog(blk,wh,vel);return;}
  if(S.scale<4){i32 w=0;for(i32 i=0;i<k;i++)if(((0x54A>>((53+i)%12))&1)==blk)w++;
    if(S.scale==0){static const u8 pt[NW][5]={{1,4,6,8,11},{1,4,6,9,11},{0,2,5,7,9},{1,4,6,9,11},{2,4,7,9,11},{2,4,6,8,10},{2,4,6,9,11}};i32 c=blk?wh+1:wh-3;i32 o=c>=0?c/5:-((4-c)/5);n=60+o*12+pt[S.world][c-o*5];}      /* five notes; the upper row is the same, an octave higher */
    else if(blk||S.scale==2){i32 c=S.scale==2&&!blk?w-3:w-1;i32 o=c>=0?c/5:-((4-c)/5),j=c-o*5;i32 v[5];for(i32 i=0;i<5;i++){v[i]=CH[S.world][chord][i]%12;}
        for(i32 i=0;i<5;i++)for(i32 q=i+1;q<5;q++)if(v[q]<v[i]){i32 t=v[i];v[i]=v[q];v[q]=t;}n=60+o*12+v[j];}
    else n=step(snap(53),w);}
  sound_(n+S.oct*12,vel,60+k*5);}
static void playnote(i32 n,i32 vel){idle=0;if(S.scale==3||S.scale==0){i32 k=n-53;while(k<0)k+=12;while(k>26)k-=12;playkey(k,CL(vel,30,250));return;}sound_(S.scale==4?n:S.scale==2?snapc(n):snap(n),CL(vel,30,250),CL(60+(n-53)*5,40,216));}   /* from MIDI */
static void sound_(i32 n,i32 vel,i32 p){
  i32 ins=keyins();
  if(ins==I_CAEL)n-=12;n=CL(n,30,103);
  note(ins,n,vel,p);lenfix(n);
  if(ins==I_NYX){i32 t=0;for(i32 i=1;i<5;i++)later(t+=rr(5,22),I_NYX,n,vel*(5-i)/6,256-p,-1);}
  light(n,p,3);remember(n);}
static void key(i32 k){idle=0;playkey(k,200);if(S.arp){for(i32 i=0;i<ln_;i++)if(latch[i]==k)return;if(ln_<8)latch[ln_++]=k;else{for(i32 i=1;i<8;i++)latch[i-1]=latch[i];latch[7]=k;}}}

static void tick(void){
  T++;idle++;
  /* PLAY: the place wakes in a few seconds, and goes to sleep in a few more */
  run+=S.play?(run<1024?6:0):(run>0?-4:0);run=CL(run,0,1024);{static i32 fr;fr+=run>900?256:run*256/900;DT+=fr>>8;fr&=255;}if(rot_)rot_--;if(msgt)msgt--;
  /* moving between worlds: only the picture goes dark. The sound never stops: the old chapter rings on under the new one */
  if(card)card--;if(xt)xt--;if(xh&&!S.play)xh=0;if(xh>1)xh--;else if(xh){i32 q=0;for(i32 i=0;i<5;i++)q+=PD[i].amp;if(q>4500||xt<TPS*10)xh=0;}
  if(pend>=0){fade-=5;if(fade<=0){fade=0;swap_(pend);pend=-1;}}else if(fade<256){fade+=4;if(fade>256)fade=256;}
  /* the common breath: long, uneven, never the same twice */
  if(--brthh<0){brtht=brtht>560?rr(120,480):rr(620,1000);brthh=TPS*rr(5,13);}brth+=(brtht-brth)/90+(brtht>brth?1:-1)*(rnd(3)==0);
  static i32 at=0;if(T%(TPS*8)==1)at=S.anom?(S.anom-1)*200:CL(at+rr(-130,130),0,360);if(S.anom)at=(S.anom-1)*200;
  i32 A=at+(ev>=0&&((ev==6&&S.world==NAVE)||(ev==3&&S.world==ABISMO)||S.world==SIREN)?160:0);anomE+=(A>anomE)-(A<anomE)+(A-anomE)/60;anomE=CL(anomE,0,1000);
  if(--bedH<0){bedH=TPS*rr(4,11);static const i16 bl[NW]={120,160,260,320,240,200,160},bh[NW]={260,420,520,1000,560,420,380};bedCutT=rr(bl[S.world],bh[S.world]);bedA=bedA?bedA:700;}
  bedCutT=CL(bedCutT,110,1200);bedCut+=(bedCutT-bedCut)/120+(bedCutT>bedCut?1:-1);{static i32 bt=800,ct=600;if(!rnd(260)){bt=rr(450,1100);ct=rr(150,1100);}bedA+=(bt>bedA)-(bt<bedA);bedB+=(ct>bedB)-(ct<bedB);}
  /* the journey */
  if(!S.hold&&pend<0&&S.play){
    if(S.seq){i32 d=DUR[S.world]*TPS;if(st<d)st++;real++;since++;i32 q=(i32)((u32)(st>>2)*256u/(u32)(d>>10))>>0;q=CL(q,0,65535);        /* the story: a chapter goes from its beginning to its end */
      if(S.world==NAVE)S.jp=(21000+q)&65535;else S.jp=400+(q>>6)*1001/16;S.jp=CL(S.jp,0,65535);
      if(st>=d&&real>TPS*150&&since>TPS*45){if(S.world==RET){S.seq=0;mode(10);rot_=0;say("ARCHIVO SELLADO",0);}else{if(S.world==ABISMO){if(!S.deep)news=1;S.deep=1;}travel(S.world+1,1);}}}
    else if(S.world==NAVE){S.jp+=2;if(S.jp>=65536)S.jp-=65536;}
    else{S.jp+=((T&1)+1)*S.jdir;if(S.jp>64500){S.jp=64500;S.jdir=S.world==RET?1:-1;}if(S.jp<400){S.jp=400;S.jdir=1;}}
    if(S.world==ABISMO&&S.jp>57000&&!S.deep){S.deep=1;news=1;say("HAS TOCADO FONDO. HAY UN CAMINO MÁS.",1);}}
  /* story mode cuts by itself between the scene, close and the map, never at a regular time */
  if(camu)camu--;if(S.seq&&S.play&&pend<0&&!camu&&!page){if(S.view==2&&ev>=0&&evt==1&&camt>TPS*2)camt=TPS*2;
    if(S.world==SIREN&&st==(DUR[SIREN]-30)*TPS){S.view=1;fade=70;camt=TPS*60;}                 /* she opens her eyes */
    if(--camt<0){static const u8 sh[8]={1,0,2,1,0,1,2,0};S.view=sh[camn++&7];camt=TPS*(S.view==2?rr(12,18):S.view==1?rr(22,38):rr(24,42));if(fade>70)fade=70;}}
  /* chords and pads */
  if(!S.play){for(i32 i=0;i<5;i++){PD[i].tgt=0;PD[i].hold=TPS*2;}ev=ev>=0&&run==0?-1:ev;}
  else if(--chordt<=0){static const i16 mv[4]={1,2,3,4};setchord((chord+mv[rnd(4)])%5);}
  for(i32 i=0;i<5;i++){pad_t*p=&PD[i];
    if(p->wait>0){if(!--p->wait&&padk()!=P_VOICE)p->tgt=0;}
    i32 w=padk();if(p->nx&&!p->wait&&(p->amp<260||(w==P_VOICE&&p->n))){if(w!=P_VOICE||p->amp<260||!p->cur){p->cur=p->nx<<8;p->pan=40+rnd(176);}p->n=p->nx;p->nx=0;p->hold=0;}
    if(p->n){i32 d=(p->n<<8)-p->cur;p->cur+=d/70+(d>0)-(d<0);}
    if(S.play&&!p->nx&&--p->hold<0){
      if(w<0||(S.world==SIREN&&(i==0||i==3)))p->tgt=0;
      else if(w==P_HOLLOW){p->hold=TPS*rr(9,28);p->tgt=rnd(100)<46?0:rr(3500,9000);}
      else if(w==P_STRING){p->hold=TPS*rr(8,18);p->tgt=rnd(5)==0?700:rr(3200,8200);}
      else if(S.world==SIREN){p->hold=TPS*rr(3,9);p->tgt=rnd(100)<74-(S.jp>>8)/6?0:rr(3000,8000);}              /* her voice comes apart */
      else if(S.world==RET&&w==P_REED){p->hold=TPS*rr(12,30);p->tgt=rnd(2)?0:rr(900,2000);}
      else if(w==1){p->hold=TPS*rr(5,14);p->tgt=i==4||i==2?0:rnd(4)==0?600:rr(2200,5200);}
      else{p->hold=TPS*rr(7,20);p->tgt=rnd(6)==0?1200:rr(6500,13500);}}
    if(xt>TPS*5&&S.play&&w>=0&&p->n&&p->tgt<1500&&!p->wait&&(i==1||i==3||w!=P_REED)&&!(S.world==SIREN&&(i==0||i==3)))p->tgt=w==P_REED?3000:w==P_VOICE?5200:4200;        /* a chapter begins with its chord there */
    if(!rnd(12))p->dr=CL(p->dr+rr(-60,60),-300-anomE*3,300+anomE*3);}
  /* phrases and small sounds */
  static const u8 gp[6]={34,24,17,12,8,5};
  i32 umbra=ev==3&&(S.world==ABISMO||S.world==SIREN);
  if(S.play&&--jrest<0){static const u8 pc[NW]={14,17,6,12,11,6,11};i32 q=gp[S.busy]*pc[S.world]/10;jrest=TPS*rr(q/2,q*3/2)+rr(50,150);if(xt&&jrest>TPS*7)jrest=TPS*rr(4,7);if(!umbra)phrase();}
  static i32 lr=200;if(S.play&&--lr<0){lr=TPS*rr(gp[S.busy]/4+1,gp[S.busy])+rnd(90);if(!umbra)life();}
  for(i32 i=0;i<NQ;i++)if(Q[i].on&&(i32)(T-Q[i].t)>=0){Q[i].on=0;i32 n=Q[i].n,kd=Q[i].kind,in=Q[i].ins,ve=CL(Q[i].vel,0,256),pn=Q[i].pan;
    if(kd>=0&&kd<4){                                                       /* CRN-2: echoes. CRN-3: octaves break. CRN-5: nothing starts where it should */
      if(anomE>340&&rnd(1000)<(anomE-250)*2/3)later(rr(24,80),in,n,ve/2,256-pn,-1);
      if(anomE>540&&rnd(1000)<(anomE-450)*2/3)n+=n>74||(n>50&&rnd(2))?-12:12;
      if(anomE>900)slip=rr(-700,700);}
    note(in,n,ve,pn);slip=0;if(kd==4){lenfix(n);kd=3;}if(kd>=0)light(n,pn,kd);}
  /* CRN-4: now and then the whole place slips out of tune, all together, and comes back. The level stays */
  {static i32 hole,hn=300,to;if(anomE>740&&S.play&&S.anom>4){if(--hn<0){hole=TPS*rr(16,30)/10;hn=TPS*rr(11,34);to=rr(90,210)*(rnd(3)?-1:1);}}if(hole>0)hole--;desy=hole;i32 g=desy>0?to:0;bend+=(g-bend)/14+(g>bend)-(g<bend);}
  for(i32 i=0;i<NL;i++)if(L[i].age&&++L[i].age>170)L[i].age=0;
  static u32 lastr;if(returned==2&&S.world==ABISMO&&ev<0&&!msgt&&(!lastr||T-lastr>TPS*150)){lastr=T;say(EV[ABISMO][5],0);}returned=0;
  /* the player's phrase is closed after a silence, and remembered */
  if(cur.n&&(T-curt>TPS*3||cur.n==6)&&!kmask){if(cur.n==6&&T-curt<TPS)goto kp;cur.user=1;cur.src=S.world;keep(&cur);cur.n=0;}kp:
  if(cur.n==6&&T-curt>TPS){cur.user=1;cur.src=S.world;keep(&cur);cur.n=0;}
  if(S.play&&S.arp&&ln_&&--latt<0){latt=S.scale==3?TPS*rr(5,11):rr(26,120);playkey(latch[rnd(ln_)],rr(60,130));if(cur.n)cur.n--;}
  /* events */
  if(run>500)crew();
  if(ev>=0){if(++evt>evl){ev=-1;evw=TPS*rr(38,85);}
    else if(!ev&&evt==TPS*6)say(SI[S.world][rnd(4)],1);
    else if(S.world==SIREN&&ev==4&&evt==TPS*9)say(SI[SIREN][rnd(4)],1);}
  else if(pend<0&&fade==256&&S.play&&--evw<0){i32 n=S.world==NAVE?7:6,e;static u32 rec_=0xFFF;do e=rnd(n);while(e==(rec_&15)||e==(rec_>>4&15)||e==(rec_>>8&15));
    if(S.world==NAVE){i32 h=hour();if(h<6||h>=22)e=rnd(3)?5:0;else if(e==5&&h<20)e=2;}
    if(S.world==ABISMO){if(e==5&&!mc)e=1;if(e==1&&S.jp<8000)e=2;if(e==4&&S.jp<36000)e=S.jp<8000?2:1;}
    if(S.world==RET&&e==2&&pick(1)<0)e=3;
    if(S.seq&&!sigd&&st>DUR[S.world]*TPS*55/100)e=SGE[S.world];                                                  /* the story never forgets the signal */
    rec_=rec_<<4|(e+0);start(e);}
  duckt=umbra?(evt>TPS*3&&evt<evl-TPS*7?22000:32767):32767;              /* it falls back, it never goes away */
  /* the sleep timer */
  if(S.sleep){static const i32 m[4]={0,15,30,60};if(++napt>m[S.sleep]*60*TPS){nap=1;mastt=0;}}}
static i32 wake(void){idle=0;if(!nap)return 0;nap=0;napt=0;S.sleep=0;mastt=32767;return 1;}

static const char*const AN[7]={"ANOMALÍA","CRN-0","CRN-1","CRN-2","CRN-3","CRN-4","CRN-5"},*const AW[7]={"LIBRE","ESTABLE","DERIVA","ECO","FRACTURA","DESINCRONÍA","VÓRTICE"};
static void jtext(char*p){
  if(S.world==NAVE){i32 m=(S.jp>>4)*1440/4096;p[0]='0'+m/600;p[1]='0'+m/60%10;p[2]=':';p[3]='0'+m%60/10;p[4]='0'+m%10;p[5]=0;return;}
  if(S.world==CRYO){p=num(p,211+S.jp*7/65536);*p=0;return;}
  if(S.world==SUPER){p=num(p,820-(S.jp>>4)/5);p[0]=' ';p[1]='M';p[2]=0;return;}
  if(S.world==ABISMO){*p++='-';p=num(p,40+(S.jp>>4)*27/10);p[0]=' ';p[1]='M';p[2]=0;return;}
  if(S.world==SIREN){p=num(p,S.jp/648);p[0]='%';p[1]=0;return;}
  i32 q=S.jp>>4;p=num(p,S.world==RET?18000+q*96:412000-q*96);p[0]=' ';p[1]='K';p[2]='M';p[3]=0;}
static const char*jname(void){static const char*const n[NW]={"CICLO","DISTANCIA","HORA A BORDO","ALTURA","PROFUNDIDAD","SINCRONÍA","DISTANCIA"};return n[S.world];}
static void enc(i32 i,i32 d){idle=0;
  switch(i){
    case 0:S.seq=0;travel((pend>=0?pend:S.world)+(d>0?1:-1),d);break;
    case 1:S.music=CL(S.music+d*4,0,100);num(rob,S.music);show("MÚSICA",rob);break;
    case 2:S.life=CL(S.life+d*4,0,100);num(rob,S.life);show("VIDA",rob);break;
    case 3:S.anom=CL(S.anom+d,0,6);show(AN[S.anom],AW[S.anom]);break;
    case 4:if(pend>=0||(S.seq&&real<TPS*4))break;since=0;if(S.seq)st=CL(st+d*DUR[S.world]*TPS/60,0,DUR[S.world]*TPS);S.jp+=d*1100;if(S.world==NAVE)S.jp&=65535;else S.jp=CL(S.jp,400,64500);jtext(rob);show(jname(),rob);break;
    case 5:S.busy=CL(S.busy+d,0,5);num(rob,S.busy);show("ACTIVIDAD",rob);break;
    case 6:camu=TPS*75;S.view=((S.view+d)%3+3)%3;fade=fade>90?90:fade;show("VISTA",S.view==0?"ESCENA":S.view==1?"CERCA":"CARTO-SON");break;}}
/* where in the chapter this point of the journey is */
static void stjp(void){i32 q=S.world==NAVE?(S.jp-21000)&65535:S.jp,d=DUR[S.world]*TPS;st=CL((q>>6)*(d>>6)/16,0,d-TPS*20);}
static void mode(i32 i){idle=0;
  static const char*const a0[5]={"PENTATÓNICA","ESCALA","ACORDE","PROGRESIÓN","LIBRE"},*const a1[7]={"EL MUNDO","LIRA","CAEL","MAREK","ARI","SIREN","NYX"},*const a2[3]={"CORTA","SUAVE","LARGA"},*const a3[4]={"CABINA","NAVE","ABISMO","EL MUNDO"},*const a9[3]={"NO","SUAVE","PLENO"},*const a4[3]={"QUIETA","SUAVE","HONDA"},*const on[2]={"NO","SÍ"},*const a8[4]={"NO","15 MIN","30 MIN","60 MIN"};
  switch(i){case 0:S.scale=(S.scale+1)%5;show("TECLAS",a0[S.scale]);break;case 1:S.voice=(S.voice+1)%7;show("VOZ",a1[S.voice]);break;
    case 2:S.len=(S.len+1)%3;show("NOTA",a2[S.len]);break;case 3:S.room=(S.room+1)%4;room(S.room);show("ESPACIO",a3[S.room]);break;
    case 4:S.breath=(S.breath+1)%3;show("RESPIRACIÓN",a4[S.breath]);break;case 5:S.arp^=1;ln_=0;show("SOSTENER",on[S.arp]);break;
    case 6:S.rec^=1;show("MEMORIA",on[S.rec]);break;case 7:S.seq^=1;if(S.seq){known=0;travel(CRYO,-1);if(!S.play)mode(10);}show("HISTORIA",on[S.seq]);break;
    case 8:S.sleep=(S.sleep+1)%4;napt=0;show("DORMIR",a8[S.sleep]);break;
    case 9:S.air=(S.air+2)%3;show("AIRE",a9[S.air]);break;
    case 10:S.play^=1;ln_=0;if(!S.play){for(i32 k=0;k<NQ;k++)Q[k].on=0;for(i32 k=0;k<NV;k++)if(V[k].on){V[k].up=0;if(V[k].dec<30)V[k].dec=30;}}else{chordt=0;jrest=TPS*rr(2,5);evw=TPS*rr(12,22);for(i32 k=0;k<5;k++)PD[k].hold=0;}show("PLAY",S.play?"SÍ":"NO");break;
    case 12:S.seq=1;stjp();if(!S.play)mode(10);show("HISTORIA","DESDE AQUÍ");break;
    case 13:page=(page+1)%3;break;
    case 14:eng^=1;news=1;show("IDIOMA","ESPAÑOL");break;
    case 11:S.hold^=1;show("VIAJE",S.hold?"QUIETO":"SIGUE");break;}}
static void init_(i32 w,u32 seed){rs=seed*2654435761u|1;S.music=72;S.life=56;S.busy=2;S.len=1;S.room=3;S.breath=1;S.play=1;S.air=1;S.world=((w%NW)+NW)%NW;bedA=700;bedB=500;idle=0;swap_(S.world);fade=0;evw=TPS*16;}
