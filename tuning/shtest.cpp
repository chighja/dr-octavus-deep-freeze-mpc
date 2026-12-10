#include "octave_shifter.h"
#include <cstdio>
#include <vector>
#include <complex>
int main(int argc,char**argv){
  double sr=44100; double ratio=atof(argv[1]); int tight=atoi(argv[2]); int mode=atoi(argv[3]);
  oct::Shifter s; s.setRatio((float)ratio); s.setTight(tight); s.reset();
  int n=44100*2; std::vector<float> y(n);
  for(int i=0;i<n;i++){ double t=i/sr; double x;
    if(mode==0) x=0.5*sin(2*M_PI*220*t);
    else if(mode==1){ x=0; for(int h=1;h<=12;h++) x+=sin(2*M_PI*220*h*t)/h*0.3; }   // saw-ish lead
    else { double fs[3]={261.63,329.63,392.0}; x=0; for(double f:fs) for(int h=1;h<=6;h++) x+=sin(2*M_PI*f*h*t)/(h*h)*0.2; } // chord
    y[i]=s.process((float)x); }
  fwrite(y.data(),4,n,stdout);
}
