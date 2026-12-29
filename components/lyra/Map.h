// Passage des règles au décor : choisit la tuile, la hauteur et la lumière de chaque case.
#pragma once
#include "Biomes.h"
#include "Rules.h"
namespace L{
inline u32 hash2(int x,int y,u32 s){u32 h=((u32)x*374761393u+(u32)y*668265263u)+s*2246822519u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
struct MapView{
  Engine&e;const LyraGame::Game&g;u32 seed;
  static constexpr int W=LyraGame::W,H=LyraGame::H;
  static bool in(int x,int y){return x>=0&&y>=0&&x<W&&y<H;}
  int at(int x,int y)const{return g.terrain[clampi(x,0,W-1)+W*clampi(y,0,H-1)];}
  static bool river(int t){return t==LyraGame::WATER||t==LyraGame::BRIDGE||t==LyraGame::FORD;}
  int land(int X,int Y)const{                       // terrain, décor au-delà des bords compris
    using namespace LyraGame;
    if(in(X,Y))return at(X,Y);
    int d=maxI(maxI(-X,X-W+1),maxI(-Y,Y-H+1));u32 r=hash2(X,Y,seed);
    if(Y>=0&&Y<H&&at(X,Y)==ROAD)return ROAD;        // la route continue
    if(X>=0&&X<W&&river(at(X,Y)))return WATER;      // la rivière aussi
    if(d>2&&r%4==0)return 99;
    return (int)(r%10)<3+d?FOREST:GRASS;
  }
  int con(int X,int Y,int a)const{                  // raccords : N, E, S, O
    using namespace LyraGame;int m=0;static const s8 dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    for(int k=0;k<4;k++){int b=land(X+dx[k],Y+dy[k]);if(a==ROAD?(b==ROAD||b==BRIDGE||b==FORT):a==WATER?river(b):b==a)m|=1<<k;}
    return m;
  }
  int treeTile(u32 r)const{int k=e.bio->trees;if(k==3)k=(r>>4)&1;return k==2?T_DEAD+(r&1):(k==1?T_PINE:T_TREE)+(int)(r&3);}
  int graphic(int X,int Y,bool flat)const{          // flat : version dégagée (duel)
    using namespace LyraGame;int t=land(X,Y);u32 r=hash2(X,Y,seed+7);
    switch(t){
      case FOREST:if(!flat)return treeTile(r);break;
      case RUIN:if(!flat)return ((e.bio->flags&B_VILLAGE)?T_HOUSE:T_RUIN)+con(X,Y,RUIN);break;
      case ROAD:return T_ROAD+con(X,Y,ROAD);
      case FORT:if(!flat)return T_FORT;break;
      case MOUNTAIN:return flat?T_GRASS+(int)(r%N_GRASS):T_HILL+(int)(r%N_HILL);
      case WATER:return T_WATER+con(X,Y,WATER);
      case FORD:return T_FORD+((con(X,Y,WATER)&5)?0:1);
      case BRIDGE:return T_BRIDGE+((con(X,Y,ROAD)&10)?0:1);
      case 99:if(!flat)return T_ROCK+(int)(r%N_ROCK);break;
    }
    return r%8==0?T_FLOWER+(int)((r>>8)%N_FLOWER):T_GRASS+(int)((r>>8)%N_GRASS);
  }
  static void setKind(Cell&c){const TileInfo&T=TINFO[c.gfx];c.kind=(u8)(T.fam|(T.water?8:0)|(T.face==255?0:(T.face+1)<<4));}
  int hq(int i)const{return (int)(e.cell[i].k>>16)-128;}
  void tops(){                                      // sommet de chaque case, décalé de 32
    for(int y=0;y<CH-1;y++)for(int x=0;x<CW-1;x++){Cell*c=e.cell+y*CW+x;int m=0;for(int k=0;k<4;k++){int h=(int)(c[(k&1)+(k>>1)*CW].k>>16);if(h>m)m=h;}c->top=(u8)(m-128+32+TINFO[c->gfx].top);}
  }
  int baseLight(int x,int y)const{                  // lumière rasante du nord-ouest, creux assombris
    int i=y*CW+x,r=hq(x<CW-1?i+1:i),l=hq(x?i-1:i),u=hq(y?i-CW:i),d=hq(y<CH-1?i+CW:i);
    return clampi((e.bio->flags&B_NIGHT?88:176)+(r-l)*6+(d-u)*5+8-(hq(i)*4<r+l+u+d-6?18:0),16,236);
  }
  void bake(){
    using namespace LyraGame;
    for(int y=0;y<CH;y++)for(int x=0;x<CW;x++){int i=y*CW+x;Cell&c=e.cell[i];c.gfx=(u8)graphic(x-MG,y-MG,false);c.tint=0;setKind(c);}
    for(int y=0;y<CH;y++)for(int x=0;x<CW;x++){
      int X=x-MG,Y=y-MG,hills=0;bool wat=false;
      for(int k=0;k<4;k++){int a=X-1+(k&1),b=Y-1+(k>>1);int t=land(a,b);hills+=t==MOUNTAIN;if(river(t))wat=true;}
      int h=(3*isin(X*147+Y*81)+2*isin(Y*179-X*57)+(int)(hash2(X,Y,seed)&16383))>>15;
      if(hills)h+=6+hills*3;
      int d=maxI(maxI(-X,X-W),maxI(-Y,Y-H));if(d>0)h+=d*4+(Y<0?d*4:0);
      if(wat)h=d>0?h/3:0;
      e.cell[y*CW+x].k=(u32)(h+128)<<16;}
    for(int y=0;y<CH;y++)for(int x=0;x<CW;x++)e.cell[y*CW+x].k|=(u32)baseLight(x,y);
    tops();
    e.sea=-(s32)(13*(1<<HS)/5);
  }
};
}
