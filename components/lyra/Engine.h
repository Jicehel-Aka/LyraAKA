// LES RUINES DE LYRA - moteur 3D à tuiles.
// Chaque case de la carte est un relief de 16x16 texels posé sur un sol dont les quatre coins ont
// leur hauteur et leur lumière. L'image est produite colonne par colonne, sans image en mémoire.
// Portable : console, PC et navigateur compilent ce même fichier.
#pragma once
#include <stdint.h>
#include <string.h>
#include "Tiles.h"
#ifndef HOT
#define HOT
#endif
#define FORCE __attribute__((always_inline))
#define FAST __attribute__((optimize("O2")))   // la place libre en flash est échangée contre de la vitesse
namespace L {
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
constexpr int SW=160,SH=128;
constexpr int MG=4,CW=30+2*MG+1,CH=10+2*MG+1;    // cases, marge comprise ; une de plus pour les coins
constexpr u32 MASK=0x07E0F81Fu;
inline u32 spread(u16 c){return (c|((u32)c<<16))&MASK;}
inline u16 pack(u32 x){return (u16)(x|(x>>16));}
inline u16 swp(u16 x){return __builtin_bswap16(x);}
FORCE inline u16 blend(u16 c,u16 add){return swp((u16)(((swp(c)>>1)&0x7BEF)+add));}    // moitié de c (octets inversés) + demi-teinte (ordre normal)
FORCE inline u32 sprS(u16 c){return spread(swp(c));}
FORCE inline u16 pkS(u32 x){return swp(pack(x));}
inline u32 mix32(u32 a,u32 b,u32 t){return ((a*(32-t)+b*t)>>5)&MASK;}
FORCE inline u32 addsat(u32 a,u32 b){u32 s=a+b,c=s&0x08010020u;return (s|(c-(c>>5)))&MASK;}
#if defined(__arm__)
inline u32 rv2(u32 x){__asm__("rev16 %0,%0":"+l"(x));return x;}
#else
inline u32 rv2(u32 x){return ((x&0x00FF00FFu)<<8)|((x>>8)&0x00FF00FFu);}
#endif
// n pixels : p = p/2 + a (a en ordre normal, demi-teinte) ; deux pixels à la fois
HOT static void tone2(u16*p,int n,u32 a){
  if(n>0&&((size_t)p&2)){*p=blend(*p,(u16)a);p++;n--;}
  u32 A=a|a<<16;const u32 M=0x7BEF7BEFu;u32*q=(u32*)p,*e=q+(n>>1);
  while(q<e){u32 x=rv2(*q);x=((x>>1)&M)+A;*q++=rv2(x);}
  if(n>0&&(n&1))*(u16*)q=blend(*(u16*)q,(u16)a);
}
HOT static void tone4(u16*p,int n,u32 a){                    // p = 3/4 p + a, et p/4 + a : voir les appels
  if(n>0&&((size_t)p&2)){u32 v=swp(*p);*p++=swp((u16)(((v>>1)&0x7BEF)+((v>>2)&0x39E7)+a));n--;}
  u32 A=a|a<<16;const u32 M=0x7BEF7BEFu,Q=0x39E739E7u;u32*q=(u32*)p,*e=q+(n>>1);
  while(q<e){u32 x=rv2(*q);x=((x>>1)&M)+((x>>2)&Q)+A;*q++=rv2(x);}
  if(n>0&&(n&1)){u32 v=swp(*(u16*)q);*(u16*)q=swp((u16)(((v>>1)&0x7BEF)+((v>>2)&0x39E7)+a));}
}
HOT static void tone1(u16*p,int n,u32 a){                    // p = p/4 + a : fond des panneaux
  if(n>0&&((size_t)p&2)){*p=swp((u16)(((swp(*p)>>2)&0x39E7)+a));p++;n--;}
  u32 A=a|a<<16;const u32 Q=0x39E739E7u;u32*q=(u32*)p,*e=q+(n>>1);
  while(q<e){u32 x=rv2(*q);x=((x>>2)&Q)+A;*q++=rv2(x);}
  if(n>0&&(n&1))*(u16*)q=swp((u16)(((swp(*(u16*)q)>>2)&0x39E7)+a));
}
HOT static void avg(u16*d,const u16*a,const u16*b){           // moyenne de deux colonnes
  u32*D=(u32*)d;const u32*A=(const u32*)a,*B=(const u32*)b,*E=A+SH/2;const u32 M=0x7BEF7BEFu;
  while(A<E){u32 x=rv2(*A++),y=rv2(*B++);*D++=rv2((x&y)+(((x^y)>>1)&M));}
}
constexpr u16 rgb(int r,int g,int b){return (u16)(((r>>3)<<11)|((g>>2)<<5)|(b>>3));}
inline int clampi(int v,int a,int b){return v<a?a:v>b?b:v;}
inline int absi(int v){return v<0?-v:v;}
extern const s16 SINQ[257];
inline s32 isin(int a){a&=1023;int q=a&255;s32 v=(a&256)?SINQ[256-q]:SINQ[q];return (a&512)?-v:v;}
inline s32 icos(int a){return isin(a+256);}

enum Ramp:u8{R_G,R_F,R_D,R_S,R_R,R_W,R_O,R_X,NRAMP};    // herbe, feuillage, terre, pierre, roche, bois, toits, fleurs
struct Biome{
  u8 c[NRAMP][3][3];                                    // sombre, moyen, clair
  u8 water[3],deep[3],foam[3];
  u8 light[3],shadow[3];                                // 128 = neutre
  u8 fog[3],sky[3][3],sun[3];                           // zénith, milieu, horizon
  u8 trees;                                             // 0 feuillus, 1 sapins, 2 morts, 3 mélange
  u8 flags;
};
enum{B_NIGHT=1,B_SNOW=2,B_RAIN=4,B_LEAVES=8,B_EMBER=16,B_FIREFLY=32,B_AURORA=64,B_VILLAGE=128};
constexpr int NFAM=7,NLV=8;
constexpr int HS=22;                                    // hauteurs en 10.22, unité : le texel
struct Cam{s32 x,y;s32 eh;int yaw;int f,hor;int zn,zf;u8 pers,fog;}; // x,y 24.8 texels ; eh 24.8 ; f et hor en pixels ; zn,zf texels ; pers : pas croissants ; fog : brume

constexpr int MAXSTEP=208,NSEG=3;
struct Cell{u32 k;u8 gfx,tint,top,kind;};                // k : hauteur du coin nord-ouest (+128) << 16 | lumière ; tuile ; teinte ; sommet (+32)
                                                        // kind : famille de couleurs (3 bits) | eau (1 bit) | motif de paroi + 1 (4 bits)
struct March{                                           // état d'une colonne ; ordre connu de l'assembleur (mots de 32 bits)
  u32 u,v;s32 du,dv;                                    // 0  position 16.16 en texels depuis l'origine du tableau, et son pas
  const u32*st;const u32*end;                           // 16 échelle de chaque pas (pixels par texel, 2^14) ; fin du tronçon
  u32 iu,iv,xu,xv;                                      // 24 inverses des pas (vue alignée : iv est un décalage) ; masques de sens
  s32 yc;u16*pix;u16*buf;                               // 40 ligne du prochain pixel relative à l'horizon (14.18) ; ce pixel ; haut de la colonne
  u32 r,valid;                                          // 52 hauteur (+128, 8.8) << 16 | lumière (8.8) au point courant
  s32 eh,eh18;                                          // 60 hauteur de l'oeil +128, 10.22, et en 1/16 de texel
  const Cell*cell;                                      // 68
  const u16*pal;const u16*tintC;const u8*wat;const u16*watP; // 72
  s32 seaG;                                             // 88 niveau de l'eau sous l'oeil, 10.22
  u32 isc;                                              // 92 texels par pixel (8.8), pour les parois
  s32 ytop;                                             // 96 valeur de yc une fois la colonne pleine
  const u8*tiles;const void*info;const u16*rn;      // 100
  u32 dp,fast;                                          // 112 pas dans la texture ; fast : pas entier vers le nord ou le sud
};
#if defined(__arm__)&&!defined(LYRA_C)
#define LYRA_ASM 1
static_assert(__builtin_offsetof(March,yc)==40&&__builtin_offsetof(March,r)==52&&__builtin_offsetof(March,cell)==68&&__builtin_offsetof(March,seaG)==88&&__builtin_offsetof(March,rn)==108&&__builtin_offsetof(March,fast)==116&&sizeof(Cell)==8&&CW==39&&CH==19,"decalages de Hot.S");
extern "C" void ly_march(March*) __attribute__((long_call));
#endif
struct Engine{
  Cell cell[CW*CH];
  u32 st[MAXSTEP];s16 segZ[NSEG+1];u16 segN[NSEG+1];u8 segS[NSEG];u16 segI[NSEG];int nseg;
  u16 pal[NFAM*NLV*16];                                 // octets inversés
  u16 watP[16],tintC[8];
  u8 wat[256];                                          // surface de l'eau animée
  u16 skyT[128];                                        // ciel, du haut de l'horizon vers le zénith
  s32 sea;u32 fogC;u16 fogH,fogQ;Cam cam;u32 time;
  s32 fx,fy,rx,ry;
  const Biome*bio;

  static u32 c32(const u8*c){return spread(rgb(c[0],c[1],c[2]));}
  static void ramp(const Biome&B,int r,int t,int*o){    // t : 0..255
    const u8(*k)[3]=B.c[r];for(int i=0;i<3;i++)o[i]=t<128?k[0][i]+(k[1][i]-k[0][i])*t/128:k[1][i]+(k[2][i]-k[1][i])*(t-128)/127;
  }
  void setBiome(const Biome*B){
    bio=B;
    // composition des sept familles de seize couleurs : (rampe, position)
    static const u8 F[NFAM][16][2]={
      #define G(p) {R_G,p}
      {G(0),G(42),G(85),G(127),G(170),G(212),G(255),{R_D,20},{R_D,60},{R_D,105},{R_D,150},{R_D,200},{R_D,250},{R_X,0},{R_X,255},{R_S,240}},
      {{R_F,0},{R_F,42},{R_F,85},{R_F,127},{R_F,170},{R_F,212},{R_F,255},G(20),G(70),G(127),G(170),G(212),{R_W,0},{R_W,80},{R_X,0},{R_X,255}},
      {{R_S,0},{R_S,36},{R_S,73},{R_S,109},{R_S,146},{R_S,182},{R_S,218},{R_S,255},G(20),G(70),G(127),G(170),G(212),{R_F,70},{R_F,150},{R_X,0}},
      {{R_R,0},{R_R,50},{R_R,100},{R_R,150},{R_R,200},{R_R,255},G(0),G(42),G(85),G(127),G(170),G(212),G(255),{R_F,60},{R_F,130},{R_X,0}},
      {{R_W,0},{R_W,50},{R_W,100},{R_W,150},{R_W,200},{R_W,255},{R_S,40},{R_S,120},{R_S,200},G(60),G(127),G(200),{R_D,60},{R_D,127},{R_D,200},{R_X,0}},
      {{R_S,20},{R_S,60},{R_S,100},{R_S,140},{R_S,175},{R_S,205},{R_S,230},{R_S,255},{R_O,40},{R_O,110},{R_O,180},{R_O,255},{R_X,255},{R_W,40},G(85),G(170)},
      {{R_S,0},{R_S,36},{R_S,73},{R_S,109},{R_S,146},{R_S,182},{R_S,218},{R_S,255},{R_O,0},{R_O,60},{R_O,120},{R_O,180},{R_O,255},{R_X,0},{R_X,128},{R_X,255}}
      #undef G
    };
    for(int f=0;f<NFAM;f++)for(int l=0;l<NLV;l++)for(int i=0;i<16;i++){
      int c[3];ramp(*B,F[f][i][0],F[f][i][1],c);
      for(int k=0;k<3;k++){int m=(B->shadow[k]*(NLV-1-l)+B->light[k]*l)/(NLV-1);m=m*(44+l*12)/128;c[k]=clampi((c[k]*m)>>7,0,255);}
      pal[(f<<7)|(l<<4)|i]=swp(rgb(c[0],c[1],c[2]));
    }
    for(int i=0;i<16;i++){int c[3];for(int k=0;k<3;k++)c[k]=i<12?B->deep[k]+(B->water[k]-B->deep[k])*i/9:B->water[k]+(B->foam[k]-B->water[k])*(i-10)/5;watP[i]=swp(rgb(clampi(c[0],0,255),clampi(c[1],0,255),clampi(c[2],0,255)));}
    fogC=c32(B->fog);fogH=(u16)((rgb(B->fog[0],B->fog[1],B->fog[2])>>1)&0x7BEF);fogQ=(u16)((rgb(B->fog[0],B->fog[1],B->fog[2])>>2)&0x39E7);
    for(int e=0;e<128;e++){int t=e*256/84;if(t>256)t=256;int q[3];for(int i=0;i<3;i++)q[i]=t<96?B->sky[2][i]+(B->sky[1][i]-B->sky[2][i])*t/96:B->sky[1][i]+(B->sky[0][i]-B->sky[1][i])*(t-96)/160;skyT[e]=swp(rgb(q[0],q[1],q[2]));}
  }
  void waves(u32 t){                                    // surface de l'eau : trois ondes croisées
    for(int y=0;y<16;y++)for(int x=0;x<16;x++){
      int s=isin(x*64+y*128+(int)t*9)+isin(x*128-y*64+(int)t*13+200)+isin((x+y)*64*3-(int)t*17);
      int k=(s+49152)*10/98304;if(s>33000)k=12+(s>38000)*2;wat[y*16+x]=(u8)k;}
  }
  int skyTop;                                           // premier pixel de relief de la dernière colonne
  s32 latK;
  void begin(const Cam&c,u32 t){cam=c;cam.eh&=~3;         // la hauteur de l'oeil ne doit pas déborder dans les bits de lumière
    latK=(1<<21)/c.f;steps();time=t;fx=icos(c.yaw);fy=isin(c.yaw);rx=-fy;ry=fx;waves(t);}
  // projette un point (texels 24.8, hauteur 24.8) ; z en texels
  bool project(s32 x,s32 y,s32 h8,int&sx,int&sy,int&z)const{
    s32 dx=x-cam.x,dy=y-cam.y;s32 f=(s32)(((s64)dx*fx+(s64)dy*fy)>>14),r=(s32)(((s64)dx*rx+(s64)dy*ry)>>14);
    if(f<8*256)return false;z=f>>8;
    sx=80+(int)((s64)r*cam.f/f);sy=cam.hor+(int)((s64)(cam.eh-h8)*cam.f/f);return true;
  }
  static s32 bil(const Cell*c,s32 fu,s32 fv){          // hauteur (8.8, +128) << 16 | lumière (8.8) ; fu, fv : 0..16
    u32 A=(c[0].k<<4)+(c[1].k-c[0].k)*fu,B=(c[CW].k<<4)+(c[CW+1].k-c[CW].k)*fu;return (s32)((A<<4)+(B-A)*fv);
  }
  s32 ground(s32 x,s32 y)const{                         // hauteur du sol nu (24.8) en un point 24.8 de la carte
    x+=MG*4096;y+=MG*4096;x=clampi(x,0,(CW-1)*4096-1);y=clampi(y,0,(CH-1)*4096-1);const Cell*c=cell+(y>>12)*CW+(x>>12);s32 fu=(x>>4)&255,fv=(y>>4)&255;
    s32 a=c[0].k>>16,b=c[1].k>>16,d=c[CW].k>>16,e=c[CW+1].k>>16;
    return (((a*(256-fu)+b*fu)*(256-fv)+(d*(256-fu)+e*fu)*fv)>>8)-(128<<8);
  }
  void steps(){                                         // échantillonnage en profondeur de l'image courante
    int n=0,z=cam.zn*2;nseg=0;                          // demi-texels
    static const s16 lim[3]={180,400,9999};             // limites des pas de 1, 2 et 4 texels
    int q=0;s16 far=9999;                               // carte : au loin, deux texels par pixel -> un seul échantillon
    if(!cam.pers){int zz=2*((cam.f*(cam.eh>>8))/300);far=(s16)clampi(zz,z+2,9999);}
    while(nseg<NSEG&&z<cam.zf*2&&n<MAXSTEP){
      int k,e;
      if(cam.pers){while(lim[q]<=z)q++;k=q+1;e=lim[q];}else{k=q+1;e=q?9999:far;}
      if(e>cam.zf*2)e=cam.zf*2;
      int d=1<<k;segZ[nseg]=z;segN[nseg]=n;segS[nseg]=k;nseg++;
      u32 num=(u32)cam.f<<15;for(;z<e&&n<MAXSTEP;z+=d)st[n++]=num/(u32)z;
      segI[nseg-1]=(u16)((256u<<14)/st[(segN[nseg-1]+n)>>1]);
      q++;if(q>2||(!cam.pers&&q>1))break;
    }
    segZ[nseg]=z;segN[nseg]=n;
  }
  int stepOf(int z)const{                               // indice du pas à la profondeur z (texels)
    z*=2;int k=0;while(k<nseg-1&&z>=segZ[k+1])k++;int i=segN[k]+((z-segZ[k])>>segS[k]);return i<0?0:i>segN[nseg]?segN[nseg]:i;
  }
#ifdef LYRA_ASM
  static void march(March&m){ly_march(&m);}
#else
  static void march(March&m);
#endif
  HOT void column(int c,u16*buf,const u16*stop,int ns,s16*clip);
};
static const u16 RN[34]={0,65535,32768,21845,16384,13107,10923,9362,8192,7282,6554,5958,5461,5041,4681,4369,4096,3855,3641,3449,3277,3121,2979,2849,2731,2621,2521,2427,2341,2260,2185,2114,2048,1986};
#ifndef LYRA_ASM
// Version C de référence, identique au pixel près à ly_march (Hot.S)
void Engine::march(March&m){                            // avance jusqu'à m.end ou jusqu'en haut de l'écran
  while(m.st<m.end){
    int tx=(s32)m.u>>20,ty=(s32)m.v>>20;                // hors du tableau : on répète le bord
    if((u32)tx>(u32)(CW-2))tx=tx<0?0:CW-2;
    if((u32)ty>(u32)(CH-2))ty=ty<0?0:CH-2;
    const Cell*c=m.cell+ty*CW+tx;
    u32 tu=m.u&0xFFFFF,tv=m.v&0xFFFFF;
    int n,left=(int)(m.end-m.st);                       // nombre d'échantillons dans la case (jamais trop)
    u32 nu=((tu^m.xu)>>8)*m.iu>>26;
    if(m.fast){n=(int)((tv^m.xv)>>m.iv)+1;if(n>left)n=left;if((tu+(u32)(m.du*(n-1)))>>20)n=(int)nu+1;}
    else{u32 nv=((tv^m.xv)>>8)*m.iv>>26;n=(int)(nu<nv?nu:nv)+1;if(n>left)n=left;if(n>33)n=33;}
    u32 u2=(u32)(m.du*n),v2=(u32)(m.dv*n);m.u+=u2;m.v+=v2;const u32*st=m.st;m.st+=n;
    s32 gt=m.eh18-c->top*16;                            // oeil au-dessus du sommet de la case (1/16 texel)
    if((s32)(gt*(s32)(gt<0?st[0]:st[n-1]))>=m.yc){m.valid=0;continue;}
    u32 r1=m.valid?m.r:(u32)bil(c,tu>>16,tv>>16);
    u32 r2=(u32)bil(c,clampi((s32)(tu+u2)>>16,0,16),clampi((s32)(tv+v2)>>16,0,16));m.r=r2;m.valid=1;
    s32 dh=(s32)(r2>>18)-(s32)(r1>>18),dl=(s32)(r2&0xFFFF)-(s32)(r1&0xFFFF);
    s32 dg=(s32)(((u32)(dl>>1)*m.rn[n]))>>15;dg-=(s32)((u32)(dh*(s32)m.rn[n])&0xFFFF0000u);
    s32 gl=m.eh-(s32)((r1>>18)<<16)+(s32)(r1&0xFFFF);
    const u8*tex=m.tiles+c->gfx*256;const u8 kd=c->kind;const u16*P=m.pal+((kd&7)<<7);const u8 tn=c->tint;const int face=(kd>>4)-1;
    u32 p=m.fast?(tv>>16<<28)|(tu<<8):((tv>>4)<<16)|(tu>>4);
    s32 yc=m.yc;u16*pix=m.pix;
    const s32 wo=kd&8?6<<22:0;
    for(int i=0;i<n;i++,p+=m.dp,gl+=dg,st++){
      u32 k=m.fast?p>>24:((p>>28)<<4)|((p<<16)>>28);u32 t=tex[k];
      s32 g=gl+wo-(s32)(t<<18);u16 col;s32 y;
      if(wo&&g>m.seaG){                                 // sous l'eau
        u32 w=m.wat[k];s32 dep=(g-m.seaG)>>20;if(dep<3)w=dep<1?14:11;
        y=(m.seaG>>18)*(s32)*st;if(y>=yc)continue;col=m.watP[w];
      }else{
        y=(g>>18)*(s32)*st;if(y>=yc)continue;
        u32 lv=((u32)gl>>13)&7;
        if(face>=0&&yc-y>(3<<18)){                  // paroi verticale : motif plaqué, ancré au sommet
          const u8*F=m.tiles+face*256;u32 q=(k+(k>>4))&15;const u16*Q=P+(lv<<4);
          u32 r=((u32)((yc-y)>>18)*m.isc);
          do{*pix--=Q[F[((r>>4)&0xF0)|q]&15];r-=m.isc;yc-=1<<18;}while(y<yc&&pix>=m.buf);
          if(pix<m.buf)break;
          continue;
        }
        col=P[(lv<<4)|(t&15)];
      }
      if(tn&&(k&15)&&k>15)col=blend(col,m.tintC[tn]);    // quadrillage laissé apparent
      do{*pix--=col;yc-=1<<18;}while(y<yc&&pix>=m.buf);
      if(pix<m.buf)break;
    }
    m.pix=pix;m.yc=yc;if(pix<m.buf)return;
  }
}
#endif
static inline u32 inv(s32 d){u32 a=(u32)absi(d);return a<16500?0xFFFFFu:(0x7FFFFFFFu/a)<<3;} // 2^34/|d|, borné
HOT void Engine::column(int c,u16*buf,const u16*stop,int ns,s16*clip){
  s32 off=((c*2-159)*latK)>>8;                          // décalage latéral 2.14 par unité de profondeur
  s32 dx=fx+((rx*off)>>14),dy=fy+((ry*off)>>14);        // 2.14
  March m;m.buf=buf;m.pix=buf+SH-1;m.yc=(s32)((SH-1-cam.hor)*2+1)*(1<<17);
  m.eh=(cam.eh+(128<<8))*(1<<(HS-8));m.eh18=(cam.eh>>4)+512;m.cell=cell;m.pal=pal;m.tintC=tintC;m.wat=wat;m.watP=watP;m.seaG=cam.eh*(1<<(HS-8))-sea;
  m.valid=0;m.tiles=TILES[0];m.info=0;m.rn=RN;m.ytop=(s32)(-cam.hor*2-1)*(1<<17);
  int k=0;int rowF[2]={-1,-1};u32 iu0=0,iv0=0;
  for(int s=0;s<nseg&&m.pix>=buf;s++){
    if(s)rowF[s-1]=(int)(m.pix-buf);
    s32 z=segZ[s];
    m.u=((u32)(cam.x+MG*4096+100)<<8)+(u32)(dx*2*z);m.v=((u32)(cam.y+MG*4096+100)<<8)+(u32)(dy*2*z);
    m.du=dx*(2<<segS[s]);m.dv=dy*(2<<segS[s]);m.valid=0;m.xu=m.du<0?0:0xFFFFF;m.xv=m.dv<0?0:0xFFFFF;
m.iu=inv(m.du);m.iv=inv(m.dv);
    m.fast=m.dv==65536||m.dv==-65536||m.dv==131072||m.dv==-131072||m.dv==262144||m.dv==-262144; // vue alignée : la ligne de la texture avance d'un nombre entier
    m.iv=m.fast?15+segS[s]:s?iv0>>(segS[s]-segS[0]):(iv0=inv(m.dv));
    m.dp=m.fast?((u32)(m.dv>>16)<<28)+(u32)(m.du*256):((u32)(m.dv>>4)<<16)+(u32)(m.du>>4);
    int i=segN[s],e=segN[s+1];m.isc=segI[s];
    while(i<e&&m.pix>=buf){
      while(k<ns&&stop[k]<=i)clip[k++]=(s16)(m.pix-buf+1);
      int t=k<ns&&stop[k]<e?stop[k]:e;
      m.st=st+i;m.end=st+t;march(m);i=t;
    }
  }
  int tp=(int)(m.pix-buf);if(tp<-1)tp=-1;
  while(k<ns)clip[k++]=(s16)(tp+1);
  if(cam.fog){                                          // voile atmosphérique : un quart puis la moitié de brume
    int y0=tp+1<0?0:tp+1,y1=rowF[0]+1,y2=rowF[1]+1;if(y1>SH)y1=SH;if(y2>y1)y2=y1;
    if(y2>y0)tone2(buf+y0,y2-y0,fogH);
    if(y2<y0)y2=y0;
    if(y1>y2)tone4(buf+y2,y1-y2,fogQ);
  }
  skyTop=tp+1;int e=cam.hor-tp;for(int y=tp;y>=0;y--,e++)buf[y]=skyT[e<0?0:e>127?127:e]; // ciel
}
}
