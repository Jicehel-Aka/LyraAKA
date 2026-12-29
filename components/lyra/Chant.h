// La dernière chanson : l'épreuve de rythme contre Varek. Quatre cordes de lyre, des étoiles à jouer quand elles touchent les anneaux.
// Le temps vient du synthétiseur (75 fois par seconde environ), pas des images : la musique, les notes et le jugement restent ensemble.
#pragma once
#include "Draw.h"
#include "Synth.h"
namespace L{
// Généré : demi-largeur de la lyre (lignes 12 à 123), silhouette de la cité
static const uint8_t ARM_[112]={43,42,41,40,40,39,38,37,37,36,35,35,34,34,33,33,32,32,31,31,31,31,31,31,30,30,30,30,30,30,30,30,30,30,30,30,30,30,30,31,31,31,31,31,31,31,32,32,32,32,32,33,33,33,33,34,34,34,34,35,35,35,35,36,36,36,37,37,37,38,38,38,39,39,39,40,40,40,40,40,40,40,40,40,40,40,40,40,40,40,40,39,39,38,37,37,36,35,34,33,32,30,29,28,26,24,22,20,18,15,11,8};
static const uint8_t HAUT_[46]={26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,26,51,58,63,112,112,112,112,112,112,112,112,112,112,112,112,112,112};   // première ligne de l'intérieur, à chaque distance du centre
static const uint8_t CITE[160]={9,12,10,11,10,12,9,12,10,12,10,10,10,12,9,12,9,9,9,10,9,11,10,9,9,8,11,16,17,18,15,16,18,18,5,5,19,19,5,5,13,11,13,11,13,11,7,8,10,11,12,12,13,12,12,11,10,8,19,19,5,5,18,18,5,5,15,15,5,5,17,15,17,15,17,15,17,15,10,10,10,19,23,19,10,10,20,22,20,19,22,22,19,22,21,20,22,22,5,5,22,22,26,24,26,24,26,24,26,24,26,11,9,11,9,11,19,17,19,17,19,17,19,17,19,17,19,15,17,14,16,15,14,14,15,21,22,23,22,22,24,24,23,21,24,21,22,20,18,20,18,20,18,7,16,20,16,7,25,25};
struct Chant{
  static constexpr int PAS=6,AVANCE=120,BIEN=11,PARFAIT=5,YB=100,HOR=84,NV=16;   // durée d'un pas, avance des étoiles, tolérances (en 75es de s), ligne de jeu, horizon
  enum:u8{AIDE,JEU,GAGNE,RATE};
  struct Vue{s16 y,fin;u8 m,r,on,pad;};                  // une étoile à l'écran : hauteur, bout de la traîne, cordes, rayon
  u16 ciel[2][SH];Vue vue[NV];u8 nv;
  u8 st[16];u16 tete,ligne;                             // cordes encore à jouer des 16 prochaines notes (128 : jouée un peu à côté) ; première note et son pas
  s16 jauge,serie,maxi,nparf,nbien,nrate;s16 tenue[4];  // 0..1000 ; fin des notes tenues
  u8 feu[4],faux_[4],tenu,perte,phase,mot,motT,accent,touche,manque;s16 T;
  static u8 cordes(u8 h){return (u8)((h&3?1:0)|(h&12?2:0)|(h&16?4:0)|(h&32?8:0));}   // gauche (ou bas), droite (ou haut), A, B : l'ordre des boutons sur la console
  static int masque(int i){return i<CHANTN?CHANT[i][1]&15:0;}
  static int hauteur(int pas){return PATC[ORD_CHANT[(pas>>3)*5]][pas&7]&127;}
  void debut(int essais){memset(this,0,sizeof *this);ligne=CHANT[0][0];for(int i=0;i<16;i++)st[i]=(u8)masque(i);jauge=500;perte=(u8)(essais>2?5:essais>1?9:essais?14:20);phase=AIDE;T=-1;}
  int reussite()const{int n=nparf+nbien+nrate;return n?(nparf*100+nbien*70)/n:0;}

  // ------------------------------------------------------------ jeu
  void gain(int d){jauge+=(s16)d;if(jauge>1000)jauge=1000;if(jauge<0)jauge=0;}
  void joue(int c,int t,Synth*s){                       // le joueur pince la corde c au temps t
    int best=-1,bd=BIEN+1,bt=0,pas=ligne,bp=0;bool pres=false;
    for(int j=0;j<16&&tete+j<CHANTN;j++){if(j)pas+=CHANT[tete+j][0];int q=pas*PAS;if(q>t+30)break;pres=true;int d=absi(q-t);if((st[j]>>c&1)&&d<bd){bd=d;best=j;bt=q;bp=pas;}}
    if(best<0){if(pres){faux_[c]=8;serie=0;gain(-perte/3);if(s)s->fx(FX_BACK);}return;}
    const int m=masque(tete+best);
    if((st[best]&15)==m&&s){if(!s->pre||!s->lead)s->pq=(u8)hauteur(bp);s->lead=1;}
    st[best]&=(u8)~(1u<<c);if(bd>PARFAIT)st[best]|=128;feu[c]=10;touche|=(u8)(1u<<c);
    int d=CHANT[tete+best][1]>>4;if(d)tenue[c]=(s16)(bt+d*2*PAS);
    if(!(st[best]&15)){serie++;if(serie>maxi)maxi=serie;if(st[best]&128){nbien++;gain(8);mot=2;}else{nparf++;gain(13);mot=1;}motT=12;if((m&(m-1))||serie%6==0)accent=6;}
  }
  void appui(u8 h,int t,Synth*s){u8 m=cordes(h),e=(u8)(m&~tenu);tenu=m;if(phase!=JEU)return;for(int c=0;c<4;c++)if(e>>c&1)joue(c,t,s);}
  void avance(int t,Synth*s){                           // une fois par image : notes manquées, notes tenues, fin
    T=(s16)t;manque=0;
    for(int c=0;c<4;c++){if(feu[c])feu[c]--;if(faux_[c])faux_[c]--;}
    if(motT)motT--;if(accent)accent--;
    if(phase!=JEU)return;
    while(tete<CHANTN&&ligne*PAS<t-BIEN){
      if(st[0]&15){manque|=(u8)(st[0]&15);serie=0;nrate++;gain(-perte);mot=3;motT=12;accent=0;if(s)s->lead=0;}
      tete++;ligne+=tete<CHANTN?CHANT[tete][0]:0;for(int i=0;i<15;i++)st[i]=st[i+1];st[15]=(u8)masque(tete+15);}
    for(int c=0;c<4;c++)if(tenue[c]){if(t>=tenue[c]){tenue[c]=0;gain(5);feu[c]=8;}else if(!(tenu>>c&1)){if(t<tenue[c]-12&&s)s->pq=1;tenue[c]=0;}else gain(1);}
    if(jauge<=0)phase=RATE;else if(t>=(CHANTFIN-20)*PAS)phase=GAGNE;
  }
  u8 pilote(int t,int e)const{                          // robot : cordes à pincer au temps t, à e près
    int pas=ligne;u8 m=0;for(int c=0;c<4;c++)if(tenue[c])m|=(u8)(1u<<c);
    for(int j=0;j<16&&tete+j<CHANTN;j++){if(j)pas+=CHANT[tete+j][0];int q=pas*PAS;if(q>t+e)break;m|=(u8)(st[j]&15);}
    return (u8)((m&1?2:0)|(m&2?4:0)|(m&4?16:0)|(m&8?32:0));}

  // ------------------------------------------------------------ image
  static int ech(int u){return 65536/(256+(205*u>>8));}  // échelle : 256 à la ligne de jeu, plus petite au loin
  static int yde(int dt){int u=dt*256/AVANCE;if(u<-60)u=-60;return -72+(172*ech(u)>>8);}
  static int xde(int c,int y){return (80*65536+32768+(2*c-3)*3048*(y+72))>>16;}   // 3048 = 8*65536/172
  static u16 mix(const u8*a,const u8*b,int k,int d){int q[3];for(int i=0;i<3;i++){int v=a[i]+(((int)b[i]-a[i])*k>>8)+d;q[i]=v>255?255:v<0?0:v;}return S(q[0],q[1],q[2]);}
  void prepare(u32 h,int t){                            // une fois par image : ciel, étoiles visibles
    const int g=jauge*256/1000,bt=phase==JEU&&t>=0?24-t%24:0;
    static const u8 N[3][3]={{6,4,16},{44,10,40},{150,30,46}},O[3][3]={{8,16,64},{50,46,150},{255,168,140}};u8 P[3][3];
    for(int i=0;i<3;i++)for(int j=0;j<3;j++)P[i][j]=(u8)(N[i][j]+((O[i][j]-N[i][j])*g>>8));
    for(int i=0;i<3;i++){int v=P[2][i]+bt*(i==2?1:2);P[2][i]=(u8)(v>255?255:v);}
    static const s8 D[2][4]={{-4,1,-2,3},{2,-3,4,-1}};
    for(int y=0;y<SH;y++)for(int c=0;c<2;c++){int d=D[c][y&3];
      if(y<HOR)ciel[c][y]=y<50?mix(P[0],P[1],y*256/50,d):mix(P[1],P[2],(y-50)*(y-50)*256/((HOR-50)*(HOR-50)),d);
      else{int m=HOR-(y-HOR)*3/2-1+(isin((int)h*30+y*160)>>13);if(m<0)m=0;u16 q=swp(ciel[c][m>=HOR?HOR-1:m]);ciel[c][y]=swp((u16)(((q>>1)&0x7BEF)+((y-HOR)<3?0x2104:0)));}}   // l'eau : le ciel renversé, assombri
    nv=0;if(phase!=JEU)return;
    int pas=ligne;for(int j=0;j<16&&tete+j<CHANTN&&nv<NV;j++){if(j)pas+=CHANT[tete+j][0];int q=pas*PAS-t;if(q>AVANCE)break;if(!(st[j]&15))continue;
      Vue&v=vue[nv++];v.y=(s16)yde(q);v.m=(u8)(st[j]&15);int s=ech(q*256/AVANCE);v.r=(u8)(7*s>>8);v.on=(u8)(q>AVANCE-12);int d=CHANT[tete+j][1]>>4;v.fin=v.y;if(d){int f=q+d*2*PAS;v.fin=(s16)yde(f>AVANCE?AVANCE:f);}}
  }
  static u16 teinte(int c){static const u16 C[4]={rgb(70,170,255),rgb(90,235,130),rgb(255,206,70),rgb(255,96,140)};return C[c];}
  static void disque(u16*p,int dx,int cy,int r,u16 c){int h=isq(r*r-dx*dx+1);if(absi(dx)>r)return;for(int y=cy-h;y<=cy+h;y++)if((unsigned)y<(unsigned)SH)p[y]=c;}
  static void etoile(u16*p,int dx,int cy,int r,u16 c,bool loin){   // cœur blanc, corps de couleur, quatre pointes
    int a=absi(dx);if(a>r+1)return;int b=r*3/4,h=a<=b?isq(b*b-a*a+1):-1,k=a<=r?r*(r-a)/(r+3*a):0;if(k>h)h=k;
    for(int y=cy-h-1;y<=cy+h+1;y++){if((unsigned)y>=(unsigned)SH)continue;int e=absi(y-cy);p[y]=loin?blend(p[y],(u16)((swp(c)>>1)&0x7BEF)):e>h?C_INK:(e+a<=(r>>1)-1)?C_WHITE:c;}}
  FAST void bande(int x0,u16*buf,u32 h){                     // fond, lyre, cordes, étoiles
    const int g=jauge*256/1000,puls=phase==JEU&&T>=0?(24-T%24)/3:2;
    for(int c=0;c<8;c++){                               // ciel, aurore, cité et son reflet
      const int x=x0+c;u16*p=buf+c*SH;memcpy(p,ciel[x&1],SH*2);
      const int top=HOR-CITE[x];u32 q=hash2(x,3,7);
      if(!(q&3)){int y=(int)((q>>8)%70);if(y<top)p[y]=((h>>2)+(q>>4))&7?S(220,226,255):S(130,140,190);}
      if(g>40){int w=(isin(x*9+(int)h*5)+isin(x*4-(int)h*3))>>12,in=(g-40)*(20+puls*2+(isin(x*23+(int)h*11)>>12))>>8;const int y=30+w;
        const u32 V=spread(rgb(60,220,170)),W=spread(rgb(120,90,255));for(int i=0;i<3&&in>1;i++){addspan(p,y-i*7-6,y-i*7+1,SH,((i?W:V)*(u32)in>>5)&MASK);in-=in/3;}}
      for(int y=top;y<HOR;y++)p[y]=S(16,12,34);
      if(top<HOR-6&&(x%5==1||x%5==2))for(int y=top+4;y<HOR-2;y+=5){u32 f=hash2(x/5,y,11)&255;if((int)f<g){p[y]=p[y+1]=S(255,206,110);int z=HOR+(HOR-y)*2/3;p[z]=S(170,120,80);}}   // les fenêtres se rallument
      for(int y=HOR,e=HOR+CITE[x]*2/3;y<e;y++)p[y]=blend(p[y],SH2(10,8,26));
      p[HOR]=blend(p[HOR],SH2(255,220,190));
    }
  }
  FAST void lyre(int x0,u16*buf,u32 h){
    if(x0+8<=80-45||x0>80+45)return;
    const int g=jauge*256/1000;
    for(int c=0;c<8;c++){const int x=x0+c,a=absi(x-80);u16*p=buf+c*SH;if(a>45)continue;
      const int y0=HAUT_[a];if(y0<111)tone2(p+y0,111-y0,SH2(6,8,26));   // l'intérieur, assombri : les étoiles s'y détachent
    }
    // cordes
    for(int k=0;k<4;k++){const int f=feu[k];const bool on=tenu>>k&1;const u16 t=teinte(k),fond=swp((u16)(((t>>1)&0x7BEF)+(on?0x7BEF:0x2965)));
      const int xa=xde(k,26),xb=xde(k,112);if((xa>xb?xa:xb)+10<x0||(xa<xb?xa:xb)-10>x0+8)continue;
      if(f||on||tenue[k]){const u32 ad=(spread(t)*(u32)(f*2+(on?5:0)+(tenue[k]?8:0))>>5)&MASK;for(int c=0;c<8;c++){int x=x0+c;int d=absi(x-xde(k,YB));if(d<8)addspan(buf+c*SH,28+d*2,YB,SH,d>4?(ad>>1)&MASK:ad);}}
      const int dx=(2*k-3)*3048;int X=80*65536+32768+dx*(26+72)-(x0<<16);u16*q=buf+26;for(int y=26;y<113;y++,q++,X+=dx){int x=X>>16;if(f>2)x+=(isin((int)h*300+y*24)>>6)*f>>10;if((unsigned)x<8)q[x*SH]=fond;}}
    // cadre d'or : bras, traverse, caisse
    const int br=g>>5;const u16 A1=S(255,240-32+br*4,150),A2=S(236,176+br*3,70),A3=S(150,92,40);
    for(int s=-1;s<=1;s+=2){if(s<0?x0>82:x0+8<78)continue;for(int y=12;y<124;y++){int X=80+s*ARM_[y-12]-2;if(X+6<x0||X-1>=x0+8)continue;u16*q=buf+y;const int x1=x0+8;
      #define PT(dx,co) {int u=X+(dx);if(u>=x0&&u<x1)q[(u-x0)*SH]=co;}
      PT(-1,C_INK)PT(0,s<0?A1:A3)PT(1,s<0?A1:A2)PT(2,A2)PT(3,s<0?A2:A1)PT(4,s<0?A3:A1)PT(5,C_INK)}}
      #undef PT
    Strip s{buf,x0};
    if(s.hit(44,72)){s.rect(45,24,70,6,C_INK);s.rect(46,25,68,1,A1);s.rect(46,26,68,2,A2);s.rect(46,28,68,1,A3);for(int k=0;k<4;k++){int x=xde(k,26);s.rect(x-2,22,5,9,C_INK);s.rect(x-1,23,3,7,A1);s.rect(x,24,1,5,C_WHITE);}}
    for(int c=0;c<8;c++){const int x=x0+c,a=absi(x-80);if(a>37)continue;u16*p=buf+c*SH;int e=113+isq((38*38-a*a)/12);if(e>SH)e=SH;p[111]=C_INK;for(int y=112;y<e;y++)p[y]=y<114?A1:y<e-3?A2:A3;if(e<SH)p[e]=C_INK;}
  }
  void notes(int x0,u16*buf,u32 h){
    Strip s{buf,x0};
    if(!s.hit(42,76))return;
    for(int k=0;k<4;k++){                               // traînes des notes tenues, puis anneaux
      const u16 t=teinte(k),T_=swp(t);const int X=xde(k,YB);
      if(tenue[k]){int y=yde(tenue[k]-T);for(int c=0;c<8;c++){int d=absi(x0+c-X);if(d<5)for(int j=y<28?28:y;j<YB;j++)buf[c*SH+j]=d<2?C_WHITE:T_;}}
      for(int c=0;c<8;c++){int dx=x0+c-X;if(absi(dx)>9)continue;u16*p=buf+c*SH;const int f=feu[k];
        const int ro=8,ri=6;int o=isq(ro*ro-dx*dx+2),n=absi(dx)<=ri?isq(ri*ri-dx*dx+1):-1;const u16 co=f>5?C_WHITE:faux_[k]?S(150,60,60):T_;
        if(absi(dx)<=ro)for(int y=YB-o-1;y<=YB+o+1;y++){int e=absi(y-YB);if(e>n)p[y]=e>o?C_INK:co;else if(tenu>>k&1)p[y]=blend(p[y],(u16)((t>>1)&0x7BEF));else p[y]=blend(p[y],SH2(8,10,30));}}
      if(feu[k]>1){Bill b=Bill();int r=9+(10-feu[k])*2;b.t=B_RING;b.x=(s16)(X-r);b.y=(s16)(YB-r);b.w=b.h=(s16)(2*r);b.a=(s16)(feu[k]*3);b.add=spread(t);for(int c=0;c<8;c++)drawBill(b,x0+c,buf+c*SH,SH,h);}
      const int bx=X-6;if(s.hit(bx,13)){const bool on=tenu>>k&1;s.rect(bx,113,13,12,C_INK);s.rect(bx+1,114,11,10,on?T_:S(30,34,66));const u16 i=on?C_INK:T_;   // la touche de chaque corde
        if(k<2)for(int j=0;j<4;j++){int w=k?5-j:0;(void)w;s.rect(k?X+2-j:X-2+j,119-j,1,2*j+1,i);if(j==3)s.rect(k?X-4:X+2,118,3,3,i);}else s.text(X-2,115,k==2?"A":"B",i);}
    }
    for(int j=nv-1;j>=0;j--){const Vue&v=vue[j];
      if((v.m&(v.m-1))&&v.y>27){int l=0,r=3;while(!(v.m>>l&1))l++;while(!(v.m>>r&1))r--;s.rect(xde(l,v.y),v.y,xde(r,v.y)-xde(l,v.y),2,S(230,232,255));}
      for(int k=0;k<4;k++)if(v.m>>k&1){const u16 t=teinte(k),T_=swp(t);const int X=xde(k,v.y);if(!s.hit(X-9,19))continue;
        if(v.fin<v.y)for(int c=0;c<8;c++){int d=absi(x0+c-X);if(d<4)for(int y=v.fin<28?28:v.fin;y<v.y&&y<SH;y++)buf[c*SH+y]=d<1?S(255,255,255):blend(buf[c*SH+y],(u16)((t>>1)&0x7BEF));}
        for(int c=0;c<8;c++)etoile(buf+c*SH,x0+c-X,v.y,v.r,T_,v.on);}}
  }
};
}
