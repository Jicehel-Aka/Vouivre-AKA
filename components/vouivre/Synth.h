// VOUIVRE - petit synthétiseur : trois voix musicales, une basse, un bruiteur et deux voix d'effets.
// sample() est appelé par l'interruption audio (16000 Hz) ; le séquenceur avance tout seul.
#pragma once
#include <stdint.h>
#include "Music.h"
namespace V{
enum Fx{FX_SHOT,FX_HIT,FX_BLAST,FX_HURT,FX_RING,FX_PURIFY,FX_MOVE,FX_OK,FX_ROAR,FX_BOOST,FX_HEAL};
struct Voice{uint32_t ph,inc;int32_t vol;uint32_t duty;};   // duty : seuil sur la phase 32 bits
struct FxV{uint32_t ph,inc;int32_t vol;uint32_t noise;int32_t dinc;int16_t dec;uint16_t n;};
struct Synth{
  Voice v[4];                                     // mélodie, contrechant, arpège, basse
  uint32_t lfsr;int32_t cnt;int32_t drum;uint32_t dph,dinc;int32_t dk; // batterie : drum = amplitude courante
  FxV f[2];int16_t dec[4];int16_t dv,dd;
  uint8_t row,pos;const Song*song;volatile const Song*next;volatile uint8_t want;
  volatile uint8_t fq;                            // effet demandé (0 : aucun)
  uint8_t volume;uint8_t tickN;uint16_t rows;
  void init(){for(int i=0;i<4;i++){v[i].ph=v[i].inc=0;v[i].vol=0;dec[i]=0;v[i].duty=0x80000000u;}for(int i=0;i<2;i++){f[i].n=0;f[i].vol=0;f[i].noise=0;f[i].ph=f[i].inc=0;f[i].dinc=0;f[i].dec=0;}
    lfsr=0xACE1u;dv=dd=0;dk=0;drum=0;dph=dinc=0;cnt=1;row=0;pos=0;song=0;next=0;want=0;fq=0;volume=5;tickN=0;rows=0;}
  void play(const Song*s){next=s;want=1;}
  void fx(int id){fq=(uint8_t)(id+1);}
  static uint32_t inc(int n){                     // note MIDI -> incrément de phase 32 bits
    int o=n/12,k=n%12;return NOTEINC[k]>>(10-o);}
  void startFx(int id){
    static const struct{int16_t n0;int16_t slide;uint8_t noise,len;uint8_t vol;}T[]={
      {76,-900,0,10,46},{50,-200,1,5,44},{38,-90,1,46,90},{45,-260,1,22,80},{84,500,0,14,52},{64,330,0,60,64},{70,0,0,3,34},{76,420,0,9,46},{34,-20,1,70,96},{52,160,1,26,40},{72,260,0,24,50}};
    const auto&t=T[id];FxV&q=f[(id==FX_SHOT||id==FX_HIT||id==FX_MOVE)?0:1];
    uint32_t i=inc(t.n0);q.inc=i;q.dinc=((int32_t)(i>>12)*t.slide)>>8;q.noise=t.noise;q.n=t.len;q.vol=t.vol;q.dec=(t.vol*4)/(t.len?t.len:1);q.ph=0;q.vol<<=2;
  }
  __attribute__((noinline)) void tick(){                                    // 75 fois par seconde environ
    if(want){song=(const Song*)next;want=0;row=pos=0;tickN=0;for(int i=0;i<4;i++)v[i].vol=0;}
    if(fq){int id=fq-1;fq=0;startFx(id);}
    for(int i=0;i<2;i++){FxV&q=f[i];if(q.n){q.n--;q.inc+=(uint32_t)q.dinc*4;q.vol-=q.dec;if(q.vol<0||!q.n){q.vol=0;q.n=0;}}}
    for(int i=0;i<4;i++){Voice&q=v[i];q.vol-=dec[i];if(q.vol<0)q.vol=0;}
    dv-=dd;if(dv<0)dv=0;drum=dv>>4;if(dk==1)dinc-=dinc>>3;
    if(!song)return;
    if(tickN==0){
      const uint8_t*o=song->order+pos*5;
      for(int i=0;i<4;i++){
        int n=song->pat[o[i]][row];
        if(n==1){dec[i]=60;}                    // étouffé
        else if(n>1){Voice&q=v[i];q.inc=inc(n);q.vol=song->vol[i]<<6;dec[i]=song->dec[i];q.duty=(uint32_t)song->duty[i]<<24;}
      }
      int d=song->pat[o[4]][row];
      if(d==2){dk=1;dv=70<<4;dd=90;dinc=inc(46);}
      else if(d==3){dk=2;dv=46<<4;dd=70;}
      else if(d==4){dk=3;dv=20<<4;dd=80;}
      if(++row>=32){row=0;if(++pos>=song->len)pos=song->loop;}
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
