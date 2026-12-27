/* every key at three pressures: loudness (dB, ear-weighted) and the time until it speaks (-6 dB, ms) */
#include "../dsp/reeds.h"
#include <cstdio>
int main(){ static wb::Reeds q; q.prepare(48000);
 for(int k=28;k<=88;k+=3){ printf("%d ",k); for(float p:{.25f,.55f,.9f}){ wb::Bellows b; b.prepare(q,48000); b.push(p); std::vector<float> o; float z=0,zz=0; b.noteOn(k,.6f); for(int s=0;s<96000;s+=16){ float L[16]={},R[16]={}; b.run(L,R,16); for(int i=0;i<16;++i){ float x=.5f*(L[i]+R[i]); z+=.019f*(x-z); x-=z; zz+=.019f*(x-zz); o.push_back(x-zz);} }
  double r=0; for(size_t i=48000;i<96000;++i) r+=o[i]*o[i]; r=sqrt(r/48000); int t=0; for(int s=0;s<48000;s+=240){ double w=0; for(int i=0;i<960;++i) w+=o[s+i]*o[s+i]; if(sqrt(w/960)>r*.5){ t=s/48+10; break; } } printf("| %5.1f dB %3d ms %.2f ",20*log10(r),t,b.keys[0].r[0].e); } puts(""); } }
