// Petit synthétiseur (repris de VOUIVRE) : trois voix musicales, une basse, un bruiteur, deux voix d'effets et de courts jingles.
// sample() est appelé par l'interruption audio (16000 Hz) ; le séquenceur avance tout seul.
#pragma once
#include <stdint.h>
#include "Music.h"
namespace L{
enum Fx{FX_MOVE,FX_OK,FX_BACK,FX_STEP,FX_HEAL,FX_WHOOSH,FX_WHOOSH2,FX_CRIT,FX_FIRE,FX_BOW,FX_SWING,FX_BIGHIT,FX_HIT,FX_MISS,FX_FALL,FX_START,FX_TALK,FX_CHAPTER,FX_LEVEL,FX_TURN};
struct Voice{uint32_t ph,inc;int32_t vol;uint32_t duty;};   // duty : seuil sur la phase 32 bits
struct FxV{uint32_t ph,inc;int32_t vol;uint32_t noise;int32_t dinc;int16_t dec;uint16_t n;};
struct Synth{
  Voice v[4];                                     // mélodie, contrechant, arpège, basse
  uint32_t lfsr;int32_t cnt;int32_t drum;uint32_t dph,dinc;int32_t dk; // batterie : drum = amplitude courante
  FxV f[2];int16_t dec[4];int16_t dv,dd;
  uint8_t row,pos;const Song*song;volatile const Song*next;volatile uint8_t want;
  const uint8_t*jin;uint8_t jt,jl,mask,age;uint32_t base;  // jingle en cours ; voix actives ; âge et hauteur de la note chantée
  volatile uint8_t fq;                            // effet demandé (0 : aucun)
  uint8_t volume;uint8_t tickN;volatile uint16_t clk;    // clk : temps du morceau, en 75es de seconde environ
  volatile uint8_t lead,pq,pre,stop;                 // l'épreuve : la mélodie chante-t-elle, note jouée par le joueur, notes jouées d'avance (navigateur)
  void init(){for(int i=0;i<4;i++){v[i].ph=v[i].inc=0;v[i].vol=0;dec[i]=0;v[i].duty=0x80000000u;}for(int i=0;i<2;i++){f[i].n=0;f[i].vol=0;f[i].noise=0;f[i].ph=f[i].inc=0;f[i].dinc=0;f[i].dec=0;}
    lfsr=0xACE1u;dv=dd=0;dk=0;drum=0;dph=dinc=0;cnt=1;row=0;pos=0;song=0;next=0;want=0;fq=0;volume=5;tickN=0;clk=0;lead=1;pq=pre=stop=0;jin=0;jt=jl=age=0;mask=31;base=0;}
  void play(int n,int voices=31){next=SONGS[n];mask=(uint8_t)voices;lead=1;pq=0;want=1;}
  void fx(int id){fq=(uint8_t)(id+1);}
  static uint32_t inc(int n){                     // note MIDI -> incrément de phase 32 bits
    int o=n/12,k=n%12;return NOTEINC[k]>>(10-o);}
  void startFx(int id){
    static const struct{int8_t n0;int16_t slide;uint8_t noise,len,vol,ch;}T[]={
      {70,0,0,3,26,0},{77,420,0,8,38,0},{62,-420,0,8,36,0},{40,-60,1,3,20,0},{0,0,0,0,0,1},{46,260,1,20,40,1},{58,-200,1,16,34,1},{80,-240,0,34,58,1},{36,90,1,34,70,0},{84,-900,0,8,44,0},
      {60,-420,1,9,48,0},{40,-70,1,34,92,1},{46,-200,1,14,78,1},{66,300,1,8,26,1},{52,-160,0,44,56,1},{0,0,0,0,0,1},{68,-60,0,2,16,0},{0,0,0,0,0,1},{0,0,0,0,0,1},{0,0,0,0,0,1}};
    // jingles : hauteurs, une toutes les quelques images (0 : fin)
    static const uint8_t J[5][8]={{79,83,86,91,0},{62,69,74,81,86,0},{50,57,62,65,69,0},{74,78,81,86,90,93,98,0},{69,74,0}};
    if(id==FX_HEAL||id==FX_START||id==FX_CHAPTER||id==FX_LEVEL||id==FX_TURN){jin=J[id==FX_HEAL?0:id==FX_START?1:id==FX_CHAPTER?2:id==FX_LEVEL?3:4];jt=0;jl=id==FX_CHAPTER?9:id==FX_LEVEL?6:4;return;}
    const auto&t=T[id];FxV&q=f[t.ch];if(t.ch)jin=0;
    uint32_t i=inc(t.n0);q.inc=i;q.dinc=((int32_t)(i>>12)*t.slide)>>8;q.noise=t.noise;q.n=t.len;q.vol=t.vol;q.dec=(t.vol*4)/(t.len?t.len:1);q.ph=0;q.vol<<=2;
  }
  void sing(int n){Voice&q=v[0];if(n<2){dec[0]=60;return;}q.inc=base=inc(n);q.vol=song->vol[0]<<6;dec[0]=song->dec[0];q.duty=(uint32_t)song->duty[0]<<24;age=0;}
  __attribute__((noinline)) void tick(){                                    // 75 fois par seconde environ
    if(want){song=(const Song*)next;want=0;row=pos=0;tickN=0;clk=0;for(int i=0;i<4;i++)v[i].vol=0;}else if(!stop)clk++;
    if(fq){int id=fq-1;fq=0;startFx(id);}
    if(jin){if(jt==0){if(!*jin)jin=0;else{FxV&q=f[1];q.inc=inc(*jin++);q.dinc=0;q.noise=0;q.n=22;q.vol=50<<2;q.dec=9;jt=jl;}}if(jt)jt--;}
    for(int i=0;i<2;i++){FxV&q=f[i];if(q.n){q.n--;q.inc+=(uint32_t)q.dinc*4;q.vol-=q.dec;if(q.vol<0||!q.n){q.vol=0;q.n=0;}}}
    for(int i=0;i<4;i++){Voice&q=v[i];q.vol-=dec[i];if(q.vol<0)q.vol=0;}
    dv-=dd;if(dv<0)dv=0;drum=dv>>4;if(dk==1)dinc-=dinc>>3;
    if(age<255)age++;
    if(age>14&&base){static const int8_t VB[8]={0,2,3,2,0,-2,-3,-2};v[0].inc=base+(int32_t)(base>>9)*VB[(age>>1)&7];}  // vibrato des notes tenues
    if(!song||stop)return;
    if(pq){sing(pq);pq=0;}
    if(tickN==0){
      const uint8_t*o=song->order+pos*5;
      for(int i=0;i<4;i++){
        int n=song->pat[o[i]][row];if(i==0){if((n>128&&!pre)||!lead)n=0;n&=127;}   // +128 : note laissée au joueur
        if(n==1){dec[i]=60;}                    // étouffé
        else if(n>1){Voice&q=v[i];q.inc=inc(n);q.vol=song->vol[i]<<6;dec[i]=song->dec[i];q.duty=(uint32_t)song->duty[i]<<24;if(!(mask>>i&1))q.vol=0;if(i==0){base=q.inc;age=0;}}
      }
      int d=mask&16?song->pat[o[4]][row]:0;
      if(d==2){dk=1;dv=70<<4;dd=90;dinc=inc(46);}
      else if(d==3){dk=2;dv=46<<4;dd=70;}
      else if(d==4){dk=3;dv=20<<4;dd=80;}
      if(++row>=8){row=0;if(++pos>=song->len)pos=song->loop;}
    }
    if(++tickN>=song->speed)tickN=0;
  }
  inline __attribute__((always_inline)) int sample(){ // renvoie environ -500..500
    if(--cnt<=0){cnt=213;tick();}
    int o;
    {Voice&q=v[0];uint32_t p=q.ph+q.inc;q.ph=p;o=q.vol;if(p>=q.duty)o=-o;}
    {Voice&q=v[1];uint32_t p=q.ph+q.inc;q.ph=p;int a=q.vol;if(p>=q.duty)a=-a;o+=a;}
    {Voice&q=v[2];uint32_t p=q.ph+q.inc;q.ph=p;int a=q.vol;if(p>=q.duty)a=-a;o+=a;}
    {Voice&q=v[3];uint32_t p=q.ph+q.inc;q.ph=p;int32_t t=(int32_t)(p^(uint32_t)((int32_t)p>>31));o+=(((t>>23)-128)*q.vol)>>6;} // basse triangle
    o>>=6;
    uint32_t l=lfsr;l=(l>>1)^((0u-(l&1))&0xB400u);lfsr=l;
    int a=drum;
    if(a){if(dk==1){dph+=dinc;if((int32_t)dph<0)a=-a;}else if(l&1)a=-a;o+=a;}
    a=f[0].vol;if(a){FxV&q=f[0];q.ph+=q.inc;if(q.noise?(l>>(q.ph>>30))&1:q.ph>>31)a=-a;o+=a>>2;}
    a=f[1].vol;if(a){FxV&q=f[1];q.ph+=q.inc;if(q.noise?(l>>(q.ph>>30))&1:q.ph>>31)a=-a;o+=a>>2;}
    return o;
  }
};
}
