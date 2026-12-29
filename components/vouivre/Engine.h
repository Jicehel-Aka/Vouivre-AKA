// VOUIVRE - moteur de rendu « voxel space » par colonnes, sans image complète en mémoire.
// L'écran est produit colonne par colonne (128 pixels de haut), dans le sens naturel de balayage
// de la dalle ST7735. Portable : console, PC et navigateur compilent ce même fichier.
#pragma once
#include <stdint.h>
#include <string.h>
#include "Data.h"
#ifndef HOT
#define HOT
#endif
namespace V {
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
constexpr int SW=320,SH=240;
constexpr int FOCAL=224;             // longueur focale en pixels (champ d'environ 71 degrés)
constexpr u32 MASK=0x07E0F81Fu;      // RGB565 écarté : 0GGGGGG00000RRRRR000000BBBBB
inline u32 spread(u16 c){return (c|((u32)c<<16))&MASK;}
inline u16 pack(u32 x){return (u16)(x|(x>>16));}
inline u16 swp(u16 x){return (u16)((x<<8)|(x>>8));}
inline u32 sprS(u16 c){return spread(swp(c));}   // lit un pixel stocké (octets inversés)
inline u16 pkS(u32 x){return swp(pack(x));}       // écrit un pixel
inline u32 mix32(u32 a,u32 b,u32 t){return ((a*(32-t)+b*t)>>5)&MASK;} // t : 0..32
inline u32 addsat(u32 a,u32 b){u32 s=a+b,c=s&0x08010020u;return (s|(c-(c>>5)))&MASK;}
constexpr u16 rgb(int r,int g,int b){return (u16)(((r>>3)<<11)|((g>>2)<<5)|(b>>3));}
inline int clampi(int v,int a,int b){return v<a?a:v>b?b:v;}
inline int absi(int v){return v<0?-v:v;}
// angles : 1024 par tour ; sinus en 2.14
inline s32 isin(int a){a&=1023;int q=a&255;s32 v=(a&256)?SINQ[256-q]:SINQ[q];return (a&512)?-v:v;}
inline s32 icos(int a){return isin(a+256);}

struct World{                       // ambiance d'un monde, en mémoire flash
  u8 sky[5][3];                     // du zénith à l'horizon
  u8 fog[3],sunfog[3],sun[3];       // brume, brume côté soleil, astre
  u8 lightc[3],shadowc[3];          // teinte de la lumière et de l'ombre
  u8 mat[8][3];                     // albédo des 8 matières
  u8 water[3],cloud[3],cloudsh[3];
  u8 inv;                           // 1 : relief retourné (montagnes -> gorges)
  s16 sea;                          // niveau de l'eau (-1 : aucune)
  s16 sunAz,sunEl,sunR;             // direction, hauteur (pixels), rayon du disque
  u8 fogEnd;                        // distance de brume totale, en cellules
  u8 cloudAmt;                      // 0..16
  u8 flags;                         // voir ci-dessous
};
enum{W_STARS=1,W_AURORA=2,W_LAVA=4,W_SNOW=8,W_EMBER=16};

enum Mode:u8{M_OPAQUE,M_ADD,M_SHADOW,M_FLASH};
struct Bill{                        // panneau visible à l'écran
  const Sprite*s;s16 x,y,w,h;       // rectangle écran (coin haut gauche, taille affichée)
  u32 z;                            // profondeur (cellules*1024)
  u32 add;                          // couleur additive (mode M_ADD) ou couleur de l'ombre
  u32 sx,sy;                        // pas dans le sprite, 16.16
  const u16*pal;                    // palette déjà embrumée, octets inversés
  u8 mode,flip,fog,step;            // step : indice de profondeur, pour l'occultation par le relief
};
constexpr int MAXB=96,NSEG=5,NPAL=32;
// Échantillonnage en profondeur : cinq tranches de pas 1/4, 1/2, 1, 2 et 4 cellules.
struct Step{u32 zk;u8 fog,shift;u16 z8;};        // zk : hauteur (16.16) couverte par un pixel à cette profondeur
constexpr int MAXSTEP=150;
constexpr s32 KH=1872;                           // 65536/(FOCAL*5/32) : une unité de hauteur vaut 5/32 de cellule

struct Camera{u32 x,y;s32 z;int yaw,horizon,roll;}; // x,y : 8.24 (256 cellules = tour complet) ; z : hauteur*16 ; roll : pente*256

struct March{                       // état d'une colonne pendant la marche (ordre connu de l'assembleur)
  u32 p,dp;                         // position (y 8.8 | x 8.8) et son pas
  s32 ht,sl;                        // hauteur du rayon du prochain pixel, variation par pas
  u16*pix;                          // prochain pixel à écrire
  const Step*st;u32 seed;
  s32 sea;                          // 16.16
  const u8*hm;                      // carte des hauteurs
  const u32*pal;u32 fogc;           // palette écartée et brume de la colonne
  u16*buf;                          // haut de la colonne
  u16*wtop;u16*wbot;                // zone d'eau courante
  u16*wtop2;u16*wbot2;              // zone d'eau précédente (devant une île)
  u32 water;u32 inv;u32 mask;s32 dsl; // dsl : KH*pas/2 (variation de pente par octet écrit)
  const u8*cm;                      // carte des couleurs
  const u8*mm;                      // carte grossière des maxima (0 : pas de saut)
  const Step*end;                   // usage interne de l'assembleur
  u16*wtop3;u16*wbot3;              // première zone d'eau, toujours gardée : c'est la plus grande
  u32 wfog,wpix;                    // dernier pixel d'eau calculé par l'assembleur
};
struct GlowJob{u16*pix;s32 n,dy,dx2,r2;const u8*tab;u32 col,mask;};
struct WaterJob{u16*dst;s32 n;const u16*src;s32 avail;const u8*off;u32 mask;};
struct SkyJob{u16*pix;s32 n;const u16*sky;const u32*zt;s32 dx,dy;u32 cx,cy;const u8*cloud;const u32*tp;u32 mask;};
#if defined(__arm__)&&!defined(VOUIVRE_C)
#define VOUIVRE_ASM 1
static_assert(__builtin_offsetof(March,dsl)==76&&__builtin_offsetof(March,cm)==80&&__builtin_offsetof(March,mm)==84&&__builtin_offsetof(March,end)==88&&__builtin_offsetof(March,wbot3)==96&&__builtin_offsetof(March,wpix)==104&&__builtin_offsetof(March,seed)==24&&sizeof(Step)==8&&sizeof(GlowJob)==32,"decalages de Hot.S");
extern "C"{
void vv_far(March*,const Step*) __attribute__((long_call));void vv_far_inv(March*,const Step*) __attribute__((long_call));
void vv_near(March*,const Step*) __attribute__((long_call));void vv_near_inv(March*,const Step*) __attribute__((long_call));void vv_sky(SkyJob*) __attribute__((long_call));void vv_glow(GlowJob*) __attribute__((long_call));void vv_water(WaterJob*) __attribute__((long_call));
}
#endif

struct Engine{
  const World*w;
  u32 pal[256];                     // palette du monde, écartée
  u16 sky[2][448];                  // dégradé tramé (octets inversés) ; indice = hauteur au-dessus de l'horizon + 32
  u32 cloudT[33];                   // teinte du nuage prémultipliée par son opacité
  u32 cloudZ[224];                  // distance du plafond nuageux, une valeur pour deux pixels
  u8 cloudOn;
  u16 haze[9][2][36];               // bas du ciel, doré par paliers en direction du soleil
  alignas(4) u16 nearBuf[SH];       // pixels de la zone proche avant reflets et panneaux
  March nearM;int nearC,nearHor,nearRow,nearBi; // zone proche de la colonne impaire voisine
  u8 clipBuf[MAXB];
  u16 palPool[NPAL][16];int np;     // palettes embrumées des panneaux opaques
  u8 speck[SW];                     // neige, braises, traits de vitesse : au plus un point par colonne (255 : aucun)
  u16 speckC;u8 speckH;
  alignas(32) Step st[MAXSTEP];int segEnd[NSEG];int nstep;
  u32 fogC,sunFogC,waterC,cloudC,cloudS,sunC;
  Camera cam;
  s32 fx,fy,rx,ry;                  // avant et droite, 2.14
  int sunX,sunY;                    // position de l'astre à l'écran
  u32 time;
  Bill b[MAXB];int nb;
  u8 order[MAXB];
  u8 act[MAXB];int na;              // panneaux présents dans la bande de 8 colonnes courante
  u32 wind;
  u8 lod;                           // 1 : zone proche calculée une colonne sur deux ; 3 : une sur quatre
  s8 ripple[64];                    // vaguelettes
  u8 refl[4][SH];                   // décalage du reflet selon la distance au rivage, 4 phases, par image
  u8 macro[2][1024];                // hauteur maximale autour de chaque bloc de 8x8 cellules (rayons 5 et 10)

  static u32 c32(const u8*c){return spread(rgb(c[0],c[1],c[2]));}
  void setWorld(const World*W){
    w=W;
    for(int m=0;m<8;m++)for(int s=0;s<32;s++){
      int c[3];
      for(int k=0;k<3;k++){
        int a=w->mat[m][k];
        int v=(a*w->shadowc[k]*(31-s)+a*w->lightc[k]*s)/(31*128);
        v=v*(10+s)/36;              // contraste
        c[k]=clampi(v,0,255);
      }
      pal[m<<5|s]=spread(rgb(c[0],c[1],c[2]));
    }
    fogC=c32(w->fog);sunFogC=c32(w->sunfog);waterC=c32(w->water);cloudC=c32(w->cloud);cloudS=c32(w->cloudsh);sunC=c32(w->sun);
    // dégradé du ciel : 5 couleurs clés, tramage 2x2
    static const u8 key[5]={150,88,46,18,0};
    static const s8 dit[2][2]={{-3,1},{3,-1}};
    for(int i=0;i<448;i++){
      int e=i<64?0:(i-64)/2;
      int k=0;while(k<3&&e<key[k+1])k++;
      int t=e>=key[0]?256:(e-key[k+1])*256/(key[k]-key[k+1]);
      for(int d=0;d<2;d++){int c[3];for(int q=0;q<3;q++){int v=(w->sky[k+1][q]*(256-t)+w->sky[k][q]*t)>>8;c[q]=clampi(v+dit[d][e&1]*(q==1?1:2)/2+ (q==1?2:3),0,255);}
        u32 q=spread(rgb(c[0],c[1],c[2]));if(e<14){int f=(14-e)*2;q=mix32(q,fogC,f>28?28:f);}sky[d][i]=pkS(q);}
    }
    for(int a=0;a<33;a++){int t=a>24?24:a;cloudT[a]=mix32(cloudC,cloudS,t)*(a>31?31:a);}
    for(int l=0;l<9;l++)for(int d=0;d<2;d++)for(int e=0;e<36;e++)
      haze[l][d][e]=pkS(mix32(sprS(sky[d][e+64]),mix32(fogC,sunFogC,l*4),l?(36-e)*30/36:0));
    cloudOn=w->cloudAmt>0;
    for(int i=0;i<224;i++)cloudZ[i]=CLOUDZ[i>127?127:i]*2;
    static const u8 cnt[NSEG]={28,32,32,24,16};
    int n=0;s32 z8=2*256;int end=w->fogEnd*307;              // vue 20 % plus loin
    for(int k=0;k<NSEG;k++){
      for(int i=0;i<cnt[k]&&z8<end;i++){
        z8+=64<<k;
        int f=(z8-end/6)*256/(end-end/6);if(f<0)f=0;if(f>256)f=256;
        f=(f*f/256*115+f*141)>>8;
        st[n].zk=(u32)(((s64)KH*z8)>>8);st[n].fog=(f*32+128)>>8;st[n].shift=k;st[n].z8=z8;n++;}
      segEnd[k]=n;}
    nstep=n;
    // maxima grossiers, en deux passes (colonnes puis lignes) pour rester sous 0,1 s
    static const u8 rad[2]={5,10};
    u8*tmp=(u8*)nearBuf;const u8 iv=w->inv?255:0;
    for(int k=0;k<2;k++)for(int Y=0;Y<32;Y++){
      int r=rad[k];memset(tmp,0,256);
      for(int y=Y*8-r;y<=Y*8+8+r;y++){const u8*row=HMAP+((y&255)<<8);for(int x=0;x<256;x++){u8 h=row[x]^iv;if(h>tmp[x])tmp[x]=h;}}
      for(int X=0;X<32;X++){int mx=w->sea<0?0:w->sea;for(int x=X*8-r;x<=X*8+8+r;x++)if(tmp[x&255]>mx)mx=tmp[x&255];macro[k][Y*32+X]=mx;}
    }
    for(int i=0;i<64;i++)ripple[i]=(isin(i*16)*2+isin(i*80+200)*2)>>10;
  }
  // hauteur brute du terrain
  int rawH(u32 x,u32 y)const{int h=HMAP[((y>>16)&0xFF00)|(x>>24)];return w->inv?255-h:h;}
  // hauteur du sol (*16), interpolée, eau comprise
  int ground(u32 x,u32 y)const{
    int u=(x>>16)&255,v=(y>>16)&255;u32 x1=x+(1u<<24),y1=y+(1u<<24);
    int a=rawH(x,y),b_=rawH(x1,y),c=rawH(x,y1),d=rawH(x1,y1);
    int h=((a*(256-u)+b_*u)*(256-v)+(c*(256-u)+d*u)*v)>>12;
    return h<w->sea*16?w->sea*16:h;
  }
  // projette un point ; renvoie faux s'il est derrière ou trop loin
  bool project(u32 x,u32 y,s32 z16,int&sx,int&sy,u32&depth)const{
    s32 dx=(s32)(x-cam.x)>>12,dy=(s32)(y-cam.y)>>12;    // 1/4096 cellule
    s32 f=((dx>>2)*(fx>>2)+(dy>>2)*(fy>>2))>>12;         // 1/1024 cellule
    if(f<1200)return false;
    s32 r=((dx>>2)*(rx>>2)+(dy>>2)*(ry>>2))>>12;
    depth=f;
    sx=SW/2+(r*FOCAL)/f;
    if(sx<-800||sx>1120)return false;
    s32 dz=cam.z-z16;                                    // hauteur*16
    sy=cam.horizon+(((sx-SW/2)*cam.roll)>>8)+(dz*(FOCAL*10))/f; // 1024*HSCALE/16
    return true;
  }
  void begin(const Camera&c,u32 t){
    cam=c;time=t;nb=0;np=0;
    fx=icos(c.yaw);fy=isin(c.yaw);rx=-fy;ry=fx;
    int da=((w->sunAz-c.yaw+512)&1023)-512;
    if(absi(da)<220){sunX=SW/2+(int)(isin(da)*FOCAL/icos(da));sunY=c.horizon+(((sunX-SW/2)*c.roll)>>8)-w->sunEl*2;}
    else{sunX=-999;sunY=0;}
    // lod 0 : toutes les colonnes calculées ; 1 : zone proche une sur deux (réglé par la plateforme)
    if(w->sea>=0)for(int f=0;f<4;f++){static const u8 ph[4]={0,23,41,10};for(int d=0;d<SH;d++){
      int o=d+(d>>2)-((ripple[(d*3+ph[f]+(t*3))&63]*(4+d))>>7);refl[f][d]=o<0?0:o>255?255:o;}}
  }
  // ajoute un panneau centré en (sx,sy), de taille wpx*hpx pixels
  Bill*bill(const Sprite*s,int sx,int sy,int wpx,int hpx,u32 z,u8 mode,u32 add,bool flip){
    if(nb>=MAXB||wpx<1||hpx<1||wpx>1020||hpx>600)return 0;
    int X=sx-wpx/2,Y=sy-hpx/2;
    if(X>=SW||X+wpx<=0||Y>=SH||Y+hpx<=0)return 0;
    Bill&q=b[nb];q.s=s;q.w=wpx;q.h=hpx;q.x=X;q.y=Y;q.z=z;q.mode=mode;q.add=add;q.flip=flip;
    q.sx=((u32)s->w<<16)/(u32)wpx;q.sy=((u32)s->h<<16)/(u32)hpx;
    u32 zz=z>>2;int lo=0,hi=nstep;while(lo<hi){int m=(lo+hi)/2;if(st[m].z8<zz)lo=m+1;else hi=m;}
    q.step=lo;q.fog=lo>=nstep?32:st[lo].fog;q.pal=0;
    if(mode==M_OPAQUE||mode==M_FLASH){
      if(q.fog>=31||np>=NPAL)return 0;            // entièrement dans la brume, ou plus de palette libre
      u16*pp=palPool[np++];q.pal=pp;
      for(int i=1;i<16;i++){u32 c=spread(s->pal[i]);if(mode==M_FLASH)c=mix32(c,MASK,14);pp[i]=pkS(mix32(c,fogC,q.fog));}
    }
    nb++;return &q;
  }
  void finish(){                    // trie les panneaux du plus proche au plus lointain
    for(int i=0;i<nb;i++){int j=i;while(j>0&&b[order[j-1]].z>b[i].z){order[j]=order[j-1];j--;}order[j]=i;}
  }
  void strip(int c0){               // prépare la liste des panneaux de la bande de 8 colonnes
    na=0;nearC=-1;for(int i=0;i<nb;i++){const Bill&q=b[order[i]];if(q.x<c0+8&&q.x+q.w>c0)act[na++]=order[i];}
  }
#ifdef VOUIVRE_ASM
  void near(March&m,const Step*end){if(m.inv)vv_near_inv(&m,end);else vv_near(&m,end);}
  void far(March&m,const Step*end){if(m.inv)vv_far_inv(&m,end);else vv_far(&m,end);}
  void skyRun(SkyJob&j){vv_sky(&j);}
  void glowRun(GlowJob&g){vv_glow(&g);}
  void waterRun(WaterJob&j){vv_water(&j);}
#else
  void near(March&m,const Step*end);
  void far(March&m,const Step*end);
  void skyRun(SkyJob&j);
  void glowRun(GlowJob&g);
  void waterRun(WaterJob&j);
#endif
  HOT void skyPart(int c,u16*buf,int top,int hor,s32 dx,s32 dy,int hz);
  HOT void night(int c,u16*buf,int top,int hor);
  HOT void water(int c,u16*buf,u16*t0,u16*b0);
  inline __attribute__((always_inline)) void keepNear(const u16*buf){
    int y=(nearRow+1)&~3;const u32*a=(const u32*)(buf+y);u32*d=(u32*)(nearBuf+y),*e=(u32*)(nearBuf+SH);
    while(d<e){d[0]=a[0];d[1]=a[1];d+=2;a+=2;}
  }
  HOT void column(int c,u16*buf);
  HOT void drawBill(const Bill&q,int c,u16*buf,int clip);
};

#ifndef VOUIVRE_ASM
// ---- Version C de référence des boucles de Hot.S (PC, navigateur) ----
// Remplit les pixels vus à cette profondeur. h : hauteur 16.16 du sol, col : couleur écartée avant brume.
static inline void fillPix(March&m,const Step*s,s32 h,u32 col){
  if(s->fog)col=mix32(col,m.fogc,s->fog);
  u16 px=pkS(col);s32 zk=(s32)s->zk;s32 ht=m.ht;u16*q=m.pix;
  do{if(q>=m.buf)*q=px;q--;ht+=zk;}while(ht<h);  // la console écrit aussi au-dessus de l'écran, dans une zone tampon
  m.sl+=(s32)(m.pix-q)*2*m.dsl;m.pix=q;m.ht=ht;
}
static inline void waterPix(March&m,const Step*s,s32 lim){
  if(m.pix+1!=m.wtop){if(!m.wbot3){m.wtop3=m.wtop2;m.wbot3=m.wbot2;}m.wtop2=m.wtop;m.wbot2=m.wbot;m.wbot=m.pix;}
  fillPix(m,s,lim,m.water);m.wtop=m.pix+1;
}
// saute un bloc de pas si le rayon passe au-dessus de tout le relief voisin
static inline bool skipBlock(March&m,int n){
  if(!m.mm)return false;
  s32 M=(s32)m.mm[((m.p>>27)<<5)|((m.p<<16)>>27)]<<16;
  if(M>=m.ht||M>=m.ht+m.sl*8)return false;
  m.p+=m.dp*n;m.ht+=m.sl*n;m.st+=n;return true;
}
// Zone proche : hauteur et lumière interpolées entre les quatre cellules voisines.
void Engine::near(March&m,const Step*end){
  const u8*hm=m.hm,*cm=m.cm;const u32 inv=m.inv;const s32 sea=m.sea;
  while(m.st<end){
    int n=(int)(end-m.st);if(n>8)n=8;
    if(skipBlock(m,n))continue;
    for(;n>0;n--){
      const Step*s=m.st;
      m.p+=m.dp;m.ht+=m.sl;u32 p=m.p;
      u32 id=((p>>16)&0xFF00)|((p>>8)&255);
      s32 a=hm[id]^inv,b_=hm[id+1]^inv,c=hm[id+256]^inv,d=hm[id+257]^inv;
      s32 u=p&255,v=(p>>16)&255;
      s32 h=a*65536+(b_-a)*256*u+v*((c-a)*256+u*(a-b_-c+d));
      m.st++;
      s32 cap=m.ht+340*(s32)s->zk;                 // au plus 170 pixels par pas
      if(h<=sea){if(sea>m.ht)waterPix(m,s,sea<cap?sea:cap);}
      else if(h>m.ht){
        s32 sa=cm[id]&31,sb=cm[id+1]&31,sc=cm[id+256]&31,sd=cm[id+257]&31;
        u32 sh=(u32)(sa*65536+(sb-sa)*256*u+v*((sc-sa)*256+u*(sa-sb-sc+sd)))>>16;
        u32 r=(m.seed^(u32)(((size_t)s)>>3))&3;    // choix tramé de la matière
        u32 uu=u+(r&1)*100,vv=v+(r>>1)*100;
        u32 mt=cm[id+(uu>164?1:0)+(vv>164?256:0)];
        fillPix(m,s,h<cap?h:cap,m.pal[(mt&0xE0)|sh]);
      }
      if(m.pix<m.buf)return;
    }
  }
}
// Zone lointaine : une cellule par échantillon.
void Engine::far(March&m,const Step*end){
  const u8*hm=m.hm;const u32 inv=m.inv;const s32 sea=m.sea;
  while(m.st<end){
    int n=(int)(end-m.st);if(n>8)n=8;
    if(skipBlock(m,n))continue;
    for(;n>0;n--){
      const Step*s=m.st;
      m.p+=m.dp;m.ht+=m.sl;m.st++;
      u32 id=((m.p>>16)&0xFF00)|((m.p>>8)&255);
      s32 h=(s32)(hm[id]^inv)<<16;
      if(h>m.ht||sea>m.ht){
        if(h<=sea)waterPix(m,s,sea);else fillPix(m,s,h,m.pal[m.cm[id]]);
        if(m.pix<m.buf)return;
      }
    }
  }
}
#endif

HOT void Engine::column(int c,u16*buf){
  int hor=cam.horizon+(((c-SW/2)*cam.roll)>>8);
  int off=((c*2-(SW-1))*(8192/7))>>5;               // décalage latéral 2.14 pour une unité de profondeur (1/FOCAL)
  s32 dx=fx+((rx*off)>>14),dy=fy+((ry*off)>>14);
  int sd=absi(c-sunX);u32 fogc=fogC;
  int hz=0;if(sd<192){fogc=mix32(fogC,sunFogC,((194-sd+(c&1))*171)>>10);hz=(196-sd+(c&1)*12)/24;if(hz>8)hz=8;} // brume teintée vers le soleil
  March m;
  s32 qx=dx>>2,qy=dy>>2;                          // 1/4096 de cellule par cellule de profondeur
  u32 cx=cam.x>>4,cy=cam.y>>4;                    // 8.20
  u32 X,Y;
  s32 hs=(s32)((hor*2-(2*SH-1))*KH)>>1;           // pente du rayon du pixel du bas, par cellule
  m.ht=(cam.z<<12)+hs*2;m.sl=hs>>2;m.dsl=KH>>3;m.pix=buf+SH-1;m.st=st;m.buf=buf;m.sea=(s32)w->sea<<16;m.hm=HMAP;m.cm=CMAP;m.seed=c*3;m.end=0;m.pal=pal;m.fogc=fogc;
  m.wtop=m.wbot=m.wtop2=m.wbot2=m.wtop3=m.wbot3=0;m.wfog=255;m.water=waterC;m.inv=w->inv?255:0;m.mask=MASK;
  u8*clips=clipBuf;int bi=0;int a0=0;
  int k=0;
  if((c&lod)!=lod&&nearC>c&&nearC-c<=lod){        // zone proche reprise de la voisine (sol très lisse)
    int dy=hor-nearHor;                           // l'inclinaison décale la voisine d'au plus un pixel
    const u16*src=nearBuf;const u16*ref=buf+(nearC-c)*SH;
    int r=nearRow,rr=r==SH-1?SH-1:clampi(r+dy,-1,SH-1); // rien à recopier si la voisine est vide
    if(rr<SH-1){
      int y0=rr+1,q0=y0-dy;if(q0<0)q0=0;          // recopie par mots de deux pixels
      const u16*a=src+q0;u16*d=buf+y0,*de=buf+SH;int n=SH-q0;if(n>de-d)n=(int)(de-d);
      if((((size_t)a^(size_t)d)&2)==0){if((size_t)d&2){*d++=*a++;n--;}
        const u32*A=(const u32*)a;u32*D=(u32*)d;for(;n>=8;n-=8,A+=4,D+=4){D[0]=A[0];D[1]=A[1];D[2]=A[2];D[3]=A[3];}
        a=(const u16*)A;d=(u16*)D;}
      for(;n>0;n--)*d++=*a++;
      while(d<de){*d=d[-1];d++;}
    }
    m.pix=buf+rr;bi=nearBi;
    if(dy)for(int i=0;i<bi;i++)clips[i]=clampi(clips[i]+dy,0,SH);
    #define MOVW(f) if(nearM.f){int y=(int)(nearM.f-ref)+dy;m.f=buf+clampi(y,0,SH-1);}
    MOVW(wtop)MOVW(wbot)MOVW(wtop2)MOVW(wbot2)MOVW(wtop3)MOVW(wbot3)
    #undef MOVW
    if(m.wtop&&nearM.wtop==ref+r+1)m.wtop=m.pix+1;
    k=2;a0=segEnd[1];m.st=st+a0;
    if(rr>=0&&a0<nstep){                          // état exact du rayon du pixel courant à cette profondeur
      s32 full=(s32)((hor*2-2*rr-1)*KH)>>1;
      m.sl=full>>1;m.dsl=KH>>2;                   // doublés à l'entrée de la tranche 2
      m.ht=(cam.z<<12)+(full>>3)*(s32)(st[a0-1].z8>>5);
    }
  }
  for(;k<NSEG&&m.pix>=buf;k++){
    int e=segEnd[k];if(a0>=e)break;
    // la position est recalculée à chaque tranche pour rester précise
    s32 px=(qx*(1<<k))>>6,py=(qy*(1<<k))>>6;      // 8.8 par pas de (1/4)<<k cellule
    s32 z8=st[a0].z8-(64<<k);
    X=cx+(u32)qx*(u32)z8;Y=cy+(u32)qy*(u32)z8;    // 8.20 : qx(1/4096)*z8(1/256)
    m.p=((Y>>12)<<16)|((X>>12)&0xFFFF);
    m.dp=((u32)py<<16)+(u32)px;
    if(k){m.sl*=2;m.dsl*=2;}
    m.mm=k<2?macro[0]:k==2?macro[1]:0;
    while(bi<na&&b[act[bi]].step<e){
      int t=b[act[bi]].step;
      if(t>a0&&m.pix>=buf){if(k<3)near(m,st+t);else far(m,st+t);a0=t;}
      int cl=(int)(m.pix-buf)+1;clips[bi++]=cl<0?0:cl;
    }
    if(m.pix>=buf){if(k<3)near(m,st+e);else far(m,st+e);}
    a0=e;
    if(k==1&&(c&lod)==lod){nearC=c;nearHor=hor;nearRow=(int)(m.pix-buf);if(nearRow<-1)nearRow=-1;nearBi=bi;nearM=m;keepNear(buf);}
  }
  if((c&lod)==lod&&nearC!=c){nearC=c;nearHor=hor;nearRow=-1;nearBi=bi;nearM=m;keepNear(buf);}
  int top=(int)(m.pix-buf)+1;if(top<0)top=0;
  while(bi<na)clips[bi++]=top;
  if(top>0)skyPart(c,buf,top,hor,dx,dy,hz);
  if(m.wbot){water(c,m.buf,m.wtop,m.wbot);if(m.wbot2)water(c,m.buf,m.wtop2,m.wbot2);if(m.wbot3)water(c,m.buf,m.wtop3,m.wbot3);}
  if(speck[c]!=255){int y=speck[c];for(int i=0;i<speckH&&y<SH;i++,y++)buf[y]=speckC;}
  for(int k=na-1;k>=0;k--){const Bill&q=b[act[k]];int dc=c-q.x;if(dc>=0&&dc<q.w)drawBill(q,c,buf,clips[k]);}
}
#ifndef VOUIVRE_ASM
void Engine::skyRun(SkyJob&j){
  u16*p=j.pix;const u16*sk=j.sky;const u32*z=j.zt;
  for(int n=j.n;n>0;n--){
    u32 zz=*z++;u32 x=j.cx+(u32)j.dx*zz,y=j.cy+(u32)j.dy*zz;
    u32 a=j.cloud[((y>>26)<<6)|(x>>26)];
    u16 c0=sk[0],c1=sk[1];sk+=2;
    if(a){c0=pkS((sprS(c0)*(32-a)+j.tp[a])>>5&MASK);c1=pkS((sprS(c1)*(32-a)+j.tp[a])>>5&MASK);}
    *p--=c0;*p--=c1;
  }
}
#endif
// Ciel : dégradé, plafond de nuages en perspective, halo de l'astre.
HOT void Engine::skyPart(int c,u16*buf,int top,int hor,s32 dx,s32 dy,int hz){
  const u16*sk=sky[c&1]+64;
  int e=hor-top+1,y=top-1;                        // e : hauteur au-dessus de l'horizon
  if(e<-63)e=-63;
  const u16*hzT=haze[hz][c&1];
  while(y>=0&&(e<36||(e&1))){buf[y--]=e<0?hzT[0]:e<36?hzT[e]:sk[e];e++;}
  if(y>=0){
    SkyJob j;j.pix=buf+y;j.n=(y+1)>>1;
    if(e+y>380)j.n=(380-e)>>1;                    // plafond de la table
    if(j.n>0){
      if(cloudOn){j.sky=sk+e;j.zt=cloudZ+(e>>1);j.dx=dx;j.dy=dy;j.cx=cam.x*2+wind;j.cy=cam.y*2;j.cloud=CLOUD;j.tp=cloudT;j.mask=MASK;skyRun(j);}
      else for(int i=0;i<j.n*2;i++)buf[y-i]=sk[e+i];
      y-=j.n*2;e+=j.n*2;
    }
    if(y==0&&cloudOn&&j.n>0){buf[0]=buf[1];y--;}   // dernière ligne isolée : même nuage que sa voisine
    while(y>=0){buf[y--]=sk[e>383?383:e];e++;}
  }
  if(w->flags&(W_STARS|W_AURORA))night(c,buf,top,hor);
  int ddx=c-sunX;ddx*=ddx;
  if(ddx<96*96){                                  // astre et halo, deux pixels par échantillon
    int y0=sunY-95,y1=sunY+96;if(y0<0)y0=0;if(y1>top)y1=top;
    if(y0<y1){GlowJob g;g.pix=buf+y0;g.n=(y1-y0)>>1;g.dy=y0-sunY;g.dx2=ddx+((c&1)<<7);g.r2=4*w->sunR*w->sunR+((c&1)<<7);g.tab=GLOW;g.col=sunC;g.mask=MASK;if(g.n>0)glowRun(g);}
  }
}
#ifndef VOUIVRE_ASM
void Engine::glowRun(GlowJob&g){
  u16*p=g.pix;int dy=g.dy;
  for(int n=g.n;n>0;n--,dy+=2,p+=2){
    s32 d2=g.dx2+dy*dy;u32 t=d2<g.r2?26:(d2>>7)<(s32)sizeof(GLOW)?g.tab[d2>>7]:0;   // bord de la table
    if(t){p[0]=pkS((sprS(p[0])*(32-t)+g.col*t)>>5&MASK);p[1]=pkS((sprS(p[1])*(32-t)+g.col*t)>>5&MASK);}
  }
}
#endif
// Nuit : rideaux d'aurore puis étoiles (une au plus par direction).
HOT void Engine::night(int c,u16*buf,int top,int hor){
  int a=cam.yaw+(((c-SW/2)*373)>>9);                // direction de la colonne, 1024 par tour
  if(w->flags&W_AURORA){
    int t=time;
    int w1=isin(a*5+t*3),w2=isin(a*11-t*5+300);
    int in=(isin(a*3+t*2)+isin(a*7-t*3))>>10;     // -32..32
    in=16+in/2+(w2>>12);
    if(in>2){
      if(in>26)in=26;
      int y=hor-44-((w1+w2)>>10);                 // bord inférieur du rideau
      // lueur additive, calculée pour deux pixels ; le ciel de nuit est assez sombre pour s'additionner sans saturer
      s32 k=8*in,dk=-(8*in)/5;const u32 GR=0x04A00806u,VI=0x02606010u;
      int i=0;
      for(;i<88&&y>=top;i+=2,y-=2)k=i<8?k+6*in:k+dk/2;
      for(;i<88&&y>0;i+=2,y-=2){
        int q=k>>5;if(q<=0&&i>8)break;
        u32 add=(((i<36?GR:VI)*(u32)q)>>5)&MASK;
        u16*p=buf+y;p[0]=pkS(sprS(p[0])+add);p[-1]=pkS(sprS(p[-1])+add);
        k=i<8?k+6*in:k+dk/2;
      }
    }
  }
  u32 h=(u32)(a&1023)*2654435761u;h^=h>>15;
  if(h&1){int y=hor-40-(int)((h>>8)&255);if(y>=0&&y<top){int t=8+((h>>20)&15)+(((time>>1)+(h>>4))&7);buf[y]=pkS(mix32(sprS(buf[y]),0x07C0F01Fu,t));}}
}
// Reflet du paysage dans l'eau : moyenne avec l'image retournée, déplacée par les vaguelettes.
HOT void Engine::water(int c,u16*buf,u16*t0,u16*b0){
  int avail=(int)(t0-buf);if(avail<=0)return;
  WaterJob j;j.dst=t0;j.n=(int)(b0-t0)+1;j.src=t0-1;j.avail=avail-1;j.off=refl[(c*5+(c>>2))&3];j.mask=0xF7DE;
  if(j.n>SH)j.n=SH;
  if(j.n>0)waterRun(j);
}
#ifndef VOUIVRE_ASM
void Engine::waterRun(WaterJob&j){
  for(int d=0;d<j.n;d++){
    int o=j.off[d];if(o>j.avail)o=j.avail;
    u32 a=j.dst[d],q=j.src[-o];a=((a&255)<<8)|(a>>8);q=((q&255)<<8)|(q>>8);
    j.dst[d]=swp((u16)((a&q)+(((a^q)&0xF7DE)>>1)));  // moyenne RGB565
  }
}
#endif
HOT void Engine::drawBill(const Bill&q,int c,u16*buf,int clip){
  const Sprite&s=*q.s;int sc=(int)(((u32)(c-q.x)*q.sx)>>16);if(q.flip)sc=s.w-1-sc;
  const u8*p=s.d+(s.d[sc*2]|s.d[sc*2+1]<<8);
  u32 st=p[0],ln=p[1];if(!ln)return;p+=2;
  if(clip>SH)clip=SH;
  const u32 step=q.sy;int y=q.y;u32 v=0;
  if(y<0){v=(u32)(-y)*step;y=0;}
  u32 a=st<<16,e=(st+ln)<<16;
  while(v<a){v+=step;y++;}                        // début de la partie non vide
  v-=a;e-=a;
  if(y>=clip||v>=e)return;
  u16*d=buf+y,*de=buf+clip;
  if(q.pal){
    const u16*pal=q.pal;
    if(step==65536){                              // taille native : le cas de la vouivre
      u32 i=v>>16;for(;d<de&&i<ln;d++,i++){u32 n=(i&1)?p[i>>1]>>4:p[i>>1]&15;if(n)*d=pal[n];}
    }else for(;d<de&&v<e;d++,v+=step){u32 i=v>>16,n=(i&1)?p[i>>1]>>4:p[i>>1]&15;if(n)*d=pal[n];}
  }else if(q.mode==M_ADD){
    u32 add=q.add;
    if(step<33000)for(;d+1<de&&v<e;d+=2,v+=step*2){ // agrandi : deux pixels par échantillon
      u32 i=v>>16,n=(i&1)?p[i>>1]>>4:p[i>>1]&15;
      if(n){u32 a2=((add*(n*2+1))>>5)&MASK;d[0]=pkS(addsat(sprS(d[0]),a2));d[1]=pkS(addsat(sprS(d[1]),a2));}
    }
    for(;d<de&&v<e;d++,v+=step){u32 i=v>>16,n=(i&1)?p[i>>1]>>4:p[i>>1]&15;
      if(n)*d=pkS(addsat(sprS(*d),((add*(n*2+1))>>5)&MASK));}
  }else{
    for(;d<de&&v<e;d++,v+=step){u32 i=v>>16,n=(i&1)?p[i>>1]>>4:p[i>>1]&15;
      if(n)*d=pkS((sprS(*d)*(32-n)>>5)&MASK);}
  }
}
}
