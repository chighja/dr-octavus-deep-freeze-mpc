import numpy as np, subprocess, sys
def run(r,t,m):
    b=subprocess.run(["/tmp/shtest",str(r),str(t),str(m)],capture_output=True).stdout
    return np.frombuffer(b,dtype=np.float32).astype(float)
sr=44100
tests=[(0.5,"sine220",0,[110]),(0.25,"sine220",0,[55]),(2.0,"sine220",0,[440]),(4.0,"sine220",0,[880]),
       (0.5,"saw220",1,[110]),(2.0,"saw220",1,[440]),(0.5,"chord",2,[130.8,164.8,196.0]),(2.0,"chord",2,[523.3,659.3,784.0])]
for tight in (0,1):
  print("mode","tight" if tight else "smooth")
  for r,name,m,f0s in tests:
    y=run(r,tight,m)[int(0.5*sr):]; y=y*np.hanning(len(y)); S=np.abs(np.fft.rfft(y,1<<17))**2; fr=np.fft.rfftfreq(1<<17,1/sr)
    tot=S[(fr>20)].sum(); mask=np.zeros(len(fr),bool)
    for f0 in f0s:
        for h in range(1,60):
            mask|=np.abs(fr-f0*h)<f0*0.02+2.5
    peak=fr[np.argmax(S)]
    print("  r=%.2f %-8s peak %.1f Hz (expect %s)  energy on harmonic comb %.1f%%  residual %.1f dB"%(r,name,peak,f0s[0]*(1 if m<2 else 1),100*S[mask&(fr>20)].sum()/tot,10*np.log10(max(1e-12,1-S[mask&(fr>20)].sum()/tot))))
