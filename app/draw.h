/* SPDX-License-Identifier: MPL-2.0 */
/* VASSEL: the picture. One 240x240 page of tones (0..239 teal, 240..255 yellow), coloured at the very end.
 * A half-size field of slow noise gives the planet, the sea and the maps their sharp, drawn edges. */
#define W 240
#ifndef PX_OWN
static u8 px[W*W];
#else
static u8*px;                        /* the second half of the screen's own page: no memory of its own */
#endif
static u16 fld[121*121] POOL;
#ifndef YIELD
#define YIELD()
#endif
static i32 fsub;static u32 full=1;
static i32 isq(i32 v){if(v<=0)return 0;i32 r=0,b=1<<30;while(b>v)b>>=2;while(b){if(v>=r+b){v-=r+b;r=(r>>1)+b;}else r>>=1;b>>=2;}return r;}
static inline u32 hs(i32 x,i32 y){u32 h=x*374761393u+y*668265263u;h=(h^h>>13)*1274126177u;return h^h>>16;}
static i32 vn(i32 x,i32 y,i32 k){i32 X=x>>8,Y=y>>8,u=x&255,v=y&255;u=u*u*(768-2*u)>>16;v=v*v*(768-2*v)>>16;
  i32 a=hs(X+k*57,Y)&255,b=hs(X+1+k*57,Y)&255,c=hs(X+k*57,Y+1)&255,d=hs(X+1+k*57,Y+1)&255;a+=(b-a)*u>>8;c+=(d-c)*u>>8;return a+((c-a)*v>>8);}
static i32 vf(i32 x,i32 y,i32 k){i32 X=x>>8,Y=y>>8,u=x&255,v=y&255;u=u*u*(768-2*u)>>12;v=v*v*(768-2*v)>>12;
  i32 a=(hs(X+k*57,Y)&255)<<4,b=(hs(X+1+k*57,Y)&255)<<4,c=(hs(X+k*57,Y+1)&255)<<4,d=(hs(X+1+k*57,Y+1)&255)<<4;a+=(b-a)*u>>12;c+=(d-c)*u>>12;return a+((c-a)*v>>12);}
static i32 fb(i32 x,i32 y,i32 k){return (vf(x,y,k)*5+vf(x*2+91,y*2,k+1)*2+vf(x*4,y*4+37,k+2))>>3;}
static inline void put(i32 x,i32 y,i32 t){if((u32)x<W&&(u32)y<W)px[y*W+x]=CL(t,0,239);}
static inline void add(i32 x,i32 y,i32 t){if((u32)x<W&&(u32)y<W&&px[y*W+x]<240){i32 v=px[y*W+x]+t;px[y*W+x]=CL(v,0,239);}}
static inline void mix(i32 x,i32 y,i32 t,i32 a){if((u32)x<W&&(u32)y<W){i32 v=px[y*W+x];if(v>239)v=200;px[y*W+x]=t>239?(a>110?t:v):v+((t-v)*a>>8);}}
static void rect(i32 x,i32 y,i32 w,i32 h,i32 t){for(i32 j=CL(y,0,W);j<y+h&&j<W;j++)for(i32 i=CL(x,0,W);i<x+w&&i<W;i++)px[j*W+i]=t;}
static void glow(i32 x,i32 y,i32 r,i32 a){i32 r2=r*r;if(r2<1)return;for(i32 j=-r;j<=r;j++)for(i32 i=-r;i<=r;i++){i32 d=i*i+j*j;if(d<r2){i32 f=256-d*256/r2;add(x+i,y+j,(f*f>>8)*a>>8);}}}
/* a transform for things that turn or come closer: local 1/1 units in, 1/16 px out */
static i32 tx=0,ty=0,ts=256,tc=32767,tn=0,tm=1;              /* tm -1: seen in a mirror */
static void tf(i32 x,i32 y,i32 s,i32 a){tx=x;ty=y;ts=s;tn=sn(a);tc=sn(a+(1u<<30));}
static i32 PX(i32 x,i32 y){return tx*16+tm*(((x*tc-y*tn)>>11)*(ts>>2)>>6);}
static i32 PY(i32 x,i32 y){return ty*16+(((x*tn+y*tc)>>11)*(ts>>2)>>6);}
static void ln16(i32 x0,i32 y0,i32 x1,i32 y1,i32 t,i32 a){i32 dx=x1-x0,dy=y1-y0,ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
  if(ax>=ay){if(dx<0){i32 q=x0;x0=x1;x1=q;q=y0;y0=y1;y1=q;dy=-dy;dx=-dx;}i32 g=dx?dy*4096/dx:0,X=x0>>4,E=x1>>4,y=(y0<<8)+(g*((X<<4)-x0)>>4);if(X<-400||E>700)return;
    for(;X<=E;X++,y+=g){i32 f=y>>4&255;mix(X,y>>12,t,a*(256-f)>>8);mix(X,(y>>12)+1,t,a*f>>8);}}
  else{if(dy<0){i32 q=x0;x0=x1;x1=q;q=y0;y0=y1;y1=q;dy=-dy;dx=-dx;}i32 g=dx*4096/dy,Y=y0>>4,E=y1>>4,x=(x0<<8)+(g*((Y<<4)-y0)>>4);if(Y<-400||E>700)return;
    for(;Y<=E;Y++,x+=g){i32 f=x>>4&255;mix(x>>12,Y,t,a*(256-f)>>8);mix((x>>12)+1,Y,t,a*f>>8);}}}
static void line(i32 x0,i32 y0,i32 x1,i32 y1,i32 t,i32 a){ln16(PX(x0,y0),PY(x0,y0),PX(x1,y1),PY(x1,y1),t,a);}
static void poly(const i16*p,i32 n,i32 t,i32 edge){i32 X[20],Y[20],lo=9999,hi=-9999;
  for(i32 i=0;i<n;i++){X[i]=PX(p[2*i],p[2*i+1]);Y[i]=PY(p[2*i],p[2*i+1]);if(Y[i]<lo)lo=Y[i];if(Y[i]>hi)hi=Y[i];}
  lo=CL(lo>>4,0,W-1);hi=CL((hi>>4)+1,0,W-1);
  if(t>=0)for(i32 y=lo;y<=hi;y++){i32 c[8],k=0,sy=y*16+8;for(i32 i=0;i<n;i++){i32 j=(i+1)%n;if((Y[i]<=sy)!=(Y[j]<=sy)&&k<8)c[k++]=X[i]+(X[j]-X[i])*(sy-Y[i])/(Y[j]-Y[i]);}
    for(i32 a=0;a<k;a++)for(i32 b=a+1;b<k;b++)if(c[b]<c[a]){i32 q=c[a];c[a]=c[b];c[b]=q;}
    for(i32 a=0;a+1<k;a+=2)for(i32 x=(c[a]+8)>>4;x<(c[a+1]+8)>>4;x++)put(x,y,t);}
  if(edge)for(i32 i=0;i<n;i++){i32 j=(i+1)%n;ln16(X[i],Y[i],X[j],Y[j],edge,256);}}
#define POLY(t,e,...) do{static const i16 q_[]={__VA_ARGS__};poly(q_,sizeof q_/4,t,e);}while(0)
static void box(i32 x,i32 y,i32 w,i32 h,i32 t,i32 e){i16 q[8]={x,y,x+w,y,x+w,y+h,x,y+h};poly(q,4,t,e);}
static void ring(i32 cx,i32 cy,i32 r,i32 w,i32 t,i32 a){if(r<1)return;i32 o=(r+w)*(r+w),q=r>w?(r-w)*(r-w):0,R=r+w+1;for(i32 j=-R;j<=R;j++)if((u32)(cy+j)<W)for(i32 i=-R;i<=R;i++){i32 d=i*i+j*j;if(d<o&&d>q){i32 k=isq(d*64)-r*8;if(k<0)k=-k;k=w*8-k;if(k>0)mix(cx+i,cy+j,t,a*(k>8?8:k)>>3);}}}
static void disc(i32 cx,i32 cy,i32 r,i32 t){for(i32 j=-r;j<=r;j++)for(i32 i=-r;i<=r;i++)if(i*i+j*j<=r*r+r/2)put(cx+i,cy+j,t);}
/* an uneven ring, drawn by hand: the epicentre of the maps */
static void wring(i32 cx,i32 cy,i32 r,i32 seed,i32 t,i32 a){i32 lx=0,ly=0;for(i32 i=0;i<=48;i++){u32 p=(u32)i*(1u<<26)/3*4;i32 k=i%48,R=r*16+(r*(vn(k<24?k*70:(48-k)*70,seed*77+(k<24?0:0)+(DT>>2),seed)-128)>>6);i32 x=cx*16+(R*sn(p+(1u<<30))>>15),y=cy*16+(R*sn(p)>>15);if(i)ln16(lx,ly,x,y,t,a);lx=x;ly=y;}}
/* lettering */
static i32 gi(const u8**p){u32 c=*(*p)++;if(c==0xC3||c==0xC2){u32 d=*(*p)++;static const u8 k[9]={0x81,0x89,0x8D,0x93,0x9A,0x91,0xBF,0xA1,0xB7};for(i32 i=0;i<9;i++)if(k[i]==d)return 65+i;return 0;}return c<32||c>96?0:c-32;}
static i32 tw(const char*s,i32 b){s=tr(s);const u8*p=(const u8*)s;i32 w=0;while(*p)w+=(b?G_W:F_W)[gi(&p)];return w;}
static void text(i32 x,i32 y,const char*s,i32 t,i32 a,i32 b){s=tr(s);const u8*p=(const u8*)s;if(a<=0)return;while(*p){i32 g=gi(&p),w=(b?G_W:F_W)[g],o=(b?G_O:F_O)[g];const u8*d=b?G_D:F_D;
    for(i32 j=0;j<(b?G_H:F_H);j++)for(i32 i=0;i<w;i++,o++){i32 v=(o&1)?d[o>>1]&15:d[o>>1]>>4;if(v)mix(x+i,y+j,t,a*v>>4);}x+=w;}}
static void ctext(i32 y,const char*s,i32 t,i32 a){s=tr(s);const char*q=s;if(tw(s,0)<=226){text(120-tw(s,0)/2,y,s,t,a,0);return;}   /* two lines */
  char b[96];i32 n=0,cut=0;while(q[n]&&n<95){b[n]=q[n];n++;}b[n]=0;for(i32 i=n-1;i>0;i--)if(b[i]==' '){char k=b[i];b[i]=0;if(tw(b,0)<=226&&tw(b+i+1,0)<=226&&(!cut||i>n*4/10))cut=i;b[i]=k;}
  b[cut]=0;text(120-tw(b,0)/2,y-14,b,t,a,0);text(120-tw(b+cut+1,0)/2,y,b+cut+1,t,a,0);}
static void siren(i32 x,i32 y,i32 s,i32 t,i32 a){                /* her sign: two arcs and a bar */
  for(i32 w=0;w<2+s/10;w++)for(i32 k=-1;k<2;k+=2){i32 lx=0,ly=0;for(i32 i=-6;i<=6;i++){i32 yy=y*16+i*s*16/6,xx=x*16+k*(s*5+i*i*s*11/36)+w*12;if(i>-6)ln16(lx,ly,xx,yy,t,a);lx=xx;ly=yy;}}
  for(i32 w=0;w<2+s/12;w++)ln16((x-s)*16,y*16+w*12,(x+s)*16,y*16+w*12,t,a);}

/* an ellipse; half: 1 only the near half, 2 only the far half */
static void ell(i32 cx,i32 cy,i32 a,i32 b,i32 rot,i32 t,i32 al,i32 half){i32 lx=0,ly=0,c=sn(rot+(1<<30)),d=sn(rot);for(i32 i=0;i<=40;i++){u32 p=(u32)i*107374182u;i32 u=a*sn(p+(1u<<30))>>11,v=b*sn(p)>>11,x=cx*16+((u*(c>>3)-v*(d>>3))>>12),y=cy*16+((u*(d>>3)+v*(c>>3))>>12);
  if(i&&(!half||(half==1?i<=20:i>20)))ln16(lx,ly,x,y,t,al);lx=x;ly=y;}}
/* a sign nobody has read: a ring, some strokes, a few points. Every number gives another one */
static void glyph(i32 x,i32 y,i32 s,u32 h,i32 t,i32 a){h=hs(h,31);if(h&1)ell(x,y,s*3/4,s*3/4,0,t,a,0);if(h&2)ell(x,y,s/3,s/3,0,t,a,0);
  for(i32 k=0;k<5;k++){u32 q=h>>(3+k*5);i32 X=((i32)(q&3)-1)*s*2/3,Y=((i32)(q>>2&3)-1)*s*2/3;if(q&16)ln16(x*16,y*16,(x+X)*16,(y+Y)*16,t,a);else if(k&1)ln16((x+X)*16,(y-s)*16,(x+X)*16,(y+Y)*16,t,a);else{mix(x+X,y+Y,t,a);mix(x+X+1,y+Y,t,a);mix(x+X,y+Y+1,t,a);}}
  ln16((x-s)*16,y*16,(x+s*(h>>29&1))*16,y*16,t,a);}

/* ---- the slow field, renewed a few rows at a time ---- */
static i32 pR,pX,pY;
static void field(void){static i32 t,cyj;i32 o=full?0:fsub*21,e=full?121:o+21;if(full||!fsub){t=DT;cyj=S.jp>>5;}fsub=full?0:(fsub+1)%6;full=0;if(e>121)e=121;
  i32 sph=(S.world==DERIVA||S.world==RET)&&S.view<2;
  for(i32 y=o;y<e;y++){YIELD();for(i32 x=0;x<121;x++){i32 v=0;
    if(sph){i32 dx=2*x-pX,dy=2*y-pY,d=dx*dx+dy*dy,R=pR+3;if(d<R*R){i32 z=isq(R*R-d)+R/3,u=dx*300/z,w=dy*300/z;     /* the skin of the sphere */
        i32 ux=u*3/2+w/2+t/14,wy=w*3-u/2;i32 q=vn(ux+300,wy,3),q2=vn(ux,wy+500+t/40,5);v=fb(ux+q*2,wy*3/2+q2*3+(anomE>>3),7);}}
    else{i32 cy=S.view==2?cyj>>2:S.world==ABISMO?cyj:0;i32 k=S.view==1?3:5,X=x*k+(S.world==ABISMO||S.world==SIREN?t/9:t/30),Y=(y+cy)*k;i32 q=vn(X/2+t/16,Y/2,11+S.world),q2=vn(X/2,Y/2-t/19,13+S.world);
      v=fb(X/2+q*(2+(anomE>>8)),Y/2+q2*2+t/50,17+S.world);}
    fld[y*121+x]=v;}}}
static inline i32 fat(i32 x,i32 y){const u16*f=fld+(y>>1)*121+(x>>1);i32 a=f[0];if(x&1)a=(a+f[1])>>1;if(y&1){i32 b=f[121];if(x&1)b=(b+f[122])>>1;a=(a+b)>>1;}return a;}
/* how strongly a contour passes through this point: the same width on steep and flat ground */
static inline i32 contour(i32 x,i32 y,i32 v,i32 stp){i32 x2=x<W-1?x+1:x-1,y2=y<W-1?y+1:y-1,gx=fat(x2,y)-v,gy=fat(x,y2)-v;if(gx<0)gx=-gx;if(gy<0)gy=-gy;i32 g=(gx>gy?gx+gy/2:gy+gx/2)+2,m=v%stp;if(m>stp/2)m=stp-m;i32 c=256-m*200/g;return g<4?0:CL(c,0,256);}

static void stars(i32 dr,i32 y1){for(i32 i=0;i<110;i++){u32 h=hs(i,77);i32 x=(((h&1023)*4-(dr>>(3+(i&3))))&4095)*W>>12,y=(h>>10&1023)*W>>10;if(y>=y1)continue;i32 b=40+(h>>20&127)+(vn(DT*2+i*999,i*300,2)-128)/3;put(x,y,CL(b,12,220));if(b>160){add(x+1,y,40);add(x-1,y,40);add(x,y-1,30);add(x,y+1,30);}}}

static void nyx(i32 x,i32 y,i32 r,i32 e){glow(x,y,r*4,46*e>>8);disc(x,y,r,5);ring(x,y,r,1,120,e);i32 a=(vn(DT*5,9,4)-128)*r/160;disc(x+a,y-r/5,r/4,200);glow(x+a,y-r/5,r,90);}

static void ship(i32 x,i32 y,i32 s,i32 a,i32 lit){
  tf(x,y,s,a);i32 e=70+lit/4,hi=100+lit/3;
  line(1,-15,1,-46,130,230);line(-7,-37,9,-36,120,220);line(-4,-16,-4,-25,90,220);line(6,-15,6,-24,90,200);box(-3,-20,8,5,14,e);
  POLY(9,e,-22,13,6,14,1,21,-3,25,-9,25,-13,21);line(-6,24,-6,46,95,230);line(-5,24,-5,40,30,230);line(-16,17,-10,23,60,200);line(4,17,-2,24,60,200);
  POLY(10,e,30,18,34,18,35,26,31,26);POLY(12,e,31,25,39,24,57,43,49,45);line(35,25,53,44,50,180);line(35,31,43,30,50,180);line(41,38,49,36,50,180);
  POLY(13,e,-50,-4,-47,-9,-41,-12,-41,12,-46,10,-50,5);line(-46,-9,-46,9,60,200);
  POLY(10,e,-41,-12,8,-16,8,15,-41,12);POLY(52+lit/5,hi,-40,-12,8,-16,8,-8,-40,-6);POLY(26,0,-38,3,6,2,6,8,-38,8);
  line(-30,-13,-30,-7,30,230);line(-18,-14,-17,-8,30,230);line(-5,-15,-5,-8,30,230);line(-17,-11,-5,-12,30,200);line(-38,9,5,11,40,160);
  if(s>330){static const i16 o[8][4]={{-34,-2,-31,4},{-31,4,-28,-2},{-25,4,-22,-3},{-22,-3,-19,4},{-15,-3,-12,-3},{-15,4,-12,4},{-8,-3,-8,4},{-5,-3,-1,-3}};(void)o;}
  static const u8 wn[5]={0,1,3,4,6};for(i32 i=0;i<5;i++){i32 q=-34+wn[i]*6;line(q,-1,q+2,-1,150+(vn(DT/2+i*700,i*90,8)>>2),240);}
  POLY(8,e,8,-15,14,-16,14,15,8,14);line(11,-15,11,14,60,180);
  POLY(12,e,14,-17,22,-22,36,-22,43,-14,45,0,43,14,34,20,20,19,14,14);POLY(48+lit/6,hi,14,-17,22,-22,36,-22,31,-15,15,-12);
  box(16,-10,10,18,20,100);line(19,-10,19,8,70,200);line(23,-10,23,8,70,200);line(16,-5,26,-5,70,200);line(16,0,26,0,70,200);line(16,4,26,4,70,200);
  i32 X=PX(38,-1)>>4,Y=PY(38,-1)>>4,g=150+(vn(DT*2,40,9)>>2)-20;disc(X,Y,10*s>>8,6);ring(X,Y,10*s>>8,1,90,230);ring(X,Y,7*s>>8,1,140,220);glow(X,Y,16*s>>8,g*3/5);disc(X,Y,4*s>>8,222);}

static void lights(i32 y0,i32 y1){for(i32 i=0;i<NL;i++)if(L[i].age){i32 a=L[i].age,k=L[i].kind,r=3+a/(k==2?2:5),al=(170-a)*(k==3?230:150)/170,x=L[i].x,y=CL(L[i].y,y0,y1);
    glow(x,y,7,al*2/3);if(k!=0||a<120)wring(x,y,r,i,k==3?245:170,al);if(k==3)put(x,y,245);}}

/* ---- 1. drifting ---- */
static void deriva(void){i32 bk=S.world==RET,sg=bk?-1:1;         /* the way back is the same picture in a mirror */
  i32 cl=S.view==1,j=S.jp>>8;
  for(i32 y=0;y<W;y++){i32 b=5+y/22;for(i32 x=0;x<W;x++)px[y*W+x]=b+(x>>6);}
  stars(-DT/2-(bk?S.jp/40:-S.jp/40),W);
  /* Pharos behind the planet */
  if(ev==2&&!bk){i32 e=evt*256/evl,mx=pX+(pR*(200+e/3)>>8),my=pY-pR*3/4-e/12;disc(mx,my,9,60);disc(mx-3,my+1,8,18);glow(mx+3,my-1,24,evk()/6);}
  /* glow, disc, light from the right */
  i32 R=pR,R2=R*R,G=R+R/3+10;if(bk&&S.ren)for(i32 q=0;q<3;q++)ell(pX,pY,R*(20+q*3)/12,R*(5+q)/12,-9000000,105+q*22,150-q*20,2);
  for(i32 y=CL(pY-G,0,W);y<pY+G&&y<W;y++)for(i32 x=CL(pX-G,0,W);x<pX+G&&x<W;x++){i32 dx=x-pX,dy=y-pY,d=dx*dx+dy*dy;
    if(d>=R2){i32 f=(G*G-d)*256/(G*G-R2);if(f>0){i32 k=CL(128+(dx*sg-dy/3)*170/R,bk&&S.ren?120:0,256);add(x,y,(f*f>>8)*k/256*76>>8);}}
    else{i32 lt=CL((dx*sg*230-dy*50)/R+(bk?S.ren?190:40:120),bk&&!S.ren?6:bk?90:14,300);i32 v=fat(x,y),q=0;static const i16 lv[5]={0,1536,1888,2176,2400};static const i16 tq[5]={20,46,84,64,106};q=20;for(i32 i=1;i<5;i++){i32 f=CL((v-lv[i])*6+128,0,256);q+=(tq[i]-tq[i-1])*f>>8;if(f>40&&f<216)q+=14;}
      i32 t=q*lt>>8;i32 ex=dx+sg*R/14,ey=dy-R/26;i32 rm=CL((ex*ex+ey*ey-R2+R)*128/R,0,256);t+=CL((dx*sg+R/3)*230/R,0,190)*rm>>8;i32 ed=CL((R2-d)*128/R,0,256);px[y*W+x]=CL(px[y*W+x]+((t+4-px[y*W+x])*ed>>8),4,236);}}
  if(bk&&S.ren){for(i32 q=0;q<3;q++)ell(pX,pY,R*(20+q*3)/12,R*(5+q)/12,-9000000,130+q*22,190-q*20,1);                      /* the rings: all that was played, going round */
    for(i32 i=0;i<NM;i++)if(M[i].n)for(i32 k=0;k<M[i].n;k++){u32 a=(u32)(i*6+k)*59652323u*7+DT*(M[i].user?90000u:60000u);i32 q=(i+k)%3,ex=R*(20+q*3)/12*(sn(a+(1u<<30))>>3)>>12,ey=R*(5+q)/12*(sn(a)>>3)>>12;i32 x=pX+ex+ey/9,y=pY+ey-ex/80;i32 dx=x-pX,dy=y-pY;if(ey<0&&dx*dx+dy*dy<R2)continue;glow(x,y,M[i].user?6:4,90);if((u32)x<W&&(u32)y<W)px[y*W+x]=M[i].user?246:220;}}
  if((ev==3&&!bk)||(ev==1&&bk)){i32 k=evk();for(i32 i=0;i<5;i++){i32 r=(evt/2+i*34)%170;wring(pX+sg*R/3,pY-R/5,r+4,i+3,150,k*(170-r)/260);}}
  /* the drift: slow, never level for long */
  i32 bx=(vn(DT*2/3,0,21)-128)/16,by=(vn(0,DT*2/3,22)-128)/12,an=(vn(DT/2,7,23)-128)*60000;
  i32 s=cl?700-j*5/4:290-j/6,x=cl?112+j/12:164,y=cl?128+j/12:126+j/14;if(bk){s=cl?400+j/2:236+j/4;x=cl?92:86-j/16;y=cl?116-j/14:128-j/10;}       /* the narrow end leads: away from the planet, the engine still turned to it */
  if(ev==1&&!bk){i32 e=evt*256/evl,nx=250-e*270/256;if(!cl||1)nyx(nx,cl?52:176-e/6,cl?11:7,256);}
  ship(x+bx,y+by,s,(u32)(-24000000+an*5),bk?ev==5?0:16:ev==4?90:30+CL(j/3,0,60));
  if(bk){if(ev==3){i32 k=evk();for(i32 i=0;i<60;i++){u32 h=hs(i,15);i32 q=(h&255)*W/256,yy=((h>>8&255)*W/256+DT*(1+(i&3))/6)%W;i32 b=vn(DT*7+i*300,i*77,6);if(b>110)add(q,yy,(b-80)*k>>7);}}lights(20,220);return;}
  if(ev==4){i32 k=evk();for(i32 i=0;i<70;i++){u32 h=hs(i,5);i32 q=(h&255)*W/256+(DT*(2+(i&3))/5),yy=(h>>8&255)*W/256+(q>>2);q%=W;yy%=W;i32 b=vn(DT*9+i*300,i*77,6);if(b>120)add(q,yy,(b-90)*k>>8);}}
  if(ev==5){i32 k=evk();for(i32 i=0;i<3;i++){i32 r=((evt*2/3)+i*60)%180;ring(x+bx-(cl?110:46),y+by,r+3,1,120,k*(180-r)/360);}}
  lights(20,220);}

/* ---- 2. inside the ship ---- */
static i32 fx=120,fy=124;
static void person(i32 i,i32 x,i32 y,i32 lt){who_t*c=&C[i];i32 k=lt/2;
  if(c->sleep)return;i32 w=c->st==1||c->st==2?sn((u32)c->step<<18)/7000:0,d=c->st==2?-1:c->st==1?1:i==0||i==1?-1:1,z=ts>300;
  static const u8 suit[4]={34,58,46,40};i32 su=suit[i]+k/4,ed=105+k/2;
  {i16 a[8]={x-3,y-12,x,y-12,x+w,y,x-2+w,y},b[8]={x,y-12,x+3,y-12,x+2-w,y,x-w,y};poly(b,4,su*2/3,ed*2/3);poly(a,4,su,ed);}
  {i16 q[12]={x-4,y-22,x-2,y-24,x+2,y-24,x+4,y-22,x+3,y-11,x-3,y-11};poly(q,6,su,ed);}
  i32 ar=ev==i+1&&S.world==NAVE?(vn(DT*5,i*50,3)-128)/45:0,hx=x+d*7,hy=y-15+ar;if(c->st){hx=x+d*3-w/2;hy=y-12;}
  line(x+d,y-21,(x+hx)/2+d,(y-21+hy)/2+2,ed+20,256);line((x+hx)/2+d,(y-21+hy)/2+2,hx,hy,ed+20,256);
  i32 X=PX(x,y-28)>>4,Y=PY(x,y-28)>>4,r=CL(9*ts>>9,4,11);
  for(i32 b=-r-1;b<=r+1;b++)for(i32 a=-r-1;a<=r+1;a++){i32 q=a*a+b*b,A=a*d;if(q>(r+1)*(r+1))continue;
    i32 hair=b<-r/3||A<-r/3;if(i==0||i==2)hair=b<-r/3||A<-r/6;if(q>r*r-r/2){if(hair)put(X+a,Y+b,6);continue;}
    i32 t=hair?8:A>r/3?166+k/3:124+k/3;if(z&&!hair&&b>r/3&&b<r/2+1&&A>r/4)t=60;if(z&&!hair&&b==-r/6&&A>r/5&&A<r*2/3)t=20;
    if(i==3&&!hair&&b>r/4)t=t*2/5;put(X+a,Y+b,t);}
  if(i==0||i==2)for(i32 b=0;b<r+1;b++)for(i32 a=0;a<1+z*2;a++)put(X-d*(r-1-a),Y+b,6);
  if(i==2){i32 g=1+z*3;rect(d>0?X-r/4:X-r-1,Y-g/2-1,r+r/4+2,g+1,232);glow(X+d*r/2,Y-1,r*2,70);}}
static void cabin(i32 x,i32 y,i32 w,i32 h,i32 lt){box(x,y,w,h,14+lt/6,0);{i32 X=PX(x+w/2,y+4)>>4,Y=PY(x+w/2,y+4)>>4;glow(X,Y,(w/2+8)*ts>>8,8+lt/4);}for(i32 i=x+6;i<x+w;i+=13)line(i,y,i,y+h,16+lt/6,150);line(x,y+7,x+w,y+7,24+lt/5,180);line(x,y+10,x+w,y+10,20+lt/6,120);
  for(i32 i=0;i<w/16;i++){u32 q=hs(i+x,y);i32 a=x+5+i*15;line(a,y+3,a+4,y+3,CL(vn(DT+i*800+x*30,i*90,5)*(120+lt)/200,20,190),220);(void)q;}
  line(x,y+h,x+w,y+h,60+lt/3,256);line(x,y+h+1,x+w,y+h+1,30,256);}
static void nave(void){i32 h=hour(),nt=h<6||h>=22,cl=S.view==1;static i32 lt=140;i32 want=ev==5?20:nt?34:h<8||h>19?90:150;lt+=(want-lt)/12+(want>lt)-(want<lt);
  for(i32 i=0;i<W*W;i++)px[i]=4+i/W/30;
  if(cl){i32 f=ev>0&&ev<5?ev-1:(h/3+DT/(TPS*60))&3;static const u8 q[7][2]={{0,0}};(void)q;i32 gx=C[f].x>>8,gy=(C[f].fl?190:120)-12;fx+=(gx-fx)/18+(gx>fx)-(gx<fx);fy+=(gy-fy)/18+(gy>fy)-(gy<fy);i32 vx=CL(fx,60,180),vy=CL(fy,100,146);tf(120-vx*560/256,120-vy*560/256,560,0);}
  else tf(0,-2,256,0);
  if(!cl)stars(DT/2,W);
  /* hull */
  if(!cl){line(150,50,150,20,120,220);line(143,29,157,29,110,200);line(120,200,120,230,95,220);line(118,200,118,220,50,200);line(66,199,60,214,70,200);line(44,214,78,214,80,200);}
  POLY(9,0,4,96,10,72,24,56,40,50,214,46,228,56,236,76,236,176,228,194,212,202,40,200,22,192,8,168);
  POLY(-1,95,4,96,10,72,24,56,40,50,214,46,228,56,236,76,236,176,228,194,212,202,40,200,22,192,8,168);
  line(42,54,212,50,40,200);line(42,197,212,199,40,200);
  /* bridge, sound lab, garden, bunks */
  cabin(14,62,98,60,lt);cabin(130,62,96,60,lt*3/4);cabin(20,132,92,58,lt*4/5);cabin(130,132,94,58,lt/2);
  /* the window: the planet outside, larger as the journey goes */
  {i16 q[12]={15,80,24,70,60,70,60,104,24,104,15,96};poly(q,6,5,130);i32 a=ev==1?evk()/5:0;i32 s=ts;for(i32 yy=71;yy<104;yy++)for(i32 xx=24;xx<60;xx++){}
   i32 cx=PX(28,104)>>4,cy=PY(28,104)>>4,r=30*s>>8,x0=PX(17,71)>>4,x1=PX(60,71)>>4,y0=PY(17,71)>>4,y1=PY(17,104)>>4;for(i32 y=CL(y0,0,W-1);y<y1&&y<W;y++)for(i32 x=CL(x0,0,W-1);x<x1&&x<W;x++){i32 lx=(x-x0)*256/s,ly=(y-y0)*256/s;if(lx<8&&(ly<8-lx||ly>25+lx))continue;i32 dx=x-cx,dy=y-cy,d=dx*dx+dy*dy;if(d<r*r){i32 v=vn(dx*600/s+DT/8,dy*1500/s+dx*3,9);px[y*W+x]=CL((v>130?72:44)+a+dx*60/r+(d>r*r-r*3?90:0),6,230);}else if((hs(x,y)&127)==0)put(x,y,130);}
   line(42,70,42,104,40,256);poly(q,6,-1,130+a);glow(PX(30,92)>>4,PY(30,92)>>4,44*s>>8,34+a/2);}
  /* the panel of Marek */
  {i16 q[8]={72,122,76,108,106,106,108,122};poly(q,4,16,80);for(i32 i=0;i<12;i++){i32 b=vn(DT*(ev==2?5:1)+i*900,i*70,4);i32 v=ev==2?b*b/200:b/2;box(78+(i%6)*5,110+(i/6)*5,3,2,CL(v,20,235),0);}
   box(78,80,26,20,8,90);i32 ly=0;for(i32 i=0;i<=24;i++){i32 am=2+brth/170,y=90+(sn((u32)i*300000000u+DT*9000000u)*am>>15)*(sn((u32)i*89478485u)>>8)/128;if(i)line(78+i,ly,79+i,y,175,256);ly=y;}if(ev==2)glow(PX(91,112)>>4,PY(91,112)>>4,30*ts>>8,evk()/3);}
  /* the column of SIREN, and the ladder */
  box(113,58,15,136,7,70);for(i32 y=64;y<194;y+=7)line(116,y,125,y,36,200);
  {i32 k=ev==0?evk():0,b=90+brth/14+k/3;siren(PX(120,92)>>4,PY(120,92)>>4,7*ts>>8,CL(b+30,0,235),256);glow(PX(120,92)>>4,PY(120,92)>>4,(22+k/12)*ts>>8,CL(b/2+k/5,0,140));}
  /* Ari: resonators along the hull */
  for(i32 i=0;i<7;i++){i32 q=ev==3?(vn(DT*7,i*600,6)-128)*evk()/9000:0,x=192+i*5;line(x+q,76+i*2,x-q,118,60+(ev==3?evk()/3:0),230);}box(136,104,30,18,12,70);ring(PX(151,92)>>4,PY(151,92)>>4,10*ts>>8,1,90,230);ring(PX(151,92)>>4,PY(151,92)>>4,6*ts>>8,1,120+brth/20,220);line(138,108,163,108,120,200);line(138,112,156,112,80,200);
  if(ev==3)glow(PX(212,96)>>4,PY(212,96)>>4,36*ts>>8,evk()/4);
  /* Cael: plants and the tank */
  box(78,150,28,40,9,110);{i32 X=PX(92,172)>>4,Y=PY(92,172)>>4;glow(X,Y,24*ts>>8,62);for(i32 i=0;i<5;i++){i32 y=188-((DT/3+i*17)%36),x=84+i*4+(vn(DT*3+i*99,i,2)-128)/50;add(PX(x,y)>>4,PY(x,y)>>4,150);}for(i32 i=0;i<3;i++){i32 lx=84+i*7,ly=189;for(i32 k=1;k<8;k++){i32 x=84+i*7+(vn(DT*2+k*60,i*200,3)-128)*k/200,y=189-k*(3+i%2);line(lx,ly,x,y,130,220);lx=x;ly=y;}}}
  for(i32 i=0;i<5;i++){i32 x=26+i*9;for(i32 k=-2;k<3;k++)line(x,181,x+k*2+(vn(DT+i*500,k*90,2)-128)/70,170-((i*7)%5)+(k<0?-k:k)*2,70+i*6,220);}box(22,181,50,9,14,70);
  /* bunks */
  for(i32 i=0;i<4;i++){i32 x=135+(i&1)*42,y=i<2?160:184;box(x,y,38,5,18,70);line(x,y-13,x+38,y-13,30,160);
    if(C[i].sleep&&(i<3||!GONE)){i32 b=ev==5?evk()/3:0;i16 q[8]={x+9,y,x+12,y-5,x+33,y-4,x+36,y};poly(q,4,22,64+b/2);i32 X=PX(x+6,y-3)>>4,Y=PY(x+6,y-3)>>4;disc(X,Y,3*ts>>8,115+b/2);disc(X-1,Y-1,2*ts>>8,20);if(ev==5)glow(X,Y,24*ts>>8,b*3/4);}}
  for(i32 i=0;i<4;i++)if(i<3||!GONE)person(i,C[i].x>>8,122+C[i].fl*68/256,lt);
  if(ev==5){i32 e=evt-TPS*8;if(e>0){i32 x=24+(e*190/(evl-TPS*8)),y=(x<120?96:164)+(vn(DT*3,5,3)-128)/14;glow(PX(x,y)>>4,PY(x,y)>>4,34*ts>>8,90);glow(PX(x,y)>>4,PY(x,y)>>4,7*ts>>8,150);}}
  if(ev==6){i32 k=evk();for(i32 i=0;i<260;i++){u32 q=rn();add(q%W,40+(q>>9)%170,(q>>20&127)*k>>9);}for(i32 i=0;i<4;i++){static const u8 z[4][2]={{40,60},{91,78},{160,76},{180,150}};i32 X=PX(z[i][0],z[i][1])>>4,Y=PY(z[i][0],z[i][1])>>4;for(i32 j=0;j<3;j++){u32 q=hs(i*7+j,DT/50);for(i32 b=0;b<9;b++)if(q>>b&1){add(X+j*9+b%3*2,Y+b/3*2,k*3/4);add(X+j*9+b%3*2+1,Y+b/3*2,k*3/4);}}glow(X+10,Y+3,24,k/4);}}
  /* the sun goes round: one long stripe of light through the ship, with the hour */
  {i32 m=S.jp-16384;if(m>0&&m<43690){i32 e=m<6000?m*256/6000:m>37690?(43690-m)*256/6000:256,x0=8+m/195;i32 X0=PX(x0,58)>>4,Y0=PY(0,58)>>4,Y1=PY(0,194)>>4,w=11*ts>>8;for(i32 Y=CL(Y0,0,W);Y<Y1&&Y<W;Y++){i32 y=58+(Y-Y0)*256/ts,c=X0+(Y-Y0)/3;if(y>118&&y<130)continue;for(i32 q=-w;q<=w;q++)if(c+q>8&&c+q<(cl?W:232))add(c+q,Y,(w-(q<0?-q:q))*e*(cl?46:62)/(w<<8));}}}
  for(i32 i=0;i<NL;i++)if(L[i].age){i32 a=170-L[i].age,x=L[i].x*200/240+20,y=L[i].y<120?66:136;i32 X=cl?L[i].x:PX(x,y)>>4,Y=cl?30+L[i].y/8:PY(x,y)>>4;glow(X,Y,L[i].kind==3?18:14,a*(L[i].kind==3?1:1)*2/3);rect(X-3,Y,6,1,L[i].kind==3?250:215);}}

/* ---- the ship over the sea ---- */
static void sea(i32 sy,i32 lx,i32 lw,i32 lb,i32 sw){                            /* from the horizon down. lx, lw, lb: the light on it. sw: a slow swell coming */
  for(i32 y=sy;y<W;y++){if(!(y&7))YIELD();i32 d=y-sy+4,z=9000/d,sp=d<14?1:d<44?2:4,q0=0,q1=0,zz=z*9+DT*5,z2=z*22,w=lw+d/5,rise=sw>0?CL(90-(d-sw>0?d-sw:sw-d)*600/(40+sw*2),0,90):0;
    for(i32 x=0;x<W;x++){if(!(x&(sp-1))){if(!x)q1=(vn(-120*z/24+DT*2,zz,30)+vn(-120*z/9-DT*3,z2,31))/2-128;q0=q1;i32 X=x+sp-120;q1=(vn(X*z/24+DT*2,zz,30)+vn(X*z/9-DT*3,z2,31))/2-128;}
      i32 q=q0+(q1-q0)*(x&(sp-1))/sp,a=16+d/7+(q>22?CL(q*2,0,90)*40/(20+d/2)+10:0)+(q>-14?rise:rise/3);i32 bx=x-lx;if(bx<0)bx=-bx;if(bx<w&&q>-8)a+=(w-bx)*lb/w;px[y*W+x]=CL(a,2,236);}}}
static void super_(void){i32 j=S.jp>>6,cl=S.view==1,sy=cl?158:118,k=ev>0?evk():0;       /* j: how far down she has come */
  static i16 cl_[W/4+2];for(i32 y=0;y<sy;y++){i32 h=sy-y,b=15+CL(46-h/2,0,46)+y/20;if(!(y&3))for(i32 x=0;x<=W/4;x++){i32 v=vn(x*5+DT/3+y,y*(cl?9:14)+DT/9,34)+vn(x*13+DT/2,y*30,35)/2-190;cl_[x]=v>0?v*(40+CL(80-h,0,60))/130:0;}
    for(i32 x=0;x<W;x++){i32 f=x&3;px[y*W+x]=CL(b+(cl_[x>>2]*(4-f)+cl_[(x>>2)+1]*f)/4,3,200);}}
  if(!cl){i32 mx=52,my=58+j/40;disc(mx,my,17,74);disc(mx+5,my-3,15,32);glow(mx-3,my+2,40,30);}                     /* Pharos */
  i32 sx=(cl?126:148)+(vn(DT/2,3,20)-128)/14,yy=(cl?26+j/19:30+j*46/1024)+(vn(DT,3,21)-128)/26,s=cl?360+j*3/8:170+j/5,bot=yy+(24*s>>8);
  i32 sw=ev==2?(evt*150/evl)%150:0,col=ev==1?k:0,lb=40+j/9+(cl?40:0);
  sea(sy,ev==1?84:sx,ev==1?10:12+j/60,ev==1?60+k*2/3:lb,sw);
  for(i32 x=0;x<W;x++)add(x,sy,34);glow(120,sy,cl?90:120,20);
  /* the light under the hull */
  for(i32 y=bot;y<sy;y++){i32 e=(y-bot)*(cl?9:12)/(sy-bot+1)+2;for(i32 x=-e;x<=e;x++)add(sx-2+x,y,(e-(x<0?-x:x))*(10+j/80)/e+4);}
  if(col){for(i32 y=0;y<sy+20;y++){i32 e=5+(sy+20-y)/26+(vn(y*24+DT*9,5,36)-128)/40;for(i32 x=-e;x<=e;x++)add(84+x+(vn(y*8,DT*2,37)-128)/40,y,(e+1-(x<0?-x:x))*col*3/5/(e+1));}glow(84,sy+10,46,col/2);}
  ship(sx,yy,s,(vn(DT/3,9,23)-128)*90000,40);
  if(ev==3)for(i32 i=0;i<5;i++){i32 e=evt-i*TPS*2;if(e>0){i32 r=e/3%110;ell(120,sy+46,r,r/4,0,190,k*(110-r)/130,0);}}
  if(ev==4){i32 e=evt*256/evl,x=252-e*270/256,y=sy-8+(e-128)*(e-128)/(cl?300:420);nyx(x,y,cl?11:7,256);glow(x,sy+(sy-y)/3+6,20,60);}
  /* the water writes: bubbles that hold a sign, more of them the lower the ship is */
  for(i32 i=0;i<9;i++){i32 on=ev==3?256:i<2+j/200?150:0;if(!on)continue;i32 n=DT/(4+i%3)+i*61,u=n%190,x=(hs(i,n/190)&255)*200/256+20+(vn(DT*2,i*300,38)-128)/9,y=sy+52-u,a=(u<30?u*8:u>140?(190-u)*5:240)*on>>8,rr_=(cl?9:6)+i%3*2;ell(x,y,rr_,rr_,0,175,a,0);glyph(x,y,rr_/2,i*7+n/190,205,a);if(u<6)ell(x,sy+50,u*2,u/2+1,0,150,150,0);}
  lights(sy+8,226);}

/* ---- the abyss ---- */
static void jelly(i32 x,i32 y,i32 s,i32 al,i32 sd){glow(x,y,s*2>70?70:s*2,60*al>>8);i32 lx=0,ly=0,big=s>30;
  if(big)for(i32 b=-s*13/16;b<=0;b++)if((u32)(y+b)<W){i32 h=isq(s*s-b*b*256/169*1);for(i32 a=-h;a<=h;a++)if((u32)(x+a)<W){u8*p=&px[(y+b)*W+x+a];*p=*p-(*p*al*5>>11);}}
  for(i32 c=0;c<(big?4:1);c++)for(i32 q=0;q<=12;q++){i32 xx=x*16-(s*sn((u32)q*178956970u+(1u<<30))>>11),yy=y*16-(s*(13-c*3)*sn((u32)q*178956970u)>>15);if(q)ln16(lx,ly,xx,yy,170-c*20,(al*220>>8)-c*40);lx=xx;ly=yy;}
  if(big){for(i32 l=1;l<8;l++){i32 bx=(x-s)*16+l*s*4;ln16(x*16+(bx-x*16)/3,y*16-s*11,bx,y*16,130,al/2);}ell(x,y,s,s/7,0,150,al*2/3,0);ell(x,y-s/3,s/3,s/5,0,215,al*(150+brth/12)>>8,0);glow(x,y-s/3,s/2,al/3);}
  i32 nl=big?9:5;for(i32 l=0;l<nl;l++){i32 bx=(x-s)*16+l*s*32/(nl-1),yy=y*16;lx=bx;ly=yy;for(i32 q=1;q<(big?11:8);q++){i32 X=bx+(vn(q*(big?70:110)-DT*5,l*140+sd*900,45)-128)*q*s/(big?150:90),Y=yy+q*s*(big?5:7);ln16(lx,ly,X,Y,140,(170-q*(big?13:20))*al>>8);lx=X;ly=Y;}}}
static void abismo(void){i32 j=170+(S.jp>>6)*853/1024,cl=S.view==1;   /* 170..1023: it begins just under the surface */
  i32 um=ev==3?CL(evk(),0,256):0,sy=112-j*3/4,sh=CL(560-j,0,560),dk=CL(1023-j,0,1023);
  static u8 ray[330];if(sh>0)for(i32 i=0;i<330;i+=2)ray[i]=ray[i+1]=vn(i*5+300,DT*2,33);
  static i16 r0[W+1],r1[W+1];i32 lg_=58+dk/34+(ev==5?evk()/3:0);
  for(i32 x=0;x<W;x++)r1[x]=fat(x,0);r1[W]=r1[W-1];
  for(i32 y=0;y<W;y++){YIELD();i32 base=9+dk*46/1023-(y*dk/1023)/8;if(base<4)base=4;
    for(i32 x=0;x<=W;x++)r0[x]=r1[x];if(y<W-1){const u16*f=fld+((y+1)>>1)*121;if((y+1)&1){const u16*g=f+121;for(i32 x=0;x<W;x+=2){i32 a=(f[0]+g[0])>>1,b=(f[1]+g[1])>>1;r1[x]=a;r1[x+1]=(a+b)>>1;f++;g++;}}else for(i32 x=0;x<W;x+=2){r1[x]=f[0];r1[x+1]=(f[0]+f[1])>>1;f++;}r1[W]=r1[W-1];}
    for(i32 x=0;x<W;x++){i32 v=r0[x],gx=r0[x+1]-v,gy=r1[x]-v;if(gx<0)gx=-gx;if(gy<0)gy=-gy;i32 g=(gx>gy?gx+(gy>>1):gy+(gx>>1))+2,m=v%250;if(m>125)m=250-m;i32 b=base+((v-2048)>>7);if(g>3&&m*200<256*g)b+=(256-m*200/g)*lg_>>8;
      if(sh>0){i32 r=ray[x+y/3]-120;if(r>0)b+=r*sh/560*(260-y)/330;}px[y*W+x]=CL(b,2,236);}}
  if(cl){                                                              /* near: beside one creature, beside one tower, inside the rings */
    i32 a=CL(256-(j-400)*2,0,256),b=CL(256-((j<640?640-j:j-640)-110)*2,0,256),c=CL((j-800)*2,0,256);
    if(a>0)jelly(116+(vn(DT/2,5,44)-128)/5,84+(j-170)/5+(vn(DT,60,44)-128)/8,58,a,3);
    if(b>0){i32 e=ev==1?evk():0,o=(j-640)*3/2,lx0=0,lx1=0,ly=0;                /* a wall of water with rooms of light in it */
      for(i32 q=0;q<=13;q++){i32 y=q*20-10,h=y+o,w=54+h/14+(vn(h*7,DT*2,40)-128)/16,x=134+(vn(h*4-DT,60,41)-128)/9,x0=(x-w)*16,x1=(x+w)*16;
        for(i32 yy=y;yy<y+20;yy++)if((u32)yy<W)for(i32 xx=CL(x-w+2,0,W);xx<x+w-2&&xx<W;xx++){i32 u=(xx-x)*256/w;px[yy*W+xx]=px[yy*W+xx]*(256-b*3/4)>>8;add(xx,yy,((u<-150?(-u-150)/2:0)+12)*b>>8);}
        if(q){ln16(lx0,ly*16,x0,y*16,185,b);ln16(lx1,ly*16,x1,y*16,150,b);}ell(x,y,w,8,0,120+e/4,b*2/3,1);
        for(i32 i=-2;i<3;i++){i32 lit=vn(DT*2+q*700+i*90+(o/20)*0,i*200+q*31,42);if(lit>96)glow(x+i*w*2/5,y+12,8+e/50,(lit-70)*b>>8);ln16((x+i*w*2/5-4)*16,(y+16)*16,(x+i*w*2/5-4)*16,(y+8)*16,150,b/2);ln16((x+i*w*2/5+4)*16,(y+16)*16,(x+i*w*2/5+4)*16,(y+8)*16,150,b/2);}
        lx0=x0;lx1=x1;ly=y;}
      jelly(30+(vn(DT/3,9,44)-128)/9,170-o/3,10,b*2/3,1);}
    if(c>0){i32 e=ev==4?evk():0;for(i32 i=0;i<8;i++){i32 r=20+i*21+brth*i/160;wring(120,128,r,i,120+e/3-i*3,c*(250-i*14)*(150+e/3)>>16);if(i<5)for(i32 k=0;k<3+i;k++){u32 p=(u32)k*(4294967295u/(3+i))+DT*(i&1?90000u:-70000u);glyph(120+((r+10)*sn(p+(1u<<30))>>15),128+((r+10)*sn(p)>>15),5,i*9+k,150,c*2/3);}}glow(120,128,60+brth/40,(70+e/3)*c>>8);disc(120,128,6,c*225>>8);}}
  else{
    /* the cities, made of water */
    i32 cv=CL(256-(j<560?560-j:j-560)*256/330,0,256),ce=ev==1?evk():0;if(cv>0){i32 by=250+(560-j)/3,gl=(70+ce*3/4)*cv>>8;
      for(i32 i=-5;i<=5;i++){i32 a=i<0?-i:i;i32 hh=(110)-a*a*3-(a*47%31)+(ce>>4),x=120+i*22,w=8-a/2;i32 px0[2]={0,0},yy=by;
        for(i32 q=0;q<=10;q++){i32 y=by-hh*q/10,ww=q==10?0:w-(q*w/22)+(vn(q*200+a*70,DT*2,40)-128)/50,o=(vn(q*90-DT*2,a*300,41)-128)/28;if(q){for(i32 s=-1;s<2;s+=2)ln16((x+px0[1]*0+s*px0[0]+px0[1])*16,yy*16,(x+s*ww+o)*16,y*16,120+ce/4,gl*2>255?255:gl*2);if(q<10&&q%2==0)ln16((x-ww+o)*16,y*16,(x+ww+o)*16,y*16,90+ce/3,gl);}px0[0]=ww;px0[1]=o;yy=y;}
        for(i32 q=1;q<9;q++){i32 b=vn(DT*2+q*700+a*90,a*200,42);if(b>105)glow(x,by-hh*q/10,3+ce/60,(b-80)*gl/130);}}
      if(ce)glow(120,by-40,110,ce/4);}
    /* the mind at the bottom: the epicentre */
    i32 ab=CL((j-640)*256/300,0,256);if(ab>0){i32 e=ev==4?evk():0;for(i32 i=0;i<11;i++){i32 r=6+i*10+brth*i/420;wring(120,118,r,i,110+e/3-i*4,(ab*(230-i*17)>>8)*(150+e/3)/256);}glow(120,118,26+brth/50,(60+e/4)*ab>>8);disc(120,118,3,ab*220>>8);}
    for(i32 i=0;i<4;i++){i32 d=250+i*190-j;if(d<-200||d>200)continue;jelly((i*83+DT/(9+i*3)*((i&1)?1:-1)+4000)%300-30,120+d*3/4+(vn(DT*2,i*500,44)-128)/3,9+i%3*2,256,i);}}
    /* snow of the deep */
    for(i32 i=0;i<44;i++){u32 h=hs(i,9);i32 x=((h&255)+(vn(DT+i*200,i,46)-128)/12)*W>>8,y=((h>>8&255)*W/256+DT/(6+(i&7))-j/2*(1+(i&1))+48000)%W;add(x,y,30+(h>>18&63));}
  if(ev==2){i32 e=evt*256/evl,y=CL(sy,-20,90)+10+e*230/256,al=e<190?256:(256-e)*256/66;nyx(120+(vn(DT,8,3)-128)/8,y,cl?12:8,al);for(i32 q=0;q<40;q++)for(i32 x=-q/3;x<=q/3;x++)add(120+(vn(DT,8,3)-128)/8+x,y+10+q,(40-q)*al>>9);}
  if(ev==4){i32 e=evk();for(i32 l=0;l<7;l++){i32 lx=0,ly=0;for(i32 q=0;q<=15;q++){i32 y=240-q*(8+e/50),x=120+(l-3)*(5+(q<4?(4-q)*4:0))+(vn(q*120-DT*4,l*60,47)-128)/12;if(q)ln16(lx*16,ly*16,x*16,y*16,190,(16-q)*e/16);lx=x;ly=y;}}glow(120,232,70,e/2);}
  lights(20,225);
  if(um)for(i32 i=0;i<W*W;i++){i32 x=i%W-120,y=i/W-120,d=(x*x+y*y)>>7;px[i]=px[i]*(256-um*CL(210-d/3,120,246)/256)>>8;}}

/* ---- CRYO-7: the east corridor ---- */
static const i16 OC[16]={-41,-100,41,-100,100,-41,100,41,41,100,-41,100,-100,41,-100,-41};
static void crystal(i32 x,i32 y,i32 r,i32 h,u32 a,i32 al,i32 lit){i32 X[6],Z[6];for(i32 k=0;k<6;k++){u32 p=a+(u32)k*715827883u;X[k]=(x*16)+(r*sn(p)>>11);Z[k]=sn(p+(1u<<30));}
  i32 yt=(y-h)*16,yb=(y+h)*16,y1=(y-h/2)*16,y2=(y+h*2/5)*16;tf(0,0,256,0);glow(x,y,h>60?60:h,al*lit/900);
  for(i32 k=0;k<6;k++){i32 n=(k+1)%6;if(Z[k]+Z[n]<=0){ln16(X[k],y1,X[k],y2,60,al/3);continue;}
    i32 t=CL(26+((X[k]+X[n])/2-x*16)*52/(r*16)+lit/4+(Z[k]+Z[n]>>12),10,190);i16 q[8]={X[k]/16,y1/16,X[n]/16,y1/16,X[n]/16,y2/16,X[k]/16,y2/16};if(al>200)poly(q,4,t,0);
    i16 u[6]={X[k]/16,y1/16,X[n]/16,y1/16,x,yt/16},v[6]={X[k]/16,y2/16,X[n]/16,y2/16,x,yb/16};if(al>200){poly(u,3,CL(t+34,0,220),0);poly(v,3,t*2/3,0);}
    ln16(X[k],y1,X[n],y1,190,al*3/4);ln16(X[k],y2,X[n],y2,140,al*3/4);ln16(X[k],y1,X[k],y2,205,al);ln16(X[k],y1,x*16,yt,215,al);ln16(X[k],y2,x*16,yb,150,al);ln16(X[n],y1,x*16,yt,190,al);ln16(X[n],y1,X[n],y2,170,al);ln16(X[n],y2,x*16,yb,130,al);}}
static void ari_back(i32 x,i32 y,i32 s){tf(x,y,s,(vn(DT/2,3,52)-128)*50000);i32 e=125+brth/20;
  POLY(5,70,-8,38,-2,38,-1,68,-9,68);POLY(5,70,1,38,8,38,9,68,2,68);                                             /* seen from behind, against the light */
  POLY(7,e,-6,-6,6,-6,15,0,18,24,13,26,12,42,-12,42,-13,26,-18,24,-15,0);line(-11,6,-13,25,60,200);line(11,6,13,25,60,200);line(0,0,0,40,30,160);
  POLY(6,e,-9,-10,-10,-20,-7,-27,0,-30,7,-27,10,-20,9,-10,6,-4,-6,-4);line(-10,-22,-6,-30,170,256);line(-6,-30,6,-30,170,256);line(6,-30,10,-22,170,256);
  POLY(20,190,-13,-22,-9,-23,-9,-12,-13,-13);POLY(20,190,9,-23,13,-22,13,-13,9,-12);                                    /* and her headphones */
  POLY(14,150,14,24,23,22,24,31,15,33);if(ev==2){i32 X=PX(19,27)>>4,Y=PY(19,27)>>4;glow(X,Y,22,evk()/2);disc(X,Y,1,235);}}
static void cryo(void){i32 j=S.jp>>6,cl=S.view==1,k=ev>0?evk():0,cy=cl?110:100;static u32 mv;mv=DT*3+S.jp/2;         /* the journey is a walk to the light */
  i32 L_=70+j/6+brth/14+(ev==4?k/3:0);
  for(i32 y=0;y<W;y+=2){if(!(y&15))YIELD();for(i32 x=0;x<W;x+=2){i32 dx=x-120,dy=y-cy,ax=dx<0?-dx:dx,ay=dy<0?-dy:dy,o=(ax+ay)*181>>8;if(ax>o)o=ax;if(ay>o)o=ay;o+=3;
      i32 z=60000/o,side=ay>=ax&&ay*2>o*17/10?(dy>0?3:1):ax*2>o*17/10?2:0;i32 fr=vn(z/3+mv/2,(dx+dy*3)*900/o,53),t=7+L_*20/(o+26)+(fr>150?(fr-150)*(cl?10:22)/(o/3+40):0)+(side==3?CL(26-(ax*60/o),0,26):side==2?6:0);
      if(o<16)t+=(16-o)*12;px[y*W+x]=px[y*W+x+1]=px[y*W+W+x]=px[y*W+W+x+1]=CL(t,3,236);}}
  /* the frames of the corridor, coming very slowly */
  i32 fz=(mv>>3)&255;for(i32 i=8;i>=0;i--){i32 z=i*256+256-fz,s=23000/(z+40);if(s>560||s<8)continue;i32 vb=ev==1?(vn(DT*9,i*500,54)-128)*k/3000:0;tf(120+vb,cy,s*(cl?300:330)/256,0);i32 a=CL(256-(z-1400)/3,0,256),t=60+L_*60/(i*12+60);poly(OC,8,-1,CL(t,0,220));tf(120+vb,cy,s*(cl?300:330)/256*15/16,0);poly(OC,8,-1,30);(void)a;}
  for(i32 i=0;i<8;i++){i32 x=OC[i*2],y=OC[i*2+1],q=ev==1?(vn(DT*11,i*400,55)-128)*k/2500:0;ln16((120+x/9)*16,(cy+y/9)*16,(120+x*2+q*4)*16,(cy+y*2)*16,ev==1?170:75,ev==1?150+k/3:150);}
  glow(120,cy,46,L_/2+(ev==5?k/3:0));
  if(cl){                                                              /* near: the crystals that hang in the air */
    static const i16 c[6][4]={{120,112,17,52},{52,84,10,33},{194,96,11,36},{84,186,8,24},{168,190,9,27},{26,164,7,20}};
    for(i32 i=5;i>=0;i--){i32 S_=170+j/4,cr=c[i][2]*S_>>8,ch=c[i][3]*S_>>8,y=112+((c[i][1]-112)*S_>>8)+(vn(DT,i*400,56)-128)/10,x=120+((c[i][0]-120)*S_>>8)+(vn(DT/2,i*400,57)-128)/18,lit=60+vn(DT*2,i*600,58)/2+(ev==3?k/2:0);
      if(i<3)for(i32 q=0;q<2;q++)ell(x,y+q*9-4,cr*2+q*7,cr/2+q*2,(i32)(i-1)*50000000,120,150-q*50,2);
      crystal(x,y,cr,ch,DT*(900000u+i*170000u)+i*900000000u+(u32)S.jp*(i&1?-52000u:52000u),256,lit);
      if(i<3)for(i32 q=0;q<2;q++)ell(x,y+q*9-4,cr*2+q*7,cr/2+q*2,(i32)(i-1)*50000000,170,190-q*60,1);}}
  else{
    if(ev==3)for(i32 i=0;i<5;i++)crystal(28+i*46,66+(i*37)%50+(vn(DT,i*400,56)-128)/12,5+i%3,15+i%2*6,DT*1200000u+i*900000000u,k>200?256:k,120);
    if(ev==5)glyph(120,cy-4,18,7,235,k);
    if(j>800)glyph(120,cy-2,15,7,235,CL((j-800)*3/2,0,256));
    ari_back(118,170-j/21,300-j/6);}
  if(cl&&ev==5)glyph(120,40,16,7,235,k);
  if(ev==4)for(i32 i=0;i<5;i++){i32 r=(evt/2+i*32)%160;ell(120,cy,r,r,0,150,k*(160-r)/240,0);}
  for(i32 i=0;i<46;i++){u32 h=hs(i,19);i32 x=((h&255)*W/256+(vn(DT+i*200,i,46)-128)/8+W)%W,y=((h>>8&255)*W/256+DT/(7+(i&7)))%W;add(x,y,40+(h>>18&95)*vn(DT*3+i*500,i,59)/256);}
  lights(20,225);}

/* ---- SIREN, without a body ---- */
static void relief(i32 stp,i32 lg_){                                   /* the field with its lines, a row at a time */
  static i16 r0[W+1],r1[W+1];for(i32 x=0;x<W;x++)r1[x]=fat(x,0);r1[W]=r1[W-1];
  for(i32 y=0;y<W;y++){if(!(y&7))YIELD();for(i32 x=0;x<=W;x++)r0[x]=r1[x];if(y<W-1){const u16*f=fld+((y+1)>>1)*121;if((y+1)&1){const u16*g=f+121;for(i32 x=0;x<W;x+=2){i32 a=(f[0]+g[0])>>1,b=(f[1]+g[1])>>1;r1[x]=a;r1[x+1]=(a+b)>>1;f++;g++;}}else for(i32 x=0;x<W;x+=2){r1[x]=f[0];r1[x+1]=(f[0]+f[1])>>1;f++;}r1[W]=r1[W-1];}
    for(i32 x=0;x<W;x++){i32 v=r0[x],b=9+y/26+((v-2048)>>8);if(lg_){i32 gx=r0[x+1]-v,gy=r1[x]-v;if(gx<0)gx=-gx;if(gy<0)gy=-gy;i32 g=(gx>gy?gx+(gy>>1):gy+(gx>>1))+2,m=v%stp;if(m>stp/2)m=stp-m;if(g>3&&m*200<256*g)b+=(256-m*200/g)*lg_>>8;}px[y*W+x]=CL(b,2,236);}}}
static i32 bump(i32 x,i32 y,i32 cx,i32 cy,i32 rx,i32 ry,i32 h){i32 a=(x-cx)*256/rx,b=(y-cy)*256/ry;a=a*a+b*b>>8;return a>=256?0:(256-a)*(256-a)/256*h>>8;}
static void siren_(void){i32 j=S.jp>>6,cl=S.view==1,k=ev>0?evk():0,un=1023-j;             /* un: how far she still is from being one thing */
  relief(330,cl?0:26+j/40);
  i32 sing=0;for(i32 i=0;i<NV;i++)if(V[i].on&&(V[i].ins==I_VOX||V[i].ins==I_VOX2||V[i].ins==I_SIREN))sing=1;static i32 mo;mo+=((sing?256:0)-mo)/8;
  i32 qt=ev==3?k:0;                                                    /* silence is also her */
  if(cl){                                                              /* near: a face that is only the way the lines bend */
    glow(120,112,110,24+j/25);i32 fs=80+j*176/1023,op=CL((j-780)*256/200,0,256)*(256-qt)>>8;
    static i16 pf_[62],fc[62];for(i32 i=0;i<62;i++)pf_[i]=0;
    for(i32 y=4;y<238;y+=4){i32 lx=0,ly=0;for(i32 i=0;i<61;i++){i32 x=i*4,ax=x<120?120-x:x-120;
        i32 f=bump(x,y,120,116,78,112,44)+bump(x,y,120,122,10,34,13)+bump(x,y,120,146,16,10,12)-bump(x,y,120+(x<120?-30:30),101,24,14,19)+bump(x,y,120+(x<120?-30:30),105,15,8,13)+bump(x,y,120+(x<120?-32:32),86,30,7,6)
          +bump(x,y,120,170-mo/64,22,7,10)+bump(x,y,120,183+mo/48,18,8,11)-bump(x,y,120,176,20,3+mo/50,9+mo/16)+bump(x,y,120,208,24,16,10);f=f*fs>>8;
        i32 n=(vn(x*7+DT*2,y*9-DT,61)-128)*(14+un/12+k/6)/200,Y=y*16+n*5-f*6*(256-qt/2)/256+70,lt=(i?f-fc[i-1]:0)*-5+(pf_[i]-f)*-9;fc[i]=f;(void)ax;
        if(i)ln16(lx,ly,x*16+n*2,Y,CL(84+f*3/2+lt*3/2,20,236),CL(70+f*7+lt,24,256)*(256-qt/2)>>8);lx=x*16+n*2;ly=Y;}for(i32 i=0;i<62;i++)pf_[i]=fc[i];}
    for(i32 e=-1;e<2;e+=2){glow(120+e*30,105,16,(22+brth/24)*(256-qt)>>8);
      for(i32 w=0;w<3;w++){i32 lx=0,ly=0;for(i32 i=-6;i<=6;i++){i32 X=(120+e*30)*16+i*42,Y=(103+w)*16+(36-i*i)*(w==2?1:3)+(vn(i*40+DT*2,e*300+900,61)-128)*(4+un/40)/40+(w==2?-90:0);if(i>-6&&(w<2||i>-6))ln16(lx,ly,X,Y,w==2?120:232,(w==2?120:210)*(256-qt/2)>>8);lx=X;ly=Y;}}}         /* eyes that are shut, until she is whole */
    if(op>0)for(i32 e=-1;e<2;e+=2){i32 lx=0,ly=0,cx=120+e*30;for(i32 i=-6;i<=6;i++){i32 X=cx*16+i*42,Y=103*16+(36-i*i)*2-(36-i*i)*op/64;if(i>-6)ln16(lx,ly,X,Y,236,op);lx=X;ly=Y;}ell(cx+(vn(DT*2,5,69)-128)/40,105,5,1+op/60,0,225,op,0);glow(cx,105,18,op/3);}
    {i32 lx=0,ly=0,l2=0;for(i32 i=-8;i<=8;i++){i32 X=120*16+i*40,a=i<0?-i:i,Y=176*16-(a==0?-6:a<4?14:14-(a-4)*8)+(vn(i*40+DT*2,1700,61)-128)*(4+un/40)/40,Z=Y+(64-i*i)*mo/360;if(i>-8){ln16(lx,ly,X,Y,228,210);if(mo>12)ln16(lx,l2,X,Z,190,mo);ln16(lx,ly+(64-(i-1)*(i-1))*2+mo/3,X,Y+(64-i*i)*2+mo/3,120,120);}lx=X;ly=Y;l2=Z;}}}
  else{
    glow(120,96,100,34+j/36);
    for(i32 i=0;i<7;i++){i32 r=20+i*17+(vn(DT*2,i*300,62)-128)/14;ell(120,206,r,r/6+2,0,150-i*10,(230-i*28)*(256-qt/2)>>8,0);}
    /* one line for every slice of her */
    static const u8 pf[26]={7,12,14,14,13,10,6,6,9,23,31,34,33,30,27,24,23,25,28,32,37,42,48,56,66,80};
    for(i32 q=0;q<50;q++){i32 y=36+q*17/5,w=pf[q/2]*16;if(q&1)w=(w+pf[q/2+1>25?25:q/2+1]*16)/2;i32 o=(vn(q*16-DT*2,9,63)-128)*(18+un/7+k/3)/40,lx=0,ly=0,g=CL((j*66/1023-(49-q))*28,0,256),sc=256-g;w+=(vn(q*40+DT*3,40,64)-128)*(6+un/16)/20;                /* she rises out of the water: what is not her yet is only loose lines */
      o+=(vn(q*211+DT/2,77,70)-128)*sc/18;w=w*(256+sc)>>8;i32 dy=(vn(q*97,DT/2,71)-128)*sc/40;
      for(i32 s=0;s<=10;s++){i32 u=s-5,x=120*16+o+w*u/5,yy=y*16+dy+(25-u*u)*-3+(vn(s*50+DT*3,q*60,65)-128)*(8+un/50)/40,e=u<0?-u:u;if(s)ln16(lx,ly,x,yy,120+e*20,((80+e*32)*(256-qt*3/4)>>8)*(70+g*186/256)>>8);lx=x;ly=yy;}}
    i32 hd=CL((j*66/1023-44)*20,0,256);qt=256-((256-qt)*hd>>8);
    for(i32 s=-1;s<2;s+=2)for(i32 h=0;h<6;h++){i32 lx=(120+s*(6+h*2))*16,ly=(37+h*2)*16;for(i32 q=1;q<13;q++){i32 x=(120+s*(13+h*2+q*h/4))*16+(vn(q*60-DT*4,h*200+s*90+500,66)-128)*q*(10+un/80)/16,y=(38+h*2+q*7)*16;ln16(lx,ly,x,y,160-h*12,(190-q*13)*(256-qt)>>8);lx=x;ly=y;}}     /* her hair, or a current */
    for(i32 e=-1;e<2;e+=2){ln16((120+e*3)*16,53*16+8,(120+e*8)*16,53*16,235,(256-qt)*3/4);glow(120+e*6,54,5,(50+brth/16)*(256-qt)>>8);}ln16(117*16,65*16,123*16,65*16,220,150*hd>>8);if(mo>20)ln16(118*16,66*16+mo/16,122*16,66*16+mo/16,235,mo*hd>>8);
    /* the cards that go round her */
    for(i32 i=0;i<7;i++){u32 p=DT*160000u+i*613566756u;i32 x=120+(94*sn(p+(1u<<30))>>15),z=sn(p)>>8,y=112+(z*16>>7)+(vn(DT,i*300,67)-128)/9+(i%3-1)*26,s=176+z/2,c=(sn(p*2+i*99999999u)>>8);if(z<0&&x>84&&x<156)continue;tf(x,y,s,c*90000);i32 b=90+z/3;i32 hw=5+((c<0?-c:c)>>4);i16 q[8]={-hw,-15,hw,-15,hw,15,-hw,15};poly(q,4,14+z/16,b+40);if(hw>7)glyph(x,y,7*s>>8,i+DT/(TPS*30)*7,b+70,220);}
    if(ev==4)for(i32 i=0;i<3;i++){u32 p=DT*300000u+i*1431655765u;for(i32 h=0;h<10;h++){i32 lx=0,ly=0;for(i32 s=-4;s<5;s++){i32 X=(120+(60*sn(p)>>15)+s*(h<4?4:7))*16,Y=(50+h*9)*16+(vn(s*50+DT*4,h*60+i*999,65)-128)/2;if(s>-4)ln16(lx,ly,X,Y,150,k/4);lx=X;ly=Y;}}}}
  if(ev==1){k=evk();for(i32 i=0;i<5;i++){i32 r=(evt/2+i*34)%170;ell(120,cl?178:64,r,r*2/3,0,190,k*(170-r)/260,0);}}
  if(ev==2)for(i32 i=0;i<40;i++){i32 x=i*6+3,h=(vn(DT*9,i*200,68)*k>>8)/5;ln16(x*16,(222-h)*16,x*16,(222+h/2)*16,i%5?200:245,k*3/4);}
  lights(20,225);}

/* ---- the map: CARTO-SON ---- */
static void carto(void){
  for(i32 y=0;y<W;y++)for(i32 x=0;x<W;x++){i32 v=fat(x,y),t=v>2272?52+(v-2272)/40:v>2016?38:22;t+=contour(x,y,v,256)*(v>2016?34:14)>>8;if(v>2050&&v<2500)t+=contour(x,y,v+2272*0+1824,4096)*90>>8;if(x%60==0||y%60==0)t+=16;px[y*W+x]=t;}
  static i32 cx=120,cy=120;i32 gx=120+(vn(DT/2,60,50)-128)/2,gy=120+(vn(60,DT/2,51)-128)/2;cx=gx;cy=gy;
  for(i32 i=0;i<9;i++)wring(cx,cy,5+i*(4+S.jp/7000)+brth*i/500,i,150-i*8,230-i*20);disc(cx,cy,2,235);glow(cx,cy,14,90);ln16(0,cy*16,W*16,cy*16,90,90);ln16(cx*16,0,cx*16,W*16,90,90);
  for(i32 i=0;i<13;i++)ln16(12*16,(60+i*10)*16,(i%4?17:22)*16,(60+i*10)*16,120,220);ln16(12*16,60*16,12*16,180*16,120,220);{i32 y=60+S.jp*120/65536;for(i32 q=0;q<5;q++)ln16((14+q)*16,(y-q)*16,(14+q)*16,(y+q)*16,240,256);ln16(20*16,y*16,cx*16,cy*16,150,110);char d[24];jtext(d);text(26,CL(y-7,44,168),d,232,250,0);}
  static const char*const z[NW]={"BASE CRYO-7","SECTOR 34-ÉPSILON","CASCO SÓNICO","UMBRAL","FALLA EPICENTRAL","NÚCLEO","CANAL ABIERTO"};static const u8 hz[NW]={142,63,142,63,63,63,142};text(30,186,z[S.world],225,230,0);
  char b[16];num(b,hz[S.world]);char*e=b;while(*e)e++;*e++=' ';*e++='H';*e++='Z';*e=0;text(226-tw(b,0),186,b,215,220,0);lights(20,220);}

#ifndef VER
#define VER "0.6"
#endif
static const char*diag;              /* the chip's load, on the synth */
static void hud(void){
  i32 a=idle<TPS*5?256:CL(256-(idle-TPS*5)*4,0,256);if(page==1)a=256;if(page==2)a=0;
  if(a>0){i32 q=a*200>>8;static const u8 c[4][2]={{6,6},{233,6},{6,233},{233,233}};for(i32 i=0;i<4;i++){i32 X=c[i][0],Y=c[i][1],dx=X<120?1:-1,dy=Y<120?1:-1;for(i32 k=0;k<9;k++){mix(X+k*dx,Y,150,q);mix(X,Y+k*dy,150,q);}}
    text(13,11,wname(S.world),190,a,0);if(!S.play){rect(222,14,2,8,230);rect(226,14,2,8,230);}else{if(S.hold)rect(204,16,4,4,246);i32 n=anomE/200;for(i32 i=0;i<5;i++)rect(212+i*4,14,2,7,i<=n?170:40);}}
  if(page==1){for(i32 y=24;y<(S.seq?150:118);y++)for(i32 x=0;x<130;x++){i32 v=px[y*W+x];if(v>239)v=200;px[y*W+x]=v*(x<100?64:64+(x-100)*6)>>8;}char b[24];jtext(b);text(13,28,jname(),130,230,0);text(13,42,b,215,256,0);i32 h=S.jp*150/65536;ln16(232*16,50*16,232*16,200*16,90,200);rect(229,50+h,7,1,235);
    text(13,62,"MEMORIA",130,230,0);if(diag)text(13,100,diag,130,230,0);
    if(S.seq){char*e;text(13,118,"HISTORIA",130,230,0);e=num(b,S.world+1);*e++='/';*e++='7';*e++=' ';*e++=' ';e=num(e,st/(DUR[S.world]*TPS/100));*e++='%';*e=0;text(13,132,b,215,256,0);}
    if(!rot_&&!msgt)text(226-tw("VASSEL " VER,0),216,"VASSEL " VER,150,230,0);for(i32 i=0;i<NM;i++)if(M[i].n)rect(13+i*6,80,4,M[i].user?6:3,M[i].user?245:150);}
  if(page==2){for(i32 i=0;i<W*W;i++)px[i]=(px[i]>239?180:px[i])/4+4;text(13,11,"BITÁCORA",200,256,0);char b[16];for(i32 i=0;i<lgn&&i<4;i++){i32 m=(T-LG[i].t)/(TPS*60);char*e=num(b,m);*e++='\'';*e=0;i32 y=52+i*48;text(13,y-14,m?b:"AHORA",LG[i].si?246:120,230,0);
      const char*q=tr(LG[i].s);for(i32 l=0;l<2&&*q;l++){char c[96];i32 n=0,cut=0;for(;q[n]&&n<95;n++){c[n]=q[n];if(q[n]==' '){c[n]=0;if(tw(c,0)<214)cut=n;c[n]=' ';}}c[n]=0;if(tw(c,0)>=214&&cut)c[n=cut]=0;text(13,y+l*14,c,205,256,0);q+=n;while(*q==' ')q++;}}return;}
  if(card&&page!=1){i32 e=TPS*8-card,al=CL(card<60?card*4:e<30?0:(e-30)*5,0,256);char b[4]={(char)('1'+S.world),0};                 /* the name of the chapter */
    for(i32 y=70;y<166;y++){i32 f=al*7/8*CL(y<90?(y-70)*13:y>146?(166-y)*13:256,0,256)>>8;for(i32 x=0;x<W;x++){i32 v=px[y*W+x];px[y*W+x]=(v>239?200:v)*(256-f)>>8;}}
    text(120-tw(b,0)/2,84,b,150,al,0);ln16(108*16,102*16,132*16,102*16,150,al);text(120-tw(wname(S.world),1)/2,106,wname(S.world),232,al,1);text(120-tw(WM[S.world],0)/2,140,WM[S.world],160,al,0);}
  if(rot_){i32 al=rot_<40?rot_*6:256;for(i32 y=196;y<W;y++)for(i32 x=0;x<W;x++)px[y*W+x]=(px[y*W+x]>239?200:px[y*W+x])*(256-al*3/4*CL(y-196,0,24)/24)>>8;text(13,198,rol,130,al,0);text(13,209,rov,225,al,1);}
  else if(msgt&&msg){i32 el=TPS*(msgs?11:8)-msgt,al=el<30?el*8:msgt<50?msgt*5:256;al=CL(al,0,256);for(i32 y=188;y<W;y++)for(i32 x=0;x<W;x++)px[y*W+x]=(px[y*W+x]>239?200:px[y*W+x])*(256-al*3/4*CL(y-188,0,20)/20)>>8;
    if(msgs){siren(120,192,5,200,al);}ctext(216,msg,msgs?225:190,al);}}

static void draw8(void){
  static i32 lw=-1,lv,lj;if(lw!=S.world||lv!=S.view||lj-S.jp>1500||S.jp-lj>1500){full=1;lw=S.world;lv=S.view;}lj=S.jp;
  i32 j=S.jp>>8;if(S.view==1){pR=66+j*2/5;pX=34-j/7;pY=80;}else{pR=40+j*64/256;pX=78-j/9;pY=112;}
  if(S.world==RET){if(S.view==1){pR=140-j*3/8;pX=214-j/12;pY=150-j/9;}else{pR=S.ren?80-j/6:96-j/4;pX=(S.ren?146:158)+j/9;pY=118;}}
  if(S.view==2||(S.world!=NAVE&&S.world!=CRYO&&S.world!=SUPER))field();
  if(S.view==2)carto();else switch(S.world){case CRYO:cryo();break;case NAVE:nave();break;case SUPER:super_();break;case ABISMO:abismo();break;case SIREN:siren_();break;default:deriva();}
  if(S.world!=NAVE&&S.world!=SIREN&&S.view<2&&ev==0){i32 k=evk(),x=S.world==DERIVA?176:S.world==RET?64:120,y=S.world==ABISMO?84:S.world==CRYO?S.view?110:100:60;glow(x,y,58,k/3);siren(x,y,17,222,k);for(i32 i=0;i<3;i++)wring(x,y,30+i*6+(vn(DT*3,i*300,60)-128)/16,i+7,130,k*(200-i*50)>>8);}
  i32 f=fade*(nap?mast>>7:256)>>8;f=f*(110+run*146/1024)>>8;if(f<256)for(i32 i=0;i<W*W;i++)px[i]=(px[i]>239?200:px[i])*f>>8;
  /* the anomaly in the picture: CRN-3 breaks strips of it, CRN-5 bends all of it */
  if(anomE>540||desy>0){static i32 bt,by[4],bh[4],bs[4];if(--bt<0){bt=rr(4,26);for(i32 i=0;i<4;i++){by[i]=rnd(W);bh[i]=rr(3,22);bs[i]=rnd(1000)<anomE-350?rr(-1,1)*rr(3,(anomE-440)/16):0;}}
    for(i32 y=0;y<W;y++){i32 d=0;for(i32 i=0;i<4;i++)if(y>=by[i]&&y<by[i]+bh[i])d+=bs[i];if(anomE>860)d+=(vn(y*9,DT*4,72)-128)*(anomE-800)/1300;if(desy>0)d+=(i32)(hs(y/5,DT/3)%9)-4;
      if(d){d=CL(d,-60,60);u8*p=px+y*W;if(d>0)for(i32 x=W-1;x>=d;x--)p[x]=p[x-d];else for(i32 x=0;x<W+d;x++)p[x]=p[x-d];}}
    }
  hud();if(nap&&mast<3000)for(i32 i=0;i<W*W;i++)px[i]=px[i]>239?0:px[i]*mast/3000;}
/* tone to colour: his ink, his teal, his paper white; and one yellow */
static void tone(i32 t,i32*r,i32*g,i32*b){static const i16 k[7][4]={{0,1,7,13},{24,3,24,35},{70,8,66,78},{120,20,122,132},{170,86,190,192},{215,190,234,222},{239,245,247,236}};
  if(t>239){*r=246;*g=212;*b=0;return;}i32 i=0;while(i<5&&t>k[i+1][0])i++;i32 f=(t-k[i][0])*256/(k[i+1][0]-k[i][0]);*r=k[i][1]+((k[i+1][1]-k[i][1])*f>>8);*g=k[i][2]+((k[i+1][2]-k[i][2])*f>>8);*b=k[i][3]+((k[i+1][3]-k[i][3])*f>>8);}
