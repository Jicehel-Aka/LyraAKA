// Dessin dans une bande de 8 colonnes : personnages (taille 1, taille 2 lissée, zoom), lueurs, texte, panneaux.
#pragma once
#include "Engine.h"
#include "Gfx.h"
#include "Figs.h"
#include "Texte.h"
namespace L{
constexpr u16 S(int r,int g,int b){return (u16)((rgb(r,g,b)<<8)|(rgb(r,g,b)>>8));}
constexpr u16 SH2(int r,int g,int b){return (u16)((rgb(r,g,b)>>1)&0x7BEF);} // demi-teinte pour blend(), ordre normal
constexpr u16 C_WHITE=S(255,255,255),C_GOLD=S(255,214,120),C_INK=S(16,18,34),C_PALE=S(196,204,226),C_DIM=S(130,138,168),C_RED=S(255,96,84),C_GREEN=S(120,230,110),C_BLUE=S(110,180,255),C_ROSE=S(255,150,150);

// Figures : images en colonnes compressées (voir tools/gfx.py)
inline int figW(const u8*d){return d[0];}
inline int figH(const u8*d){return d[1];}
inline const u8*figCol(const u8*d,int x){               // colonne x : (début, longueur, quartets)
  const u8*p=d+2;int k=(x>>2)*2;const u8*q=p+(p[k]|p[k+1]<<8);
  for(int i=x&3;i>0;i--)q+=2+((q[1]+1)>>1);return q;
}
enum BT:u8{B_FIG,B_ARC,B_RING,B_SHADE,B_GLOW,B_DOT,B_BAR,B_BEAM,B_STREAK,B_SWIRL};
struct Bill{
  s16 x,y,w,h;u16 step;u8 t,flip;                       // coin haut gauche et taille à l'écran ; indice de profondeur
  const u8*d;const u16*pal;                            // figure et palette
  u32 add;                                              // numéro de pose (taille 2) ou couleur additive écartée (lueurs)
  u16 c;s16 a;                                          // couleur, paramètre
};
// Textes : compressés par paires (tools/textes.py) et lus caractère par caractère, sans jamais être déroulés en mémoire.
// Les codes 32 à 31+NCAR sont les caractères de la police, les autres des paires. Chiffres, « / », « % », « + »... gardent leur code ASCII.
static u8 ENG=0;                                        // langue : 0 français, 1 anglais
struct Langue{const u8*tx,*di;const u16*of;};
static const Langue LANGUES[2]={{TXFR,DIFR,OFFR},{TXEN,DIEN,OFEN}};
static const char*tx(int i){const u8*p=LANGUES[ENG].tx+LANGUES[ENG].of[i>>2];for(i&=3;i>0;p++)if(!*p||*p>=FIN[ENG])i--;return (const char*)p;}
static char* __attribute__((noinline)) colle(char*q,const char*a){while((*q=*a++))q++;return q;}   // copie, rend la fin
struct Lit{
  const u8*s;u8 p[8];int n;
  Lit(const char*q):s((const u8*)q),n(0){}
  int __attribute__((noinline)) next(){                 // caractère suivant, 0 à la fin
    int c;if(n)c=p[--n];else if((c=*s))s++;
    while((c&&c<32)||c>=32+NCAR){const u8*q=LANGUES[ENG].di+(c<32?c-1:c-NCAR-1)*2;p[n++]=q[1];c=q[0];}
    return c;}
};
struct Strip{
  u16*b;int x0;
  u16*col(int x){return b+(x-x0)*SH;}
  void rect(int x,int y,int w,int h,u16 c){
    int x1=x+w,y1=y+h;if(x<x0)x=x0;if(x1>x0+8)x1=x0+8;if(y<0)y=0;if(y1>SH)y1=SH;
    for(;x<x1;x++){u16*p=col(x);for(int j=y;j<y1;j++)p[j]=c;}}
  void shade(int x,int y,int w,int h,u16 add,int n=1){  // n=1 : moitié + teinte ; n=2 : quart + teinte (add est une demi-teinte)
    int x1=x+w,y1=y+h;if(x<x0)x=x0;if(x1>x0+8)x1=x0+8;if(y<0)y=0;if(y1>SH)y1=SH;if(y1<=y)return;
    u32 a=n>1?(u32)add+((add>>1)&0x7BEF):add;
    for(;x<x1;x++){u16*p=col(x)+y;if(n>1)tone1(p,y1-y,a);else tone2(p,y1-y,a);}}
  bool hit(int x,int w)const{return x<x0+8&&x+w>x0;}
  void panel(int x,int y,int w,int h,int look=0){       // 0 bleu, 1 rouge, 2 sombre
    if(!hit(x,w))return;
    static const u16 bg[3]={SH2(24,40,92),SH2(96,26,40),SH2(14,16,34)};
    shade(x+1,y+1,w-2,h-2,bg[look],2);frame(x,y,w,h,look);
  }
  void frame(int x,int y,int w,int h,int look){
    if(!hit(x,w))return;
    static const u16 e1[3]={S(214,176,98),S(222,150,96),S(150,140,130)};u16 e=e1[look],d=C_INK;
    rect(x+2,y,w-4,1,e);rect(x+2,y+h-1,w-4,1,e);rect(x,y+2,1,h-4,e);rect(x+w-1,y+2,1,h-4,e);
    rect(x+1,y+1,1,1,e);rect(x+w-2,y+1,1,1,e);rect(x+1,y+h-2,1,1,e);rect(x+w-2,y+h-2,1,1,e);
    rect(x+2,y+1,w-4,1,d);rect(x+1,y+2,1,h-4,d);
  }
  static int width(const char*s){int w=0;Lit l(s);while(int c=l.next()){w+=FONTO[c-31]-FONTO[c-32]+1;}return w?w-1:0;}
  void text(int x,int y,const char*s,u16 c=C_WHITE,int n=999){ // n : nombre de caractères montrés
    Lit l(s);while(n-->0){int g=l.next();if(!g)return;g-=32;int a=FONTO[g],w=FONTO[g+1]-a;
      if(x>x0+7)return;
      if(x+w>x0)for(int i=0;i<w;i++)if(x+i>=x0&&x+i<x0+8){u16*p=col(x+i);u32 m=FONTD[a+i];u32 sh=(m<<1)&~m;
        for(int r=y;m|sh;r++,m>>=1,sh>>=1)if((unsigned)r<(unsigned)SH){if(m&1)p[r]=c;else if(sh&1)p[r]=C_INK;}}
      x+=w+1;}}
  void textR(int xr,int y,const char*s,u16 c=C_WHITE){text(xr-width(s),y,s,c);}
  void textC(int xc,int y,const char*s,u16 c=C_WHITE){text(xc-width(s)/2,y,s,c);}
  void num(int xr,int y,int v,u16 c=C_WHITE,const char*suf=0){char z[16];fmt(z,v,suf);textR(xr,y,z,c);}
  static char*fmt(char*z,int v,const char*suf=0){char t[8];int n=0;char*o=z;if(v<0){*o++='-';v=-v;}do{t[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)*o++=t[--n];return suf?colle(o,suf):(*o=0,o);}
  void bar(int x,int y,int w,int v,int m,u16 c){if(!hit(x,w))return;rect(x,y,w,4,C_INK);int f=m>0?(w-2)*v/m:0;if(v>0&&f<1)f=1;rect(x+1,y+1,w-2,2,S(60,50,70));rect(x+1,y+1,f,2,c);if(f>1)rect(x+1,y+1,f-1,1,swp((u16)(((swp(c)>>1)&0x7BEF)+0x7BEF)));}
  void fig(int x,int y,const u8*d,const u16*pal,bool flip=false){ // figure en taille 1
    int w=figW(d);if(!hit(x,w))return;
    for(int c=x0;c<x0+8;c++){int k=c-x;if(k<0||k>=w)continue;const u8*q=figCol(d,flip?w-1-k:k);int n=q[1],r=y+q[0];u16*p=col(c);q+=2;
      for(int i=0;i<n;i++,r++){int v=(i&1)?q[i>>1]>>4:q[i>>1]&15;if(v&&(unsigned)r<(unsigned)SH)p[r]=pal[v];}}}
};
// Images compressées (figures de duel, portraits) : une colonne déroulée -> l'écran
HOT static void putcol(const u8*c,int n,u16*p,const u16*pal){for(;n>0;n--,p++){u32 v=*c++;if(v)*p=pal[v];}}
HOT static void dim(u16*p,int n,u32 a){                 // n pixels assombris : a/16
  for(;n>0;n--,p++){u32 c=__builtin_bswap16(*p);if(!c)continue;c=(c|c<<16)&MASK;c=(c*a>>4)&MASK;*p=__builtin_bswap16((u16)(c|c>>16));}
}
struct Show{                                            // une image à l'écran : coin, échelle (256 = taille réelle), découpe, dissolution
  const Pic*P=0;const u16*pal=0;s16 x=0,y=0,z=256;s16 x0_=0,x1=SW,y0=0,y1=SH;u8 port=0,set=0,dis=0;Unroll*u=0;
  s8 live=0,br=0;u8 ph=0,leg=0,arm=0;s16 ax=0,ay=0;     // garde vivante : sens, respiration, phase du vent, hauteurs fixes (jambes, étoffes), ancre
  void part(u16*p,int a,int e,int dy)const{             // lignes a..e de la colonne, décalées de dy
    int o=y+dy;if(a+o<y0)a=y0-o;if(e+o>y1)e=y1-o;if(e>a)putcol(u->c+a,e-a,p+o+a,pal);}
  FAST void strip(int x0,u16*buf)const{
    const Pic&q=*P;int w=q.w*z>>8;if(x>=x0+8||x+w<=x0)return;
    for(int c=0;c<8;c++){int X=x0+c,k=X-x;if(k<0||k>=w||X>=x1||X<x0_)continue;int sx=z==256?k:(k<<8)/z;if(sx>=q.w)continue;
      if(u->cx>sx)u->start(FIGD+q.off*2,FIGG+port*NCTX,FIGT+(port?NFIG*NTREEF+set*NTREEP:set*NTREEF),q.h,port?32:16);
      while(u->cx<sx)u->next();
      u16*p=buf+c*SH;
      if(z==512){int v=0,r=y;if(r<y0){v=(y0-r+1)>>1;r+=v*2;}for(;v<q.h&&r<y1;v++,r+=2){int t=u->c[v];if(t){u16 e=pal[t];p[r]=e;if(r+1<y1)p[r+1]=e;}}}
      else if(z!=256){int h=q.h*z>>8,st=65536/z,v=0;for(int j=0;j<h;j++,v+=st){int r=y+j;if(r<y0||r>=y1)continue;int t=u->c[v>>8<q.h?v>>8:q.h-1];if(t)p[r]=pal[t];}}
      else if(dis){for(int j=0;j<q.h;j++){int r=y+j,t=u->c[j];if(!t||r<y0||r>=y1)continue;int n=(int)(((u32)(sx*37+j*101+(sx*j)*7)>>2)&15)+(j>>3);if(n<dis)continue;p[r]=n<dis+2?C_WHITE:pal[t];}}   // s'efface du haut vers le bas, en lumière
      else if(live){int d=(live>0?ax-X:X-ax)-10,dy=br,cut=ay-leg-y;                    // le buste respire ; derrière lui, cape et cheveux ondulent, les pieds restent posés
        if(d>0&&arm){dy+=(isin(ph*40-d*34)*(d>24?24:d))/(24*11000);cut=ay-arm-y;}
        if(cut<0)cut=0;if(cut>q.h)cut=q.h;
        part(p,0,dy>0?cut-dy:cut,dy);part(p,dy<0?cut+dy:cut,q.h,0);}
      else part(p,0,q.h,0);}}
};
FAST static int isq(int v){if(v<=0)return 0;int r=0;for(int b=64;b;b>>=1)if((r+b)*(r+b)<=v)r+=b;return r;}   // racine entière, jusqu'à 127
FAST static void addspan(u16*p,int a,int e,int clip,u32 add){if(a<0)a=0;if(e>clip)e=clip;for(;a<e;a++)p[a]=pkS(addsat(sprS(p[a]),add));}
static const u8 GLOWT[33]={31,30,29,28,27,25,24,22,21,19,18,16,15,13,12,11,10,8,7,6,5,5,4,3,3,2,2,1,1,1,0,0,0};
HOT static void blit(const u8*s,int i,int n,u16*p,const u16*pal){  // n pixels à partir du quartet i
  s+=i>>1;if((i&1)&&n>0){u32 v=*s++>>4;if(v)*p=pal[v];p++;n--;}
  for(;n>=2;n-=2,p+=2){u32 v=*s++;if(v){u32 a=v&15,b=v>>4;if(a)p[0]=pal[a];if(b)p[1]=pal[b];}}
  if(n>0){u32 v=*s&15;if(v)*p=pal[v];}
}
FAST static void drawBill(const Bill&q,int c,u16*p,int clip,u32 time){
  int k=c-q.x;if(k<0||k>=q.w)return;
  if(clip>SH)clip=SH;
  switch(q.t){
    case B_FIG:{int w=figW(q.d);const u8*s=figCol(q.d,q.flip?w-1-k:k);int n=s[1],r=q.y+s[0];s+=2;if(!n)break;
      int i=0,e=n;if(r<0){i=-r;}if(r+e>SH-1)e=SH-1-r;if(i>=e)break;                  // i..e : partie à l'écran
      int vis=clip-r;if(vis>e)vis=e;
      int w0=q.y+q.h-9-r;                                                            // respiration (a=1) : au-dessus de la taille, un pixel plus bas
      if(q.a&&w0>0){int m=w0<vis?w0:vis;if(m>i)blit(s,i,m-i,p+r+i+1,q.pal);if(m>i)i=m;}
      if(vis>i)blit(s,i,vis-i,p+r+i,q.pal);
      for(i=vis>i?vis:i;i<e;i++){int v=(i&1)?s[i>>1]>>4:s[i>>1]&15;if(v&&(((r+i)^c)&1))p[r+i]=blend(p[r+i],q.c);}  // caché par le relief : silhouette tramée
      break;}
    case B_ARC:{int R=q.h/2,dx=k-R;int f=q.flip?-1:1;int ya=isq(R*R-dx*dx);int d2=dx*f+q.w/5,R2=R-2;int yb=d2<R2&&d2>-R2?isq(R2*R2-d2*d2):0;if(dx*f<-R/2)break; // croissant de lame : entre deux cercles décalés
      int cy=q.y+R;for(int s=-1;s<=1;s+=2){int a=s<0?cy-ya:cy+yb,e=s<0?cy-yb:cy+ya;for(int y=a<0?0:a;y<e&&y<clip;y++){int t=q.a-(y-q.y);if(t<0)break;int v=31-(t*31)/(q.h+10);if(v<=2)continue;int o=s<0?y-a:e-y;
          if(o<2&&v>14)p[y]=C_WHITE;else p[y]=pkS(addsat(sprS(p[y]),(q.add*(u32)v>>5)&MASK));}}break;}
    case B_RING:{int R=q.w/2,dx=k-R,r=R-2-q.step/64-(q.a>>2);int o=isq(R*R-dx*dx),n=dx<r&&dx>-r?isq(r*r-dx*dx):0;u32 ad=(q.add*(u32)q.a>>5)&MASK;int cy=q.y+R;addspan(p,cy-o,cy-n,clip,ad);addspan(p,cy+n,cy+o,clip,ad);break;} // onde de choc
    case B_STREAK:{int f=q.flip?q.w-1-k:k;int t=f*q.h/(2*q.w);if(f>q.w-6)t=(q.w-f)*q.h/12;int cy=q.y+q.h/2;u32 ad=(q.add*(u32)q.a>>5)&MASK;addspan(p,cy-t,cy+t+1,clip,ad);if(f>q.w/3)for(int y=cy-t/3;y<=cy+t/3;y++)if((unsigned)y<(unsigned)clip)p[y]=C_WHITE;break;} // estoc
    case B_SWIRL:{int A=q.w/2,dx=k-A;int e=isq(A*A-dx*dx);bool bk=q.c&1;int f=q.flip?-dx:dx;   // ruban d'énergie : ellipse inclinée, moitié avant ou arrière, dont la tête avance (q.a)
      int pos=bk?96+(A-f)*96/(2*A):(f+A)*96/(2*A),n=q.a-pos;if(n<0||n>=112)break;int v=31-n*31/112;if(n<6)v=v*(n+1)/6;int R=1+v*((q.c>>4)&15)/31;
      int cy=q.y+q.h/2+(bk?-1:1)*e*(q.h/2)/A-dx*((q.flip?-1:1)*(int)(s8)(q.c>>8))/64;
      addspan(p,cy-R-3,cy+R+4,clip,(q.add*(u32)(v/3)>>5)&MASK);addspan(p,cy-R,cy+R+1,clip,(q.add*(u32)v>>5)&MASK);if(v>9)for(int y=cy-R/3;y<=cy+R/3;y++)if((unsigned)y<(unsigned)clip)p[y]=C_WHITE;break;}
    case B_SHADE:{static const u8 E[8]={16,16,15,15,14,12,10,6};int d=absi(k*2+1-q.w)*8/q.w;int hh=(E[d>7?7:d]*q.h+16)>>5; // ombre au sol, teintée par le camp
      int y0=q.y+q.h/2-hh,y1=q.y+q.h/2+hh;if(y0<0)y0=0;if(y1>clip)y1=clip;for(int y=y0;y<y1;y++)p[y]=blend(p[y],q.c);break;}
    case B_GLOW:{const int R=q.w/2,dx=k-R,sc=q.c;int d0=dx*dx,j=-isq(R*R-d0),cy=q.y+q.h/2,y1=cy-j;if(y1>clip)y1=clip;if(cy+j<0)j=-cy;   // disque seul, distance au carré mise à jour par additions
      u32 d=(u32)((d0+j*j)*sc);int in=4*(j+1)*sc;const int s2=8*sc;const u32 ad=q.add,al=(u32)q.a;                                    // deux lignes par échantillon
      for(u16*o=p+cy+j,*e=p+y1-1;o<e;o+=2){u32 g=d>>8;d+=(u32)in;in+=s2;if(g<32){u32 t=(GLOWT[g]*al)>>5;if(t){t=(ad*t>>5)&MASK;o[0]=pkS(addsat(sprS(o[0]),t));o[1]=pkS(addsat(sprS(o[1]),t));}}}
      break;}
    case B_DOT:{int y0=q.y<0?0:q.y,y1=q.y+q.h;if(y1>clip)y1=clip;for(int y=y0;y<y1;y++)p[y]=q.c;break;}
    case B_BAR:{int f=q.a;for(int i=0;i<q.h;i++){int y=q.y+i;if((unsigned)y>=(unsigned)SH)continue;p[y]=(i==0||i==q.h-1||k==0||k==q.w-1)?C_INK:(k<=f?q.c:S(50,44,60));}break;}
    case B_BEAM:{int dx=absi(k*2+1-q.w);int t=q.a-dx*q.a/q.w;t+=isin((int)time*40+k*200)>>12;if(t<1)break;int y0=q.y<0?0:q.y,y1=q.y+q.h;if(y1>clip)y1=clip;u32 ad=(q.add*(u32)t>>5)&MASK;
      for(int y=y0;y<y1;y++)p[y]=pkS(addsat(sprS(p[y]),ad));break;}
  }
}
}
