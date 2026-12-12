// core_test <in.raw> <out.raw> <sr> events: t:param=value ...   (params: dry sub2 sub1 up1 up2 filter attack detune tight out freeze release fzlevel; plain units)
#include "OctavusCore.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>
int main(int argc, char** a)
{
    FILE* f = fopen(a[1], "rb"); std::vector<float> in; float x; while (fread(&x, 4, 1, f) == 1) in.push_back(x); fclose(f);
    double sr = atof(a[3]); octcore::Params p; octcore::Engine e; e.prepare(sr);
    struct Ev { double t; char k[16]; float v; }; std::vector<Ev> ev;
    for (int i = 4; i < argc; ++i) { Ev q; if (sscanf(a[i], "%lf:%15[a-z0-9]=%f", &q.t, q.k, &q.v) == 3) ev.push_back(q); }
    std::vector<float> out(in.size()); const int B = 128;
    for (size_t pos = 0; pos + B <= in.size(); pos += B)
    {
        double t = pos / sr;
        for (auto& q : ev) if (q.t <= t && q.t > t - B / sr - 1e-9)
        {
            const char* k = q.k; float v = q.v;
            if (!strcmp(k,"dry")) p.dry=v; else if(!strcmp(k,"sub2")) p.sub2=v; else if(!strcmp(k,"sub1")) p.sub1=v; else if(!strcmp(k,"up1")) p.up1=v;
            else if(!strcmp(k,"up2")) p.up2=v; else if(!strcmp(k,"filter")) p.filterHz=v; else if(!strcmp(k,"attack")) p.attack=v; else if(!strcmp(k,"detune")) p.detune=v;
            else if(!strcmp(k,"tight")) p.tight=v>0.5f; else if(!strcmp(k,"out")) p.outDb=v; else if(!strcmp(k,"freeze")) p.freeze=v>0.5f;
            else if(!strcmp(k,"release")) p.releaseMs=v; else if(!strcmp(k,"fzlevel")) p.fzLevel=v;
        }
        e.process(&in[pos], &in[pos], &out[pos], &out[pos], B, p);
    }
    FILE* o = fopen(a[2], "wb"); fwrite(out.data(), 4, out.size(), o); fclose(o);
}
