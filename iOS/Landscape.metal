#include <metal_stdlib>
using namespace metal;

struct Frame {
    float4x4 vp,lightVP;
    float4 eye,right,up,forward,sun,light,params;
};
struct Vertex {packed_float3 point,normal,tint;};
struct Tree {float4 base,variation;};
struct Raster {
    float4 position [[position]];
    float3 world,normal,tint;
};
vertex Raster terrainVS(uint i [[vertex_id]],device const Vertex* vertices [[buffer(0)]],
                       constant Frame& f [[buffer(1)]]) {
    Vertex v=vertices[i];
    float3 p=float3(v.point);
    return {f.vp*float4(p,1),p,float3(v.normal),float3(v.tint)};
}
vertex Raster forestVS(uint i [[vertex_id]],uint j [[instance_id]],device const Vertex* vertices [[buffer(0)]],
                      constant Frame& f [[buffer(1)]],device const Tree* trees [[buffer(2)]]) {
    Tree t=trees[j];
    Vertex v=vertices[i];
    float2 a=t.variation.xy;
    float2x2 rot=float2x2(a,float2(-a.y,a.x));
    float3 localPos=float3(v.point);
    localPos.xz=rot*localPos.xz*t.variation.w;
    float3 p=t.base.xyz+localPos*t.base.w;
    float3 normal=float3(v.normal);
    normal.xz=rot*normal.xz/t.variation.w;
    return {f.vp*float4(p,1),p,normalize(normal),float3(v.tint)*t.variation.z};
}
struct Sky {float4 position [[position]];float2 uv;};
vertex Sky skyVS(uint i [[vertex_id]]){
    float2 p=float2(i==1?3.0:-1.0,i==2?3.0:-1.0);
    return {float4(p,1,1),p};
}
float3 horizon(constant Frame& f) {
    float warmth=1.0-smoothstep(.0,.38,abs(f.sun.y));
    return mix(float3(.055,.099,.178),mix(float3(.74,.865,.945),float3(1,.60,.32),warmth),f.sun.w);
}
float3 skyColor(float3 d,constant Frame& f) {
    float3 zenith=mix(float3(.008,.018,.06),float3(.16,.49,.82),f.sun.w);
    float3 c=mix(horizon(f),zenith,pow(saturate(d.y),.52));
    float cosSun=saturate(dot(d,f.sun.xyz));
    c+=float3(1,.78,.42)*(.34*pow(cosSun,50.0)+smoothstep(.99973,.99987,cosSun))*f.sun.w;
    c+=float3(.67,.79,.92)*smoothstep(.99978,.99992,saturate(dot(d,-f.sun.xyz)))*(1-f.sun.w);
    return c;
}
fragment float4 skyFS(Sky in [[stage_in]],constant Frame& f [[buffer(1)]]){
    float3 d=normalize(f.forward.xyz+in.uv.x*f.right.xyz+in.uv.y*f.up.xyz);
    return float4(skyColor(d,f),1);
}
float visibility(float3 p,float3 n,constant Frame& f,depth2d<float> shadowTex) {
    if(f.params.z==0)return 1;
    float3 l=(f.lightVP*float4(p+n*f.light.w,1)).xyz;
    float2 uv=l.xy*float2(.5,-.5)+.5;
    float edge=max(abs(l.x),abs(l.y));
    if(edge>=1)return 1;
    constexpr sampler cmp(coord::normalized,address::clamp_to_edge,filter::linear,compare_func::less_equal);
    float s=shadowTex.sample_compare(cmp,uv,l.z-.00007);
    return mix(s,1.0,smoothstep(.89,1.0,edge));
}
float3 haze(float3 c,float3 p,constant Frame& f){
    float d=distance(p,f.eye.xyz);
    float amount=1-exp(-d*d*.000000092);
    return mix(c,horizon(f),amount*.91);
}
fragment float4 terrainFS(Raster in [[stage_in]],constant Frame& f [[buffer(1)]],
                           depth2d<float> shadowTex [[texture(0)]]) {
    if(f.params.y<0 && in.world.y<-.05)discard_fragment();
    float3 n=normalize(in.normal);
    float lit=saturate(dot(n,f.light.xyz))*visibility(in.world,n,f,shadowTex);
    float3 ambient=mix(float3(.14,.205,.36),float3(.57,.64,.72),f.sun.w);
    float3 direct=mix(float3(.125,.188,.26),mix(float3(1,.52,.27),float3(.72,.655,.52),
                       smoothstep(.06,.62,f.sun.y)),f.sun.w);
    float3 c=in.tint*(ambient*(.84+.16*n.y)+direct*lit);
    return float4(haze(c,in.world,f),1);
}
fragment float4 waterFS(Raster in [[stage_in]],constant Frame& f [[buffer(1)]],
                         depth2d<float> shadowTex [[texture(0)]],texture2d<float> mirror [[texture(1)]]) {
    float t=f.params.x;
    float2 q=in.world.xz;
    float2 wave=float2(sin(dot(q,float2(.24,.13))+t*1.58)+.46*sin(q.y*.66-t*1.95),
                       cos(dot(q,float2(.09,-.37))+t*1.72)+.4*sin(q.x*.82+t*2.6));
    float3 n=normalize(float3(wave.x*.042,1,wave.y*.04));
    float3 v=normalize(f.eye.xyz-in.world);
    float3 ray=reflect(-v,n);
    float3 reflected=skyColor(ray,f);
    if(f.params.w>0){
        constexpr sampler s(coord::normalized,address::clamp_to_edge,filter::linear);
        float4 h=f.vp*float4(in.world,1);
        float2 uv=h.xy/h.w*float2(.5,-.5)+.5;
        reflected=mirror.sample(s,uv+wave*.0035).rgb;
    }
    float3 bed=mix(float3(.32,.698,.631),float3(.034,.32,.43),smoothstep(0.,7.,in.tint.x));
    float sunlit=visibility(in.world,float3(0,1,0),f,shadowTex);
    float shine=pow(saturate(dot(ray,f.light.xyz)),220.0)*sunlit;
    float3 c=bed*(.19+.81*f.sun.w)*(.66+.34*sunlit);
    c=mix(c,reflected,.235+.68*pow(saturate(1-dot(v,n)),3.0));
    c+=float3(1,.902,.684)*shine*(.25+.72*f.sun.w);
    return float4(haze(c,in.world,f),1);
}
