// Images compressées par prédiction : chaque pixel est deviné d'après ses voisins (dessus, gauche, diagonales),
// et un codeur arithmétique binaire n'enregistre que les surprises. Lecture colonne par colonne, de gauche à droite.
//   u : pixel du dessus ; l : même ligne, colonne précédente ; k : ligne suivante, colonne précédente
//   état e : (l==u) | (k==u)<<1 | (d==u)<<2 | (u2==u)<<3, où d et u2 sont l et u de la ligne précédente
#pragma once
#include <stdint.h>
#include <string.h>
#ifndef HOT
#define HOT
#endif
namespace L{
// probabilités partagées : pour chaque classe de u (vide, contour, couleur), 16 probabilités puis 16 états suivants ;
// ensuite « comme à gauche », « comme en bas à gauche », bloc vide. L'arbre des couleurs est propre à chaque image :
// combattants (16 couleurs) : 4 questions, un jeu de probabilités par couleur du dessus ; portraits (32) : 5 questions, un jeu par classe.
constexpr int XL=96,XC=120,XF=126,NCTX=127,NTREEF=256,NTREEP=96;
inline int cls(int v){return v<2?v:2;}
inline int nextState(int e){return 8|(e&1)<<2|(e>>1&1);}                         // après « comme dessus » ; le bit 1 se recalcule
inline int ctxL(int e,int k,int l){return XL+((k==l)|(e&6)|cls(l)<<3);}
inline int ctxC(int e,int k){return XC+((e>>2&1)|cls(k)<<1);}
constexpr int UH=96;                                     // hauteur maximale d'une image
struct Pic{uint8_t w,h;int8_t x,y;uint16_t off;};        // taille, coin par rapport à l'ancre, début (en mots de 2 octets)
struct Unroll{                                          // déroule une image, une colonne à la fois ; décalages connus de Hot.S
  const uint8_t*p,*G,*T;uint32_t range,code;uint8_t lim,zero[3];uint8_t c[UH+4];int16_t cx;uint8_t h;   // lim : 16 ou 32 couleurs ; cx : colonne présente dans c
  void start(const uint8_t*s,const uint8_t*g,const uint8_t*t,int height,int n){p=s;G=g;T=t;h=(uint8_t)height;lim=(uint8_t)n;range=0xFFFFFFFFu;code=0;for(int i=0;i<4;i++)code=code<<8|*p++;cx=-1;memset(zero,0,sizeof zero+sizeof c);}
  void next();
};
#if defined(__arm__)&&!defined(NO_ASM)
extern "C" void unrollF(Unroll*,uint8_t*end) __attribute__((long_call));
inline void Unroll::next(){unrollF(this,c+h);cx++;}
#else
#define BIT(pr,b) {uint32_t r_=(range>>8)*(pr);if(code<r_){range=r_;b=1;}else{code-=r_;range-=r_;b=0;}while(range<0x1000000u){code=code<<8|*p++;range<<=8;}}
inline void Unroll::next(){
  uint8_t*q=c,*end=c+h;uint32_t b;int u=0,e=4|8|(q[0]==0)|(q[1]==0)<<1;cx++;
  while(q<end){int l=*q,k=q[1],v;
    if(u==0&&((q-c)&3)==0&&q+8<=end&&!(q[0]|q[1]|q[2]|q[3]|q[4]|q[5]|q[6]|q[7])){BIT(G[XF],b);if(b){q+=8;e=4|8|(q[0]==0)|(q[1]==0)<<1;continue;}}
    BIT(G[cls(u)*32+e],b);
    if(b){v=u;e=nextState(e);}
    else{
      b=0;if(!(e&1))BIT(G[ctxL(e,k,l)],b);
      if(b){v=l;e=4|(k==l);}
      else{if(!(e&2)&&k!=l)BIT(G[ctxC(e,k)],b);
        if(b){v=k;e=1;}
        else{const uint8_t*t=T+(lim==16?16*u:32*cls(u));uint32_t n=1;do{BIT(t[n],b);n=n*2+b;}while(n<lim);v=n-lim;e=0;}}}
    *q++=(uint8_t)v;u=v;if(q[1]==u)e|=2;}
}
#endif
}
