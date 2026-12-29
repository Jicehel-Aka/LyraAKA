// LES RUINES DE LYRA - mise en scène : caméra, carte, duels, récit, interface.
// Les règles (déplacements, combats, IA, progression) sont dans Rules.h et ne savent rien de l'affichage.
#pragma once
#include "Sin.h"
#include "Map.h"
#include "Draw.h"
#include "Story.h"
#include "Synth.h"
#include "Chant.h"
namespace L{
namespace R=LyraGame;
struct SaveData{u32 magic;R::Campaign camp;u8 volume,fast;u8 cleared;u8 pad;u32 sum;};   // cleared : 1 Varek vaincu, 2 lumières éteintes, 4 anglais ; pad : meilleure justesse à l'épreuve
constexpr u32 SAVE_ID=0x4C595237;
struct View{s32 fx,fy;int D,f,eh,yc,yaw;};              // point visé (24.8 texels), recul, focale, hauteur de l'oeil, ligne du point visé, cap
struct Part{s16 x,y,vx,vy;u8 life,g;u16 c;};            // particule en 1/16 de pixel
enum Scene:u8{S_TITLE,S_STORY,S_INTRO,S_PLAY,S_DIN,S_DUEL,S_DOUT,S_CHANT};
constexpr int MB=40,NP=7,MP=26;

struct App{
  Engine e;R::Game g;Synth*syn;SaveData sv;
  Bill b[MB];int nb;u8 ord[MB];u16 pool[NP][16];int np;Part part[MP];
  Scene sc;u8 led[3],lt,fade,fadeTo,after;              // fade : 0 image pleine, 16 noir
  u32 t;int st;                                         // horloge ; temps passé dans la scène
  View v,from,to;u8 held,prev,rep[4];u8 volume;bool saveReq,quitReq,hasSave,pause;s8 pmenu;
  u8 line,nline;u8 say;u16 shown;u8 storyOut;     // récit
  s16 shake,hold;u8 flash,cut;s16 dmgY,dmgV;bool dl;s16 pan;u8 seenHit;s8 num;u8 numT,combo; // duel
  u8 essais=0;bool libre=false;u8 lag=0;                 // la dernière chanson : échecs, partie libre depuis le titre, avance du son (navigateur)
  s16 gh;u8 lastMode;u32 rnd;u8 speck[SW];u8 titleSel,bio;
  MapView mv{e,g,1};

  // ------------------------------------------------------------ outils
  int rn(int n){rnd=rnd*1664525u+1013904223u;return (int)((rnd>>16)*(u32)n>>16);}
  static int ease(int t,int T){int x=t*256/T;x=clampi(x,0,256);return x*x/256*(768-2*x)/256;}  // 0..256
  static int lerp(int a,int c,int k){return a+(int)((s64)(c-a)*k/256);}
  static int slot(int kind,bool foe){static const u8 h[]={0,1,7,4,5,10,8,9},f[]={2,3,7,6,5,10,11,9};return (foe?f:h)[kind];}
  static const u8*figure(int s,int fr){return CASTD+CASTI[s*4+fr];}
  Unroll un[2];Show hero[2];u8 nhero=0;                 // images déroulées au fil des bandes
  int figOf(int i)const{const R::Unit&u=g.u[i];bool foe=i>=6;if(foe&&u.kind==5&&g.chapter==8)return 12;return slot(u.kind,foe);}
  Unroll*un2(){static_assert(sizeof(Unroll)<=sizeof(Bill)*6,"place");return (Unroll*)&b[MB-6];}   // pendant le plan de coupe, la liste d'affichage ne sert pas
  const u16*heroPal(int h,int set,int look){            // 0 : lumière du lieu, 1 : éclair blanc, 2 : silhouette noire, 3 : silhouette dorée, 4 : reflet de magie
    u16*p=pool[h];np=2;const u16*q=FPAL+FPALO[set]-1;int n=FPALO[set+1]-FPALO[set];const u8*L_=BIOMES[bio].light;
    for(int i=1;i<=n;i++){u16 c=swp(q[i]);int rr=(c>>11)<<3,gg=((c>>5)&63)<<2,bb=(c&31)<<3;
      if(look==2||look==3){p[i]=look==2?S(18,10,24):S(255,190+(i&1)*30,90);continue;}
      rr=rr*(L_[0]+3*128)>>9;gg=gg*(L_[1]+3*128)>>9;bb=bb*(L_[2]+3*128)>>9;
      if(look==1){rr=(rr+765)/4;gg=(gg+765)/4;bb=(bb+765)/4;}else if(look==4){rr+=20;gg+=24;bb+=52;}
      p[i]=S(rr>255?255:rr,gg>255?255:gg,bb>255?255:bb);}
    return p;}
  void setHero(int h,int f,int role,int ax,int ay,int z,int look){Show&s=hero[h];s=Show();const Pic&P=PICS[FIGI[f*NROLE+role]];s.P=&P;s.set=(u8)(f==12?10:f);s.z=(s16)z;s.x=(s16)(ax+P.x*z/256);s.y=(s16)(ay+P.y*z/256);s.pal=heroPal(h,f,look);s.u=&un[h];un[h].cx=999;nhero=(u8)(nhero>h?nhero:h+1);
    if(role==0&&z==256){int n=(int)((t+(h?11:0))%34);const bool ride=f==8||f==11;s.live=h?-1:1;s.br=n<17?0:1;s.ph=(u8)(t+(h?9:0));s.ax=(s16)ax;s.ay=(s16)ay;s.leg=ride?46:30;s.arm=(1u<<f&(1u<<1|1u<<2|1u<<3|1u<<7|1u<<10|1u<<12))?0:ride?50:14;}}
  // portrait du combattant f, état m (0 repos, 1 yeux clos, 2 parle) ; Varek reprend les images du Capitaine, avec ses couleurs. Faux si l'état n'existe pas
  static bool setPort(Show&s,Unroll*w,int f,int m,int X,int Y,int z=256){int k=f==12?10:f,id=PORI[k*3+m];if(id==255)return false;const Pic&P=PICS[id];s=Show();s.P=&P;s.port=1;s.set=(u8)k;s.z=(s16)z;s.x=(s16)(X+P.x*z/256);s.y=(s16)(Y+P.y*z/256);s.pal=FPAL+FPALO[NFIG+(f==12?12:k)]-1;s.u=w;return true;}
  void title_(int k,int x,int y,int x0,u16*buf,Unroll*w=0){const Pic&P=PICS[PORI[36+k]];Show s;s.P=&P;s.set=12;s.x=(s16)x;s.y=(s16)y;s.pal=LOGOP;s.u=w?w:&un[1];s.strip(x0,buf);}   // 0 logo, 1 critique, 2 victoire ; 3 à 5 en anglais ; 6 « Lyra »
  const char*nameOf(int i)const{return tx(i<6?T_HERO+i:g.u[i].kind!=5?T_ENEMY+(g.u[i].kind&7):g.chapter==8?T_HERO+VA:g.chapter<8?T_HERO+SO:T_ECHO);}
  void fx(int id){if(syn)syn->fx(id);}
  void light(int r,int gg,int bb,int n){led[0]=r;led[1]=gg;led[2]=bb;lt=n;}
  void spark(int x,int y,int n,int sp,u16 c,u16 c2,int up=0){
    for(int i=0;i<MP&&n>0;i++)if(!part[i].life){int a=rn(1024),s=sp/3+rn(sp);Part&p=part[i];p.x=x*16;p.y=y*16;p.vx=(s16)(icos(a)*s>>14);p.vy=(s16)((isin(a)*s>>14)-up);p.life=8+rn(10);p.g=up?1:3;p.c=n&1?c:c2;n--;}}

  // ------------------------------------------------------------ démarrage
  void boot(Synth*s,const SaveData*d,u32 seed,bool en=false){  // en : langue d'une première partie
    syn=s;rnd=seed|1;t=0;nb=np=0;volume=5;sv=SaveData();sv.cleared=en?4:0;hasSave=false;held=prev=0;saveReq=quitReq=pause=false;memset(part,0,sizeof part);memset(rep,0,sizeof rep);
    if(d&&d->magic==SAVE_ID&&sum(*d)==d->sum){sv=*d;volume=sv.volume>8?5:sv.volume;g.setSaved(sv.camp);hasSave=g.hasSave;}
    if(syn)syn->volume=volume;
    ENG=sv.cleared>>2&1;fade=16;fadeTo=0;after=0;lt=0;led[0]=led[1]=led[2]=0;
    title();
  }
  static u32 sum(const SaveData&d){u32 h=2166136261u;const u8*p=(const u8*)&d;for(unsigned i=0;i<sizeof(SaveData)-4;i++)h=(h^p[i])*16777619u;return h;}
  void store(){sv.magic=SAVE_ID;sv.camp=g.camp;sv.volume=volume;sv.sum=sum(sv);saveReq=true;}
  void plan(int ch){                                    // but et terrain du chapitre à venir
    if(ch<=8){const Chapter&c=CHAP[ch-1];g.planGoal=c.goal;g.planType=c.type;g.planSeed=c.seed;bio=c.biome;}
    else{g.planGoal=255;g.planType=255;bio=(u8)(hash2(ch,7,g.camp.seed)%NBIOME);}
  }
  void scenery(){                                       // construit le décor du chapitre
    mv.seed=g.chapter*977u+(g.chapter>8?g.camp.seed:0);e.setBiome(&BIOMES[bio]);mv.bake();
    static const u8 T[8][3]={{0,0,0},{70,130,255},{255,70,70},{70,230,130},{255,226,140},{90,150,255},{255,190,60},{255,110,90}};
    for(int i=0;i<8;i++)e.tintC[i]=SH2(T[i][0],T[i][1],T[i][2]);
    memset(speck,255,sizeof speck);
  }
  void go(Scene s){sc=s;st=0;vic=0;}
  void title(){                                         // vol au-dessus de la cité
    shake=flash=cut=0;hold=0;numT=0;pan=0;gh=0;
    g.start();g.camp.seed=77;g.camp.chapter=8;plan(8);g.chapter=8;R::Campaign keep=g.camp;for(int i=0;i<6;i++){g.camp.allies[i]=g.u[i];g.camp.stats[i]=g.stats[i];}g.beginChapter();(void)keep;
    g.saveRequest=false;
    static const char T[4][15]={"..T....T..T...","#.##.#..#.##.#","T....h.F......","..#..T...#.T#."};   // colonnades derrière Lyra
    for(int y=0;y<4;y++)for(int x=0;x<14;x++){char q=T[y][x];g.terrain[8+x+R::W*(y+1)]=q=='#'?R::RUIN:q=='T'?R::FOREST:q=='F'?R::FORT:q=='h'?R::MOUNTAIN:R::GRASS;}
    scenery();go(S_TITLE);titleSel=0;to.D=88;to.f=214;to.eh=25*256;to.yc=112;to.yaw=768;to.fx=14*4096;to.fy=7*4096+2048;v=to;stage();if(syn)syn->play(0);
  }
  void enter(bool story){                               // début de chapitre
    if(story)essais=0;
    scenery();const u8 ch=g.chapter;v=mapView();
    if(story&&ch<=8){recit(0);}else intro();
    if(sc!=S_STORY)battleSong();
  }
  void battleSong(){static const u8 M[8]={2,1,3,2,3,1,2,4};int ch=g.chapter;if(syn)syn->play(ch<=8?M[ch-1]:1+(int)(hash2(ch,3,1)%4));}
  void recit(int fin){const u8*q=RECITS+(g.chapter-1)*4+fin*2;say=q[0];nline=q[1];storyOut=(u8)fin;startSay();}   // avant ou après la bataille
  void startSay(){
    static const u8 V_[9]={0,1,9,11,11,15,15,31,31};if(syn)syn->play(0,V_[g.chapter+(storyOut&&g.chapter<8?1:0)>8?8:g.chapter+(storyOut&&g.chapter<8?1:0)]); // le thème gagne une voix par corde retrouvée
line=0;shown=0;q0=255;go(S_STORY);View a=mapView();v=a;v.yaw=700;v.D=210;v.f=280;v.eh=95*256;v.yc=52;int i=0;v.fx=g.u[i].x*4096+2048;v.fy=g.u[i].y*4096+2048;}
  void intro(){go(S_INTRO);int i=g.alive(6)?6:0;from=mapView();from.fx=clampi(g.u[i].x*4096+2048,3*4096,27*4096);from.fy=clampi(g.u[i].y*4096+2048,2*4096,8*4096);to=mapView();v=from;}
  void fadeOut(int what){fadeTo=16;after=(u8)what;}
  enum{F_NONE,F_NEW,F_CONT,F_NEXT,F_RETRY,F_TITLE,F_OUT,F_TIT2,F_LIBRE,F_CHANT,F_ECHEC};
  void afterFade(){
    int a=after;after=0;fadeTo=0;
    if(a==F_NEW){g.rng^=rnd|1;plan(1);g.newGame();enter(true);}
    else if(a==F_CONT){g.camp=g.saved;plan(g.camp.chapter);g.beginChapter();enter(true);}
    else if(a==F_NEXT){int n=g.camp.chapter<R::MAX_CHAPTER?g.camp.chapter+1:g.camp.chapter;plan(n);g.nextChapter();store();enter(true);}
    else if(a==F_RETRY){plan(g.camp.chapter);g.beginChapter();enter(false);}
    else if(a==F_TITLE){title();g.setSaved(sv.camp);hasSave=g.hasSave;}   // la partie reprendra au début du chapitre
    else if(a==F_TIT2){title();titleSel=g.hasSave?2:1;}   // retour de l'épreuve : prêt à la rejouer
    else if(a==F_LIBRE)chantBegin(true);
    else if(a==F_CHANT)chantBegin(false);
    else if(a==F_ECHEC){R::Unit&q=g.u[6];q.hp=(int8_t)R::maxI(4,q.maxhp/4);gh=0;mv.bake();if(syn)syn->play(0,8);parle(ECHEC,2,3);}   // Varek se relève
    else if(a==F_OUT){recit(1);}
  }

  // ------------------------------------------------------------ caméra
  View mapView()const{                                  // vue de la carte, centrée sur le curseur
    View q;q.D=320;q.f=400;q.eh=240*256;q.yc=72;q.yaw=768;int x=g.cx,y=g.cy;
    if(g.mode==R::WALK&&g.walker>=0){x=g.u[g.walker].x;y=g.u[g.walker].y;}else if(g.mode==R::ENEMY&&g.focus>=0){x=g.u[g.focus].x;y=g.u[g.focus].y;}
    q.fx=clampi(x*4096+2048,3*4096+2048,26*4096+2048);q.fy=clampi(y*4096+2048,2*4096,8*4096);return q;
  }
  static void approach(s32&a,s32 c,int k){s32 d=c-a;if(absi(d)<k*32)a=c;else a+=d/k;}
  void setCam(){
    Cam k;k.yaw=v.yaw&1023;s32 fx=(v.fx+128)&~255,fy=(v.fy+128)&~255;   // texel entier : image stable
    k.x=fx-(icos(k.yaw)*v.D>>6);k.y=fy-(isin(k.yaw)*v.D>>6);k.f=v.f;
    int sh=shake?((t&1)?shake:-shake):0;
    k.hor=v.yc+sh-(int)((s64)v.f*v.eh/(v.D*256));k.eh=v.eh+gh;k.pers=v.D<260;k.fog=v.D<120;
    int et=k.eh>>8,zn;
    if(v.D<120)zn=(v.eh>>8)*k.f/(SH-k.hor)-3;           // au ras du sol : la scène est dégagée devant
    else zn=k.hor<SH?(et-40)*k.f/(SH-k.hor):0;
    k.zn=clampi(zn,30,1000);
    int zf=k.hor<0?(et+12)*k.f/(-k.hor):620;if(zf>620||zf<=0)zf=620;k.zf=zf<=k.zn+8?k.zn+8:zf;
    e.begin(k,t);
  }

  // ------------------------------------------------------------ panneaux
  Bill*add(int ty,int x,int y,int w,int h,int step){
    if(nb>=MB||x>=SW||x+w<=0||y>=SH||y+h<=0)return 0;Bill&q=b[nb++];q.t=(u8)ty;q.x=x;q.y=y;q.w=w;q.h=h;q.step=(u16)step;q.flip=0;q.a=0;q.c=0;return &q;}
  const u16*palette(int s,int look){                    // 0 normale, 1 grisée, 2 éclair blanc, 3..: fondu
    if(look==0||np>=NP)return CASTP+s*16;
    u16*p=pool[np++];const u16*q=CASTP+s*16;
    for(int i=0;i<16;i++){u16 c=swp(q[i]);int r=(c>>11)<<3,gg=((c>>5)&63)<<2,bb=(c&31)<<3;
      if(look==1){int y=(r*3+gg*6+bb)/10;r=(r+y*2)*2/9+10;gg=(gg+y*2)*2/9+12;bb=(bb+y*2)*2/9+22;}
      else{r=(r+255*3)/4;gg=(gg+255*3)/4;bb=(bb+255*3)/4;}
      p[i]=S(r,gg,bb);}
    return p;}
  void glow(int x,int y,int r,u16 c,int a,int step=0){Bill*q=add(B_GLOW,x-r,y-r,2*r,2*r,step);if(q){q->add=spread(c);q->a=(s16)a;q->c=(u16)((32<<8)/(r*r));}}
  void unitBill(int i,int shrink){                      // personnage debout sur la carte
    const R::Unit&u=g.u[i];if(u.hp<=0||u.carried)return;
    s32 x=u.x*4096+2048,y=u.y*4096+2600;int fr=0;bool walk=g.mode==R::WALK&&g.walker==i&&g.pathPos>=0;
    if(walk){int p=g.path[g.pathPos];int k=g.walkFrame;x+=(p%R::W-u.x)*4096*k/6;y+=(p/R::W-u.y)*4096*k/6;
      // Deux appuis par case, synchronisés avec les pas de Rules.h.
      static const u8 cycle[]={2,1,1,2,3,3};fr=cycle[k];}
    int sx,sy,z;s32 gz=e.ground(x,y);if(!walk&&g.terrain[u.x+R::W*u.y]==R::FORT)gz+=3*256;if(!e.project(x,y,gz,sx,sy,z))return;
    if(sx<-24||sx>SW+24||sy<-4||sy>SH+34)return;
    bool foe=i>=6;int s=slot(u.kind,foe);const u8*d=figure(s,fr);int w=figW(d),h=figH(d);
    bool left=u.dir==1||(u.dir>1&&foe);
    int pivot=CASTX[s*4+fr],cx=left?w-pivot:pivot;int stp=e.stepOf(z-6);
    bool br=!u.used&&!walk&&((t+i*7)%32)<16;            // respiration : le buste descend d'un pixel
    Bill*q=add(B_FIG,sx-cx,sy-h+2,w,h,stp);if(q){q->d=d;q->flip=left;q->pal=palette(s,u.used?1:(g.mode==R::DUEL?0:0));q->c=foe?SH2(200,60,50):SH2(60,120,240);q->a=br;}
    q=add(B_SHADE,sx-9,sy-4,18,7,stp);if(q)q->c=u.used?SH2(30,30,40):foe?SH2(110,20,20):SH2(20,50,130);
    if(shrink)return;
    if(u.hp<u.maxhp||i==g.at(g.cx,g.cy)){q=add(B_BAR,sx-7,sy+3,14,4,0);if(q){q->a=u.hp*12/u.maxhp;if(q->a<1)q->a=1;q->c=foe?C_RED:C_GREEN;}}
    if(u.carry>=0){q=add(B_DOT,sx-1,sy-h-3,3,3,stp);if(q)q->c=C_BLUE;}
  }
  void tints(){                                         // cases colorées : portée, cibles, curseur, but
    using namespace R;
    for(int y=0;y<R::H;y++)for(int x=0;x<R::W;x++){
      int p=x+R::W*y,c=0;
      if((g.mode==MOVE||g.mode==CANTO)&&g.dist[p]!=255)c=((x+y)&1)?1:5;
      else if(g.mode==TARGET){int i=g.at(x,y);if(g.act==DROP){if(g.canDropAt(g.sel,x,y))c=1;}else if(i>=0&&g.legalTarget(g.sel,i))c=g.act==ATTACK?2:3;}
      if(x==g.goalX&&y==g.goalY&&(t&16))c=6;
      if((g.mode==SELECT||g.mode==MOVE||g.mode==TARGET||g.mode==CANTO)&&x==g.cx&&y==g.cy&&sc==S_PLAY)c=(t%20)<14?4:c;
      e.cell[(y+MG)*CW+x+MG].tint=(u8)c;}
  }
  void torches(){                                       // nuit : halos des forts et des héros, vacillants ; 4 rangées par image
    if(!(BIOMES[bio].flags&B_NIGHT))return;
    int fl=12+((isin((int)t*70)+isin((int)t*113))>>12);
    for(int n=0;n<4;n++){int y=rowL;rowL=(u8)(rowL+1<CH?rowL+1:0);int Y=y-MG;
      for(int x=0;x<CW;x++){int X=x-MG,l=mv.baseLight(x,y);
        for(int k=0;k<R::ALLIES;k++){const R::Unit&q=g.u[k];int dy=2*Y-2*q.y-1;dy*=dy;if(dy>=20||q.hp<=0||q.carried)continue;int d=2*X-2*q.x-1;d=d*d+dy;if(d<20)l+=(20-d)*(k==5?5:3);}
        for(int dy=-2;dy<=1;dy++)if(Y+dy>=0&&Y+dy<R::H)for(int dx=-2;dx<=1;dx++)if(X+dx>=0&&X+dx<R::W&&g.terrain[X+dx+R::W*(Y+dy)]==R::FORT){int d=(2*dx+1)*(2*dx+1)+(2*dy+1)*(2*dy+1);if(d<22)l+=(22-d)*fl/2;}
        Cell&c=e.cell[y*CW+x];c.k=(c.k&0xFFFF0000u)|(u32)clampi(l,16,236);}}
  }
  u8 rowL=0;bool still=false;s32 lx=0,ly=0;int lh=0;          // still : la caméra n'a pas bougé depuis l'image précédente

  // ------------------------------------------------------------ duel
  static constexpr int CUT=30;u8 impact=0,ringT=0;bool ringBig=false;s16 ringX=0; // coup critique : images du plan de coupe, image d'impact, onde de choc
  int dA,dB;                                            // unités à gauche et à droite de l'écran
  void duelBegin(){
    using namespace R;const Strike&s=g.strikes[0];int a=s.attacker,c=s.defender;dA=g.ally(a)?a:c;dB=dA==a?c:a;
    const Unit&p=g.u[dA],&q=g.u[dB];int dx=q.x-p.x,dy=q.y-p.y;
    from=v;to=v;to.D=88;to.f=214;to.eh=25*256;to.yc=99;to.yaw=absi(dx)>=absi(dy)?(dx>0?768:256):(dy>0?0:512); // l'allié est toujours à gauche
    to.fx=(p.x+q.x+1)*2048;to.fy=(p.y+q.y+1)*2048;
    int da=((to.yaw-from.yaw+512)&1023)-512;to.yaw=from.yaw+da;
    go(S_DIN);pan=0;seenHit=0;cut=0;numT=0;impact=ringT=0;fx(FX_WHOOSH);
  }
  void stage(){                                         // dégage la scène du duel : arbres et murs devant les combattants
    s32 fx=icos(to.yaw),fy=isin(to.yaw);int gx=to.fx>>8,gy=to.fy>>8;
    gh=0;int g0=e.ground(to.fx,to.fy)>>8;
    for(int y=0;y<CH-1;y++)for(int x=0;x<CW-1;x++){Cell&c=e.cell[y*CW+x];c.tint=0;int X=(x-MG)*16+8-gx,Y=(y-MG)*16+8-gy;int d=(int)((X*fx+Y*fy)>>14),r=(int)((Y*fx-X*fy)>>14);
      if(d<30&&absi(r)<120){c.gfx=(u8)mv.graphic(x-MG,y-MG,true);MapView::setKind(c);}
      int cx=(x-MG)*16-gx,cy=(y-MG)*16-gy,d2=(int)((cx*fx+cy*fy)>>14);if(d2<72&&absi(r)<140){int h=mv.hq(y*CW+x);h=d2<-14?(h>g0?g0:h):d2<14?g0:g0+(h-g0)*(d2-14)/58;c.k=((u32)(h+128)<<16)|(c.k&0xFFFF);}} // sol raccordé en pente douce
    mv.tops();gh=(s16)(g0*256);
  }
  void duelFrame(int keys){
    using namespace R;
    const Strike&s=g.strikes[g.strikeIndex];int dt=g.duelFrame;bool fast=(keys&32)||sv.fast;
    if(ringT)ringT--;
    if(impact){impact--;if(!impact){flash=1;shake=6;}return;}
    if(hold>0){hold--;return;}
    if(cut){cut--;if(cut==17)fx(FX_CRIT);if(cut==5){fx(FX_SWING);light(255,255,255,4);}if(cut==1)flash=2;if(cut)return;}
    if(dt==15&&s.crit&&!(seenHit&1)){seenHit|=1;cut=fast?0:CUT;fx(FX_WHOOSH);light(255,220,80,CUT);if(cut)return;}
    for(int n=fast?2:1;n>0&&g.mode==DUEL&&hold<=0;n--){
      dt=g.duelFrame;int si=g.strikeIndex;g.step(0);if(g.mode!=DUEL)break;
      const Strike&q=g.strikes[si];
      if(dt==5&&!ranged(g.u[q.attacker].kind))fx(FX_STEP);
      if(!ranged(g.u[q.attacker].kind)&&dt>=5&&dt<14&&(dt&1))spark(q.attacker==dA?34+(dt-5)*3:126-(dt-5)*3,99,2,12,S(236,224,196),S(170,150,128),14);
      if(dt==16)fx(magic(g.u[q.attacker].kind)?FX_FIRE:g.u[q.attacker].kind==3?FX_BOW:FX_SWING);
      if(dt==20){                                       // l'instant de l'impact
        int x=q.defender==dA?40:120;num=(s8)(q.hit?q.damage:-1);numT=26;dmgY=0;dmgV=-26;combo=1;for(int i=0;i<si;i++)if(g.strikes[i].attacker==q.attacker&&g.strikes[i].hit)combo++;
        if(q.hit){bool big=q.crit||g.u[q.defender].hp<=0;hold=fast?1:big?6:3;shake=big?5:3;flash=big?3:2;ringT=big?18:12;ringBig=big;ringX=(s16)x;if(q.crit&&!fast){impact=5;flash=0;}fx(q.crit?FX_BIGHIT:FX_HIT);
          bool m=magic(g.u[q.attacker].kind);spark(x,72,q.crit?22:12,q.crit?70:46,m?S(200,220,255):S(255,255,230),m?S(130,110,255):S(255,214,120));light(m?90:200,m?110:200,m?255:220,6);}
        else fx(FX_MISS);
      }
      if(dt==30&&g.u[q.defender].hp<=0){fx(FX_FALL);spark(q.defender==dA?40:120,76,24,30,S(230,230,255),S(150,170,255),18);}
      if(g.strikeIndex!=si){seenHit=0;numT=0;}
    }
  }
    static bool slashes(int k,bool foe){return k==0||k==2||k==5||(k==6&&!foe);}
  void fighter(int i,bool attacker,int dt,const R::Strike&s,int step){
    using namespace R;const Unit&u=g.u[i];bool onLeft=i==dA;const int dir=attacker?(onLeft?1:-1):(onLeft?-1:1);const int f=figOf(i);
    int role=0,shift=0,y=101,look=0,dis=0;const bool horse=mounted(u.kind);
    if(attacker){
      if(ranged(u.kind)){
        // Appui arrière, visée, détente au départ du projectile, retour.
        if(dt>=2&&dt<34){
          role=dt<8?3:dt<17?6:dt<20?7:dt<27?8:9;
          shift=dt<8?-(dt-2)/2:dt<17?-2:dt<20?2:dt<27?1:0;
        }}
      else{const Pic&T=PICS[FIGI[f*NROLE+8]];const int R_=clampi(96-(onLeft?T.x+T.w:-T.x),12,52);   // la course s'arrête quand l'arme atteint sa cible
        if(dt>=4&&dt<14){role=3+(((dt-4)>>1)&1);shift=R_*(dt-3)/11;y-=role==3?(horse?3:1):0;}
        else if(dt<18&&dt>=14){role=6;shift=R_-(dt-13);y+=horse?0:1;}
        else if(dt>=18&&dt<20){role=7;shift=R_+(dt-18)*3;}
        else if(dt>=20&&dt<27){role=8;shift=R_+clampi(29-dt,3,6);}
        else if(dt>=27&&dt<37){int k=dt-27;role=k<5?9:0;shift=(R_+3)*(9-k)/10;y-=k*(9-k)/(horse?6:4);}}
    }else{
      if(u.hp<=0&&dt<21)return;
      if(dt>=21&&dt<33){if(s.hit){role=10;int k=dt-21;shift=k<3?4+k*2:12-k;y-=k<6?k*(6-k)/3:0;if(dt<23||hold>2)look=1;}else{int k=dt-21;role=0;shift=k<4?(k+1)*5:20-(k-4)*5/2;y-=k*(11-k)/3;}}
      if(u.hp<=0&&dt>=26){role=11;shift=6;look=0;if(dt>=32&&f!=12&&(f!=10||g.chapter>8))dis=(dt-31)*2;}
      if(dt>=17&&dt<27&&magic(g.u[s.attacker].kind)&&look==0)look=4;
    }
    if(dis>30)return;
    if(impact>2)look=2;else if(impact)look=3;
    int ax=(onLeft?36:124)+dir*shift-pan;
    setHero(onLeft?0:1,f,role,ax,y,256,look);hero[onLeft?0:1].dis=(u8)dis;
    if(!impact){Bill*q=add(B_SHADE,ax-(horse?34:26),97,horse?68:52,10,step);if(q)q->c=SH2(16,18,40);
      if(f==12&&!dis){glow(ax,64,33+(isin((int)t*30)>>13),rgb(180,50,250),27);b[nb-1].step=(u16)step;if(!(t&1))spark(ax-22+rn(44),96,1,7,S(236,120,255),S(120,50,200),26);}}   // l'aura du roi
  }
  void duelBills(){
    using namespace R;
    int dt=0;const Strike&s=g.strikes[g.strikeIndex];if(sc==S_DUEL)dt=g.duelFrame;if(g.mode!=DUEL)dt=47;
    int step=e.stepOf(to.D);
    bool left=s.attacker==dA;int dir=left?1:-1;int k=g.u[s.attacker].kind;
    if(k==3&&dt>=17&&dt<21){int x=(left?66:94)+dir*(dt-17)*14-pan;Bill*q=add(B_STREAK,left?x-34:x-2,63,36,9,0);if(q){q->flip=!left;q->add=spread(rgb(150,190,255));q->a=20;}q=add(B_DOT,x-8,66,16,3,0);if(q)q->c=C_INK;q=add(B_DOT,x-7,67,14,1,0);if(q)q->c=S(214,170,110);q=add(B_DOT,left?x+6:x-9,66,3,3,0);if(q)q->c=C_WHITE;glow(x,67,10,rgb(190,200,220),12);}
    constexpr u16 C1=rgb(40,120,255),C2=rgb(200,246,255),S2=S(130,230,255),S3=S(60,120,255);   // la flamme bleue d'Eren
    if(magic(k)){
      if(dt>=8&&dt<17){int r=4+(dt-6);int X=62-pan,Y=48;glow(X,Y,r+8,C1,24);glow(X,Y,r/2+3,C2,30);if(dt&1)spark(X,Y,1,20,S2,S3,12);}
      else if(dt>=17&&dt<(s.hit?21:26)){int x=(left?70:90)+dir*(dt-17)*13-pan,y=64+(dt-17)*2;for(int j=0;j<4;j++)glow(x-dir*j*9,y-j,15-j*3,C1,26-j*5);glow(x,y,8,C2,31);spark(x-dir*8,y,1,14,S2,S3,6);}
      else if(dt>=21&&dt<32&&s.hit){int r=10+(dt-21)*4,x=(left?120:40)-pan;glow(x,72,r>38?38:r,C1,30-(dt-21)*2);glow(x,72,r/2,C2,30-(dt-21)*3);}
    }else if(s.hit&&dt>=21&&dt<26)glow((left?120:40)-pan,70,20+(dt-21)*3,s.crit?rgb(255,220,120):rgb(200,220,255),20-(dt-21)*4);
    if(slashes(k,!left)&&dt>=17&&dt<25){int R=k==5?44:38,x=(left?74:86)-pan;Bill*q=add(B_ARC,x-R,62-R,2*R,2*R,0);if(q){q->flip=!left;q->a=(s16)((dt-16)*26);q->add=spread(s.attacker==dA?rgb(110,170,255):rgb(255,120,90));}}
    if(!magic(k)&&k!=3&&dt>=17&&dt<30){                   // ruban d'énergie qui s'enroule autour du coup : moitié arrière derrière les combattants, moitié avant devant
      const bool big=s.crit;int A=big?74:62,B=big?20:15,cx=(left?84:76)-pan;for(int h=0;h<2;h++){Bill*q=add(B_SWIRL,cx-A,(big?70:74)-B,2*A,2*B,h?0:step);if(q){q->flip=!left;q->a=(s16)((dt-16)*26);q->c=(u16)((h?0:1)|(big?6:4)<<4|(14&255)<<8);q->add=spread(s.attacker==dA?rgb(90,160,255):rgb(255,104,70));}}}
    if((k==1||(k==6&&!left))&&dt>=18&&dt<24){int w=70-(dt-18)*6;Bill*q=add(B_STREAK,left?124-w-pan:36-pan,64+(dt-18)/2,w,13-(dt-18)*2,0);if(q){q->flip=!left;q->a=(s16)(30-(dt-18)*4);q->add=spread(left?rgb(130,190,255):rgb(255,140,110));}}
    if(ringT){int r=8+(18-ringT)*(ringBig?5:3);for(int j=0;j<(ringBig?2:1);j++){int q0=r-j*16;if(q0<6||q0>78)continue;Bill*q=add(B_RING,ringX-q0,72-q0,2*q0,2*q0,0);if(q){q->a=(s16)(ringT+ringT/2);q->add=spread(ringBig?rgb(255,210,120):rgb(170,200,255));}}}
    fighter(s.attacker,true,dt,s,step);fighter(s.defender,false,dt,s,step);
  }

  // ------------------------------------------------------------ la dernière chanson
  Chant&chant(){static_assert(sizeof(Chant)<=sizeof(Bill)*(MB-6),"place");return *(Chant*)&b[0];}   // la liste d'affichage ne sert pas pendant l'épreuve
  int instant()const{                                   // temps du morceau entendu
#ifdef LY_CMP
    return st*3;
#else
    return syn&&!syn->want?(int)syn->clk-1-lag:0;
#endif
  }
  void tap(u8 h){if(sc==S_CHANT&&!pause&&!after)chant().appui(h,instant(),syn);}   // appelé plusieurs fois par image sur la console
  void parle(int s,int n,u8 suite){say=(u8)s;nline=(u8)n;storyOut=suite;line=0;shown=0;q0=255;go(S_STORY);
    View a=mapView();v=a;v.yaw=700;v.D=210;v.f=280;v.eh=95*256;v.yc=52;const int i=g.onMap(0)?0:6;v.fx=g.u[i].x*4096+2048;v.fy=g.u[i].y*4096+2048;}
  void chantBegin(bool seul){libre=seul;go(S_CHANT);chant().debut(seul?0:essais);if(syn){syn->play(7);syn->stop=1;}}
  void chantFrame(u8 h,int k){
    using namespace R;Chant&c=chant();const u8 ph=c.phase;const int T=instant();
    c.appui(h,T,syn);
    c.avance(T,syn);
    if(ph==Chant::AIDE){if((k&A)&&st>12){c.phase=Chant::JEU;st=0;if(syn)syn->stop=0;fx(FX_START);}
      else if((k&B)&&libre&&!fadeTo)fadeOut(F_TIT2);return;}
    if(ph==Chant::JEU){
      static const u8 Q[4][3]={{70,170,255},{90,235,130},{255,206,70},{255,96,140}};
      for(int i=0;i<4;i++){const int X=Chant::xde(i,Chant::YB);const u16 q=swp(Chant::teinte(i));
        if(c.touche>>i&1){spark(X,Chant::YB-6,c.mot==1?9:5,64,C_WHITE,q,34);light(Q[i][0],Q[i][1],Q[i][2],3);}
        if(c.manque>>i&1){spark(X,Chant::YB+4,3,20,C_DIM,S(90,60,90));shake=2;}}
      c.touche=0;                                       // notes jouées depuis l'image précédente : montrées une fois
      if(c.accent==5)shake=2;
      if(c.phase==Chant::RATE){st=0;if(syn)syn->play(6);fx(FX_FALL);flash=2;light(150,20,60,20);}
      if(c.phase==Chant::GAGNE){st=0;flash=3;light(255,230,150,40);for(int i=0;i<4;i++)spark(Chant::xde(i,60),60,6,60,C_WHITE,C_GOLD,10);const u8 q=(u8)c.reussite();if(q>sv.pad){sv.pad=q;store2();}}
      return;}
    if((k&A)&&st>30&&!fadeTo){
      fx(FX_OK);
      if(libre)fadeOut(F_TIT2);
      else if(ph==Chant::GAGNE){essais=0;g.levelUp.unit=-1;g.resume=0;g.sel=-1;g.mode=WIN;ended=false;retour();}
      else{if(essais<9)essais++;fadeOut(F_ECHEC);}}
  }
  void retour(){gh=0;mv.bake();v=mapView();go(S_PLAY);}
  int coupe(const Chant&c)const{                        // image du plan de coupe entre deux couplets : +1.. Varek, 64+.. Lyra
    if(c.phase!=Chant::JEU)return 0;for(int i=1;i<3;i++){int n=(c.T-(COUPLET[i]-64)*Chant::PAS)/3;if(n>=0&&n<CUT)return n+(i==2?65:1);}return 0;}
  void chantDraw(){
    Chant&c=chant();nb=np=0;nhero=0;c.prepare(t,c.T+3);
    const bool ko=c.phase==Chant::GAGNE,mal=c.phase==Chant::RATE||c.motT>6&&c.mot==3,ac=c.accent>1;const int sh=shake?((t&1)?1:-1):0;
    setHero(0,0,mal?10:ac?8:0,(mal?22:ac?26:21)+sh,119,256,mal&&c.motT>10?1:0);
    setHero(1,12,ko?11:ac?10:mal?8:0,(ko?136:ac?138:mal?118:139)+sh,119,256,ac&&c.accent>5?1:0);
    if(!ko&&!(t&3))spark(130+rn(24),110,1,7,S(236,120,255),S(120,50,200),26);
    un[0].cx=un[1].cx=un2()->cx=999;still=false;
  }
  void chantStrip(int x0,u16*buf){
    Chant&c=chant();char z[24];Strip s{buf,x0};
    const int cp=coupe(c);if(cp&&!pause){const bool l=cp>=64;cutin(x0,buf,(cp&63)-1,l?0:12,!l,false,-1);
      const int n=(cp&63)-1;if(n>=8&&n<27)textO(s,80,107,tx(l?T_LYRASONG:T_VERSE2),C_GOLD);if(fade)darken(buf);return;}
    c.bande(x0,buf,t);
    for(int h=0;h<nhero;h++)if(hero[h].u->cx!=-2)hero[h].strip(x0,buf);
    c.lyre(x0,buf,t);c.notes(x0,buf,t);
    for(int i=0;i<MP;i++)if(part[i].life){const Part&p=part[i];int q=p.life>9?2:1;s.rect(p.x>>4,p.y>>4,q,q,p.c);}
    {const int f=c.jauge*94/1000;s.rect(27,3,100,8,C_INK);s.rect(28,4,f,6,C_GOLD);s.rect(28,4,f,2,S(255,244,190));s.rect(28+f,4,98-f,6,S(120,36,150));s.rect(28+f,4,98-f,2,S(176,70,210));s.rect(28+f,2,3,10,C_WHITE);}
    s.text(4,3,tx(T_HERO),C_GOLD);s.textR(157,3,tx(T_HERO+VA),S(214,130,255));
    if(c.motT>2){textO(s,24,40-(c.motT>9?c.motT-9:0),tx(T_MOT+c.mot),c.mot==1?C_GOLD:c.mot==2?C_WHITE:C_ROSE);}
    if(c.serie>=5&&c.phase==Chant::JEU){Strip::fmt(z,c.serie);bigNum(s,24,17,z,c.serie>=30?C_GOLD:C_WHITE);}
    if(c.phase==Chant::AIDE){
      s.panel(8,18,144,92,2);s.textC(80,23,tx(T_SONG),C_GOLD);flow(s,16,35,130,tx(T_AIDE1),999,C_WHITE);
      flow(s,16,68,130,tx(T_AIDE2),999,C_PALE);
      if(sv.pad){char*q=colle(z,tx(T_RECORD));Strip::fmt(q,sv.pad," %"+ENG);s.textC(80,88,z,C_WHITE);}
      if((t&31)<22)s.textC(80,98,tx(libre?T_PLAYBACK:T_PLAY),C_GOLD);}
    else if(c.phase!=Chant::JEU&&st>8){const bool ok=c.phase==Chant::GAGNE;s.panel(14,34,132,58,ok?0:1);s.textC(80,40,tx(ok?T_LYREOK:T_LYREKO),C_GOLD);
      Strip::fmt(z,c.reussite()," %"+ENG);s.text(30,55,tx(T_ACC),C_PALE);s.textR(130,55,z);Strip::fmt(z,c.maxi);s.text(30,66,tx(T_STREAK),C_PALE);s.textR(130,66,z);
      if(st>30&&(t&31)<22)s.textC(80,80,tx(T_NEXT),C_GOLD);}
    else if(c.phase==Chant::JEU&&c.T>=0){int e=(COUPLET[0]*Chant::PAS-c.T);if(e>0&&e<=96){Strip::fmt(z,(e+23)/24);bigNum(s,80,56,z,C_GOLD);}}   // décompte avant le premier couplet
    ui(s);if(flash)tone2(buf,8*SH,SH2(255,255,255));if(fade)darken(buf);
  }

  // ------------------------------------------------------------ une image
  void frame(u8 h){                                     // h : bas, gauche, droite, haut, A, B, MENU, HOME
    t++;st++;u8 pr=(u8)(h&~prev);prev=h;held=h;
    int k=0;static const u8 bit[4]={1,2,3,0},key[4]={1,2,4,8};
    for(int i=0;i<4;i++){if(h>>bit[i]&1){int r=rep[i];if(r==0||(r>=6&&(r-6)%3==0))k|=key[i];if(rep[i]<60)rep[i]++;else rep[i]=6;}else rep[i]=0;}
    if(pr&16)k|=16;if(pr&32)k|=32;
    if(lt){lt--;if(!lt)led[0]=led[1]=led[2]=0;}
    if(shake>0&&(t&1))shake--;if(flash)flash--;if(numT){numT--;dmgY+=dmgV;dmgV+=5;if(dmgY>0){dmgY=0;dmgV=(s16)(-dmgV/2);}}
    if(fade!=fadeTo){fade+=fade<fadeTo?2:-2;if(fade==16&&after)afterFade();k=0;}
    if(syn)syn->stop=sc==S_CHANT&&(pause||chant().phase==Chant::AIDE);
    if(pause){pauseKeys(k,pr);}
    else if(!after){
      if((pr&0xC0)&&sc!=S_TITLE){pause=true;pmenu=0;fx(FX_OK);}
      else if((pr&0xC0)&&sc==S_TITLE){pause=true;pmenu=0;}
      else if(sc==S_CHANT)chantFrame(h,k);
      else update(k);
    }
    if(sv.cleared&2)led[0]=led[1]=led[2]=0;              // réglage « Lumières : non »
    for(int i=0;i<MP;i++)if(part[i].life){Part&p=part[i];p.x+=p.vx;p.y+=p.vy;p.vy+=p.g;p.life--;}
    draw();
  }
  void pauseKeys(int k,u8 pr){
    if(pmenu==6){                                       // retour au titre : le chapitre en cours sera à refaire
      if(k&R::A)quitte(F_TITLE);else if((k&R::B)||(pr&0xC0)){pmenu=4;fx(FX_BACK);}
      return;}
    if(k&R::UP){pmenu=(s8)((pmenu+5)%6);fx(FX_MOVE);}if(k&R::DOWN){pmenu=(s8)((pmenu+1)%6);fx(FX_MOVE);}
    if(pmenu==1&&(k&(R::LEFT|R::RIGHT))){volume=(u8)clampi(volume+((k&R::RIGHT)?1:-1),0,8);if(syn)syn->volume=volume;fx(FX_OK);}
    if(pmenu==2&&(k&(R::LEFT|R::RIGHT|R::A))){sv.fast^=1;fx(FX_OK);k&=~R::A;}
    if(pmenu==3&&(k&(R::LEFT|R::RIGHT|R::A))){sv.cleared^=2;fx(FX_OK);if(!(sv.cleared&2))light(255,220,120,12);k&=~R::A;}   // rallumées : un bref éclat le montre
    if((k&R::B)||(pr&0xC0)||((k&R::A)&&(pmenu==0||(pmenu==4&&sc==S_TITLE)))){pause=false;store2();}
    else if((k&R::A)&&pmenu==4){if(sc==S_CHANT&&libre)quitte(F_TIT2);else{pmenu=6;fx(FX_OK);}}
    else if((k&R::A)&&pmenu==5)quitReq=true;
  }
  void quitte(int vers){pause=false;store2();fx(FX_OK);fadeOut(vers);}
  void store2(){sv.magic=SAVE_ID;sv.volume=volume;sv.sum=sum(sv);saveReq=true;} // réglages seuls
  void update(int k){
    using namespace R;
    switch(sc){
    case S_TITLE:{
      const int n=g.hasSave?4:3;                        // [Continuer], Nouvelle partie, La dernière chanson, l'autre langue
      if(k&(UP|DOWN)){titleSel=(u8)((titleSel+(k&UP?n-1:1))%n);fx(FX_MOVE);}
      v.fx=to.fx+(isin((int)t*2)>>3);
      if((k&A)&&!fadeTo&&titleSel==n-1){sv.cleared^=4;ENG^=1;fx(FX_OK);store2();}
      else if((k&A)&&!fadeTo){fx(FX_START);fadeOut(titleSel==n-2?F_LIBRE:n==4&&titleSel==0?F_CONT:F_NEW);}
      else if((k&B)&&!fadeTo&&st>34){fx(FX_START);fadeOut(F_LIBRE);}
      break;}
    case S_STORY:{
      const int who=QUI[say+line];int len=0;for(Lit l(tx(T_RECIT+say+line));l.next();)len++;
      if(slide)slide--;talking=shown<len;if(q0!=who){q0=(u8)who;slide=8;}
      if(shown<len){shown+=2;if(shown%6==0)fx(FX_TALK);if(k&(A|B))shown=(u16)len;}
      else if(k&(A|B)){fx(FX_MOVE);line++;shown=0;if(line>=nline){line=(u8)(nline-1);shown=999;if(storyOut==2)fadeOut(F_CHANT);else if(storyOut==3){battleSong();retour();}else if(storyOut){if(g.chapter==8&&!(sv.cleared&1))sv.cleared|=1;fadeOut(F_NEXT);}else{battleSong();intro();}}}
      break;}
    case S_INTRO:{
      int q=ease(st-14,52);v.fx=lerp(from.fx,to.fx,q);v.fy=lerp(from.fy,to.fy,q);
      if(st==2)fx(FX_CHAPTER);
      if((k&(A|B))&&st>8)st=70;
      if(st>=70){v=to;g.mode=CHAPTER;g.step(A);if(g.saveRequest){g.saveRequest=false;store();}go(S_PLAY);}
      break;}
    case S_DIN:{
      if(st==7){stage();}
      int q=ease(st,14);tween(q);if(st==14){v=to;go(S_DUEL);}break;}
    case S_DUEL:
      duelFrame(k|((held&32)?32:0));
      {int want=0;if(g.mode==DUEL){const Strike&s=g.strikes[g.strikeIndex];int d=g.duelFrame;if(d>=8&&d<32)want=s.attacker==dA?8:-8;}pan+=want>pan?1:want<pan?-1:0;s32 off=pan*256*10/24;v.fx=to.fx-((isin(to.yaw)*(off>>4))>>10);v.fy=to.fy+((icos(to.yaw)*(off>>4))>>10);}
      if(g.mode!=DUEL&&g.chapter==8&&g.u[6].kind==5&&g.u[6].hp<=0&&g.alive(0)){gh=0;mv.bake();if(syn)syn->play(0,8);parle(DEFI,essais?1:3,2);break;}   // Varek refuse de tomber : la chanson
      if(g.mode!=DUEL&&g.chapter<8&&g.chapter!=4&&((g.u[dA].kind==5&&g.u[dA].hp<=0)||(g.u[dB].kind==5&&g.u[dB].hp<=0))){gh=0;mv.bake();if(syn)syn->play(0,8);fx(FX_WHOOSH2);parle(FUITE+g.chapter-1,1,3);break;}   // Garan s'enfuit
      if(g.mode!=DUEL){from=v;gh=0;mv.bake();View m=mapView();to=m;int da=((to.yaw-from.yaw+512)&1023)-512;to.yaw=from.yaw+da;go(S_DOUT);fx(FX_WHOOSH2);}
      break;
    case S_DOUT:{int q=ease(st,10);tween(q);if(st>=10){v=to;v.yaw=768;go(S_PLAY);}break;}
    case S_PLAY:play(k);break;
    }
  }
  void tween(int q){v.fx=lerp(from.fx,to.fx,q);v.fy=lerp(from.fy,to.fy,q);v.D=lerp(from.D,to.D,q);v.eh=lerp(from.eh,to.eh,q);v.yc=lerp(from.yc,to.yc,q);v.yaw=lerp(from.yaw,to.yaw,q);
    // la focale garde une échelle régulière pendant la plongée
    int s0=from.f*256/from.D,s1=to.f*256/to.D;v.f=lerp(s0,s1,q)*v.D/256;}
  void play(int k){
    using namespace R;
    int m=g.mode;
    if(m!=WIN&&m!=LOSE)ended=false;
    else if(!ended){ended=true;st=0;if(m==WIN){fx(FX_LEVEL);if(syn)syn->play(5);light(255,220,120,60);vic=1;}else if(syn)syn->play(6);}   // que la fin vienne d'un duel ou de la carte
    if(m==WIN&&vic){if((k&A)&&vic<48)vic=48;if(++vic>57){vic=0;flash=2;}return;}
    if(m==WIN){if(st>1000)st=1000;if((k&A)&&!fadeTo){fx(FX_START);if(g.chapter<=8)fadeOut(F_OUT);else fadeOut(F_NEXT);}return;}
    if(m==LOSE){if((k&A)&&!fadeTo)fadeOut(F_RETRY);else if((k&B)&&!fadeTo)fadeOut(F_TITLE);return;}
    int hp0=g.target>=0?g.u[g.target].hp:0,tg=g.target,act=g.act;u8 lv=g.levelUp.unit>=0;
    g.step((u8)k);
    if(m==ENEMY&&g.mode==ENEMY&&(held&32)&&g.phaseTick<11)g.step(0);  // B maintenu : tour ennemi accéléré
    if(m==WALK&&g.mode==WALK&&(held&32)&&g.walkAI)g.step(0);
    static const s8 map[11]={-1,FX_MOVE,FX_OK,FX_BACK,-1,FX_STEP,-1,-1,FX_HEAL,-1,-1};
    if(g.sound>0&&g.sound<11&&map[g.sound]>=0)fx(map[g.sound]);
    if(m==FORECAST&&act==HEAL&&tg>=0&&g.u[tg].hp>hp0){int sx,sy,z;s32 x=g.u[tg].x*4096+2048,y=g.u[tg].y*4096+2600;if(e.project(x,y,e.ground(x,y),sx,sy,z))spark(sx,sy-10,20,20,S(150,255,170),S(255,255,200),22);light(60,255,110,10);}
    if(!lv&&g.levelUp.unit>=0){fx(FX_LEVEL);light(255,200,60,20);}
    if(g.mode!=m){
      if(g.mode==ENEMY&&m!=WALK&&m!=LEVELUP&&m!=DUEL){numT=0;st=0;fx(FX_TURN);banner=24;foeTurn=true;}
      if(g.mode==SELECT&&m==ENEMY){fx(FX_TURN);banner=24;foeTurn=false;}
      if(g.mode==DUEL){duelBegin();return;}
    }
    if(banner)banner--;
    if(g.mode==LEVELUP){if(lvT<200)lvT++;if(lvT>=12&&lvT<52&&(lvT-12)%5==0&&g.levelUp.gains[(lvT-12)/5])fx(FX_OK);}else lvT=0;
    View w=mapView();approach(v.fx,w.fx,4);approach(v.fy,w.fy,4);v.D=w.D;v.f=w.f;v.eh=w.eh;v.yc=w.yc;v.yaw=w.yaw;
  }
  bool ended=false;u8 slide=0,q0=255,lvT=0,vic=0;bool talking=false;u8 banner=0;bool foeTurn=false;

  void draw(){
    using namespace R;
    if(sc==S_CHANT){chantDraw();return;}
    nb=np=0;nhero=0;torches();
    bool big=sc==S_DUEL||(sc==S_DIN&&st>=8)||(sc==S_DOUT&&st<3);
    if(sc==S_PLAY||sc==S_DOUT||sc==S_INTRO)tints();
    setCam();
    still=(sc==S_PLAY||(sc==S_STORY&&st>1))&&e.cam.x==lx&&e.cam.y==ly&&e.cam.hor==lh&&!flash&&!slide&&!vic&&g.mode!=LEVELUP&&fade==fadeTo&&g.mode!=WALK;un[0].cx=un[1].cx=999;lx=e.cam.x;ly=e.cam.y;lh=e.cam.hor;
    if(sc==S_TITLE){int st0=e.stepOf(88);setHero(0,0,0,40,115,256,0);Bill*q=add(B_SHADE,16,110,48,10,st0);if(q)q->c=SH2(10,12,36);}
    else if(!big){
      for(int i=0;i<U;i++)unitBill(i,sc==S_STORY);
      if(sc==S_PLAY&&(g.mode==SELECT||g.mode==MOVE||g.mode==TARGET||g.mode==CANTO)){ // flèche au-dessus de la case
        int sx,sy,z;s32 x=g.cx*4096+2048,y=g.cy*4096+2048;if(e.project(x,y,e.ground(x,y),sx,sy,z)){int i=g.at(g.cx,g.cy);int top=sy-(i>=0?36:20)-((isin((int)t*48)+16384)>>13);
          for(int r=0;r<5;r++){Bill*q;if(r<4){q=add(B_DOT,sx-4+r,top+r,8-2*r,1,0);if(q)q->c=r<2?C_WHITE:C_GOLD;}q=add(B_DOT,sx-5+r,top+r-(r?0:1),10-2*r,r?1:2,0);if(q)q->c=C_INK;}}}
      if(g.goalX>=0&&sc!=S_TITLE){int sx,sy,z;s32 x=g.goalX*4096+2048,y=g.goalY*4096+2048;if(e.project(x,y,e.ground(x,y),sx,sy,z)){Bill*q=add(B_BEAM,sx-8,sy-90,16,90,e.stepOf(z));if(q){q->add=spread(rgb(255,206,110));q->a=16;}}}
    }else if(sc==S_DIN||sc==S_DOUT){                    // pendant la plongée : personnages à l'échelle de la caméra
      int sc8=(v.f*256/v.D)*256/622;if(sc8>256)sc8=256;for(int j=0;j<2;j++){int i=j?dB:dA;if(g.u[i].hp<=0&&sc==S_DOUT)continue;setHero(j,figOf(i),0,80+(j?44:-44)*sc8/256,v.yc+2,sc8,0);}
    }else duelBills();
    for(int i=0;i<MP;i++)if(part[i].life){const Part&p=part[i];int z=p.life>9?2:1;Bill*q=add(B_DOT,p.x>>4,p.y>>4,z,z,0);if(q)q->c=p.c;}
    for(int i=0;i<nb;i++){int j=i;while(j>0&&b[ord[j-1]].step>b[i].step){ord[j]=ord[j-1];j--;}ord[j]=(u8)i;}
    weather();
    if((sc==S_DUEL&&cut)||vic||sc==S_TITLE)un[0].cx=un[1].cx=un2()->cx=999;   // chaque image repart du début
  }
  void weather(){                                       // au plus un point par colonne : pétales, neige, pluie, braises, lucioles
    int f=BIOMES[bio].flags;for(int c=0;c<SW;c++){u32 h=hash2(c,3,5);int s=255;
      if(f&B_RAIN)s=(int)((h>>3)+t*(9+(h&3)))&255;
      else if(f&B_SNOW)s=(int)((h>>3)+t*(1+(h&1)))&255;
      else if(f&B_LEAVES){if(!(h&12))s=(int)((h>>5)+t+c)&255;}
      else if(f&B_EMBER){if(!(h&12))s=255-((int)((h>>5)+t*2)&255);}
      else if(f&B_FIREFLY){if(!(h&28)&&((t+(h>>9))&31)<20)s=((h>>5)&127)+(isin((int)t*8+(int)h)>>12);}
      speck[c]=(u8)(s<0||s>=SH?255:s);}
  }

  // ------------------------------------------------------------ une bande de 8 colonnes
  void strip(int k,u16*buf){
    if(sc==S_CHANT){chantStrip(k*8,buf);return;}
    if(sc==S_PLAY&&!pause&&(g.mode==R::INFO||g.mode==R::LEVELUP)){Strip q{buf,k*8};bool foe=g.mode==R::INFO&&g.sel>=6;
      if(g.mode==R::LEVELUP)rays(k*8,buf,34,62,(int)t*2,S(24,40,112),S(34,58,146));
      else for(int y=0;y<SH;y++){int v=y>>3;u16 c=foe?S(74-v*2,20+v/2,30+v):S(16+v/2,26+v,72+v*2);for(int c2=0;c2<8;c2++)buf[c2*SH+y]=c;}
      ui(q);if(fade)darken(buf);return;}
    if(sc==S_DUEL&&cut){int w=g.strikes[g.strikeIndex].attacker;cutin(k*8,buf,CUT-cut,figOf(w),w>=6,R::ranged(g.u[w].kind),1);return;}
    if(sc==S_PLAY&&vic&&!pause){cutin(k*8,buf,vic<20?vic:vic<48?20:vic-28,0,false,false,2);return;}
    int x0=k*8;u8 act[MB];u16 stop[MB];s16 clip[MB];int na=0;
    for(int i=0;i<nb;i++){const Bill&q=b[ord[i]];if(q.x<x0+8&&q.x+q.w>x0){act[na]=ord[i];stop[na++]=q.step;}}
    int nf=0;while(nf<na&&stop[nf]==0)nf++;              // les éléments de profondeur nulle ne sont jamais cachés
    const Biome&B=BIOMES[bio];
    s16 cl2[MB];s16*C0=clip,*C1=cl2;                    // hauteurs d'occultation : colonne courante et colonne impaire précédente
    bool sky=B.flags&(B_AURORA|B_NIGHT);
    int tp0=0,tp1=0;
    const int lo=nhero?nf:0;
    auto over=[&](int c,const s16*cl,int tp){                  // temps qu'il fait, puis personnages et effets, du plus loin au plus proche
      u16*p=buf+c*SH;int x=x0+c;if(sky)star(x,p,tp);
      if(speck[x]!=255){int y=speck[x];u16 q=B.flags&B_RAIN?S(170,196,220):B.flags&B_SNOW?C_WHITE:B.flags&B_LEAVES?swp(rgb(B.c[R_X][x%3][0],B.c[R_X][x%3][1],B.c[R_X][x%3][2])):B.flags&B_EMBER?S(255,214,150):S(214,255,170);
        int n=B.flags&B_RAIN?6:1;for(int i=0;i<n&&y+i<SH;i++)p[y+i]=n>1?blend(p[y+i],SH2(170,196,220)):q;}
      for(int i=na-1;i>=lo;i--)drawBill(b[act[i]],x,p,i<nf?SH:cl[i],t);
    };
    if(sc==S_DUEL&&impact){rays(x0,buf,ringX,70,(int)impact*23,impact>2?C_WHITE:S(120,14,30),impact>2?S(214,220,236):S(60,6,20));}
    else if(e.cam.pers&&sc!=S_STORY){                        // vue rasante : décor calculé une colonne sur deux, les autres sont la moyenne des voisines
      for(int c=7;c>0;c-=2){
        e.column(x0+c,buf+c*SH,stop+nf,na-nf,C0+nf);tp0=e.skyTop;if(sky)nightSky(x0+c,buf+c*SH);
        if(c<7){avg(buf+(c+1)*SH,buf+c*SH,buf+(c+2)*SH);over(c+2,C1,tp1);over(c+1,C1,tp1<tp0?tp1:tp0);}
        s16*q=C0;C0=C1;C1=q;tp1=tp0;
      }
      memcpy(buf,buf+SH,SH*2);over(1,C1,tp1);over(0,C1,tp1);
    }else for(int c=7;c>=0;c--){e.column(x0+c,buf+c*SH,stop+nf,na-nf,clip+nf);if(sky)nightSky(x0+c,buf+c*SH);over(c,clip,e.skyTop);}
    if(nhero){for(int h=0;h<nhero;h++)if(hero[h].P&&hero[h].u->cx!=-2)hero[h].strip(x0,buf);if(!impact)for(int c=0;c<8;c++)for(int i=nf-1;i>=0;i--)drawBill(b[act[i]],x0+c,buf+c*SH,SH,t);}
    Strip s{buf,x0};
    ui(s);
    if(flash){tone2(buf,8*SH,SH2(255,255,255));}
    if(fade)darken(buf);
  }
  // rayons depuis (cx,cy) : deux couleurs en alternance, tournés de ph
  void rays(int x0,u16*buf,int cx,int cy,int ph,u16 a,u16 c2){
    s32 T[15];int n=0;for(int i=0;i<14;i++){int an=((i*512/14+ph)%512)-256;s32 co=icos(an);if(co<300)co=300;T[n++]=(s32)((s64)isin(an)*256/co);}
    for(int i=1;i<n;i++){s32 q=T[i];int j=i;while(j>0&&T[j-1]>q){T[j]=T[j-1];j--;}T[j]=q;}
    for(int c=0;c<8;c++){u16*p=buf+c*SH;int dx=x0+c-cx,y=0;bool o=(dx<0);for(int i=0;i<=n;i++){int e=i<n?cy+(int)((dx*(dx<0?T[n-1-i]:T[i]))>>8):SH;if(e>SH)e=SH;u16 q=((i&1)!=0)!=o?a:c2;while(y<e)p[y++]=q;}}
  }
  // coup critique : bande oblique, portrait, traits de vitesse, titre, puis l'entaille qui ouvre l'écran
  void cutin(int x0,u16*buf,int n,int f,bool foe,bool rg,int title){
    int hb=n<2?0:n<5?(n-1)*9:n<14?33:n<16?41+(n-14)*5:49;const int sl=foe?3:-3;
    for(int c=0;c<8;c++){int x=x0+c;u16*p=buf+c*SH;int cy=60+(x-80)*sl/16,a=cy-hb,e=cy+hb;
      for(int y=0;y<SH;y++)p[y]=y<a||y>=e?S(12,8,22):0;
      if(a<0)a=0;if(e>SH)e=SH;
      for(int y=a;y<e;y++){int d=(y-cy)*(y-cy)>>6;int v=40-d;p[y]=foe?S(120+v*3,16+v,26):S(16+v/2,50+v*2,130+v*3);}}
    for(int i=0;i<26;i++){                              // traits de vitesse
      u32 h=hash2(i,5,9);int y0=(int)(h%124),L_=40+(int)((h>>8)&63),v=9+(int)((h>>14)&7),X=(int)(((h>>17)+(u32)t*v)%(SW+L_+20));int x=foe?SW-X:X-L_;
      for(int c=0;c<8;c++){int q=x0+c-x;if(q<0||q>=L_)continue;int cy=60+(x0+c-80)*sl/16,y=y0+(x0+c-80)*sl/16;if(y<=cy-hb||y>=cy+hb-1||y<0||y>SH-2)continue;u16*p=buf+c*SH+y;*p=i&1?C_WHITE:foe?S(255,170,90):S(120,220,255);if(!(i&3))p[1]=foe?S(255,120,60):S(80,170,255);}}
    int in=n<3?120:n<9?(9-n)*(9-n)*2:-(n-9)/2;if(n>=24)in-=(n-24)*(n-24)*3;
    if(n>=5){Show s;const Pic&P=PICS[FIGI[f*NROLE+(rg||n<20?6:7)]];s.P=&P;s.set=(u8)(f==12?10:f);s.z=512;s.x=(s16)((foe?44-in/2:112+in/2)+P.x*2);s.y=(s16)(126+P.y*2);s.u=un2(); // l'attaquant en ombre, deux fois plus grand
      u16*q=pool[0];for(int i=0;i<16;i++)q[i]=foe?S(120,18,30):S(20,64,170);s.pal=q;int cy=60+(x0+4-80)*sl/16;s.y0=(s16)(cy-hb+1<0?0:cy-hb+1);s.y1=(s16)(cy+hb-1>SH?SH:cy+hb-1);s.strip(x0,buf);}
    static const u8 EY[13][2]={{48,36},{53,27},{55,34},{41,23},{60,24},{46,25},{41,31},{38,19},{62,21},{52,25},{53,21},{40,23},{53,21}};   // iris de chaque portrait
    const bool zoom=n>=14;const int ex=foe?108:52,gl=n-16,ey=2*EY[f][1]<56?2*EY[f][1]+4:60;                                   // d'abord le buste, puis un gros plan sur les yeux
    if(n>=3){Show s;if(zoom)setPort(s,un,f,0,ex-2*EY[f][0]-(foe?-1:1)*(n-14)/2,ey-2*EY[f][1],512);else setPort(s,un,f,0,foe?SW-94+in:-in,24);
      int cy=60+(x0+4-80)*sl/16;s.y1=(s16)(cy+hb<SH?cy+hb:SH);s.y0=(s16)(cy-hb>0?cy-hb:0);s.strip(x0,buf);}
    if(gl>=0&&gl<6){static const u8 G[6]={5,16,30,20,9,3};int r=G[gl],X=ex-(foe?-1:1)*(n-14)/2,Y=ey;for(int c=0;c<8;c++){int d=absi(x0+c-X);if(d>r)continue;u16*p=buf+c*SH;int a=d<3?r*2/3-d*r/4:0,w=(r-d)/12;if(a<w)a=w;for(int y=Y-a;y<=Y+a;y++)p[y]=C_WHITE;}}   // l'éclat du regard
    for(int c=0;c<8;c++){u16*p=buf+c*SH;int cy=60+(x0+c-80)*sl/16;for(int s=-1;s<=1;s+=2){int y=cy+s*hb;for(int j=0;j<2;j++)if((unsigned)(y+j)<(unsigned)SH)p[y+j]=j?S(150,96,40):C_GOLD;y+=s*4;if(hb>40&&(unsigned)y<(unsigned)SH)p[y]=S(150,96,40);}}
    if(n>=15&&n<27){int q=n-15;int X=foe?2:30;if(title>=0)title_(title+ENG*3,X+(q<3?(foe?-1:1)*(3-q)*26:0),94+(q==3?2:q==4?-1:0),x0,buf);}
    if(n==14||n==18)tone2(buf,8*SH,SH2(255,255,255));
    if(n<2){for(int i=0;i<8*SH;i++)buf[i]=n?S(255,240,200):C_WHITE;}
    if(n>=24){int w=(n-24)*(n-24)*4+1;for(int c=0;c<8;c++){int x=x0+c;if(n==24&&(foe?x<60:x>100))continue;int y=64+(foe?1:-1)*(x-80)*3/4;for(int j=y-w;j<=y+w;j++)if((unsigned)j<(unsigned)SH)buf[c*SH+j]=(j-y>w-2||y-j>w-2)?S(255,236,170):C_WHITE;}}  // l'entaille
    if(fade)darken(buf);
  }
  void darken(u16*buf){dim(buf,8*SH,(u32)(16-fade));}
  void star(int x,u16*p,int top){int a=e.cam.yaw+(((x-80)*373)>>8);u32 h=hash2(a&1023,1,9);if(h&1){int y=(int)((h>>8)%64);if(y<top&&e.cam.hor>3)p[y]=(((t>>2)+(h>>4))&7)?S(210,220,255):S(120,130,180);}}
  void nightSky(int x,u16*p){                           // étoiles et aurore, seulement dans le ciel visible
    int hor=e.cam.hor;if(hor<4)return;int top=e.skyTop;if(top<=0)return;
    int a=e.cam.yaw+(((x-80)*373)>>8);
    if(BIOMES[bio].flags&B_AURORA){int w1=isin(a*5+(int)t*3),w2=isin(a*11-(int)t*5+300);int in=16+((isin(a*3+(int)t*2)+isin(a*7-(int)t*3))>>11);
      if(in>2){int y=hor-14-((w1+w2)>>12),k=8*in,dk=k/11;constexpr u32 GR=0x04A00806u,VI=0x02606010u;   // deux pixels par échantillon
        for(int i=0;i<34&&y>0;i+=2,y-=2){int q=i<4?in*(i+1)/4:k>>3;k-=dk;if(q<=0)break;if(y>=top)continue;u32 add=(((i<14?GR:VI)*(u32)q)>>4)&MASK;p[y]=pkS(addsat(sprS(p[y]),add));p[y-1]=pkS(addsat(sprS(p[y-1]),add));}}}
  }

  // ------------------------------------------------------------ interface
  void flow(Strip&s,int x,int y,int w,const char*q,int n,u16 c){ // texte coupé aux mots, n caractères montrés
    Lit l(q);int cx=x,g;
    do{char z[28];int i=0;while((g=l.next())&&g!=' ')if(i<26)z[i++]=(char)g;z[i]=0;int ww=Strip::width(z);if(cx+ww>x+w){cx=x;y+=10;}s.text(cx,y,z,c,n);n-=i+1;cx+=ww+4;}while(g&&n>0);
  }
  void ui(Strip&s){
    using namespace R;char z[40];
    if(sc==S_TITLE)uiTitle(s);
    else if(sc==S_STORY)uiStory(s);
    else if(sc==S_INTRO)uiIntro(s);
    else if(sc==S_PLAY)uiMap(s);
    else if(sc==S_DUEL)uiDuel(s);
    if(pause){
      s.shade(0,0,SW,SH,SH2(10,12,30));
      if(pmenu==6){s.panel(4,42,152,44);s.textC(80,47,tx(T_SURE),C_GOLD);s.textC(80,59,tx(T_SURE+1),C_WHITE);s.textC(80,73,tx(T_YN),C_PALE);return;}
      s.panel(26,15,108,98);s.textC(80,20,tx(T_PAUSE),C_GOLD);
      for(int i=0;i<6;i++){int y=35+i*12;if(pmenu==i)s.shade(30,y-2,100,11,SH2(90,120,220));s.text(36,y,tx(T_MENU+i),pmenu==i?C_GOLD:C_WHITE);
        if(i==1){for(int j=0;j<8;j++)s.rect(82+j*5,y+6-j,3,j+2,j<volume?C_GOLD:C_DIM);}
        if(i==2)s.textR(126,y,tx(T_FAST+(sv.fast?1:0)),C_PALE);
        if(i==3)s.textR(126,y,tx(T_YES+(sv.cleared>>1&1)),C_PALE);}
    }(void)z;
  }
  void uiTitle(Strip&s){
    int by=st<30?-60+ease(st,30)*66/256:6;title_(ENG*3,5,by,s.x0,s.b);title_(6,5,by+13,s.x0,s.b,un2());
    if(st<34)return;
    char z[40];char*q=colle(z,tx(T_CONT));Strip::fmt(q,g.saved.chapter);
    const char*const M[4]={z,tx(T_NEW),tx(T_SONG),tx(T_LANG)};const int d=g.hasSave?0:1,n=4-d,y0=122-n*12;s.panel(42,y0-4,116,n*12+5);
    for(int i=0;i<n;i++){if(titleSel==i)s.shade(45,y0+i*12-1,110,11,SH2(70,110,200),2);s.textC(100,y0+i*12,M[i+d],titleSel==i?C_GOLD:C_PALE);}
  }
  void uiStory(Strip&s){
    const int who=QUI[say+line];const char*txt=tx(T_RECIT+say+line),*nom=tx(T_HERO+who);
    if(who==NA){s.panel(4,76,152,50,2);flow(s,10,81,142,txt,shown,C_PALE);return;}
    bool right=who>=6;static const u8 F_[6]={0,1,4,5,8,9};int f=who==VA?12:who==SO?10:F_[who];int in=slide*slide*2,X=right?SW-94+in:-in;
    Show w;setPort(w,un,f,0,X,0);w.strip(s.x0,s.b);int m=(t%96)<4?1:(shown<999&&talking&&((t>>2)&1))?2:0;if(m&&setPort(w,un+1,f,m,X,0))w.strip(s.x0,s.b);
    s.panel(4,82,152,43);int nw=Strip::width(nom)+10;s.panel(right?152-nw:8,74,nw,13,who>=6?1:0);s.text(right?157-nw:13,77,nom,C_GOLD);
    flow(s,10,90,142,txt,shown,C_WHITE);
  }
  void uiIntro(Strip&s){
    using namespace R;char z[40];int a=st<10?ease(st,10):st>60?ease(70-st,10):256;int h=38*a/256;if(h<4)return;
    s.shade(0,50-h/2,SW,h,SH2(16,20,54),2);s.rect(0,50-h/2,SW,1,C_GOLD);s.rect(0,49+h/2,SW,1,C_GOLD);if(h<34)return;
    char*q=colle(z,tx(T_CHAPTER));Strip::fmt(q,g.chapter);s.textC(80,35,z,C_PALE);
    s.textC(80,46,tx(g.chapter<=8?T_CHAP+g.chapter-1:T_ENDLESS),C_GOLD);goalText(z);s.textC(80,57,z,C_WHITE);
  }
  void goalText(char*z){
    using namespace R;const char*a=tx(g.chapter==8?T_GOALV:g.goal==ROUT?T_GOAL:g.goal==SEIZE?T_GOAL+1:T_GOAL+2);while(*a)*z++=*a++;*z=0;
    if(g.goal==SURVIVE){Strip::fmt(z,g.surviveTurns,tx(T_TURNS));}
  }
  void unitCard(Strip&s,int x,int y,int i){             // fiche courte : nom, classe, PV
    const R::Unit&u=g.u[i];char z[16];bool foe=i>=6;s.panel(x,y,92,27,foe);s.text(x+5,y+4,nameOf(i),C_GOLD);
    char*q=colle(z,tx(T_LV));Strip::fmt(q,u.level);s.textR(x+87,y+4,z,C_PALE);
    s.bar(x+5,y+17,48,u.hp,u.maxhp,u.hp*3<=u.maxhp?C_RED:C_GREEN);Strip::fmt(Strip::fmt(z,u.hp,"/"),u.maxhp);s.textR(x+87,y+15,z);
  }
  void uiMap(Strip&s){
    using namespace R;char z[48];int m=g.mode;
    if(m==INFO){info(s);return;}
    if(m==LEVELUP){level(s);return;}
    if(m==WIN||m==LOSE){const int w0=m==WIN?T_WIN:T_LOSE;int a=ease(st,14);int h=52*a/256;if(h<8)return;s.shade(0,64-h/2,SW,h,m==WIN?SH2(20,32,96):SH2(80,12,26),2);s.rect(0,64-h/2,SW,1,C_GOLD);s.rect(0,63+h/2,SW,1,C_GOLD);if(h<50)return;
      s.textC(80,46,tx(w0),C_GOLD);s.textC(80,60,tx(w0+1),C_WHITE);
      s.textC(80,76,tx(w0+2),C_PALE);return;}
    if(banner&&banner<23){int a=banner>18?ease(23-banner,5):banner<5?ease(banner,5):256;int w=SW*a/256;s.shade(80-w/2,48,w,20,foeTurn?SH2(120,20,30):SH2(30,60,170),2);s.rect(80-w/2,48,w,1,C_GOLD);s.rect(80-w/2,67,w,1,C_GOLD);if(a>200)s.textC(80,54,tx(foeTurn?T_FOETURN:T_YOURTURN),C_WHITE);}
    if(m==SELECT||m==ENEMY||(m==WALK&&g.walkAI)){       // tour et chapitre
      char*q=colle(z,tx(T_TURN));if(g.goal==SURVIVE){Strip::fmt(Strip::fmt(q,g.round,"/"),g.surviveTurns);}else Strip::fmt(q,g.round);
      int w=Strip::width(z)+10;s.panel(2,2,w,13,m!=SELECT);s.text(7,5,z,C_PALE);}
    if(m==SELECT&&g.chapter==1&&g.round==1&&!banner){s.panel(56,2,102,13,2);s.textC(107,5,tx(T_KEYS),C_PALE);} // rappel des touches, premier tour seulement
    bool low=g.cy>=6;                                   // les fiches passent en haut quand le curseur est en bas
    int py=low?2:99;
    if(m==SELECT||m==MOVE||m==TARGET||m==CANTO){
      int i=m==MOVE||m==CANTO?g.sel:g.at(g.cx,g.cy);
      if(i>=0)unitCard(s,m==SELECT&&low?66:2,py,i);
      int ld=g.terrain[g.cx+R::W*g.cy];const char*ln=tx(ld==R::RUIN&&bio==1?T_HOUSE:T_LAND+ld),*lb=tx(T_LANDB+ld);bool two=*lb;int w=Strip::width(lb),w2=Strip::width(ln);if(w2>w)w=w2;w+=10;
      if(!(low&&i>=0)){int h=two?23:13;int y=low?2:SH-2-h;if(i>=0&&w>62)w=w;if(i<0||w+96<=SW){s.panel(SW-2-w,y,w,h,2);s.text(SW+3-w,y+3,ln,C_WHITE);if(two)s.text(SW+3-w,y+13,lb,C_PALE);}
        else{s.panel(SW-2-w2-10,y,w2+10,13,2);s.text(SW+3-w2-10,y+3,ln,C_WHITE);}}
    }
    if(m==ACTION){int h=7+12*g.menuCount,x=98,y=maxI(4,64-h/2);s.panel(x,y,58,h);
      for(int i=0;i<g.menuCount;i++){int yy=y+4+12*i;bool on=i==g.menu;if(on)s.shade(x+2,yy-1,54,11,SH2(90,120,220));s.text(x+7,yy+1,tx(T_ACT+g.menuItems[i]),on?C_GOLD:C_WHITE);if(g.menuItems[i]==ITEM){char y2[6];y2[0]=*FOIS;Strip::fmt(y2+1,g.u[g.sel].potions);s.textR(x+53,yy+1,y2,C_PALE);}}
      unitCard(s,2,99,g.sel);}
    if(m==CONFIRM){s.panel(28,46,104,34);s.textC(80,52,tx(T_END),C_GOLD);s.textC(80,66,tx(T_YN),C_WHITE);}
    if(m==FORECAST)forecast(s);
  }
  void stat(Strip&s,int x,int y,const char*l,int v){s.text(x,y,l,C_PALE);s.num(x+42,y,v);}
  void info(Strip&s){                                   // fiche complète, portrait compris
    using namespace R;int i=g.sel;if(i<0)return;const Unit&u=g.u[i];const Stats&q=g.stats[i];char z[32];bool foe=i>=6;
    s.frame(2,2,156,124,foe);
    {int k=figOf(i),X=foe?-6:-26;for(int m=0;m<((t%96)<4?2:1);m++){Show w;if(!setPort(w,un+m,k,m,X,3))break;w.x0_=3;w.x1=64;w.y1=85;w.y0=3;w.strip(s.x0,s.b);}s.rect(2,3,1,82,foe?S(222,150,96):S(214,176,98));}
    s.text(72,7,nameOf(i),C_GOLD);s.text(72,18,tx(foe?T_ARME+(u.kind&7):T_CLASS+i),C_PALE);
    char*p=colle(z,tx(T_LV));Strip::fmt(p,u.level);s.textR(152,7,z);if(!foe){p=colle(z,tx(T_XP));Strip::fmt(p,u.exp);s.textR(152,18,z,C_PALE);}
    s.bar(72,31,46,u.hp,u.maxhp,u.hp*3<=u.maxhp?C_RED:C_GREEN);Strip::fmt(Strip::fmt(z,u.hp,"/"),u.maxhp);s.textR(152,29,z);
    int V_[8]={q.str,q.mag,g.skill(i),g.speed(i),q.luck,q.def,q.res,q.con};
    for(int k=0;k<8;k++){int x=k<4?66:109,y=42+(k&3)*10;s.text(x,y,tx(T_STAT+k),C_PALE);s.num(k<4?105:153,y,V_[k]);}
    stat(s,8,86,tx(T_MOVE),u.mov);stat(s,58,86,tx(T_ATT),u.atk);stat(s,108,86,tx(T_HIT),u.hit);
    s.rect(8,96,144,1,C_DIM);
    if(!foe){
      s.text(8,100,tx(T_TRAIT+i),C_GOLD);if(u.carry>=0){s.text(8,111,tx(T_CARRY),C_PALE);s.text(36,111,nameOf(u.carry),C_WHITE);}else if(mounted(u.kind))s.text(8,111,tx(T_RESCUER),C_PALE);else{s.text(8,111,tx(T_POTIONS),C_PALE);s.num(60,111,u.potions);}
      s.textR(152,111,tx(u.used?T_DONE:T_PLAY),C_PALE);
    }else{s.text(8,100,tx(g.chapter>=2?T_PAIR:T_LAND+g.terrain[u.x+R::W*u.y]),C_GOLD);s.textR(152,111,tx(T_BACK),C_PALE);}
  }
  void level(Strip&s){
    using namespace R;int i=g.levelUp.unit;if(i<0)return;const Stats&q=g.stats[i];char z[24];
    s.frame(2,2,156,124,0);{Show w;setPort(w,un,figOf(i),0,-20,41);w.x0_=3;w.x1=72;w.y1=125;w.strip(s.x0,s.b);}char*p=colle(z,tx(T_LEVEL));Strip::fmt(p,g.levelUp.level," !"+ENG);
    s.text(76,20,tx(T_HERO+i),C_WHITE);s.text(76,31,z,C_GOLD);
    int V_[8]={g.u[i].maxhp,q.str,q.mag,q.skill,q.speed,q.luck,q.def,q.res};
    for(int k=0;k<8;k++){int y=45+k*8,up=g.levelUp.gains[k],n=(int)lvT-12-k*5;bool on=up&&n>=0;if(on&&n<4)s.shade(74,y-1,80,9,SH2(255,226,140));   // les gains tombent un par un
      s.text(76,y,tx(T_LSTAT+k),on?C_WHITE:C_DIM);s.num(128,y,V_[k]-(up&&!on?up:0),on?C_WHITE:C_DIM);if(on)s.text(133+(n<3?3-n:0)*4,y,"+1",C_GOLD);}
    s.textC(114,113,tx(T_NEXT),C_PALE);
  }
  void forecast(Strip&s){
    using namespace R;int a=g.sel,c=g.target;if(a<0||c<0)return;char z[24];s.panel(10,20,140,80);
    s.shade(12,22,67,12,SH2(50,90,200));s.shade(81,22,67,12,g.ally(c)?SH2(50,90,200):SH2(180,50,60));s.textC(45,25,nameOf(a),C_WHITE);s.textC(115,25,nameOf(c),C_WHITE);
    if(g.u[a].kind==4){int h=minI(g.healPower(a,c),g.u[c].maxhp-g.u[c].hp);char*p=colle(z,tx(T_HEALN));Strip::fmt(p,h);s.textC(80,46,z,C_GREEN);Strip::fmt(Strip::fmt(z,g.u[c].hp," " VERS " "),g.u[c].hp+h);s.textC(80,60,z);s.textC(80,84,tx(T_HEALBACK),C_PALE);return;}
    bool back=g.canAttack(c,a);int va[4]={g.u[a].hp,g.damage(a,c),g.hitRate(a,c),g.critRate(a,c)},vb[4]={g.u[c].hp,g.damage(c,a),g.hitRate(c,a),g.critRate(c,a)};
    for(int k=0;k<4;k++){int y=38+k*11;s.textC(80,y,tx(T_FORE+k),C_PALE);
      const char*x2=FOIS "2";s.num(34,y,va[k],C_WHITE,k==1&&g.doubles(a,c)?x2:k>1?"%":0);
      if(k==0||back)s.num(144,y,vb[k],C_WHITE,k==1&&g.doubles(c,a)?x2:k>1?"%":0);else s.textR(144,y,"-",C_DIM);}
    s.textC(80,86,tx(T_ATTBACK),C_GOLD);
  }
  void duelCard(Strip&s,int x,int i,int o){
    using namespace R;const Unit&u=g.u[i];char z[16];bool foe=i>=6;s.panel(x,105,79,22,foe);s.text(x+5,108,nameOf(i),C_GOLD);Strip::fmt(z,u.hp);s.textR(x+74,108,z);int pv=x+72-Strip::width(z);if(x+5+Strip::width(nameOf(i))+14<pv)s.textR(pv,108,tx(T_HP),C_PALE);
    s.bar(x+5,119,69,u.hp,u.maxhp,u.hp*3<=u.maxhp?C_RED:C_GREEN);(void)o;
  }
  void textO(Strip&s,int x,int y,const char*t_,u16 c){  // texte cerné, lisible sur un ciel clair
    if(x+44<s.x0||x-44>s.x0+8)return;for(int i=0;i<4;i++)s.textC(x+(i==0)-(i==1),y+(i==2)-(i==3),t_,S(24,18,34));s.textC(x,y,t_,c);
  }
  void uiDuel(Strip&s){
    using namespace R;duelCard(s,0,dA,dB);duelCard(s,81,dB,dA);if(g.mode!=DUEL)return;
    const Strike&k=g.strikes[g.strikeIndex];
    if(numT&&g.duelFrame>=20){int x=k.defender==dA?36:124,y=34+dmgY/8;char z[10];if(num<0)textO(s,x,y,tx(T_MOT+3),C_WHITE);else{Strip::fmt(z,num);bigNum(s,x,y-4,z,k.crit?C_GOLD:C_WHITE);if(k.crit)textO(s,x,y-14,tx(T_CRIT),C_GOLD);if(combo>1){int q=numT>22?(numT-22)*8:0,X=(k.defender==dA?108:26)+(k.defender==dA?q:-q);Strip::fmt(z,combo);bigNum(s,X,26,z,C_GOLD);textO(s,X+(combo>9?26:24),32,tx(T_COMBO),C_GOLD);}}}
  }
  void bigNum(Strip&s,int xc,int y,const char*z,u16 c){ // chiffres doublés, cernés
    int w=0;for(const char*q=z;*q;q++){int gg=*q-32;w+=(FONTO[gg+1]-FONTO[gg])*2+2;}int x=xc-w/2;
    for(const char*q=z;*q;q++){int gg=*q-32,a=FONTO[gg],n=FONTO[gg+1]-a;
      if(s.hit(x-1,n*2+2))for(int i=0;i<n;i++)for(int r=0;r<8;r++)if(FONTD[a+i]>>r&1)s.rect(x+i*2-1,y+r*2-1,4,4,C_INK);
      if(s.hit(x,n*2))for(int i=0;i<n;i++)for(int r=0;r<8;r++)if(FONTD[a+i]>>r&1)s.rect(x+i*2,y+r*2,2,2,c);
      x+=n*2+2;}
  }
};
}
