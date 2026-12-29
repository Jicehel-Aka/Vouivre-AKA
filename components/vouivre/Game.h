// VOUIVRE - règles du jeu, menus et interface. Portable : aucune dépendance matérielle.
#pragma once
#include "Worlds.h"
#include "Synth.h"
#include "Textes.h"
namespace V{
enum Btn{K_DOWN=1,K_LEFT=2,K_RIGHT=4,K_UP=8,K_A=16,K_B=32,K_MENU=64,K_HOME=128};
enum Type:u8{T_NONE,T_GARG,T_FOE,T_GUARD,T_BOSS,T_OBEL,T_PURE,T_RING,T_PORTAL,T_HEART,T_SHOT,T_ESHOT,T_BOOM,T_WAVE,T_SPARK};
enum State:u8{S_TITLE,S_WORLDS,S_INTRO,S_PLAY,S_CLEAR,S_DEAD,S_END,S_PAUSE};
constexpr int MAXE=30;
constexpr s32 CELL=1<<24;
struct Ent{u32 x,y;s32 z;s32 vx,vy;s16 vz;s16 t;s16 hp;s16 f,r,u;u8 type,k,tgt,hit;}; // z et vz : hauteur*256 ; f,r,u : place visée devant le joueur (cellules*4)
struct SaveData{u32 magic;u32 best;u8 unlocked,volume,done,pad;/* pad : 1 anglais */u32 sum;};
struct Txt{char s[27];u8 n;s16 x;u8 y,big;u16 c;};
static const u8 NOBEL[5]={3,4,4,5,5};

struct Game{
  Engine e;Synth*syn;
  Ent en[MAXE];Txt tx[9];int ntx;
  State st,back;u8 world,wLoaded,sel,keys,prev,press,goal,left,flash;
  u32 px,py;s32 pz;s32 yawF;s32 roll,vz,spd;int hp,energy,cool,hurt,shake,combo,comboT,combat;
  u32 score,best;s16 stT;u32 frameN;u32 rs;s32 spawnT,ringT;
  int lock;s16 lx0,ly0,lx1,ly1;                   // cible verrouillée et son cadre
  int bossMax,bossHp;u8 flapT;
  char msg[27];s16 msgT;
  SaveData sv;bool saveReq,quitReq,freeFlight;
  u8 led[3];                                      // couleur demandée pour les lumières
  int iris;                                       // 0 : fermé ; 200 : ouvert
  s16 irisD;State irisTo;u8 heroX,heroY;
  s16 pickup;int sclip;

  u32 rnd(){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
  int rr(int a,int b){return a+(int)((rnd()>>8)%(u32)(b-a+1));}
  void sfx(int i){syn->fx(i);}
  static u32 sum(const SaveData&s){return (s.magic*31u+s.best)*2654435761u+s.unlocked*257u+s.volume*65537u+s.done*99991u;}
  void boot(Synth*s,const SaveData*d,u32 seed,bool en=false){
    syn=s;rs=seed|1;frameN=0;saveReq=quitReq=false;wLoaded=255;
    if(d&&d->magic==0x564F5531u&&d->sum==sum(*d)&&d->unlocked<5&&d->volume<=8)sv=*d;
    else{sv.magic=0x564F5531u;sv.best=0;sv.unlocked=0;sv.volume=5;sv.done=0;sv.pad=en;sv.sum=0;}
    best=sv.best;syn->volume=sv.volume;prev=0xFF;lock=-1;msgT=0;hurt=shake=0;led[0]=led[1]=led[2]=0;score=0;
    memset(e.speck,255,sizeof e.speck);e.speckC=0xFFFF;e.speckH=1;
    freeFlight=false;title();iris=0;irisD=8;
  }
  const char* __attribute__((noinline)) T(int i)const{const char*p=sv.pad&1?TEXTE_EN:TEXTE_FR;while(i)if(!*p++)i--;return p;}   // texte n° i dans la langue choisie
  const char* __attribute__((noinline)) chiffre(char*b,int i,int n)const{const char*q=T(i);char*o=b;while((*o=*q++)){if(*o=='0')*o=(char)('0'+n);o++;}return b;}
  void save(){sv.best=best;sv.volume=syn->volume;sv.sum=sum(sv);saveReq=true;}
  void load(int w){if(wLoaded!=w){e.setWorld(&WORLDS[w]);wLoaded=w;}}
  void clearEnts(){for(int i=0;i<MAXE;i++)en[i].type=T_NONE;lock=-1;}
  void go(State s){irisTo=s;irisD=-14;}           // changement d'écran avec fermeture en iris
  void title(){st=S_TITLE;stT=0;sel=0;clearEnts();world=(u8)(frameN/7%5);place(world*7+3);load(world);syn->play(&SONG_TITLE);freeFlight=false;hp=100;}
  // cherche un endroit dégagé
  bool spot(u32&x,u32&y,int minD,int tries){
    for(int t=0;t<tries;t++){
      u32 X=rnd(),Y=rnd();int h=e.ground(X,Y)>>4;
      int d=absi((e.ground(X+3*CELL,Y)>>4)-h)+absi((e.ground(X,Y+3*CELL)>>4)-h)+absi((e.ground(X-3*CELL,Y)>>4)-h)+absi((e.ground(X,Y-3*CELL)>>4)-h);
      if(h<=e.w->sea+4||h>200||d>70)continue;
      bool ok=true;for(int i=0;i<MAXE&&ok;i++)if(en[i].type==T_OBEL&&dist(en[i].x,en[i].y,0,X,Y,0)<minD*1024)ok=false;
      if(ok){x=X;y=Y;return true;}
    }
    return false;
  }
  void place(u32 seed){                           // position de départ : au-dessus d'un endroit bas
    u32 k=rs;rs=seed*2654435761u|1;load(world);u32 bx=0,by=0;int bh=9999;
    for(int i=0;i<24;i++){u32 X=rnd(),Y=rnd();int h=e.ground(X,Y)>>4;if(h<bh){bh=h;bx=X;by=Y;}}
    rs=k;px=bx;py=by;yawF=(s32)((seed*173)&1023)<<8;pz=(bh+70)<<8;roll=vz=0;spd=CELL*2/5;cool=hurt=shake=0;energy=100;flapT=0;heroX=80;heroY=84;
  }
  // distance approchée, en 1/1024 de cellule
  static int dist(u32 ax,u32 ay,s32 az,u32 bx,u32 by,s32 bz){
    int a=absi((s32)(ax-bx)>>14),b=absi((s32)(ay-by)>>14),c=absi((az-bz)*5>>3);
    if(a<b){int t=a;a=b;b=t;}
    if(a<c){int t=a;a=c;c=t;}
    if(b<c){int t=b;b=c;c=t;}
    return a+(b*3>>3)+(c>>2);
  }
  Ent*add(Type t,u32 x,u32 y,s32 z){
    for(int i=0;i<MAXE;i++)if(en[i].type==T_NONE){Ent&q=en[i];memset(&q,0,sizeof q);q.type=t;q.x=x;q.y=y;q.z=z;q.tgt=255;return &q;}
    return 0;
  }
  void boom(u32 x,u32 y,s32 z,int k){Ent*q=add(T_BOOM,x,y,z);if(q)q->k=k;}
  void __attribute__((noinline)) say(const char*s,int t){int i=0;while(s[i]&&i<26){msg[i]=s[i];i++;}msg[i]=0;msgT=t;}
  void startWorld(int w){
    world=w;load(w);clearEnts();place(w*5+11+(freeFlight?(rnd()&63):0));
    goal=left=freeFlight?0:NOBEL[w];hp=freeFlight?100:hp<60?60:hp;combo=0;comboT=0;combat=0;spawnT=90;ringT=freeFlight?60:260;bossHp=bossMax=0;msgT=0;lock=-1;pickup=0;
    if(!freeFlight)for(int i=0;i<goal;i++){u32 x,y;int md=90;while(!spot(x,y,md,120)&&md>10)md-=20;
      if(md<=10){x=px+(u32)(i+1)*50*CELL;y=py+(u32)(i&1)*60*CELL;}
      Ent*q=add(T_OBEL,x,y,(e.ground(x,y)<<4)+(20<<8));if(q){q->hp=20+w*4;q->t=(s16)(i*17);}}
    st=S_INTRO;stT=0;
    syn->play(w==1||w==0?&SONG_FLY:w==4?&SONG_FLY:&SONG_NIGHT);
  }
  // ---------- vol ----------
  void fly(int kx,int ky,bool boost){
    s32 trg=kx*30;roll+=(trg-roll)>>2;if(absi(trg-roll)<4)roll=trg;
    yawF+=roll*(boost?56:72);                     // environ 8 unités (3 degrés) par image au maximum
    s32 tv=ky*(boost?1300:1050);vz+=(tv-vz)>>2;
    s32 ts=boost?CELL*7/10:CELL*2/5;spd+=(ts-spd)>>3;
    int yaw=(yawF>>8)&1023;s32 c=icos(yaw),s=isin(yaw);
    u32 nx=px+(u32)((spd>>14)*c),ny=py+(u32)((spd>>14)*s);
    pz+=vz;px=nx;py=ny;
    int g0=e.ground(px,py)>>4,g1=e.ground(px+(u32)c*1536,py+(u32)s*1536)>>4;
    int g=(g0>g1?g0:g1)+13;
    if(pz<(g<<8)){
      int pen=g-(pz>>8);pz+=(pen<<8)*2/5;if(vz<0)vz=0;
      if(pen>30&&st==S_PLAY&&!hurt){hit(8);spd=spd*2/3;}
      if(pen>60)pz=(g-60)<<8;
      if(g0<=e.w->sea&&(frameN&1)&&!(e.w->flags&W_LAVA)){Ent*q=add(T_SPARK,px+(u32)c*1024,py+(u32)s*1024,(s32)(e.w->sea+2)<<8);if(q){q->k=1;q->vz=500;}}
    }
    if(pz>(285<<8)){pz=285<<8;if(vz>0)vz=0;}
    flapT+=boost?26:vz>300?20:vz<-400?5:12;
  }
  void hit(int d){
    if(hurt||freeFlight||st!=S_PLAY)return;
    hp-=d;hurt=34;shake=10;combo=0;sfx(FX_HURT);led[0]=255;led[1]=led[2]=0;
    if(hp<=0){hp=0;stT=0;st=S_DEAD;boom(px,py,pz,1);sfx(FX_BLAST);syn->play(&SONG_NIGHT);if(score>best){best=score;save();}}
  }
  void gain(int p){comboT=75;if(combo<4)combo++;score+=p*(u32)combo;}
  // position absolue d'un point donné par rapport au joueur (cellules*4 devant et à droite, hauteur)
  void rel(int f,int r,u32&x,u32&y)const{
    int yaw=(yawF>>8)&1023;s32 c=icos(yaw),s=isin(yaw);
    x=px+(u32)(c*f-s*r)*256u;y=py+(u32)(s*f+c*r)*256u;
  }
  void spawnWave(){
    int n=0;for(int i=0;i<MAXE;i++)if(en[i].type==T_GARG||en[i].type==T_FOE)n++;
    if(n>=4+world/2)return;
    int kind=rr(0,9);
    if(kind<6){int m=2+(world>0)+(world>2);int sd=rnd()&1?1:-1;for(int i=0;i<m;i++){u32 x,y;rel(240+i*28,sd*(40+i*20),x,y);Ent*q=add(T_GARG,x,y,pz+rr(-10,30)*256);if(q){q->hp=2;q->f=230+i*26;q->r=sd*i*10;q->k=(u8)(i*50);}}}
    else{u32 x,y;rel(280,rr(-60,60),x,y);Ent*q=add(T_FOE,x,y,pz+(40<<8));if(q){q->hp=8+world*2;q->f=110;q->k=(u8)rnd();}}
  }
  void eshot(const Ent&s,int spread,int T){
    T-=world;
    Ent*q=add(T_ESHOT,s.x,s.y,s.z);if(!q)return;
    u32 tx_,ty_;rel((int)(((s64)spd*4*T)>>24)+4,spread,tx_,ty_); // vise là où le joueur sera
    q->vx=(s32)(tx_-s.x)/T;q->vy=(s32)(ty_-s.y)/T;int d=(pz+vz*T/3-s.z)/T;q->vz=clampi(d,-4000,4000);q->t=T+14;sfx(FX_MOVE);
  }
  void damage(Ent&q,int d){
    if(q.type==T_PURE||q.type==T_NONE)return;
    q.hp-=d;q.hit=3;sfx(FX_HIT);
    if(q.type==T_GUARD||q.type==T_BOSS)bossHp=q.hp<0?0:q.hp;
    if(q.hp>0)return;
    lock=-1;
    switch(q.type){
      case T_GARG:gain(100);boom(q.x,q.y,q.z,0);sfx(FX_BLAST);q.type=T_NONE;break;
      case T_FOE:gain(300);boom(q.x,q.y,q.z,1);sfx(FX_BLAST);q.type=T_NONE;if(hp<90&&rr(0,2)==0){Ent*h=add(T_HEART,q.x,q.y,q.z);(void)h;}break;
      case T_OBEL:{
        gain(1000);q.type=T_PURE;q.t=0;for(int i=0;i<3;i++)boom(q.x+(u32)rr(-1,1)*CELL,q.y+(u32)rr(-1,1)*CELL,q.z+rr(-10,24)*256,1);
        Ent*wv=add(T_WAVE,q.x,q.y,q.z+(16<<8));(void)wv;sfx(FX_PURIFY);flash=10;hp=hp+12>100?100:hp+12;led[0]=40;led[1]=200;led[2]=255;
        if(left)left--;
        if(left){char b[30];say(chiffre(b,T_COEUR,left),70);}
        else{say(T(T_GARDIEN),90);spawnT=80;combat=1;}
      }break;
      case T_GUARD:case T_BOSS:
        gain(q.type==T_BOSS?10000:3000);for(int i=0;i<4;i++)boom(q.x+(u32)rr(-2,2)*CELL,q.y+(u32)rr(-2,2)*CELL,q.z+rr(-14,14)*256,1);
        {Ent*wv=add(T_WAVE,q.x,q.y,q.z);(void)wv;}
        q.type=T_NONE;sfx(FX_BLAST);flash=14;
        {bool more=false;for(int i=0;i<MAXE;i++){if(en[i].type==T_GUARD||en[i].type==T_BOSS){more=true;bossHp=en[i].hp;}if(en[i].type==T_ESHOT||en[i].type==T_GARG)en[i].type=T_NONE;}
         if(!more){combat=3;spawnT=50;bossMax=0;syn->play(&SONG_WIN);say(T(T_LIBRE),80);}}
        break;
      default:;
    }
  }
  // l'ennemi rejoint une place mouvante devant le joueur
  void steer(Ent&q,int f,int r,int u,int sh){
    u32 x,y;rel(f,r,x,y);q.x+=(u32)((s32)(x-q.x)>>sh);q.y+=(u32)((s32)(y-q.y)>>sh);
    int yaw=(yawF>>8)&1023;q.x+=(u32)((spd>>14)*icos(yaw));q.y+=(u32)((spd>>14)*isin(yaw));
    s32 tz=pz+u*256;s32 g=(e.ground(q.x,q.y)<<4)+(16<<8);if(tz<g)tz=g;q.z+=(tz-q.z)>>sh;
  }
  void updateEnts(){
    for(int i=0;i<MAXE;i++){
      Ent&q=en[i];if(q.type==T_NONE)continue;
      q.t++;if(q.hit)q.hit--;
      int d=dist(px,py,pz,q.x,q.y,q.z);
      switch(q.type){
        case T_GARG:{int f=q.f-q.t*2;int w=q.t*14+q.k*4;steer(q,f,q.r+(isin(w)*46>>14),(isin(w*2+100)*16>>14)+4,3);
          if((q.t==30+(q.k&31)||(world>2&&q.t==52+(q.k&31)))&&f>36)eshot(q,0,24);
          if(d<1700){hit(10);boom(q.x,q.y,q.z,0);q.type=T_NONE;}
          else if(f<-16)q.type=T_NONE;}break;
        case T_FOE:{int w=q.t*9+q.k*4;int out=q.t>230?(q.t-230)*3:0;steer(q,q.f+(isin(w/2)*20>>14),isin(w)*60>>14,(isin(w*2)*20>>14)+6+out,4);
          if(q.t>40&&!out&&(q.t%36)==0)eshot(q,0,25);
          if(world>2&&q.t>40&&!out&&(q.t%36)==6)eshot(q,8,25);
          if(out>240)q.type=T_NONE;}break;
        case T_GUARD:{int w=q.t*8+q.k*4;int c=q.t%260;int f=c>200?(c<230?130-(c-200)*4:10+(c-230)*4):130;
          steer(q,f,isin(w)*52>>14,(isin(w*2+q.k)*24>>14)+4,4);
          if(c<190&&(c%(34-world*2))==20){eshot(q,-12,26);eshot(q,0,26);eshot(q,12,26);}
          if(d<2300)hit(16);}break;
        case T_BOSS:{int w=q.t*6;int c=q.t%360;int f=c>300?(c<330?150-(c-300)*4:30+(c-330)*4):150;
          steer(q,f,isin(w)*56>>14,(isin(w*2+100)*26>>14)+6,4);
          if(c<280&&(c%30)==10)for(int k=-1;k<=1;k++)eshot(q,k*14,24);
          if(c>140&&c<200&&(c%8)==0)eshot(q,rr(-20,20),30);
          if(c==299)sfx(FX_ROAR);
          if((c==60||c==240)&&q.hp<bossMax*2/3)spawnWave();
          if(d<3000)hit(20);}break;
        case T_OBEL:if(d<52*1024&&st==S_PLAY&&(q.t%(56-world*3))==0){Ent s=q;s.z+=22<<8;eshot(s,0,30);}break;
        case T_RING:if(d<1900){q.type=T_NONE;energy=100;score+=50;sfx(FX_RING);pickup++;if(pickup>=4){pickup=0;if(hp<100)hp=hp+10>100?100:hp+10;say(T(T_SERIE),40);score+=500;}led[0]=255;led[1]=180;led[2]=20;}else if(q.t>420)q.type=T_NONE;break;
        case T_PORTAL:if(d<4200){sfx(FX_PURIFY);q.type=T_NONE;finishWorld();}
          else{u32 x,y;rel(-30,0,x,y);if(q.t>170){rel(200,0,x,y);q.x=x;q.y=y;q.z=pz;s32 g=(e.ground(x,y)<<4)+(40<<8);if(q.z<g)q.z=g;q.t=0;}}break;
        case T_HEART:steer(q,q.t>12?90-q.t*2:60,0,0,2);if(d<1800||q.t>44){hp=hp+15>100?100:hp+15;sfx(FX_HEAL);q.type=T_NONE;}break;
        case T_SHOT:{
          if(q.tgt<MAXE&&en[q.tgt].type!=T_NONE&&en[q.tgt].type<T_PURE&&q.hp>0){
            Ent&g=en[q.tgt];s32 gz=g.z+(g.type==T_OBEL?18<<8:0);
            q.x+=(u32)((s32)(g.x-q.x)/q.hp);q.y+=(u32)((s32)(g.y-q.y)/q.hp);q.z+=(gz-q.z)/q.hp;
            if(--q.hp==0){boom(q.x,q.y,q.z,2);q.type=T_NONE;damage(g,2);}
          }else{
            q.x+=(u32)q.vx;q.y+=(u32)q.vy;q.z+=q.vz;
            if(q.t>34)q.type=T_NONE;
            else if((q.z>>4)<e.ground(q.x,q.y)){boom(q.x,q.y,q.z,2);q.type=T_NONE;}
          }}break;
        case T_ESHOT:q.x+=(u32)q.vx;q.y+=(u32)q.vy;q.z+=q.vz;if(d<1350){hit(8+world/2);boom(q.x,q.y,q.z,2);q.type=T_NONE;}else if(q.t<0||q.t>60||(q.z>>4)<e.ground(q.x,q.y))q.type=T_NONE;break;
        case T_BOOM:if(q.t>(q.k==2?5:11))q.type=T_NONE;break;
        case T_WAVE:if(q.t>18)q.type=T_NONE;break;
        case T_SPARK:q.z+=q.vz;q.vz-=90;if(q.t>10)q.type=T_NONE;break;
        default:;
      }
    }
  }
  void finishWorld(){
    st=S_CLEAR;stT=0;score+=(u32)hp*20;if(world+1>sv.unlocked&&world<4)sv.unlocked=world+1;
    if(score>best)best=score;
    if(world==4)sv.done=1;
    save();
  }
  void fire(){
    int yaw=(yawF>>8)&1023;s32 c=icos(yaw),s=isin(yaw);
    Ent*q=add(T_SHOT,px+(u32)c*1024,py+(u32)s*1024,pz+(4<<8));if(!q)return;
    q->vx=c*2048+(s32)((spd>>14)*c);q->vy=s*2048+(s32)((spd>>14)*s);q->vz=vz/3;
    if(lock>=0){q->tgt=lock;int d=dist(px,py,pz,en[lock].x,en[lock].y,en[lock].z);q->hp=2+d/3000;}
    sfx(FX_SHOT);if(led[0]<120){led[0]=120;led[1]=60;}
  }
  // ---------- une image ----------
  void frame(u8 k){
    frameN++;keys=k;press=k&~prev;prev=k;stT++;ntx=0;
    for(int i=0;i<3;i++)led[i]=led[i]>10?led[i]*7/8:0;
    if(shake)shake--;
    if(hurt)hurt--;
    if(flash)flash--;
    if(msgT)msgT--;
    if(comboT&&!--comboT)combo=0;
    iris+=irisD;if(iris>200){iris=200;irisD=0;}
    if(iris<0){iris=0;irisD=14;enter(irisTo);}
    bool moving=irisD<0;                          // pendant la fermeture, plus de commandes
    if(moving)press=0;
    switch(st){
      case S_TITLE:uTitle();break;
      case S_WORLDS:uWorlds();break;
      case S_INTRO:uIntro();break;
      case S_PLAY:uPlay();break;
      case S_CLEAR:uClear();break;
      case S_DEAD:uDead();break;
      case S_END:uEnd();break;
      case S_PAUSE:uPause();break;
    }
    draw();
  }
  void enter(State s){
    if(s==S_TITLE)title();
    else if(s==S_INTRO)startWorld(world);
    else if(s==S_END){st=S_END;stT=0;clearEnts();world=0;place(3);load(0);syn->play(&SONG_TITLE);}
    else{st=s;stT=0;}
  }
  void autopilot(){                               // survol automatique des écrans de menu
    int g=e.ground(px+(u32)icos((yawF>>8)&1023)*9000,py+(u32)isin((yawF>>8)&1023)*9000)>>4;
    int want=g+64;int ky=(pz>>8)<want-8?1:(pz>>8)>want+30?-1:0;
    fly(isin(frameN*3)>9000?1:isin(frameN*3)<-9000?-1:0,ky,false);
  }
  void uTitle(){
    autopilot();updateEnts();
    int n=5;if(press&K_DOWN){sel=(sel+1)%n;sfx(FX_MOVE);}
    if(press&K_UP){sel=(sel+n-1)%n;sfx(FX_MOVE);}
    if(sel==3&&(press&(K_LEFT|K_RIGHT|K_A)))vol(press&K_LEFT?-1:1);
    else if(sel==4&&(press&(K_LEFT|K_RIGHT|K_A))){sv.pad^=1;sfx(FX_OK);save();}
    else if(press&K_A){sfx(FX_OK);score=0;hp=100;
      if(sel==0){world=0;freeFlight=false;go(S_INTRO);}
      else if(sel==1){world=sv.unlocked;freeFlight=false;st=S_WORLDS;}
      else{freeFlight=true;st=S_WORLDS;}
      stT=0;}
    if(press&(K_HOME|K_MENU)){back=S_TITLE;sel=0;st=S_PAUSE;}
    if(st!=S_TITLE)return;
    for(int i=0;i<3;i++)menu(T(T_NEUF+i),74+i*9,sel==i);
    volLine(101,sel==3);menu(T(T_LANGUE),110,sel==4);
    if(best)number(T(T_RECORD),best,80,49,0xE73C);
  }
  void vol(int d){int v=syn->volume+d;if(v>8)v=d>0&&(press&K_A)?0:8;if(v<0)v=0;syn->volume=v;sfx(FX_OK);save();}
  void volLine(int y,bool s){char b[20];char*o=colle(b,T(T_VOLUME));for(int k=0;k<8;k++)*o++=k<syn->volume?'|':'.';*o=0;menu(b,y,s);}
  void uWorlds(){
    autopilot();int m=freeFlight?4:sv.unlocked;if(world>m)world=m;
    if(press&K_RIGHT){world=world>=m?0:world+1;sfx(FX_MOVE);}
    if(press&K_LEFT){world=world?world-1:m;sfx(FX_MOVE);}
    if(wLoaded!=world){load(world);place(world*5+11);}
    text(T(freeFlight?T_VOL:T_CHOIX),80,22,0xFEC8,1);
    char b[30],c[30];colle(colle(colle(b,"< "),chiffre(c,T_MONDE,world+1))," >");text(b,80,96,0xFFFF,1);text(T(T_NOM+world),80,107,0xFFFF,1);
    if(press&K_A){sfx(FX_OK);score=0;hp=100;go(S_INTRO);}
    if(press&K_B){sfx(FX_MOVE);st=S_TITLE;stT=0;sel=0;freeFlight=false;}
  }
  void uIntro(){
    fly(0,0,false);if((pz>>8)<(e.ground(px,py)>>4)+50)pz+=2<<8;
    updateEnts();
    char b[30];text(chiffre(b,T_MONDE,world+1),80,30,0xFEC8,1);if(stT>8)text(T(T_NOM+world),80,42,0xFFFF,1);if(stT>26)text(T(freeFlight?T_CIEL:T_PHRASE+world),80,98,0xE73C,1);
    if(stT>80||(stT>14&&(press&(K_A|K_B)))){st=S_PLAY;stT=0;if(!freeFlight)say(chiffre(b,T_BUT,goal),80);}
  }
  void uPlay(){
    int kx=(keys&K_RIGHT?1:0)-(keys&K_LEFT?1:0),ky=(keys&K_UP?1:0)-(keys&K_DOWN?1:0);
    bool boost=(keys&K_B)&&energy>0;
    if(boost){if(!freeFlight&&(frameN&1))energy--;if(press&K_B)sfx(FX_BOOST);}else if(energy<100&&(frameN&1)&&!(keys&K_B))energy++;
    fly(kx,ky,boost);
    findLock();
    if(cool)cool--;
    if((keys&K_A)&&!cool){fire();cool=5;}
    updateEnts();
    if(st!=S_PLAY)return;
    if(!freeFlight){
      if(combat==0&&--spawnT<=0){spawnWave();spawnT=rr(95,145)-world*7;}
      if(combat==1&&--spawnT<=0){combat=2;startGuard();}
      if(combat==2){}
      if(combat==3&&--spawnT<=0){combat=4;u32 x,y;rel(190,0,x,y);s32 g=(e.ground(x,y)<<4)+(40<<8);Ent*q=add(T_PORTAL,x,y,g>pz?g:pz);if(q)say(T(T_PORTE),110);else{combat=3;spawnT=5;}}
      if(combat==4){bool p=false;for(int i=0;i<MAXE;i++)if(en[i].type==T_PORTAL)p=true;if(!p){combat=3;spawnT=20;}}
    }
    if(--ringT<=0){ringT=combat==0?rr(330,460):400;pickup=0;int r=rr(-20,20),cv=rr(-6,6);
      for(int i=0;i<4;i++){u32 x,y;rel(170+i*34,r+i*cv*2,x,y);s32 g=(e.ground(x,y)<<4)+(26<<8),z=pz+(isin(i*170)*10>>14)*256;add(T_RING,x,y,z>g?z:g);}}
    if(press&(K_MENU|K_HOME)){back=S_PLAY;st=S_PAUSE;sel=0;sfx(FX_MOVE);}
  }
  void startGuard(){
    syn->play(&SONG_BOSS);sfx(FX_ROAR);u32 x,y;
    int n=world==3?2:1;bossMax=0;
    for(int i=0;i<n;i++){rel(260,i*80-40*(n-1),x,y);Ent*q=add(world==4?T_BOSS:T_GUARD,x,y,pz+(60<<8));if(!q){for(int k=0;k<MAXE;k++)if(en[k].type>=T_BOOM||en[k].type==T_RING||en[k].type==T_PURE)en[k].type=T_NONE;q=add(world==4?T_BOSS:T_GUARD,x,y,pz+(60<<8));}
      if(q){q->hp=world==4?300:n==2?80:80+world*25;q->k=(u8)(i*128);bossHp=bossMax=q->hp;}}
  }
  void findLock(){
    lock=-1;int bd=1<<30;
    for(int i=0;i<MAXE;i++){Ent&q=en[i];
      if(!(q.type==T_GARG||q.type==T_FOE||q.type==T_GUARD||q.type==T_BOSS||q.type==T_OBEL))continue;
      int sx,sy;u32 z;if(!e.project(q.x,q.y,(q.z>>4)+(q.type==T_OBEL?18*16:0),sx,sy,z))continue;
      if(z>78*1024||absi(sx-heroX*2)>80||absi(sy-heroY*2+28)>88)continue;
      int d=(int)z+absi(sx-heroX*2)*150+absi(sy-heroY*2+28)*150;
      if(d<bd){bd=d;lock=i;}}
  }
  void uClear(){
    autopilot();updateEnts();
    text(T(T_PUR),80,26,0xFEC8,1);
    if(stT>14)number(T(T_VIE),(u32)hp*20,80,46,0xFFFF);
    if(stT>28)number(T(T_SCORE),score,80,58,0xFFFF);
    if(stT>42)number(T(T_RECORD),best,80,70,0xE73C);
    if(stT>42&&(stT&15)<11)text(T(T_SUITE),80,104,0xFFFF,1);
    if(stT>30&&(press&K_A)&&!irisD){sfx(FX_OK);if(world<4){world++;go(S_INTRO);}else go(S_END);}
  }
  void uDead(){
    vz-=60;pz+=vz;int g=(e.ground(px,py)>>4)+14;if((pz>>8)<g)pz=g<<8;roll+=(80-roll)>>4;yawF+=600;updateEnts();
    text(T(T_CHUTE),80,34,0xFB6D,1);number(T(T_SCORE),score,80,48,0xFFFF);
    if(stT>30){menu(T(T_ENCORE),84,sel==0);menu(T(T_TITRE),94,sel==1);
      if(press&(K_UP|K_DOWN)){sel^=1;sfx(FX_MOVE);}
      if(sel>1)sel=0;
      if((press&K_A)&&!irisD){sfx(FX_OK);if(sel==0){score=0;hp=100;go(S_INTRO);}else go(S_TITLE);}}
    else sel=0;
  }
  void uEnd(){
    autopilot();
    int y0=118-stT/3;for(int i=0;i<11;i++){int y=y0+i*11;const char*l=T(T_FIN+i);if(y>4&&y<112&&*l)text(l,80,y,i>=7?0xFEC8:0xFFFF,1);}
    if(stT>760||(stT>60&&(press&K_A)&&!irisD))if(!irisD)go(S_TITLE);
  }
  void uPause(){
    text(T(T_PAUSE),80,24,0xFEC8,1);
    menu(T(T_REPRENDRE),48,sel==0);volLine(58,sel==1);menu(T(T_TITRE),68,sel==2);menu(T(T_QUITTER),78,sel==3);
    if(press&K_DOWN){sel=(sel+1)&3;sfx(FX_MOVE);}
    if(press&K_UP){sel=(sel+3)&3;sfx(FX_MOVE);}
    if(sel==1&&(press&(K_LEFT|K_RIGHT|K_A)))vol(press&K_LEFT?-1:1);
    else if(press&K_A){sfx(FX_OK);if(sel==0){st=back;}else if(sel==2)go(S_TITLE);else if(sel==3)quitReq=true;}
    if(press&(K_B|K_MENU))st=back;
  }
  // ---------- textes : UTF-8 vers la police 5x8 ----------
  void text(const char*s,int x,int y,u16 c,bool center){
    if(ntx>=9)return;
    Txt&t=tx[ntx];int n=0;
    while(*s&&n<27){u8 a=(u8)*s++;int g=a-32;
      if(a>=0xC0){u8 b=(u8)*s;if(b)s++;int cp=((a&31)<<6)|(b&63);g=0;for(unsigned i=0;i<sizeof ACC;i++)if(ACC[i]==cp)g=95+i;}
      if(g<0||g>=(int)(sizeof FONT/5))g=0;
      t.s[n++]=(char)g;}
    t.n=n;t.x=center?x-(n*6-1)/2:x;t.y=clampi(y,0,111);t.c=c;ntx++;
  }
  static char* __attribute__((noinline)) colle(char*o,const char*q){while((*o=*q++))o++;return o;}   // copie, rend la fin
  void menu(const char*s,int y,bool on){char b[60];char*o=b;if(on)o=colle(o,"> ");o=colle(o,s);if(on)colle(o," <");text(b,80,y,on?0xFEC8:0xDEFB,true);}
  void number(const char*s,u32 v,int x,int y,u16 c){char b[44];char*o=colle(b,s);char d[11];int n=0;do{d[n++]='0'+v%10;v/=10;}while(v);while(n)*o++=d[--n];*o=0;text(b,x,y,c,true);}
  // ---------- préparation de l'image ----------
  void sprite(const Sprite*s,const Ent&q,int cells64,u8 mode,u32 col,bool flip,int dz=0){ // cells64 : largeur réelle en 1/64 de cellule
    int sx,sy;u32 z;if(!e.project(q.x,q.y,(q.z>>4)+dz*16,sx,sy,z))return;
    int w=(int)((u32)cells64*16u*FOCAL/z);if(w<1)w=1;int h=w*s->h/s->w;if(h<1)h=1;
    e.bill(s,sx,sy,w,h,z,mode,col,flip);
  }
  void shot(const Ent&q,bool foe){       // le premier panneau ajouté est dessiné au-dessus
    const u32 core=spread(rgb(255,250,210)),col=foe?spread(rgb(255,40,200)):spread(rgb(255,140,20));
    int sx,sy;u32 z;if(!e.project(q.x,q.y,q.z>>4,sx,sy,z))return;
    int p=(int)((foe?150u:120u)*16u*FOCAL/z);p=clampi(p,foe?14:10,90);
    if(foe)p+=(q.t&2)*p/8;                               // les tirs ennemis pulsent
    e.bill(&FX_GLOW,sx,sy,p/2,p/2,z,M_ADD,core,false);
    e.bill(&FX_FIRE,sx,sy,p,p,z,M_ADD,col,q.t&1);
    e.bill(&FX_GLOW,sx,sy,p*2,p*2,z,M_ADD,col,false);
    if(foe)e.bill(&FX_GLOW,sx,sy,p*3,p*3,z,M_SHADOW,0,false);
    for(int i=1;i<=2;i++){                               // traînée
      u32 x=q.x-(u32)(q.vx*i/2),y=q.y-(u32)(q.vy*i/2);
      if(e.project(x,y,(q.z-q.vz*i/2)>>4,sx,sy,z))e.bill(&FX_GLOW,sx,sy,p/i,p/i,z,M_ADD,col,false);
    }
  }
  void draw(){
    // caméra : derrière la vouivre, un peu au-dessus
    int yaw=(yawF>>8)&1023;Camera c;
    s32 cs=icos(yaw),sn=isin(yaw);
    c.x=px-(u32)cs*4608u;c.y=py-(u32)sn*4608u;    // 4,5 cellules en arrière
    int sh=shake?((int)(rnd()&7)-3)*shake/8:0;
    c.z=(pz>>4)+18*16+sh*16;int g=e.ground(c.x,c.y)+9*16;if(c.z<g)c.z=g;
    c.yaw=yaw;c.horizon=(47+(vz>>7)+sh)*2;c.roll=-(roll*3+(roll>>1));
    e.wind=frameN<<18;e.begin(c,frameN);
    bool hero=st!=S_END||true;
    // position de la vouivre à l'écran : elle glisse dans les virages
    int hx=80+(roll>>1),hy=84-(vz>>7)+(isin(frameN*20)>>13);if(hy>94)hy=94;if(hy<62)hy=62;
    if(st==S_TITLE||st==S_WORLDS)hy=hy-22;
    heroX=hx;heroY=hy;hx*=2;hy*=2;
    if(hero&&!(hurt&&(hurt&2)&&st==S_PLAY)){
      static const Sprite*const HS[12]={&SP_HERO_0,&SP_HERO_1,&SP_HERO_2,&SP_HERO_3,&SP_HERO_4,&SP_HERO_5,&SP_HERO_6,&SP_HERO_7,&SP_HERO_8,&SP_HERO_9,&SP_HERO_10,&SP_HERO_11};
      int bk=absi(roll);bk=bk>22?2:bk>8?1:0;const Sprite*s=HS[bk*4+(flapT>>6)];
      e.bill(s,hx,hy,s->w*2,s->h*2,1,hurt>28?M_FLASH:M_OPAQUE,0,roll<0);
      // ombre portée au sol
      Ent sd;sd.x=px;sd.y=py;sd.z=(e.ground(px,py)<<4)+256;int alt=(pz-sd.z)>>8;
      if(alt<110)sprite(&FX_SHADOW,sd,140-alt/2,M_SHADOW,0,false);
    }
    lx0=-99;
    static const Sprite*const GS[4]={&SP_GARG_0,&SP_GARG_1,&SP_GARG_2,&SP_GARG_3},*const FS[4]={&SP_FOE_0,&SP_FOE_1,&SP_FOE_2,&SP_FOE_3},*const BS[4]={&SP_BOSS_0,&SP_BOSS_1,&SP_BOSS_2,&SP_BOSS_3},*const XS[3]={&FX_BOOM0,&FX_BOOM1,&FX_BOOM2};
    const u32 FIREC=spread(rgb(255,150,50)),BLUEC=spread(rgb(110,200,255)),REDC=spread(rgb(255,70,70)),GOLD=spread(rgb(255,200,90)),WHITE=spread(rgb(200,220,240));
    for(int i=0;i<MAXE;i++){
      Ent&q=en[i];if(q.type==T_NONE)continue;
      u8 m=q.hit==2?M_FLASH:M_OPAQUE;int fr=((q.t+q.k)>>2)&3;bool side=isin(q.t*9)>0;
      switch(q.type){
        case T_GARG:sprite(GS[((q.t+q.k)>>1)&3],q,303,m,0,side);break;
        case T_FOE:sprite(FS[fr],q,516,m,0,side);break;
        case T_GUARD:sprite(world==1?GS[fr]:FS[fr],q,world==1?809:841,m,0,side);break;
        case T_BOSS:sprite(BS[fr],q,1215,m,0,side);break;
        case T_OBEL:case T_PURE:{bool o=q.type==T_OBEL;sprite(o?&SP_OBEL_0:&SP_OBEL_1,q,157,m,0,false,0);
          int pu=20+(isin(frameN*24+i*200)>>12);
          sprite(&FX_BEAM,q,o?70:36,M_ADD,o?FIREC:BLUEC,false,24+(((o?70:36)*4*64/10)>>6)); // colonne de lumière, visible de loin
          sprite(&FX_GLOW,q,110+pu*2,M_ADD,o?FIREC:BLUEC,false,17);}break;
        case T_RING:sprite(&SP_RING_0,q,216,m,0,(q.t>>3)&1);break;
        case T_PORTAL:sprite(&SP_RING_0,q,600,m,0,(q.t>>3)&1);sprite(&FX_GLOW,q,700+(isin(frameN*30)>>8),M_ADD,GOLD,false);break;
        case T_HEART:sprite(&FX_GLOW,q,130,M_ADD,spread(rgb(90,255,140)),false);break;
        case T_SHOT:shot(q,false);break;
        case T_ESHOT:shot(q,true);break;
        case T_BOOM:if(q.k==2)sprite(&FX_BOOM0,q,60+q.t*16,M_ADD,FIREC,false);else sprite(XS[q.t/4],q,(q.k?260:150)+q.t*(q.k?22:12),M_ADD,FIREC,i&1);break;
        case T_WAVE:sprite(&FX_WAVE,q,120+q.t*70,M_ADD,q.t>12?mix32(0,BLUEC,(18-q.t)*4):BLUEC,false);break;
        case T_SPARK:sprite(&FX_GLOW,q,50+q.t*4,M_ADD,WHITE,false);break;
        default:;
      }
      if(i==lock&&st==S_PLAY){int sx,sy;u32 z;if(e.project(q.x,q.y,(q.z>>4)+(q.type==T_OBEL?18*16:0),sx,sy,z)){int w=clampi((int)(130*16*FOCAL/z),10,52);lx0=sx-w;lx1=sx+w;ly0=sy-w;ly1=sy+w;}}
    }
    if(st==S_TITLE)e.bill(&SP_LOGO,160,54,SP_LOGO.w*2,SP_LOGO.h*2,0,M_OPAQUE,0,false);
    e.finish();
    specks();
    if(msgT&&st==S_PLAY)text(msg,80,30,msgT>10||(msgT&1)?0xFFFF:0xBDF7,1);
    if(st==S_PLAY&&!freeFlight){
      char b[12];u32 v=score;for(int i=6;i>=0;i--){b[i]='0'+v%10;v/=10;}
      b[7]=0;text(b,116,2,0xFFFF,0);
      if(combo>1){char d[3]={'x',(char)('0'+combo),0};text(d,146,11,0xFEC8,0);}
    }
  }
  void specks(){                                  // neige, braises ou traits de vitesse
    bool snow=e.w->flags&W_SNOW,em=e.w->flags&W_EMBER,fast=st==S_PLAY&&spd>CELL/2;
    e.speckH=fast?6:2;e.speckC=swp(snow?0xDF1F:em?0xFCA6:0xEF7D);
    if(!snow&&!em&&!fast){if(e.speck[0]!=254){memset(e.speck,255,SW);e.speck[0]=254;}return;}
    for(int x=0;x<SW;x++){
      if(e.speck[x]>=SH){if((rnd()&31)==0)e.speck[x]=em?SH-1:(u8)(rnd()&(fast?255:15));else e.speck[x]=255;}
      else{int d=fast?18:em?-4-(x&1)*2:4+(x&1)*2;int y=e.speck[x]+(fast&&e.speck[x]<108?-d:d);e.speck[x]=y<0||y>=SH?255:y;}
    }
  }
  int nobelOnMap(int i,int&rx){                   // boussole : direction des objectifs, -1 si aucun
    const Ent&q=en[i];if(!(q.type==T_OBEL||q.type==T_PORTAL))return -1;
    s32 dx=(s32)(q.x-px)>>16,dy=(s32)(q.y-py)>>16;int yaw=(yawF>>8)&1023;
    s32 f=(dx*icos(yaw)+dy*isin(yaw))>>14,r=(-dx*isin(yaw)+dy*icos(yaw))>>14;
    int a;if(f>0&&absi(r)<=f)a=r*28/f;else if(f<=0&&absi(r)<-f)a=r>0?56:-56;else a=(r>0?1:-1)*(56-(f*28)/absi(r?r:1));
    rx=80+clampi(a*3/4,-42,42);return 1;
  }
  s16 mark[6];u8 nm;
  void hudPrep(){nm=0;if(st==S_PLAY&&!freeFlight)for(int i=0;i<MAXE&&nm<6;i++){int x;if(nobelOnMap(i,x)>0)mark[nm++]=x;}}
  // Interface dessinée par-dessus une colonne terminée. Pixels en octets inversés.
  static void px2(u16*b,int y,u16 v){b[2*y]=v;b[2*y+1]=v;}
  void overlay(int hc,u16*b){             // hc : colonne réelle (0..319)
    const int c=hc>>1;const u16 DK=swp(rgb(16,14,30));
    if(st==S_PLAY){
      if(!freeFlight){
        if(c>=3&&c<=56){int k=c-4;bool edge=c==3||c==56;px2(b,3,DK);px2(b,8,DK);
          for(int y=4;y<8;y++)px2(b,y,edge?DK:k*2<hp+1?swp(y==4?0xFF9C:hp>30?0xEA8A:(frameN&8?0xFFFF:0xE986)):DK);}
        if(c>=3&&c<=40){int k=c-4;bool edge=c==3||c==40;px2(b,9,DK);px2(b,12,DK);
          for(int y=10;y<12;y++)px2(b,y,edge?DK:k*25<energy*9?swp(y==10?0xAFFF:0x4E9F):DK);}
        if(c>=36&&c<=124&&bossMax==0){
          if(c==80){px2(b,114,0xFFFF);px2(b,115,0xFFFF);}
          if(((c-80)&15)==0&&c!=80)px2(b,115,swp(0xAD75));
          for(int i=0;i<nm;i++){int d=absi(c-mark[i]);if(d<3){for(int y=109+d;y<114;y++)px2(b,y,swp(combat>=3?0xFEC8:0xFC47));px2(b,108+d,DK);}}
        }
        if(bossMax&&c>=30&&c<=130){bool ed=c==30||c==130;px2(b,110,DK);px2(b,115,DK);for(int y=111;y<115;y++)px2(b,y,ed||(c-31)*bossMax>=bossHp*99?DK:swp(y==111?0xFDD0:0xC945));}
      }
      if(lx0>-50&&((hc>=lx0&&hc<=lx0+7)||(hc<=lx1&&hc>=lx1-7))){ // viseur
        u16 col=swp(frameN&2?0xFFFF:0xFEC8);
        for(int k=0;k<2;k++){if(ly0+k>=0&&ly0+k<SH)b[ly0+k]=col;if(ly1-k>=0&&ly1-k<SH)b[ly1-k]=col;}
        if(hc<=lx0+1||hc>=lx1-1)for(int k=2;k<8;k++){if(ly0+k>=0&&ly0+k<SH)b[ly0+k]=col;if(ly1-k>=0&&ly1-k<SH)b[ly1-k]=col;}
      }
      if(hurt>20){int k=hurt-20;int w=hc<k?SH:hc>=SW-k?SH:k;for(int y=0;y<SH;y++)if(y<w||y>=SH-w)b[y]=pkS(mix32(sprS(b[y]),0x0000F800u,18));}
    }
    if(flash>4&&(hc&1)==(flash&1))for(int y=(hc>>1)&1;y<SH;y+=2)b[y]=pkS(mix32(sprS(b[y]),MASK,flash*2));
    for(int i=0;i<ntx;i++){               // textes cernés de sombre
      const Txt&t=tx[i];int k=c-t.x;if(k<-1||k>t.n*6)continue;
      u32 m=glyph(t,k)<<1,o=m|(m<<1)|(m>>1)|(glyph(t,k-1)<<1)|(glyph(t,k+1)<<1);
      if(!o)continue;
      int y=t.y-1;u16 col=swp(t.c);
      for(;o;o>>=1,m>>=1,y++)if(o&1&&y>=0&&y<120)px2(b,y,(m&1)?col:DK);
    }
    if(iris<200){                         // ouverture et fermeture en iris
      int dx=absi(hc*2-(SW-1))/2,r=iris*iris*2/330;int h=0;if(dx<r){int q=r*r-dx*dx;while(h<SH/2&&(h+1)*(h+1)<=q)h++;}
      for(int y=0;y<SH/2-h;y++)b[y]=b[SH-1-y]=0;
    }
  }
  static u32 glyph(const Txt&t,int k){if(k<0||k>=t.n*6)return 0;int i=(k*171)>>10;k-=i*6;return k<5?FONT[(u8)t.s[i]*5+k]:0;}
  // Rend la bande de 8 colonnes n (0..19) dans buf ; les 192 pixels avant buf servent de zone tampon.
  // eng : moteur du cœur appelant (copie de e). hudPrep() est à appeler avant.
  void strip(int n,u16*buf,Engine&eng){
    eng.strip(n*8);for(int x=7;x>=0;x--)eng.column(n*8+x,buf+x*SH);
    for(int x=0;x<8;x++)overlay(n*8+x,buf+x*SH);
  }
};
}
