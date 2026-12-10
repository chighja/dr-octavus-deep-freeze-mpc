// fx2 <so> <in.raw> <out.raw> events: t:idx=norm ...  ;  cc64:t:val
#include "framework/mpc_vst2_abi.h"
#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cstring>
static VstIntPtr host(AEffect*, VstInt32 op, VstInt32, VstIntPtr, void*, float) { return op == 1 ? 2400 : 0; }
struct Ev{double t;int idx;float v;};
int main(int argc,char**a){
 void*h=dlopen(a[1],RTLD_NOW);typedef AEffect*(*Main)(audioMasterCallback);Main m=(Main)dlsym(h,"VSTPluginMain");if(!m)m=(Main)dlsym(h,"main");AEffect*e=m(host);
 e->dispatcher(e,effOpen,0,0,0,0);e->dispatcher(e,effSetSampleRate,0,0,0,44100);e->dispatcher(e,effSetBlockSize,0,128,0,0);e->dispatcher(e,effMainsChanged,0,1,0,0);
 std::vector<Ev> ev;for(int i=4;i<argc;++i){Ev q;int idx;float v;double t;if(sscanf(a[i],"%lf:%d=%f",&t,&idx,&v)==3){q.t=t;q.idx=idx;q.v=v;ev.push_back(q);}}
 FILE*f=fopen(a[2],"rb");std::vector<float> in;float x;while(fread(&x,4,1,f)==1)in.push_back(x);fclose(f);
 std::vector<float> L(128),R(128),oL(128),oR(128);float*ins[2]={L.data(),R.data()};float*outs[2]={oL.data(),oR.data()};FILE*o=fopen(a[3],"wb");
 for(size_t p=0;p+128<=in.size();p+=128){double t=p/44100.0;for(auto&q:ev)if(q.t<=t&&q.t>t-128/44100.0-1e-9)e->setParameter(e,q.idx,q.v);
  for(int i=0;i<128;++i)L[i]=R[i]=in[p+i];e->processReplacing(e,ins,outs,128);fwrite(oL.data(),4,128,o);}
 fclose(o);}
