#pragma once
// Game rules and state machine, independent of the display (shared by the META sketch, the
// browser version and the native tests).
#include <stdint.h>

namespace LyraGame {

constexpr int W=30,H=10,N=W*H,U=22,ALLIES=6,ENEMIES=U-ALLIES,VW=8,VH=5,TILE=10,SPRITE=12,MAX_LEVEL=20;
enum Key:uint8_t { LEFT=1, RIGHT=2, UP=4, DOWN=8, A=16, B=32 };
enum Mode:uint8_t { TITLE, SELECT, MOVE, WALK, ACTION, TARGET, FORECAST, CONFIRM, ENEMY, DUEL, WIN, LOSE, INFO, CANTO, LEVELUP, CHAPTER };
// Chapter objectives: defeat every enemy, bring Lyra onto the marked fort, or hold out.
enum Goal:uint8_t { ROUT, SEIZE, SURVIVE };
// Actions of the unit menu, in display order.
enum Act:uint8_t { ATTACK, HEAL, RESCUE, DROP, ITEM, WAIT, ACT_COUNT };
// kind: 0 sword (Lyra), 1 lance, 2 axe (brigand), 3 bow, 4 staff (healer), 5 axe (boss),
// 6 mounted lance, 7 magic. carry: index of the rescued unit (-1); carried: rescued, off the map.
struct Unit { int8_t x,y,hp,maxhp,atk,hit,crit,mov,kind,dir; bool used; int8_t carry; bool carried; uint8_t level,exp,potions; };
struct Stats { uint8_t str,mag,skill,speed,luck,def,res,con; };
// FOR MAG TEC VIT CHA DEF RES CON; individual, raised by level-ups. Balance (combat audit):
// Lyra fast and evasive, Kael sturdy and slow, Alys and Eren fragile (Eren: high damage,
// low HP/DEF/CON), Mira fragile support; brigands strong but clumsy, soldiers armoured,
// mercenaries skilful and fast, archers fragile, cavaliers mobile, the chief a boss. Allies 0-5, then the six
// enemies of chapter 1 (also the level-1 templates of the generated enemies).
static const Stats initialStats[12]={{9,0,12,13,7,6,2,6},{8,0,7,4,3,9,1,11},{7,0,11,10,6,3,3,4},{0,6,5,9,8,2,8,4},{8,0,8,8,4,6,2,9},{1,8,8,7,3,2,6,3},{7,0,3,5,1,1,0,8},{6,0,5,4,2,7,1,9},{5,0,8,7,2,2,3,5},{6,0,10,11,4,4,1,7},{6,0,6,8,3,5,1,9},{10,0,8,6,3,7,3,12}};
// Growth rates of the allies, in %: PV FOR MAG TEC VIT CHA DEF RES (constitution does not grow).
static const uint8_t growth[ALLIES][8]={{70,45,5,55,60,50,25,20},{85,45,0,35,25,30,40,10},{50,40,5,55,45,40,15,20},{45,0,55,30,50,55,10,50},{75,40,0,40,40,35,30,15},{40,5,60,45,45,25,10,40}};
constexpr int POTION_HEAL=10,MAX_POTIONS=3;
constexpr uint8_t SAVE_MAGIC=0x4c,SAVE_VERSION=1,MAX_CHAPTER=99;
// Generated enemies: class template (stats of chapter 1's enemy of that class at level 1).
struct EnemyType { uint8_t kind,hp,atk,hit,crit,mov,tpl; };
static const EnemyType enemyTypes[6]={{2,26,8,70,0,3,6},{1,21,7,80,0,4,7},{3,17,7,85,0,4,8},{0,20,5,90,0,4,9},{6,22,7,80,0,6,10},{5,32,9,75,5,2,11}};
// Expected enemy growth per level, in %: PV FOR MAG TEC VIT CHA DEF RES.
static const uint8_t enemyGrowth[8]={70,35,0,30,30,15,25,15};
struct Strike { int8_t attacker, defender, damage; bool hit,crit; };
inline bool mounted(int k){return k==6;}
inline bool magic(int k){return k==7;}
inline bool ranged(int k){return k==3||magic(k);}
inline bool inRange(int k,int d){return magic(k)?(d==1||d==2):k==3?d==2:d==1;}
inline int weapon(int k){return k==5?2:k==6?1:k;}

// 0 grass, 1 forest, 2 ruins (blocked), 3 road, 4 fort, 5 mountain, 6 river (blocked), 7 bridge, 8 ford
enum Land:uint8_t { GRASS, FOREST, RUIN, ROAD, FORT, MOUNTAIN, WATER, BRIDGE, FORD };
inline int terrainCost(int t,int kind){return t==RUIN||t==WATER||(t==MOUNTAIN&&mounted(kind))?255:t==MOUNTAIN||t==FORD?2:t==FOREST?(mounted(kind)?3:2):1;}
inline int terrainDefense(int t){return t==FOREST||t==FORT?2:t==MOUNTAIN?1:0;}
inline int terrainAvoid(int t){return t==FORT?20:t==MOUNTAIN?25:t==FOREST?15:t==FORD?-10:0;} // in a ford one dodges badly
// Chapter 1 map (hand-made): the battle is in the 14 western columns, the rest is the land beyond.
static const uint8_t firstMap[N]={
0,0,1,1,5,5,2,2,0,0,0,1,0,0,0,0,1,1,0,0,0,5,5,0,0,1,1,0,0,0,
0,0,0,1,0,5,0,2,0,0,1,1,0,0,0,1,1,0,0,0,0,0,5,0,0,0,1,0,0,0,
3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
0,1,0,2,0,4,1,0,0,5,1,0,0,0,0,0,0,0,1,1,0,0,0,0,2,2,2,0,0,0,
0,0,0,2,0,1,1,0,2,5,5,0,1,0,0,5,0,0,1,0,0,0,0,0,2,0,2,0,1,0,
1,0,0,0,0,0,0,0,2,0,0,1,0,0,0,5,5,0,0,0,0,1,0,0,0,0,2,0,1,1,
0,1,1,0,0,0,0,3,3,3,4,3,3,0,0,0,0,0,0,0,1,1,0,0,2,2,2,0,0,0,
0,0,0,2,2,0,0,3,0,0,1,1,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,5,0,
0,0,0,0,5,0,0,3,0,0,0,0,4,0,1,1,0,0,4,0,0,0,0,1,0,0,0,5,5,0,
1,0,0,1,5,5,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,5,0};
inline int absI(int v){return v<0?-v:v;}
inline int minI(int a,int b){return a<b?a:b;}
inline int maxI(int a,int b){return a>b?a:b;}
inline int clampI(int v,int a,int b){return maxI(a,minI(b,v));}
inline int md(int x,int y,int X,int Y){return absI(x-X)+absI(y-Y);}
// Stat gains of the last level-up, shown by the LEVELUP screen.
struct LevelUp { int8_t unit=-1; uint8_t level=0; uint8_t gains[8]={}; };
// Progress kept between chapters and saved on the microSD card (block 0 of SAVE.SAV): the
// chapter to play, the campaign seed (maps are generated from it) and the allies.
struct Campaign { uint8_t magic,version,chapter,unused; uint32_t seed; Unit allies[ALLIES]; Stats stats[ALLIES]; };
struct Game {
 Unit u[U]; Stats stats[U]; uint8_t terrain[N];
 Mode mode=TITLE; int8_t cx=1,cy=2,sel=-1,enemyNext=ALLIES; uint16_t round=1;
 int8_t target=-1,ox=0,oy=0,odir=0,menu=0; int8_t camX=0,camY=0; int8_t focus=-1; // cursor or AI focus
 uint8_t dist[N]; int8_t prev[N]; uint16_t path[16]; int pathLen=0,pathPos=0,walkFrame=0; // cells: 0..N-1, prev stores ±1 or ±W
 int8_t walker=-1; bool walkAI=false,enemyDuel=false,kaelMoved=false; uint32_t tick=0; int phaseTick=0;
 Strike strikes[3]; int strikeCount=0,strikeIndex=0,duelFrame=0; bool impact=false;
 uint32_t rng=0x5ca7a93u; int sound=0;
 // Unit menu of the selected ally, current action, movement spent this turn (canto).
 uint8_t menuItems[ACT_COUNT]; int8_t menuCount=0; uint8_t act=ATTACK; int8_t spent=0;
 // Enemy AI: target chosen while choosing where to move; smart = best target instead of first.
 int8_t aiTarget=-1; bool aiSmart=true;
 LevelUp levelUp; uint8_t resume=0; // what follows the LEVELUP screen: 1 end of duel, 2 end of action
 // Campaign: current chapter, its objective, the progress at its start (kept for a retry and
 // for saving), and the saved game found on the card (title screen).
 Campaign camp; Campaign saved; bool hasSave=false,saveRequest=false;
 uint8_t chapter=1,goal=ROUT,surviveTurns=0; int8_t goalX=-1,goalY=-1; uint8_t titleMenu=0; uint32_t gr=1;

 void place(int i,int x,int y,int hp,int atk,int hit,int crit,int mov,int kind,int dir,int level,int potions){
  u[i]={(int8_t)x,(int8_t)y,(int8_t)hp,(int8_t)hp,(int8_t)atk,(int8_t)hit,(int8_t)crit,(int8_t)mov,(int8_t)kind,(int8_t)dir,false,-1,false,(uint8_t)level,0,(uint8_t)potions};
 }
 void start(){
  kaelMoved=false;menu=0;
  for(int p=0;p<N;p++)terrain[p]=firstMap[p];
  place(0,1,2,23,6,85,5,4,0,0,1,2);
  place(1,1,4,28,7,80,0,4,1,0,2,1);
  place(2,2,5,18,7,85,5,4,3,0,1,1);
  place(3,0,3,17,4,100,0,4,4,0,1,1);
  place(4,2,1,25,7,80,0,6,6,0,2,1);
  place(5,2,3,17,5,80,0,4,7,0,1,1);
  place(6,8,2,26,8,70,0,3,2,1,2,0);
  place(7,10,1,21,7,80,0,4,1,1,2,0);
  place(8,9,5,17,7,85,0,4,3,1,2,0);
  place(9,11,7,20,5,90,0,4,0,1,3,0);
  place(10,6,8,22,7,80,0,6,6,1,3,0);
  place(11,13,6,32,9,75,5,2,5,1,5,0);
  for(int i=12;i<U;i++){u[i]=u[11];u[i].hp=0;}
  for(int i=0;i<12;i++)stats[i]=initialStats[i];
  for(int i=12;i<U;i++)stats[i]=initialStats[11];
  chapter=1;goal=ROUT;goalX=goalY=-1;surviveTurns=0;aiSmart=false;
  mode=SELECT; cx=1;cy=2;sel=-1;round=1;enemyNext=ALLIES;tick=0;sound=0;camX=camY=0;focus=-1;target=-1;walker=-1;
  levelUp=LevelUp();resume=0;aiTarget=-1;spent=0;act=ATTACK;cantoMove=false;menuCount=0;
 }
 // ---------------------------------------------------------------- campaign
 uint32_t grand(){gr^=gr<<13;gr^=gr>>17;gr^=gr<<5;return gr;}
 int pick(int n){return (int)(grand()%(uint32_t)n);}
 void snapshotAllies(){for(int i=0;i<ALLIES;i++){camp.allies[i]=u[i];camp.stats[i]=stats[i];}}
 void newGame(){
  start();camp.magic=SAVE_MAGIC;camp.version=SAVE_VERSION;camp.chapter=1;camp.unused=0;
  camp.seed=rng^(tick*2654435761u);if(!camp.seed)camp.seed=1;snapshotAllies();beginChapter();
 }
 // Chapter objective: chapter 1 rout; then every 3rd chapter seize, every 4th survive.
 uint8_t planGoal=255,planType=255;uint16_t planSeed=0; // campaign plan set by the story (255: free)
 static uint8_t goalOf(int c){return c<=1?ROUT:c%3==0?SEIZE:c%4==0?SURVIVE:ROUT;}
 void beginChapter(){
  start();chapter=camp.chapter;
  for(int i=0;i<ALLIES;i++){Unit a=camp.allies[i];a.hp=a.maxhp;a.used=false;a.carry=-1;a.carried=false;a.dir=0;u[i]=a;stats[i]=camp.stats[i];}
  if(chapter>1){gr=planGoal!=255?planSeed*2654435761u+chapter*40503u:camp.seed*2654435761u+chapter*40503u;if(!gr)gr=1;generate();}
  else{for(int i=0;i<ALLIES;i++){static const int8_t x0[ALLIES]={1,1,2,0,2,2},y0[ALLIES]={2,4,5,3,1,3};u[i].x=x0[i];u[i].y=y0[i];}}
  aiSmart=chapter>=2;round=1;sel=-1;cx=u[0].x;cy=u[0].y;camera();mode=CHAPTER;saveRequest=true;
 }
 void nextChapter(){
  for(int i=0;i<ALLIES;i++){if(u[i].potions<MAX_POTIONS)u[i].potions++;if(!alive(i))u[i].hp=u[i].maxhp;}
  snapshotAllies();if(camp.chapter<MAX_CHAPTER)camp.chapter++;beginChapter();
 }
 // Generated enemy of class t at level lv: chapter-1 stats grown by the expected rates.
 void spawn(int i,int t,int x,int y,int lv){
  const EnemyType&e=enemyTypes[t];Stats st=initialStats[e.tpl];int hp=e.hp;
  uint8_t* f[7]={&st.str,&st.mag,&st.skill,&st.speed,&st.luck,&st.def,&st.res};
  for(int l=1;l<lv;l++){if(pick(100)<enemyGrowth[0])hp++;for(int k=0;k<7;k++)if(pick(100)<enemyGrowth[k+1]&&*f[k]<30)(*f[k])++;}
  place(i,x,y,minI(hp,99),e.atk,e.hit,e.crit,e.mov,e.kind,1,lv,0);stats[i]=st;
 }
 bool passable(int x,int y,int kind)const{return x>=0&&x<W&&y>=0&&y<H&&terrainCost(terrain[x+W*y],kind)!=255;}
 static bool absOk(int x,int y){return x>=0&&x<W&&y>=0&&y<H;}
 bool inside(int x,int y)const{return x>=0&&x<W&&y>=0&&y<H;}
 int landAt(int x,int y)const{return inside(x,y)?terrain[x+W*y]:-1;}
 void setLand(int x,int y,uint8_t t){if(inside(x,y))terrain[x+W*y]=t;}
 // Cells reachable on foot from Lyra's cell, ignoring units (ruins and rivers are the obstacles).
 void footReach(bool*seen)const{
  for(int p=0;p<N;p++)seen[p]=false;
  uint16_t queue[N];int head=0,tail=0;int s0=u[0].x+W*u[0].y;seen[s0]=true;queue[tail++]=(uint16_t)s0;
  const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
  while(head<tail){
   int p=queue[head++];
   for(int k=0;k<4;k++){int x=p%W+dx[k],y=p/W+dy[k];if(!inside(x,y))continue;int q=x+W*y;if(!seen[q]&&terrainCost(terrain[q],0)!=255){seen[q]=true;queue[tail++]=(uint16_t)q;}}
  }
 }
 // Free of roads, ruins and forts in the rectangle, with a margin of m cells.
 bool clearArea(int x0,int y0,int w,int h,int m)const{
  for(int y=y0-m;y<y0+h+m;y++)for(int x=x0-m;x<x0+w+m;x++){int t=landAt(x,y);if(t==ROAD||t==RUIN||(t>=FORT&&t!=MOUNTAIN))return false;}
  return true;
 }
 // Road from (x,y) straight up or down to row ty, ending at a fort.
 void branch(int x,int y,int ty){int d=ty>y?1:-1;for(int yy=y+d;yy!=ty;yy+=d)setLand(x,yy,ROAD);setLand(x,ty,FORT);}
 // Foot movement cost from Lyra's cell to every cell (255: unreachable or beyond 254), units
 // ignored. Plain Dijkstra over N cells: run a few times per chapter only.
 void footCost(uint8_t*d)const{
  uint8_t done[(N+7)/8]={};for(int p=0;p<N;p++)d[p]=255;d[u[0].x+W*u[0].y]=0;
  for(;;){int b=-1;for(int p=0;p<N;p++)if(!(done[p/8]&(1u<<(p%8)))&&d[p]<255&&(b<0||d[p]<d[b]))b=p;if(b<0)return;done[b/8]|=1u<<(b%8);
   const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
   for(int k=0;k<4;k++){int x=b%W+dx[k],y=b/W+dy[k];if(!inside(x,y))continue;int q=x+W*y,c=terrainCost(terrain[q],0);if(c==255)continue;int v=d[b]+c;if(v<d[q]&&v<255)d[q]=(uint8_t)v;}}
 }
 // Map types: the terrain is laid out where the two armies meet (columns 4-9, around the road).
 enum MapType:uint8_t { PASS, VILLAGE, WOODS, PLAIN, FORTRESS };
 bool grassAt(int x,int y)const{return landAt(x,y)==GRASS;}
 bool nearRoad(int x,int y)const{for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){int t=landAt(x+dx,y+dy);if(t==ROAD||t==BRIDGE)return true;}return false;}
 void hill(int x,int y){if(grassAt(x,y)&&!nearRoad(x,y)&&x>=3)setLand(x,y,MOUNTAIN);}
 // A small rise of 2 to 4 hills around (x,y).
 void knoll(int x,int y){hill(x,y);for(int n=1+pick(3);n>0;n--){static const int8_t ox[4]={1,-1,0,0},oy[4]={0,0,1,-1};int k=pick(4);hill(x+ox[k],y+oy[k]);}}
 // Fort next to the main road in columns x0..x1 (an outpost, a tower, a crossroads keep), at
 // least 3 cells from any other fort.
 bool fortNear(int x,int y,int r)const{for(int dy=-r;dy<=r;dy++)for(int dx=-r;dx<=r;dx++)if(absI(dx)+absI(dy)<=r&&landAt(x+dx,y+dy)==FORT)return true;return false;}
 bool roadFort(const int*ry,int x0,int x1){for(int t=0;t<16;t++){int x=x0+pick(x1-x0+1),y=ry[x]+(pick(2)?1:-1);if(grassAt(x,y)&&!fortNear(x,y,2)){setLand(x,y,FORT);return true;}}return false;}
 // A river from north to south crossing the road at column x (one bridge there), meandering
 // away from the road within 3 columns of x; one or two fords elsewhere. Any road it meets
 // becomes a bridge.
 void river(const int*ry,int x){
  int lo=x-3,hi=x+3;
  for(int dir=-1;dir<=1;dir+=2){int cx=x;for(int yy=ry[x]+dir;yy>=0&&yy<H;yy+=dir){
    if(absI(yy-ry[x])>=2&&pick(4)==0){int nx=clampI(cx+(pick(2)?1:-1),lo,hi);if(nx!=cx){setLand(cx,yy,landAt(cx,yy)==ROAD?BRIDGE:WATER);cx=nx;}} // a bend: one cell across, at a right angle
    setLand(cx,yy,landAt(cx,yy)==ROAD?BRIDGE:WATER);}}
  setLand(x,ry[x],BRIDGE);
  bool ford=false;
  for(int k=1+pick(2),tries=0;k>0&&tries<30;tries++){int yy=pick(H);if(absI(yy-ry[x])<2)continue;
   for(int xx=lo;xx<=hi;xx++)if(landAt(xx,yy)==WATER&&landAt(xx,yy-1)!=FORD&&landAt(xx,yy+1)!=FORD&&landAt(xx-1,yy)!=WATER&&landAt(xx+1,yy)!=WATER){setLand(xx,yy,FORD);ford=true;k--;break;}}
  // Random attempts can all miss. A bend needs both of its tiles to be fordable.
  if(!ford)for(int y=0;y<H;y++)if(absI(y-ry[x])>=2){
   for(int xx=lo;xx<=hi;xx++)if(landAt(xx,y)==WATER){setLand(xx,y,FORD);ford=true;}
   if(ford)return;
  }
 }
 // Woods: noise smoothed twice; density in % (a cell is wooded when most of its neighbourhood is).
 void woods(int density){bool wood[N];for(int p=0;p<N;p++)wood[p]=pick(100)<density;
  for(int pass=0;pass<2;pass++){bool next[N];for(int p=0;p<N;p++){int n=0;for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){int x=p%W+dx,yy=p/W+dy;n+=inside(x,yy)?wood[x+W*yy]:0;}next[p]=n>=5;}for(int p=0;p<N;p++)wood[p]=next[p];}
  for(int p=0;p<N;p++)if(wood[p]&&terrain[p]==GRASS)terrain[p]=FOREST;}
 // Cover along the road: single trees beside the way.
 void hedges(const int*ry,int chance){for(int x=5;x<=22;x++)for(int s=-1;s<=1;s+=2){int y=ry[x]+s;if(grassAt(x,y)&&pick(100)<chance)setLand(x,y,FOREST);}}
 // Row on the far side of the road from y0 (a rise or a house away from the way).
 static int aside(int ry,int d){return ry>=H/2?ry-d:ry+d;}
 // Enemies of a chapter: 6 + chapter, at most ENEMIES.
 int enemyCount()const{return planGoal!=255?minI(13,5+chapter-(goal==SEIZE)):minI(ENEMIES,6+chapter);} // the story is a little gentler
 // Score of a generated map: forts and hills within about three turns of the allies, cover
 // near the road, not too much open grass. Higher is better.
 int mapScore()const{uint8_t d[N];footCost(d);int s=0,hills=0,cover=0,grass=0;bool fort=false;
  for(int p=0;p<N;p++){int t=terrain[p],x=p%W;if(t==FORT&&!(x==goalX&&p/W==goalY)&&d[p]>=4&&d[p]<=16)fort=true;if(t==MOUNTAIN&&d[p]<=16)hills++;if(t==FOREST&&x>=5&&x<=22&&nearRoad(x,p/W))cover++;if(t==GRASS)grass++;}
  // Reward a defended approach, with bounded bonuses independent of army size.
  int supported=0,isolated=0;bool contested=false;
  for(int i=ALLIES;i<U;i++)if(alive(i)){
   int nearest=99;
   for(int j=ALLIES;j<U;j++)if(i!=j&&alive(j)&&u[j].kind!=3)
    nearest=minI(nearest,md(u[i].x,u[i].y,u[j].x,u[j].y));
   if(u[i].kind==3&&nearest<=2)supported++;
   if(nearest>5&&u[i].kind!=5)isolated++;
   for(int p=0;p<N&&!contested;p++)if(terrain[p]==FORT&&!(p%W==goalX&&p/W==goalY)&&d[p]>=4&&d[p]<=16&&
     md(u[i].x,u[i].y,p%W,p/W)<=3)contested=true;
  }
  s+=minI(2,supported)*3-minI(3,isolated)+(contested?6:0);
  s+=fort?20:0;s+=3*minI(hills,5);s+=minI(cover,6);s-=maxI(0,grass-N*55/100)/4;return s;}
 // One complete map of the given type (deterministic for a given state of the generator).
 // The land is read from west to east: the allies' edge (x 0-2), the approach (5-12), the
 // middle with the main fort (11-19), the enemy side (18-27), the chief's keep (26-29).
 // noRuins: last resort, without walls (ruins and rivers are the only obstacles).
 void build(int type,bool noRuins){
  goalX=goalY=-1;
  for(int p=0;p<N;p++)terrain[p]=GRASS;
  // main road, west to east; it may shift by one row between columns (both cells are road)
  int ry[W];int y=3+pick(H-6);
  for(int x=0;x<W;x++){ry[x]=y;setLand(x,y,ROAD);if(x>=2&&x<W-2&&pick(10)<3){int ny=clampI(y+(pick(2)?1:-1),2,H-3);if(ny!=y){setLand(x,ny,ROAD);y=ny;}}}
  // chief's fort near the east edge on a side road (seize and rout chapters)
  int bx=-1,by=-1;
  if(goal!=SURVIVE){bx=W-2-pick(2);int up=ry[bx]>=H/2;by=up?1+pick(2):H-2-pick(2);if(absI(by-ry[bx])<2)by=up?0:H-1;branch(bx,ry[bx],by);
   if(type==FORTRESS&&!noRuins){ // walled keep: the side road is the gate, a second breach on the west wall
    int x0=bx-2,x1=minI(W-1,bx+2),y0=maxI(0,by-2),y1=minI(H-1,by+2);
    for(int x=x0;x<=x1;x++)for(int yy=y0;yy<=y1;yy++)if((x==x0||x==x1||yy==y0||yy==y1)&&grassAt(x,yy)&&!(x==bx&&yy==by))setLand(x,yy,RUIN);
    if(landAt(x0,by)==RUIN)setLand(x0,by,GRASS);
    for(int k=0;k<3;k++){int hx=x0-1-pick(3),hy=y0+pick(y1-y0+1);hill(hx,hy);} // archers' hills before the walls
   }}
  // sometimes a river between the two armies (not around a fortress)
  if(type!=FORTRESS&&pick(100)<55){int x=9+pick(11);for(int t=0;t<6&&ry[x+1]!=ry[x];t++)x=9+pick(11);if(ry[x+1]==ry[x])river(ry,x);}
  // the main fort in the middle, beside the road; often a second one (approach or enemy side)
  roadFort(ry,11,17);
  if(pick(2)){bool west=pick(2);roadFort(ry,west?5:18,west?9:24);}
  // a rise on the approach and one on the enemy side (for their bows)
  {int kx=6+pick(5),ky=aside(ry[8],2+pick(2));knoll(kx,ky);} // draws in a fixed order: same map with every compiler
  {int kx=19+pick(6),ky=aside(ry[21],2+pick(2));knoll(kx,ky);}
  switch(type){
   case PASS: // two ridges on each side of the road through the middle
    for(int s=-1;s<=1;s+=2){int gap=10+pick(10);for(int x=9;x<=20;x++)if(absI(x-gap)>(s>0)){int yy=ry[x]+s*(2+(pick(3)==0));hill(x,yy);if(pick(3)==0)hill(x,yy+s);}}
    woods(40);break;
   case VILLAGE: // houses (2x2 or 3x2 walls) along the road, a rise behind them
    if(!noRuins)for(int k=4+pick(3),tries=0;k>0&&tries<60;tries++){int w=2+pick(2),x0=6+pick(17),s=pick(2)?1:-1,y0=s>0?ry[x0]+2:ry[x0]-3;if(!clearArea(x0,y0,w,2,1))continue;for(int x=x0;x<x0+w;x++)for(int yy=y0;yy<y0+2;yy++)setLand(x,yy,RUIN);k--;}
    knoll(13+pick(5),aside(ry[15],3));woods(40);hedges(ry,15);break;
   case WOODS: // a forest crossed by the road, a wooded hill in the middle
    knoll(12+pick(6),aside(ry[14],3));woods(52);break;
   case FORTRESS:
    knoll(12+pick(6),aside(ry[14],3));woods(42);hedges(ry,20);break;
   default: // PLAIN: copses, a rise near the road, an old enclosure
    {int kx=12+pick(6),ky=ry[14]+(pick(2)?2:-2);knoll(kx,ky);}
    if(!noRuins)for(int tries=0;tries<30;tries++){int w=3+pick(2),h=3,x0=6+pick(17),y0=pick(H-h+1);if(!clearArea(x0,y0,w,h,1))continue;
     for(int x=x0;x<x0+w;x++){setLand(x,y0,RUIN);setLand(x,y0+h-1,RUIN);}for(int yy=y0;yy<y0+h;yy++){setLand(x0,yy,RUIN);setLand(x0+w-1,yy,RUIN);}
     {int gx=pick(2)?x0:x0+w-1,gy=pick(2)?y0:y0+h-1;setLand(gx,y0+1,GRASS);setLand(x0+1,gy,GRASS);}break;}
    woods(44);hedges(ry,25);break;}
  // allies: a block on the west edge, around the road
  int cy=clampI(ry[0],2,H-3);static const int8_t ax[ALLIES]={1,1,0,0,2,2},ay[ALLIES]={0,1,1,-1,-1,1};
  for(int i=0;i<ALLIES;i++){int x=ax[i],yy=clampI(cy+ay[i],0,H-1);int t0=terrain[x+W*yy];if(t0!=GRASS&&t0!=ROAD)setLand(x,yy,GRASS);u[i].x=(int8_t)x;u[i].y=(int8_t)yy;}
  // enemies: the chief on his fort; then three groups from west to east (vanguard on the
  // approach, the main body around the middle fort, the rearguard), each unit choosing the
  // best of a few cells for its weapon (bows on hills, lances and swords in forts). In
  // survival chapters everybody starts within reach of the allies' side.
  int count=enemyCount(),bossLevel=minI(MAX_LEVEL,chapter+3),first=ALLIES;
  bool holdFort=chapter>=4&&pick(3)==0; // sometimes the enemy holds the main fort; otherwise it is free
  if(bx>=0){spawn(ALLIES,5,bx,by,bossLevel);first++;if(goal==SEIZE){goalX=(int8_t)bx;goalY=(int8_t)by;}}
  for(int i=first;i<U;i++)u[i].hp=0;
  static const uint8_t pool[10]={0,0,1,1,2,3,0,1,2,4};
  static const int8_t zoneX[3]={8,13,20},zoneW[3]={7,9,10};
  int pc=chapter>=3?10:9,n=ALLIES+count-first;
  for(int i=first;i<ALLIES+count;i++){int t=pool[pick(pc)],kind=enemyTypes[t].kind,zone=(i-first)*3/maxI(1,n);if(goal==SURVIVE)zone=minI(zone,1);
   int best=-1,bestScore=-1000;
   for(int tries=0;tries<40;tries++){int x=zoneX[zone]+pick(zoneW[zone]),yy=pick(H);if(x>=W||!passable(x,yy,kind)||at(x,yy)>=0||(x==goalX&&yy==goalY))continue;
    int land=terrain[x+W*yy],s=pick(4);
    if(kind==3||magic(kind))s+=land==MOUNTAIN?8:land==FOREST?3:land==FORT?-20:0;
    else if(kind==0||kind==1)s+=land==FORT?(holdFort?8:-20):land==FOREST?2:0;
    else s+=land==FOREST?2:land==FORT?-20:0;
    if(goal==SEIZE&&zone==2&&kind==1&&md(x,yy,bx,by)<=2)s+=12;
    if(zone==0&&absI(yy-ry[x])<=2)s+=2; // the vanguard watches the road
    if(s>bestScore){bestScore=s;best=x+W*yy;}}
   if(best>=0)spawn(i,t,best%W,best/W,minI(MAX_LEVEL,chapter+pick(2)));}
 }
 bool playable()const{bool seen[N];footReach(seen);
  for(int i=0;i<U;i++)if(alive(i)&&!seen[u[i].x+W*u[i].y])return false;
  int n=0;for(int i=ALLIES;i<U;i++)n+=alive(i);if(n!=enemyCount())return false;
  return goalX<0||seen[goalX+W*goalY];}
 // Procedural map: several candidate maps of the chapter's type are built, the playable one
 // with the best score is kept (rebuilt from the generator state that produced it, so the
 // same seed always gives the same map). Last resort: a map without ruins.
 void generate(){
  goal=planGoal!=255?planGoal:goalOf(chapter);surviveTurns=goal==SURVIVE?(uint8_t)(8+chapter/4):0;
  int type=planType!=255?planType:goal==SEIZE?FORTRESS:(int)((chapter+(camp.seed>>4))%4); // the types take turns
  uint32_t bestState=0;int bestScore=-1000,found=0;
  for(int attempt=0;attempt<24&&found<6;attempt++){uint32_t s0=gr;build(type,false);
   if(playable()){found++;int sc=mapScore();if(sc>bestScore){bestScore=sc;bestState=s0;}}}
  if(found){gr=bestState;build(type,false);}else build(type,true);
 }
 // A save read from the card is used only if it is coherent.
 bool validSave(const Campaign&c)const{
  if(c.magic!=SAVE_MAGIC||c.version!=SAVE_VERSION||c.chapter<1||c.chapter>MAX_CHAPTER||!c.seed)return false;
  static const int8_t kinds[ALLIES]={0,1,3,4,6,7};
  for(int i=0;i<ALLIES;i++){const Unit&a=c.allies[i];if(a.kind!=kinds[i]||a.maxhp<1||a.maxhp>99||a.level<1||a.level>MAX_LEVEL||a.exp>=100||a.potions>MAX_POTIONS||a.mov<1||a.mov>8)return false;
   const Stats&st=c.stats[i];const uint8_t* v=&st.str;for(int k=0;k<8;k++)if(v[k]>40)return false;}
  return true;
 }
 void setSaved(const Campaign&c){if(validSave(c)){saved=c;hasSave=true;}}
 int titleItems()const{return hasSave&&saved.chapter>1?2:1;}

 // ---------------------------------------------------------------- queries
 int land(int x,int y)const{return terrain[x+W*y];}
 bool alive(int i)const{return i>=0&&i<U&&u[i].hp>0;}
 bool onMap(int i)const{return alive(i)&&!u[i].carried;}
 int at(int x,int y,int ignore=-1)const{for(int i=0;i<U;i++)if(i!=ignore&&onMap(i)&&u[i].x==x&&u[i].y==y)return i;return -1;}
 bool adjacent(int a,int b)const{return onMap(a)&&onMap(b)&&md(u[a].x,u[a].y,u[b].x,u[b].y)==1;}
 bool ally(int i)const{return i<ALLIES;}
 bool canAttack(int a,int b)const{if(!onMap(a)||!onMap(b)||ally(a)==ally(b)||u[a].kind==4)return false;int d=md(u[a].x,u[a].y,u[b].x,u[b].y);return inRange(u[a].kind,d);}
 bool canHeal(int a,int b)const{return u[a].kind==4&&a!=b&&ally(a)==ally(b)&&adjacent(a,b)&&u[b].hp<u[b].maxhp;}
 // Rescue: only a mounted ally carries an adjacent ally on foot whose constitution does not
 // exceed its aid (20 - its own constitution).
 int aid(int i)const{return mounted(u[i].kind)?20-stats[i].con:0;}
 bool canRescue(int a,int b)const{return ally(a)&&ally(b)&&a!=b&&mounted(u[a].kind)&&!mounted(u[b].kind)&&adjacent(a,b)&&u[a].carry<0&&u[b].carry<0&&stats[b].con<=aid(a);}
 bool canDropAt(int a,int x,int y)const{int c=u[a].carry;return c>=0&&x>=0&&x<W&&y>=0&&y<H&&md(x,y,u[a].x,u[a].y)==1&&at(x,y)<0&&terrainCost(land(x,y),u[c].kind)!=255;}
 bool legalTarget(int a,int b)const{if(!onMap(a)||!onMap(b))return false;switch(act){case HEAL:return canHeal(a,b);case RESCUE:return canRescue(a,b);case ATTACK:return canAttack(a,b);default:return false;}}
 int firstTarget(int i)const{for(int j=0;j<U;j++)if(legalTarget(i,j))return j;return -1;}
 int firstEnemyTarget(int i)const{for(int j=0;j<U;j++)if(canAttack(i,j))return j;return -1;}
 bool allUsed()const{for(int j=0;j<ALLIES;j++)if(onMap(j)&&!u[j].used)return false;return true;}
 bool allDead()const{for(int j=ALLIES;j<U;j++)if(alive(j))return false;return true;}
 void camera(){int x=cx,y=cy;if(mode==WALK&&walker>=0){x=u[walker].x;y=u[walker].y;if(pathPos>=0){x=path[pathPos]%W;y=path[pathPos]/W;}}else if(mode==ENEMY&&focus>=0){x=u[focus].x;y=u[focus].y;}camX=clampI(x-VW/2,0,W-VW);camY=clampI(y-VH/2,0,H-VH);}

 // Movement range of unit i (shortest paths, costs >= 1, budget <= 6; default: its movement).
 // Dial's algorithm: cells are settled by increasing distance d = 0..budget, scanning in index
 // order inside each level. Every move costs at least 1, so a level never gains cells while it
 // is scanned: this settles cells in exactly the order of an O(N^2) Dijkstra (smallest
 // distance, then smallest index), hence the same distances and paths (checked in tests), with
 // about 7*N cell visits instead of N*N. Occupied cells are marked once instead of calling at().
 void reach(int i,int budget=-1){
  if(budget<0)budget=u[i].mov;
  uint8_t occupied[(N+7)/8]={};
  for(int j=0;j<U;j++)if(j!=i&&onMap(j)){int p=u[j].x+u[j].y*W;occupied[p/8]|=1u<<(p%8);}
  for(int p=0;p<N;p++){dist[p]=255;prev[p]=0;}
  dist[u[i].x+u[i].y*W]=0;
  const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
  for(int level=0;level<=budget;level++)
   for(int p=0;p<N;p++){
    if(dist[p]!=level)continue;
    for(int k=0;k<4;k++){int x=p%W+dx[k],y=p/W+dy[k];if(x<0||x>=W||y<0||y>=H)continue;int q=y*W+x;
     int cost=terrainCost(terrain[q],u[i].kind);if(cost==255||(occupied[q/8]&(1u<<(q%8))))continue;
     int d=level+cost;if(d<=budget&&d<dist[q]){dist[q]=d;prev[q]=(int8_t)(p-q);}
    }
   }
 }
 // ---------------------------------------------------------------- combat numbers
 uint32_t nextRand(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
 int defense(int i)const{return terrainDefense(terrain[u[i].x+W*u[i].y]);}
 int triangle(int a,int b)const{int x=weapon(u[a].kind),y=weapon(u[b].kind);if(x>=3||y>=3||x==y)return 0;return ((x==0&&y==2)||(x==2&&y==1)||(x==1&&y==0))?1:-1;}
 int weight(int i)const{switch(weapon(u[i].kind)){case 0:return 5;case 1:return 8;case 2:return 10;case 3:return 5;case 7:return 4;default:return 4;}}
 // A unit carrying another one fights with half its skill and speed.
 int skill(int i)const{return u[i].carry>=0?stats[i].skill/2:stats[i].skill;}
 int speed(int i)const{return u[i].carry>=0?stats[i].speed/2:stats[i].speed;}
 int attackSpeed(int i)const{return maxI(0,speed(i)-maxI(0,weight(i)-stats[i].con));}
 // Personal abilities use party slots, never the enemy sharing that class.
 bool alone(int i)const{
  for(int j=0;j<ALLIES;j++)if(adjacent(i,j))return false;
  return true;
 }
 int avoid(int i)const{return (i==0&&alone(i)?5:0)+2*attackSpeed(i)+stats[i].luck+terrainAvoid(terrain[u[i].x+W*u[i].y]);}
 // A second enemy in contact pins the defender. Break the line to cancel it.
 int accuracyBonus(int a,int b)const{
  if(ally(a))return a==2&&land(u[a].x,u[a].y)==FOREST?15:0;
  if(chapter>=2)for(int j=ALLIES;j<U;j++)
   if(j!=a&&u[j].kind!=3&&adjacent(j,b))return 12;
  return 0;
 }
 int hitRate(int a,int b)const{return clampI(accuracyBonus(a,b)+u[a].hit+2*skill(a)+stats[a].luck/2-avoid(b)+10*triangle(a,b),0,100);}
 int critRate(int a,int b)const{return clampI(u[a].crit+skill(a)/2-stats[b].luck,0,100);}
 // Terrain defence protects against magic too (as in Fire Emblem).
 int damage(int a,int b)const{
  int guard=defense(b)+(b==1&&!kaelMoved?1:0);
  if(magic(u[a].kind)){
   int siege=a==5&&land(u[b].x,u[b].y)==FORT?2:0;
   return maxI(0,stats[a].mag+u[a].atk+siege-stats[b].res-guard);
  }
  int charge=a==4&&sel==4&&pathLen>=3?2:0;
  return maxI(0,stats[a].str+u[a].atk+charge-stats[b].def-guard+triangle(a,b));
 }
 int healPower(int a,int b)const{return stats[a].mag+u[a].atk+(a==3&&2*u[b].hp<u[b].maxhp?3:0);}
 bool doubles(int a,int b)const{return canAttack(a,b)&&attackSpeed(a)>=attackSpeed(b)+4;}
 Strike roll(int a,int b){bool h=(int)(nextRand()%100)<hitRate(a,b);bool c=h&&(int)(nextRand()%100)<critRate(a,b);return {(int8_t)a,(int8_t)b,(int8_t)(h?minI(127,damage(a,b)*(c?3:1)):0),h,c};}

 // ---------------------------------------------------------------- experience
 // Gains: 1 for a fight without damage, 10 with damage, +20 for a defeat, adjusted by the level
 // gap (3 per level); healing 20. 100 points make a level; stats grow with the growth rates.
 bool gainExp(int i,int amount){
  if(!ally(i)||!alive(i)||u[i].level>=MAX_LEVEL)return false;
  amount=clampI(amount,1,100);int e=u[i].exp+amount;
  if(e<100){u[i].exp=(uint8_t)e;return false;}
  u[i].exp=(uint8_t)(e-100);u[i].level++;if(u[i].level>=MAX_LEVEL)u[i].exp=0;
  levelUp=LevelUp();levelUp.unit=(int8_t)i;levelUp.level=u[i].level;
  uint8_t* st[7]={&stats[i].str,&stats[i].mag,&stats[i].skill,&stats[i].speed,&stats[i].luck,&stats[i].def,&stats[i].res};
  bool any=false;
  for(int k=0;k<8;k++){if((int)(nextRand()%100)<growth[i][k]){levelUp.gains[k]=1;any=true;}}
  if(!any)levelUp.gains[1+(int)(nextRand()%7)]=1; // never an empty level
  if(levelUp.gains[0]&&u[i].maxhp<99){u[i].maxhp++;u[i].hp++;}
  for(int k=1;k<8;k++)if(levelUp.gains[k]&&*st[k-1]<30)(*st[k-1])++;
  sound=2;return true;
 }
 bool duelExp(){
  const Strike&s=strikes[0];int a=ally(s.attacker)?s.attacker:s.defender,e=ally(s.attacker)?s.defender:s.attacker;
  if(!alive(a))return false;
  bool hurt=false;for(int k=0;k<strikeCount;k++)if(strikes[k].attacker==a&&strikes[k].damage>0)hurt=true;
  int gap=(int)u[e].level-(int)u[a].level;int amount=(hurt?10:1)+(alive(e)?0:20)+3*gap;
  return gainExp(a,amount);
 }
 // ---------------------------------------------------------------- turn flow
 void moveCursor(uint8_t k){int ox=cx,oy=cy;if(k&LEFT)cx--;else if(k&RIGHT)cx++;else if(k&UP)cy--;else if(k&DOWN)cy++;cx=clampI(cx,0,W-1);cy=clampI(cy,0,H-1);if(cx!=ox||cy!=oy)sound=1;}
 void face(int i,int x,int y){if(x>u[i].x)u[i].dir=0;else if(x<u[i].x)u[i].dir=1;else if(y<u[i].y)u[i].dir=2;else if(y>u[i].y)u[i].dir=3;}
 void walk(int i,int dest,bool ai){
  walker=i;walkAI=ai;int root=u[i].x+W*u[i].y,p=dest;pathLen=0;while(p!=root&&pathLen<16&&prev[p]!=0){path[pathLen++]=(uint16_t)p;p+=prev[p];}
  if(p!=root){pathLen=0;}pathPos=pathLen-1;walkFrame=0;mode=WALK;if(pathLen)face(i,path[pathPos]%W,path[pathPos]/W);
 }
 void endCheck(){if(!alive(0)){mode=LOSE;sound=3;}else if((goal!=SEIZE&&allDead())||(goal==SEIZE&&onMap(0)&&u[0].x==goalX&&u[0].y==goalY)){mode=WIN;sound=2;}}
 void healForts(bool allies){for(int i=0;i<U;i++)if(onMap(i)&&ally(i)==allies&&terrain[u[i].x+W*u[i].y]==FORT&&u[i].hp<u[i].maxhp){u[i].hp=minI(u[i].maxhp,u[i].hp+maxI(1,u[i].maxhp/5));sound=8;}}
 void endPlayer(){healForts(false);mode=ENEMY;enemyNext=ALLIES;phaseTick=0;focus=-1;sel=-1;}
 void undoMove(){if(sel==1)kaelMoved=false;if(sel<0)return;u[sel].x=ox;u[sel].y=oy;u[sel].dir=odir;cx=ox;cy=oy;walker=-1;target=-1;menu=0;spent=0;reach(sel);mode=MOVE;sound=3;}
 void endAction(){if(sel>=0)u[sel].used=true;sel=-1;mode=SELECT;endCheck();if(mode==SELECT&&allUsed())endPlayer();}
 // After an action other than Wait: a mounted unit may use its remaining movement (canto).
 void afterAction(){
  endCheck();if(mode==WIN||mode==LOSE)return;
  int left=sel>=0&&onMap(sel)?u[sel].mov-spent:0;
  if(left>0&&mounted(u[sel].kind)){reach(sel,left);bool any=false;for(int p=0;p<N;p++)if(dist[p]!=255&&dist[p]>0)any=true;
   if(any){cx=u[sel].x;cy=u[sel].y;spent=u[sel].mov;mode=CANTO;sound=2;return;}}
  endAction();
 }
 bool canDropSomewhere(int i)const{const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};for(int k=0;k<4;k++)if(canDropAt(i,u[i].x+dx[k],u[i].y+dy[k]))return true;return false;}
 void buildMenu(){
  menuCount=0;int i=sel;uint8_t keep=act;
  act=u[i].kind==4?HEAL:ATTACK;if(firstTarget(i)>=0)menuItems[menuCount++]=act;
  act=RESCUE;if(firstTarget(i)>=0)menuItems[menuCount++]=RESCUE;
  if(canDropSomewhere(i))menuItems[menuCount++]=DROP;
  if(u[i].potions>0&&u[i].hp<u[i].maxhp)menuItems[menuCount++]=ITEM;
  menuItems[menuCount++]=WAIT;menu=0;act=keep;
 }
 void finishWalk(){int i=walker;walker=-1;
  if(walkAI){int t=aiTarget>=0&&canAttack(i,aiTarget)?aiTarget:firstEnemyTarget(i);if(t>=0)beginDuel(i,t,true);else{mode=ENEMY;phaseTick=0;}return;}
  cx=u[i].x;cy=u[i].y;if(spent>=u[i].mov&&mode==WALK&&sel>=0&&cantoMove){cantoMove=false;endAction();return;} // end of a canto move
  buildMenu();mode=ACTION;
 }
 bool cantoMove=false;
 void beginDuel(int a,int b,bool ai){
  face(a,u[b].x,u[b].y);face(b,u[a].x,u[a].y);enemyDuel=ai;strikeCount=0;
  int ahp=u[a].hp,bhp=u[b].hp;
  strikes[strikeCount++]=roll(a,b);bhp-=strikes[0].damage;
  if(bhp>0&&canAttack(b,a)){strikes[strikeCount]=roll(b,a);ahp-=strikes[strikeCount++].damage;}
  if(ahp>0&&bhp>0){if(doubles(a,b))strikes[strikeCount++]=roll(a,b);else if(doubles(b,a))strikes[strikeCount++]=roll(b,a);}
  strikeIndex=0;duelFrame=0;impact=false;mode=DUEL;sound=2;
 }
 // A defeated unit that was carrying someone drops it on its own cell.
 void defeated(int i){int c=u[i].carry;if(c>=0){u[c].carried=false;u[c].x=u[i].x;u[c].y=u[i].y;u[i].carry=-1;}}
 void finishDuel(){if(enemyDuel){mode=ENEMY;phaseTick=0;endCheck();}else afterAction();}
 void rescue(int a,int b){if(b==1)kaelMoved=true;u[a].carry=(int8_t)b;u[b].carried=true;u[b].x=u[a].x;u[b].y=u[a].y;sound=2;afterAction();}
 void drop(int a,int x,int y){int c=u[a].carry;if(c==1)kaelMoved=true;u[c].carried=false;u[c].x=(int8_t)x;u[c].y=(int8_t)y;u[c].used=true;face(c,x+(x-u[a].x),y+(y-u[a].y));u[a].carry=-1;sound=5;afterAction();}
 void usePotion(int i){u[i].potions--;u[i].hp=minI(u[i].maxhp,u[i].hp+POTION_HEAL);sound=8;afterAction();}
 // ---------------------------------------------------------------- enemy AI
 // Value of attacking j from cell p: expected damage, chance to defeat, the leader as a
 // priority, minus the expected counter-attack. The unit is moved to p for the estimate.
 int attackValue(int i,int j,int p){
  int sx=u[i].x,sy=u[i].y;u[i].x=(int8_t)(p%W);u[i].y=(int8_t)(p/W);int v=-1;
  if(canAttack(i,j)){int dmg=damage(i,j)*(doubles(i,j)?2:1),hit=hitRate(i,j);v=1000+dmg*hit/10+(dmg>=u[j].hp?hit*3:0)+(j==0?60:0)+terrainAvoid(terrain[p])/2;
   // Concentrate pressure on injured targets and avoid exposing a unit to a double.
   if(chapter>=3){
    v+=minI(dmg,u[j].maxhp-u[j].hp)*hit/8;
    if(doubles(j,i))v-=damage(j,i)*hitRate(j,i)/10;
    if(!canAttack(j,i))v+=45;
   }
   // Veteran mercenaries finish wounded units. Riders prioritise exposed support.
   if(chapter>=5&&u[i].kind==0&&2*u[j].hp<u[j].maxhp)v+=80;
   if(chapter>=7&&u[i].kind==6&&(j==3||j==5)&&alone(j))v+=100;
   if(canAttack(j,i))v-=damage(j,i)*hitRate(j,i)/20;}
  u[i].x=(int8_t)sx;u[i].y=(int8_t)sy;return v;
 }
 void aiStep(){
  while(enemyNext<U&&!alive(enemyNext))enemyNext++;
  if(enemyNext>=U){round++;kaelMoved=false;if(goal==SURVIVE&&round>surviveTurns){mode=WIN;sound=2;return;}healForts(true);for(int i=0;i<ALLIES;i++)u[i].used=false;mode=SELECT;sel=-1;cx=u[0].x;cy=u[0].y;return;}
  int i=enemyNext++;focus=i;reach(i,u[i].kind==5&&goal==SEIZE?0:-1);aiTarget=-1; // the chief guards the fort to seize
  int best=u[i].x+W*u[i].y;
  if(aiSmart){int bestValue=-1;
   for(int p=0;p<N;p++)if(dist[p]!=255)for(int j=0;j<ALLIES;j++)if(onMap(j)){int v=attackValue(i,j,p);if(v>bestValue||(v==bestValue&&dist[p]<dist[best])){bestValue=v;best=p;aiTarget=(int8_t)j;}}
   if(aiTarget>=0){if(best==u[i].x+W*u[i].y){beginDuel(i,aiTarget,true);return;}walk(i,best,true);return;}
  }else{int t=firstEnemyTarget(i);if(t>=0){beginDuel(i,t,true);return;}}
  // A guard stays with the chief until the approach is threatened.
  if(goal==SEIZE&&u[i].kind==1&&alive(ALLIES)&&md(u[i].x,u[i].y,goalX,goalY)<=2){
   bool alert=false;
   for(int j=0;j<ALLIES;j++)if(onMap(j)&&md(u[j].x,u[j].y,goalX,goalY)<=7)alert=true;
   if(!alert){phaseTick=0;return;}
  }
  // No attack this turn: score reachable cells by proximity to allies.
  int bestScore=999;best=u[i].x+W*u[i].y;
  for(int p=0;p<N;p++)if(dist[p]!=255){int ideal=u[i].kind==3?2:1;int miss=99;for(int j=0;j<ALLIES;j++)if(onMap(j)){int d=md(p%W,p/W,u[j].x,u[j].y);miss=minI(miss,inRange(u[i].kind,d)?0:absI(d-ideal));}
   int score=miss*32+dist[p]-terrainDefense(terrain[p])-(terrain[p]==FORT&&u[i].hp<u[i].maxhp?2:0);
   if(aiSmart&&u[i].kind==3){
    for(int j=ALLIES;j<U;j++)if(alive(j)&&u[j].kind!=3&&md(p%W,p/W,u[j].x,u[j].y)==1){
     score-=6;break;
    }
   }
   if(score<bestScore){bestScore=score;best=p;}}
  walk(i,best,true);
 }
 // ---------------------------------------------------------------- input
 void chooseAction(){
  uint8_t a=menuItems[menu];
  if(a==WAIT){endAction();return;}
  if(a==ITEM){usePotion(sel);return;}
  act=a;sound=2;
  if(a==DROP){const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};for(int k=0;k<4;k++)if(canDropAt(sel,u[sel].x+dx[k],u[sel].y+dy[k])){cx=u[sel].x+dx[k];cy=u[sel].y+dy[k];break;}mode=TARGET;return;}
  int t=firstTarget(sel);if(t<0){endAction();return;}cx=u[t].x;cy=u[t].y;mode=TARGET;
 }
 void step(uint8_t k){tick++;sound=0;
  if(mode==TITLE){int n=titleItems();if(k&(UP|DOWN)){titleMenu=(uint8_t)((titleMenu+1)%n);sound=1;}if(titleMenu>=n)titleMenu=0;
   if(k&A){rng^=(uint32_t)tick*2351u;if(!rng)rng=1;if(n==2&&titleMenu==0){camp=saved;beginChapter();}else newGame();}return;}
  if(mode==CHAPTER){if(k&A){mode=SELECT;sound=2;}return;}
  if(mode==WIN){if(k&A)nextChapter();return;}
  if(mode==LOSE){if(k&A)beginChapter();else if(k&B){hasSave=true;saved=camp;mode=TITLE;titleMenu=0;}return;}
  if(mode==SELECT){moveCursor(k);if(k&B){mode=CONFIRM;return;}if(k&A){int i=at(cx,cy);if(i>=0){sel=i;menu=0;mode=INFO;sound=2;}else sound=3;}return;}
  if(mode==INFO){if((ally(sel)||chapter>=2)&&(k&(LEFT|RIGHT))){menu^=1;return;}if(k&B){sel=-1;mode=SELECT;}else if(k&A){if(ally(sel)&&!u[sel].used){ox=u[sel].x;oy=u[sel].y;odir=u[sel].dir;spent=0;cantoMove=false;reach(sel);mode=MOVE;sound=2;}else{sel=-1;mode=SELECT;}}return;}
  if(mode==CONFIRM){if(k&A)endPlayer();else if(k&B)mode=SELECT;return;}
  if(mode==MOVE){moveCursor(k);if(k&B){cx=u[sel].x;cy=u[sel].y;sel=-1;mode=SELECT;}else if(k&A){int p=cx+cy*W;if(dist[p]!=255){spent=(int8_t)dist[p];if(sel==1)kaelMoved=spent>0;walk(sel,p,false);}else sound=3;}return;}
  if(mode==CANTO){moveCursor(k);if(k&B){endAction();}else if(k&A){int p=cx+cy*W;if(p==u[sel].x+W*u[sel].y)endAction();else if(dist[p]!=255){cantoMove=true;walk(sel,p,false);}else sound=3;}return;}
  if(mode==WALK){if(!walkAI&&!cantoMove&&(k&B)){undoMove();return;}if(walkFrame==1||walkFrame==4)sound=5;if(pathPos<0){finishWalk();return;}if(++walkFrame>=6){int p=path[pathPos--];u[walker].x=p%W;u[walker].y=p/W;walkFrame=0;if(pathPos<0)finishWalk();else face(walker,path[pathPos]%W,path[pathPos]/W);}return;}
  if(mode==ACTION){if(k&B){undoMove();return;}if(k&UP){menu=(int8_t)((menu+menuCount-1)%menuCount);sound=1;}if(k&DOWN){menu=(int8_t)((menu+1)%menuCount);sound=1;}if(k&A)chooseAction();return;}
  if(mode==TARGET){moveCursor(k);if(k&B){cx=u[sel].x;cy=u[sel].y;mode=ACTION;return;}
   if(k&A){if(act==DROP){if(canDropAt(sel,cx,cy))drop(sel,cx,cy);else sound=3;return;}
    int t=at(cx,cy);if(!legalTarget(sel,t)){sound=3;return;}
    if(act==RESCUE){rescue(sel,t);return;}target=t;mode=FORECAST;sound=2;}return;}
  if(mode==FORECAST){if(k&B){mode=TARGET;}else if(k&A){if(act==HEAL){u[target].hp=minI(u[target].maxhp,u[target].hp+healPower(sel,target));sound=8;if(gainExp(sel,20)){resume=2;mode=LEVELUP;return;}afterAction();}else beginDuel(sel,target,false);}return;}
  if(mode==ENEMY){if(++phaseTick>=12)aiStep();return;}
  if(mode==LEVELUP){if(k&(A|B)){levelUp.unit=-1;uint8_t r=resume;resume=0;if(r==1)finishDuel();else afterAction();}return;}
  if(mode==DUEL){duelFrame++;Strike &s=strikes[strikeIndex];if(duelFrame==17)sound=magic(u[s.attacker].kind)?8:u[s.attacker].kind==3?7:6;
   if(duelFrame==21){u[s.defender].hp=maxI(0,u[s.defender].hp-s.damage);if(!u[s.defender].hp)defeated(s.defender);impact=true;sound=s.hit?(s.crit?9:4):10;}
   if(duelFrame>=47){strikeIndex++;duelFrame=0;impact=false;if(strikeIndex>=strikeCount){strikeIndex=strikeCount-1;duelFrame=47;
     if(duelExp()){resume=1;mode=LEVELUP;return;}finishDuel();}}return;}
 }
 void update(uint8_t k){step(k);camera();}
};
static_assert(N<0xffff && W<=127,"Cell index and parent step fit");
static_assert(sizeof(Game)<3072,"Game RAM budget");
}
