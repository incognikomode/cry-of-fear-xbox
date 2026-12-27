// Turns the fixed OpenGL pipeline state into shaders. Compiled ones are kept on disk, so each is only compiled once.
#include "shaders.h"
static std::string ship = "shaders", work = "shaders";
extern "C" void gl11_paths(const char *a, const char *b) { ship = a; work = b; CreateDirectoryA(b, 0); }
static const char *IO = "struct V{float4 p:SV_Position;float4 c:COLOR;float4 t0:TEXCOORD0;float4 t1:TEXCOORD1;float4 t2:TEXCOORD2;float4 t3:TEXCOORD3;float f:TEXCOORD4;};\n";
static std::string S(const char *f, ...) { char b[1024]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
std::string vsText(const VKey &k) {
    std::string s = IO; s.insert(s.size() - 3, k.clip ? "float2 cd:SV_ClipDistance0;" : "");
    s += "cbuffer T:register(b0){float4x4 MVP,MV,P;float4x4 TM[4];float4 TG[16];float4 cc;float4 ct[4];float4 rs[4];float4 cp[2];};\n";
    if (k.prog == 1) s += "cbuffer U:register(b1){float4 bones[384];float4 ambient,addlight,lightdir,lambert,numdl;float4 dlorg[4],dlspot[4],dlcolor[4];float4 mesh,stscale;};\n";
    if (k.prog == 2) s += "cbuffer U:register(b1){float4 lightorg,spot;float4 tg2[4];float4 tg3;};\n";
    s += "V main(float4 pos:POSITION"; if (k.arr & 2) s += ",float4 col:COLOR"; for (int i = 0; i < UNITS; i++) if (k.arr >> (A_TC0 + i) & 1) s += S(",float4 tc%d:TEXCOORD%d", i, i);
    if (k.prog == 1) s += ",float4 norm:ATTR0,float2 st:ATTR1"; if (k.prog == 2) s += ",float3 norm:ATTR0,float3 tans:ATTR1,float3 tant:ATTR2";
    s += "){V o;precise float4 q;float4 wp=float4(pos.xyz,1);\n"; if (k.prog != 1) s += "wp=pos;";
    if (k.prog == 1) s += "int vb=int(pos.w)*3;wp=float4(dot(bones[vb],wp),dot(bones[vb+1],wp),dot(bones[vb+2],wp),1);\n";
    s += "q=mul(MVP,wp);float4 ep=mul(MV,wp);\n";                       // one expression for every shader: later passes compare for equal depth
    s += "o.p=float4(q.x,-q.y,(q.z+q.w)*0.5,q.w);o.f=abs(ep.z);\n"; if (k.clip) s += "o.cd=float2(dot(cp[0],ep),dot(cp[1],ep));\n";
    s += k.arr & 2 ? "o.c=saturate(col);\n" : "o.c=saturate(cc);\n";
    for (int i = 0; i < UNITS; i++) {
        if (!(k.on >> i & 1)) { s += S("o.t%d=0;", i); continue; }
        s += S("float4 g%d=%s;", i, k.arr >> (A_TC0 + i) & 1 ? S("tc%d", i).c_str() : S("ct[%d]", i).c_str());
        if (k.prog == 1 && i == 0) s += "g0=float4(st*stscale.xy,0,1);";
        if (k.prog == 2 && i == 0) s += "float3 l=lightorg.xyz-pos.xyz;g0=float4(dot(tans,l),dot(tant,l),dot(norm,l),1);";
        if (k.prog == 2 && i == 2) s += "g2=float4(dot(tg2[0],pos),dot(tg2[1],pos),dot(tg2[2],pos),spot.x>0.5?dot(tg2[3],pos):g2.w);";
        if (k.prog == 2 && i == 3) s += "if(spot.x>0.5)g3.x=dot(tg3,pos);";
        for (int c = 0; c < 4; c++) if (k.gen >> (i * 4 + c) & 1) s += S("g%d.%c=dot(TG[%d],%s);", i, "xyzw"[c], i * 4 + c, k.genobj >> (i * 4 + c) & 1 ? "wp" : "ep");
        s += k.tm >> i & 1 && !(k.prog == 2 && i == 0) ? S("o.t%d=mul(TM[%d],g%d)", i, i, i) : S("o.t%d=g%d", i, i); s += k.rect >> i & 1 ? S("*rs[%d];\n", i) : ";\n";
    }
    if (k.prog == 1) s += R"(float3 il;
if(mesh.x>1.5)il=mesh.y;else{ if(mesh.x>0.5)il=ambient.xyz+0.8*addlight.xyz;else{int nb=int(norm.w)*3;
float3 n=float3(dot(bones[nb].xyz,norm.xyz),dot(bones[nb+1].xyz,norm.xyz),dot(bones[nb+2].xyz,norm.xyz));float lc=min(dot(n,lightdir.xyz),1);il=ambient.xyz+addlight.xyz;lc=(lc+(lambert.x-1))/lambert.x;
if(lc>0)il-=lc*addlight.xyz;il=max(il,0);float3 bone=float3(bones[nb].w,bones[nb+1].w,bones[nb+2].w);
[loop]for(int i=0;i<int(numdl.x);i++){float3 d=bone-dlorg[i].xyz;float ds=dot(d,d),at=max(1-ds/dlorg[i].w,0);if(ds>0)d*=1/sqrt(ds);
if(dlspot[i].w<1.5){float cn=dot(dlspot[i].xyz,d);at=cn<dlspot[i].w?0:at*(cn-dlspot[i].w)/(1-dlspot[i].w);}
float c=-dot(n,d)*at;if(c>0)il+=c*dlcolor[i].xyz;}}
float m=max(il.x,max(il.y,il.z));if(m>1)il*=1/m;il/=mesh.z;}o.c=saturate(float4(il,mesh.w));
)";
    return s + "return o;}\n";
}
static std::string src(int s, int unit, int op, bool alpha) {   // one combiner argument
    std::string v = s == 0 ? S("T%d", unit) : s == 1 ? S("ec[%d]", unit) : s == 2 ? "v.c" : s == 3 ? "r" : S("T%d", s - 4);
    const char *f = alpha ? (op & 1 ? "(1-%s.a)" : "%s.a") : op == 0 ? "%s.rgb" : op == 1 ? "(1-%s.rgb)" : op == 2 ? "%s.aaa" : "(1-%s.aaa)"; return S(f, v.c_str());
}
static std::string comb(int f, const std::string *a, bool alpha) {
    const char *h = alpha ? "0.5" : "float3(0.5,0.5,0.5)";
    switch (f) { case 0: return a[0]; case 1: return a[0] + "*" + a[1]; case 2: return a[0] + "+" + a[1]; case 3: return a[0] + "+" + a[1] + "-" + h; case 4: return a[0] + "*" + a[2] + "+" + a[1] + "*(1-" + a[2] + ")"; case 5: return a[0] + "-" + a[1];
    default: return "(4*dot(" + a[0] + "-0.5," + a[1] + "-0.5)).xxx"; }
}
std::string psText(const PKey &k) {
    std::string s = IO; s += "cbuffer C:register(b0){float4 ec[4];float4 fc;float4 fp;float4 ar;};\n"; static const char *ty[] = {"", "Texture2D", "Texture2D", "Texture2D", "Texture3D", "TextureCube"};
    for (int i = 0; i < UNITS; i++) if (k.u[i].target) s += S("%s x%d:register(t%d);SamplerState s%d:register(s%d);\n", ty[k.u[i].target], i, i, i, i);
    s += "float4 main(V v):SV_Target{float4 r=v.c;\n";
    for (int i = 0; i < UNITS; i++) if (k.u[i].target) { auto &u = k.u[i]; std::string c = S("v.t%d", i), w = u.proj ? "/" + c + ".w" : "";
        c += u.target == TGT_CUBE ? ".xyz" : u.target == TGT_3D ? ".xyz" + w : ".xy" + w; s += S("float4 T%d=x%d.Sample(s%d,%s);\n", i, i, i, c.c_str()); }
    if (k.fp == 1) s += "float3 e=T0.rgb*2-1,l=T1.rgb*2-1;float sd=saturate(dot(e,l));sd=pow(max(sd,1e-6),4);r=saturate(float4(T2.rgb*T3.rgb,T3.a)*sd);\n";
    else if (k.fp == 2) s += "float3 h=normalize(v.t0.xyz)+(T1.rgb*2-1);h=normalize(h);float3 n=T0.rgb*2-1;float sd=pow(max(saturate(dot(n,h)),1e-6),16);r=saturate(T2*sd)*T3;\n";
    else for (int i = 0; i < UNITS; i++) if (k.u[i].target) { auto &u = k.u[i]; std::string t = S("T%d", i), rgb, a = u.alpha ? "r.a*" + t + ".a" : "r.a";
        switch (u.mode) {
        case 0: rgb = u.color ? "r.rgb*" + t + ".rgb" : "r.rgb"; break;
        case 1: rgb = u.color ? t + ".rgb" : "r.rgb"; a = u.alpha ? t + ".a" : "r.a"; break;
        case 2: rgb = "lerp(r.rgb," + t + ".rgb," + t + ".a)"; a = "r.a"; break;
        case 3: rgb = u.color ? "r.rgb+" + t + ".rgb" : "r.rgb"; break;
        case 4: rgb = u.color ? S("lerp(r.rgb,ec[%d].rgb,T%d.rgb)", i, i) : "r.rgb"; break;
        default: { std::string x[3], y[3]; for (int j = 0; j < 3; j++) x[j] = src(u.srgb[j], i, u.orgb[j], false), y[j] = src(u.sa[j], i, u.oa[j], true);
            rgb = "(" + comb(u.crgb, x, false) + ")"; a = "(" + comb(u.ca, y, true) + ")"; if (u.scrgb > 1) rgb += S("*%d", u.scrgb); if (u.sca > 1) a += S("*%d", u.sca); if (u.crgb == 7) a = rgb + ".x"; } }
        s += "r=saturate(float4(" + rgb + "," + a + "));\n"; }
    static const char *af[] = {"", "true", "r.a<ar.x", "r.a==ar.x", "r.a<=ar.x", "r.a>ar.x", "r.a!=ar.x", "r.a>=ar.x"};
    if (k.afunc > 1) s += S("if(!(%s))discard;\n", af[k.afunc]); else if (k.afunc == 1) s += "discard;\n";
    if (k.fog) s += S("float f=saturate(%s);r.rgb=lerp(fc.rgb,r.rgb,f);\n", k.fog == 1 ? "(fp.y-v.f)*fp.z" : k.fog == 2 ? "exp(-fp.x*v.f)" : "exp(-fp.x*fp.x*v.f*v.f)");
    return s + "return r;}\n";
}
bool compileShader(const std::string &t, const char *model, std::vector<uint8_t> &out) {
    uint64_t h = 1469598103934665603ull; for (char c : t + model) h = (h ^ (uint8_t)c) * 1099511628211ull;
    for (auto &d : {work, ship}) if (FILE *f = fopen((d + S("/%016llx.cso", h)).c_str(), "rb")) { fseek(f, 0, SEEK_END); out.resize(ftell(f)); rewind(f); size_t n = fread(out.data(), 1, out.size(), f); fclose(f); if (n && n == out.size()) return true; }
    ID3DBlob *b = 0, *e = 0; if (FAILED(D3DCompile(t.data(), t.size(), 0, 0, 0, "main", model, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b, &e))) { glog("shader error: %s\n%s\n", e ? (char *)e->GetBufferPointer() : "?", t.c_str()); if (e) e->Release(); return false; }
    out.assign((uint8_t *)b->GetBufferPointer(), (uint8_t *)b->GetBufferPointer() + b->GetBufferSize()); b->Release(); if (e) e->Release();
    CreateDirectoryA(work.c_str(), 0); if (FILE *f = fopen((work + S("/%016llx.cso", h)).c_str(), "wb")) fwrite(out.data(), 1, out.size(), f), fclose(f); glog("compiled shader %016llx (%s)\n", h, model); return true;
}
