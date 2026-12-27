#include <metal_stdlib>
#include "../Core/CityLighting.h"
#include "../Core/Signal.h"
using namespace metal;

struct Frame {
    float4x4 vp,lightVP;
    float4 eye,right,up,forward,sun,light,params,weather,season;
    float quality[24];
};
struct Vertex {packed_float3 point,normal,tint;};
struct Tree {float4 base,variation;};
struct Raster {
    float4 position [[position]];
    float3 world,normal,tint;
    float land;
};
vertex Raster terrainVS(uint i [[vertex_id]],device const Vertex* vertices [[buffer(0)]],
                       constant Frame& f [[buffer(1)]]) {
    Vertex v=vertices[i];
    float3 p=float3(v.point);
    return {f.vp*float4(p,1),p,float3(v.normal),float3(v.tint),1.0};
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
    float gust=sin(dot(t.base.xz,float2(.045,.018))+f.params.x*1.7);
    p.xz+=float2(.032,.009)*(.55+f.season.y*.065)*gust*max(0.f,p.y-t.base.y)*f.quality[4];
    float crown=saturate((p.y-t.base.y)*.18);
    float fleck=sin(dot(localPos.xz,float2(2.2,3.1))+gust);
    p.xz+=float2(.055,-.032)*fleck*crown*f.quality[4];
    float3 normal=float3(v.normal);
    normal.xz=rot*normal.xz/t.variation.w;
    return {f.vp*float4(p,1),p,normalize(normal),mix(float3(v.tint),float3(.56,.28,.08),smoothstep(.62,.78,f.season.x)*(1-smoothstep(.78,.93,f.season.x))*.73)*t.variation.z*(.77+.27*crown+.06*fleck),0.0};
}
struct Sky {float4 position [[position]];float2 uv;};
vertex Sky skyVS(uint i [[vertex_id]]){
    float2 p=float2(i==1?3.0:-1.0,i==2?3.0:-1.0);
    return {float4(p,1,1),p};
}
float grit(float2 x){
    float3 a=fract(float3(x.xyx)*float3(.1031,.11369,.13787));
    a+=dot(a,a.yzx+19.19);
    return fract((a.x+a.y)*a.z);
}
float grain(float2 uv){
    float2 q=floor(uv),s=fract(uv);
    s=s*s*(3-2*s);
    return mix(mix(grit(q),grit(q+float2(1,0)),s.x),
               mix(grit(q+float2(0,1)),grit(q+1),s.x),s.y)-.5;
}
float3 horizon(constant Frame& f) {
    float warmth=1.0-smoothstep(.0,.38,abs(f.sun.y));
    return mix(float3(.055,.099,.178),mix(float3(.74,.865,.945),float3(1,.60,.32),warmth),f.sun.w);
}
float3 skyColor(float3 d,constant Frame& f) {
    float3 zenith=mix(float3(.008,.018,.06),float3(.16,.49,.82),f.sun.w);
    float3 c=mix(horizon(f),zenith,pow(saturate(d.y),.52));
    float cosSun=saturate(dot(d,f.sun.xyz));
    float twilight=(1.-smoothstep(.02,.36,abs(f.sun.y)))*smoothstep(-.18,.05,f.sun.y);
    c+=float3(.57,.18,.065)*twilight*exp(-abs(d.y)*6.)*(.26+.74*cosSun);
    c+=float3(1,.78,.42)*(.34*pow(cosSun,50.0)+smoothstep(.99973,.99987,cosSun))*f.sun.w;
    c+=float3(.67,.79,.92)*smoothstep(.99978,.99992,saturate(dot(d,-f.sun.xyz)))*(1-f.sun.w);
    return c;
}
fragment float4 skyFS(Sky in [[stage_in]],constant Frame& f [[buffer(1)]]){
    float3 d=normalize(f.forward.xyz+in.uv.x*f.right.xyz+in.uv.y*f.up.xyz);
    float3 sky=skyColor(d,f);
    if(d.y>.012 && f.quality[5]>.001){
        float2 uv=d.xz/(d.y+.11);
        float2 p=uv*2.7+float2(-.008,.003)*f.params.x*(.4+f.season.y*.1);
        float vapor=grain(p)+.53*grain(p*2.35)+.25*grain(p*5.6);
        float cover=smoothstep(.22-f.quality[5]*.46,.46,vapor)*smoothstep(.012,.22,d.y);
        float3 cloud=mix(float3(.075,.102,.164),float3(1,.95,.89),f.sun.w);
        float billow=grain(p*4.1+float2(.023,-.014)*f.params.x);
        float rimLight=(1.-cover)*pow(saturate(dot(d,f.sun.xyz)),9.)*f.sun.w;
        cloud*=.85+.21*billow+.14*cover;
        cloud+=float3(.87,.68,.45)*rimLight;
        sky=mix(sky,cloud*(.84+.24*vapor),saturate((cover+.53*f.weather.x)*f.weather.x*1.25));
    }
    float stars=grit(floor(d.xz/(.25+d.y*d.y)*410));
    sky+=step(.998,stars)*smoothstep(.06,.3,d.y)*(1-f.sun.w)*f.quality[6];
    float flash=f.season.z*(1-smoothstep(.0,.13,fmod(f.params.x,9.0)));
    return float4(sky*(1-.28*f.weather.x)+float3(.58,.65,.79)*flash,1);
}
float visibility(float3 p,float3 n,constant Frame& f,depth2d<float> shadowTex) {
    if(f.params.z==0)return 1;
    float3 l=(f.lightVP*float4(p+n*f.light.w,1)).xyz;
    float2 uv=l.xy*float2(.5,-.5)+.5;
    float edge=max(abs(l.x),abs(l.y));
    if(edge>=1)return 1;
    constexpr sampler cmp(coord::normalized,address::clamp_to_edge,filter::linear,compare_func::less_equal);
    float s=shadowTex.sample_compare(cmp,uv,l.z-.00007);
    if(f.quality[7]>.35&&f.params.z>1){
        float r=(.35+f.quality[7]*1.6)/float(shadowTex.get_width());
        float z=l.z-.00007;
        s=(s*2+shadowTex.sample_compare(cmp,uv+float2(r,0),z)+shadowTex.sample_compare(cmp,uv-float2(r,0),z)
             +shadowTex.sample_compare(cmp,uv+float2(0,r),z)+shadowTex.sample_compare(cmp,uv-float2(0,r),z))/6;
    }
    if(f.quality[7]>.78&&f.params.z>1&&s>.01&&s<.99){
        float2 delta=float2(1.18,1.18)/float(shadowTex.get_width());
        float2 diag=delta*float2(1.,-1.);
        float z=l.z-.00007;
        s=.6*s+.1*(shadowTex.sample_compare(cmp,uv+delta,z)+shadowTex.sample_compare(cmp,uv-delta,z)
            +shadowTex.sample_compare(cmp,uv+diag,z)+shadowTex.sample_compare(cmp,uv-diag,z));
    }
    s=mix(1.f,s,.35+.65*f.quality[8]);
    return mix(s,1.0,smoothstep(.89,1.0,edge));
}
float3 haze(float3 c,float3 p,constant Frame& f){
    float d=distance(p,f.eye.xyz);
    float amount=1-exp(-d*d*(.00000014+f.weather.w*.000011)*f.quality[9]);
    float mist=exp(-max(0.f,p.y)*.013)*f.weather.w*f.quality[9];
    float3 air=horizon(f)+float3(.15,.108,.064)*pow(saturate(dot(normalize(p-f.eye.xyz),f.sun.xyz)),8.)*f.sun.w;
    float3 rgb=mix(c*(1-.23*f.weather.x*f.season.w),air,saturate(amount*(.83+.21*mist)));
    float y=dot(rgb,float3(.2126,.7152,.0722));
    rgb=mix(float3(y),rgb,.45+f.quality[10]*1.1);
    rgb*=.76+.48*f.quality[11];
    return max(float3(0),rgb/(1.+max(float3(0),rgb-.7)*(.68*f.quality[12])));
}
fragment float4 terrainFS(Raster in [[stage_in]],constant Frame& f [[buffer(1)]],
                           depth2d<float> shadowTex [[texture(0)]],texture2d<float> mouths [[texture(2)]],constant uchar* deposits [[buffer(4)]],texture2d<float> mineral [[texture(3)]],sampler detailSampler [[sampler(0)]]) {
    constexpr sampler cut(coord::normalized,address::clamp_to_edge,filter::linear);
    if(in.land>.5&&mouths.sample(cut,in.world.xz/4096+.5).r>.54)discard_fragment();
    if(f.params.y<0 && in.world.y<-.05)discard_fragment();
    float3 n=normalize(in.normal);
    float4 stone=mineral.sample(detailSampler,in.world.xz/19.f);
    if(in.land>.5)n=normalize(n+float3(stone.x-.5,0,stone.y-.5)*(.78*f.quality[13]));
    float lit=saturate(dot(n,f.light.xyz))*visibility(in.world,n,f,shadowTex);
    float3 ambient=mix(float3(.14,.205,.36),float3(.57,.64,.72),f.sun.w);
    float3 direct=mix(float3(.125,.188,.26),mix(float3(1,.52,.27),float3(.72,.655,.52),
                       smoothstep(.06,.62,f.sun.y)),f.sun.w);
    float3 c=in.tint*(ambient*(.84+.16*n.y)+direct*lit);
    if(in.land>.5 && f.quality[13]>0.){
        float2 p=in.world.xz;
        float slope=1-saturate(n.y);
        float clumps=grain(p*.37)+.5*grain(p*1.98);
        float loose=grit(floor(p*16))-.5;
        float small=1-smoothstep(40.,220.,distance(in.world,f.eye.xyz));
        c*=.81+.22*stone.w;
        c*=1+f.quality[13]*(.22*clumps+.29*loose*small);
        float rock=smoothstep(.15,.55,slope+.13*clumps);
        c=mix(c,c*float3(1.13,.97,.89),rock*f.quality[14]);
        float meadow=(1.-rock)*smoothstep(1.,3.,in.world.y)*small*f.quality[13];
        float grass=sin(p.x*8.+clumps*4.5)*cos(p.y*11.-loose);
        c+=float3(.035,.057,.017)*grass*meadow*(.15+.85*f.sun.w);
        float bank=1-smoothstep(.15,2.4,in.world.y+.48*clumps);
        float3 shore=mix(float3(.23,.204,.144),float3(.73,.625,.414),smoothstep(.05,1.5,in.world.y));
        c=mix(c,shore*(ambient+direct*lit)*(.68+.3*stone.w),bank*f.quality[15]*.83);
        float strata=sin(in.world.y*4.7+clumps*3.+p.x*.13);
        c*=1.+small*(rock*.105*strata*f.quality[14]+(1.-rock)*(1.-bank)*clumps*float3(.12,.18,.05));
    }
    if(f.up.w>0 && in.land>.5){
        uint2 cellIndex=uint2(clamp((in.world.xz+2048.0f)/128.0f,float2(0.0f),float2(31.0f)));
        float v=float(deposits[cellIndex.x+32*cellIndex.y])/255.0;
        c=mix(c*.44,mix(float3(.12,.46,.54),float3(1,.75,.13),v),v>0?f.up.w:0.);
    }
    if(f.forward.w>0&&in.land>.5){
        float2 gridDist=abs(fract(in.world.xz/8+.5)-.5)*8;
        float2 footprint=max(fwidth(in.world.xz),float2(.03));
        float2 lines=1-smoothstep(float2(0),footprint*1.25,gridDist);
        float strength=max(lines.x,lines.y)*(1-smoothstep(.65,2.4,max(footprint.x,footprint.y)));
        c=mix(c,float3(.61,.98,.84),strength*.39);
    }
    if(f.up.w<=0)c=mix(c,float3(.79,.86,.92)*(.42+.58*f.sun.w),f.weather.z*saturate(in.normal.y+.12)*.88);
    return float4(haze(c,in.world,f),f.eye.w<0?.32:1.0);
}
fragment float4 waterFS(Raster in [[stage_in]],constant Frame& f [[buffer(1)]],
                         depth2d<float> shadowTex [[texture(0)]],texture2d<float> mirror [[texture(1)]]) {
    float t=f.params.x;
    float2 q=in.world.xz;
    float2 wave=float2(sin(dot(q,float2(.24,.13))+t*1.58)+.46*sin(q.y*.66-t*1.95),
                       cos(dot(q,float2(.09,-.37))+t*1.72)+.4*sin(q.x*.82+t*2.6));
    float swell=sin(dot(q,float2(.51,.26))-t*1.66);
    float chop=cos(dot(q,float2(.41,-.91))+t*2.35);
    wave+=float2(chop,swell)*(.13+.01*f.season.y);
    wave*=.25+1.12*f.quality[16];
    float3 n=normalize(float3(wave.x*.042,1,wave.y*.04));
    float3 v=normalize(f.eye.xyz-in.world);
    float3 ray=reflect(-v,n);
    float3 reflected=skyColor(ray,f);
    if(f.params.w>0){
        constexpr sampler s(coord::normalized,address::clamp_to_edge,filter::linear);
        float4 h=f.vp*float4(in.world,1);
        float2 uv=h.xy/h.w*float2(.5,-.5)+.5;
        reflected=mirror.sample(s,uv+wave*.006*f.quality[17]).rgb;
    }
    float3 bed=mix(float3(.32,.698,.631),float3(.034,.32,.43),smoothstep(0.,7.,in.tint.x));
    float sunlit=visibility(in.world,float3(0,1,0),f,shadowTex);
    float shine=pow(saturate(dot(ray,f.light.xyz)),220.0)*sunlit;
    float3 c=bed*(.19+.81*f.sun.w)*(.66+.34*sunlit);
    float ripple=sin(q.x*2.36+wave.y+t)*cos(q.y*2.13-wave.x-t*.73);
    c+=float3(.12,.18,.14)*smoothstep(.52,.99,ripple)*(1.-smoothstep(.1,4.,in.tint.x))*sunlit*f.sun.w*f.quality[16];
    c=mix(c,reflected,.235+.68*pow(saturate(1-dot(v,n)),3.0));
    float foam=(1.0-smoothstep(.03,1.75,in.tint.x))*smoothstep(-.2,.9,wave.x*.6+wave.y*.5);
    c=mix(c,float3(.72,.93,.91)*(.28+.72*f.sun.w),.81*foam*f.quality[18]);
    float glitter=pow(saturate(dot(ray,f.light.xyz)),45.)*saturate(.38+.62*chop*swell);
    c+=float3(.27,.21,.12)*glitter*sunlit*f.sun.w*f.quality[19];
    c+=float3(1,.902,.684)*shine*(.25+.72*f.sun.w)*f.quality[19]*1.6;
    return float4(haze(c,in.world,f),f.eye.w<0?.24:1.0);
}

// Mirrors ca::road::PaveVertex, 56 bytes with no SIMD padding.
struct PaveVertex {packed_float3 p,n; packed_float4 tag,section;};
struct Street {
    float4 pos [[position]];
    float3 p,n;
    float4 tag,section;
};
vertex Street streetVS(uint i [[vertex_id]],device const PaveVertex *v [[buffer(0)]],
                       constant Frame &f [[buffer(1)]]){
    float3 p=float3(v[i].p);
    return {f.vp*float4(p,1),p,float3(v[i].n),float4(v[i].tag),float4(v[i].section)};
}
float paint(float dist,float width,float aa){
    return 1-smoothstep(width-aa,width+aa,abs(dist));
}
fragment float4 streetFS(Street in [[stage_in]],constant Frame &f [[buffer(1)]],
                          depth2d<float> sm [[texture(0)]],device const float4 *lights [[buffer(2)]],
                          constant float4 &traffic [[buffer(3)]],texture2d<float> mineral [[texture(3)]],sampler detailSampler [[sampler(0)]]){
    float x=in.tag.x,y=in.tag.y,a=abs(x);
    int mat=int(in.tag.z+.5),type=int(in.tag.w+.5);
    float w=in.section.x,m=in.section.y,lane=in.section.z;
    float2 uv=in.tag.xy;
    float aa=clamp(fwidth(x)*.56,.018,.43);
    float pixel=max(fwidth(x),fwidth(y));
    float2 worldUV=in.p.xz;
    float g=grain(worldUV*.7)*.055+grain(worldUV*4)*.07*(1-smoothstep(.1,.5,pixel))
           +grit(floor(worldUV*23))*.093*(1-smoothstep(.025,.16,pixel));
    float3 asphalt=type>=4?float3(.165,.19,.217):float3(.21,.229,.245);
    float3 base=asphalt;
    float3 chalk=float3(.95,.942,.86);
    float period=(a-m)/lane;
    float seam=abs(fract(period+.5)-.5)*lane;
    float wheel=abs(fract(period)-.5);
    if(mat==0||mat==7){
        if(type==7){
            base=float3(.635,.454,.287)+g*1.4;
            if(mat==0)base-=.11*exp(-60*powr(abs(wheel-.265),2.0));
        }else if(type==8){
            base=float3(.765,.658,.514);
            if(mat==0){
                float2 tile=abs(fract(uv*float2(2,1.4)+.5)-.5);
                base-=.14*paint(min(tile.x,tile.y),.033,aa);
            }
        }else if(mat==0){
            base-=.027*exp(-75*powr(abs(wheel-.24),2.0));
            float dash=1-smoothstep(2.0,2.0+aa,abs(fract((y+2)/10)-.5)*10);
            float shoulder=smoothstep(w-.93,w-.14,a);
            base*=1.-.17*shoulder;
            base+=float3(.032,.028,.021)*shoulder*grain(worldUV*4.2);
            float marks=paint(seam,.088,aa)*dash*step(.45,a-m)*step(.4,w-a);
            marks=max(marks,paint(w-a-.18,.095,aa));
            if(type==3){
                float ay=fract((y+10)/22)*22-11;
                float ax=abs(a-lane*.5);
                float head=step(-.05,ay)*step(ay,1.65)*step(ax,(1.65-ay)*.45);
                float stem=step(-1.9,ay)*step(ay,.12)*paint(ax,.13,aa);
                marks=max(marks,max(head,stem));
            }
            base=mix(base,chalk,marks);
            if(type!=3){
                float centerLine=m>0?m+.14:(type==0?0:.16);
                base=mix(base,float3(1,.774,.30),paint(a-centerLine,.084,aa));
            }
        }
    }else if(mat==1)base=float3(.70,.70,.668)-.13*paint(fract(y*.7)-.5,.027,aa);
    else if(mat==2){
        float2 tile=abs(fract(uv*float2(1.35,.82)+.5)-.5);
        base=float3(.599,.584,.544)-.13*paint(min(tile.x,tile.y),.024,aa);
    }else if(mat==3)base=type==7?float3(.47,.33,.20):(type==8?float3(.415,.36,.32):float3(.302,.31,.314));
    else if(mat==4)base=m>.8?float3(.268,.457,.204):float3(.52,.51,.47);
    else if(mat==5)base=float3(.225,.248,.262);
    else if(mat==6||mat==10)base=chalk;
    else if(mat==11||mat==12)base=float3(.55,.555,.545);
    else if(mat==13)base=float3(.95,.123,.07);
    else if(mat==14)base=float3(1,.74,.085);
    if(mat==12&&f.eye.w<0)discard_fragment();
    float3 n=normalize(in.n);
    float4 aggregate=mineral.sample(detailSampler,worldUV/12.f);
    if(mat<=4){
        n=normalize(n+.55*float3(aggregate.x-.5,0,aggregate.y-.5));
        base*=.7+.35*aggregate.w;
    }
    float lit=saturate(dot(n,f.light.xyz))*visibility(in.p,n,f,sm);
    float3 ambient=mix(float3(.16,.226,.34),float3(.615,.664,.722),f.sun.w);
    float3 beam=mix(float3(.12,.16,.215),float3(.71,.633,.49),f.sun.w);
    float3 color=(base+g)*(ambient+beam*lit);
    if(mat==0&&type<7){
        float wear=grain(worldUV*1.18)*.055;
        float patch=1-smoothstep(.0,.032,abs(fract(dot(worldUV,float2(.032,.038))+grain(worldUV*.33)*.02)-.5));
        color+=(wear-patch*.048)*(.22+.78*f.sun.w)*1.6*f.quality[20];
        float ring=length(float2(a-m-lane*.38,fract(y/44.)*44.-22.));
        float closeUp=1-smoothstep(.04,.18,pixel);
        color=mix(color,float3(.11,.125,.13)*(.25+.75*f.sun.w),closeUp*(1-smoothstep(.32,.33+aa,ring)));
        color+=.09*closeUp*paint(abs(ring-.25),.016,aa)*f.sun.w;
    }
    if(mat>=15&&mat<=20){
        int signal=(mat-15)%3;
        int phaseIndex=traffic.x<0?-1:roadAspect(traffic.x,(mat-15)/3);
        float3 lamp=signal==0?float3(1,.07,.02):(signal==1?float3(1,.65,.03):float3(.01,1,.43));
        color=lamp*(signal==phaseIndex?2.45:.075);
    }
    if((mat<=4||mat==7||mat==10)&&f.sun.w<.999){
        int2 bin=clamp(int2((in.p.xz+2048.)/32.),int2(0),int2(127));
        float4 range=lights[bin.y*128+bin.x];
        float power=0;
        for(int j=0;j<int(range.y);j++){
            float4 source=lights[int(range.x)+j];
            float3 delta=in.p-source.xyz;delta.y*=2.5;
            power+=lampFalloff(dot(delta,delta),source.w);
        }
        color+=(base+.15)*float3(1,.775,.477)*(1-f.sun.w)*1.42*(1-exp(-power*1.6));
    }
    if(traffic.y>=0&&(mat==0||mat==7)){
        float h=traffic.y;
        float3 loadColor=h<.24?float3(.15,.87,.38):h<.49?float3(.98,.82,.16):h<.74?float3(1,.43,.07):h<.94?float3(1,.12,.105):float3(.49,.015,.027);
        color=mix(color,loadColor,.69);
    }
    if(mat==10)color+=.14*(1-f.sun.w);
    if(mat==6)color=mix(color,float3(1.35,1.18,.72),saturate((1-f.sun.w)*traffic.z));
    if(in.section.w!=0){
        float3 accent=in.section.w<0?float3(1,.212,.14):float3(.1,1,.37);
        color=mix(color,accent,(mat==8||mat==9||a>=w-.22)?.87:.37);
        if(mat==8&&length(uv)<.60)color=float3(.06,.115,.174);
    }
    float alpha=(in.section.w!=0&&mat!=8&&mat!=9)?.67:1.0;
    if(f.eye.w<0&&in.section.w==0)color=mix(color,float3(.22,.67,.88),.18);
    if((mat==0||mat==7)&&traffic.y<0&&in.section.w==0){
        float puddle=smoothstep(.04,.31,grain(in.p.xz*.19));
        float shimmer=pow(1-saturate(normalize(f.eye.xyz-in.p).y),3.);
        color=mix(color,color*.61+horizon(f)*(.06+.55*shimmer*puddle),f.weather.y);
        float3 wetRay=reflect(normalize(in.p-f.eye.xyz),float3(0,1,0));
        color+=float3(.45,.39,.32)*pow(saturate(dot(wetRay,f.light.xyz)),62.)*puddle*f.weather.y*f.sun.w;
        color=mix(color,float3(.72,.79,.85)*(.4+.6*f.sun.w),traffic.w*(.76+.15*puddle));
    }
    return float4(haze(color,in.p,f),alpha);
}

struct LotData {float4 basis,tint,h0,h1,options;};
struct ParcelRaster {
    float4 position [[position]];
    float2 uv;
    float4 tint;
    float3 flags;
};
vertex ParcelRaster parcelVS(uint vid [[vertex_id]],uint iid [[instance_id]],
                           device const LotData *lots [[buffer(0)]],constant Frame &f [[buffer(1)]]){
    LotData lot=lots[iid];
    const uint corners[6]={0,1,3,3,1,4};
    uint cell=vid/6;
    uint index=(cell%2)+(cell/2)*3+corners[vid%6];
    float2 uv=float2(index%3,index/3)*.5;
    float2 axis=lot.basis.zw;
    float2 cellOffset=(uv-.5)*8.0;
    float2 p=lot.basis.xy+cellOffset.x*axis+cellOffset.y*float2(-axis.y,axis.x);
    float y=index==8?lot.options.x:(index<4?lot.h0[index%4]:lot.h1[index%4]);
    return {f.vp*float4(p.x,y,p.y,1),uv,lot.tint,lot.options.yzw};
}
fragment float4 parcelFS(ParcelRaster in [[stage_in]]){
    float2 extent=min(in.uv,1.0-in.uv);
    float aa=clamp(max(fwidth(in.uv.x),fwidth(in.uv.y)),.004,.25);
    float rim=1-smoothstep(.018,.043+aa,min(extent.x,extent.y));
    float4 c=in.tint;
    if(in.flags.z==11.0)c.rgb=mix(float3(.14,.52,.98),float3(.22,.88,.45),smoothstep(.46,.54,in.uv.y));
    if(in.flags.x>.5){
        c.rgb=mix(c.rgb,float3(1),rim*.94);
        if(in.flags.z<0){
            float x=min(abs(in.uv.x-in.uv.y),abs(in.uv.x+in.uv.y-1.0));
            c.rgb=mix(c.rgb,float3(1,.89,.81),1-smoothstep(.02,.04+aa,x));
        }
    }else if(in.flags.y>.5){
        c.rgb=mix(c.rgb,float3(.91,1,.98),.64*rim);c.a=max(c.a,rim*.98);
    }
    return c;
}

struct CityVertex {packed_float3 p,n;};
struct CityPart {float4 base,scale,tint,detail;};
struct CityRaster {
    float4 position [[position]];
    float3 world,n;
    float2 uv,span;
    float4 tint,detail;
};
vertex CityRaster cityVS(uint i [[vertex_id]],uint j [[instance_id]],
    device const CityVertex *mesh [[buffer(0)]],constant Frame &f [[buffer(1)]],
    device const CityPart *parts [[buffer(3)]]){
    CityPart a=parts[j];
    float3 x=float3(a.base.w,0,a.scale.w),z=float3(-x.z,0,x.x);
    float3 v=float3(mesh[i].p)*a.scale.xyz;
    float3 p=a.base.xyz+x*v.x+z*v.z+float3(0,v.y,0);
    float3 normal=float3(mesh[i].n)/a.scale.xyz;
    float3 n=normalize(x*normal.x+z*normal.z+float3(0,normal.y,0));
    bool side=abs(mesh[i].n.x)>.5,cap=abs(mesh[i].n.y)>.65;
    float2 span=float2(side?a.scale.z:a.scale.x,cap?a.scale.z:a.scale.y);
    float2 uv=float2(side?v.z:v.x,cap?v.z:v.y)+span*float2(.5,cap?.5:0.);
    return {f.vp*float4(p,1),p,n,uv,span,a.tint,a.detail};
}
float cityNoise(float2 cell){
    float3 h=fract(cell.xyx*float3(.1031,.103,.0973));
    h+=dot(h,h.yzx+33.33);
    return fract((h.x+h.y)*h.z);
}
fragment float4 cityFS(CityRaster in [[stage_in]],constant Frame &f [[buffer(1)]],
                        depth2d<float> shadowTex [[texture(0)]],texture2d<float> mineral [[texture(3)]],sampler detailSampler [[sampler(0)]]){
    if(f.params.y<0&&in.world.y<0)discard_fragment();
    float3 n=normalize(in.n),view=normalize(f.eye.xyz-in.world);
    float2 uv=in.uv;
    float aa=clamp(max(fwidth(uv.x),fwidth(uv.y)),.005,1.0);
    float nearFade=1-smoothstep(.035,.42,aa);
    int m=int(in.tint.w+.5);float style=in.detail.y,seed=in.detail.z;
    float night=1-f.sun.w;
    float3 base=in.tint.rgb,glow=float3(0);
    if(m==20){
        float3 ray=reflect(-view,n);
        float rim=powr(saturate(1.-abs(dot(n,view))),3.);
        base=mix(base,skyColor(ray,f),(.035+.26*rim)*smoothstep(-.3,.4,ray.y));
        glow+=float3(.73,.68,.56)*pow(saturate(dot(ray,f.light.xyz)),96.)*f.sun.w;
    }
    if(m==19)return float4(base*(.72+.28*abs(n.y)),1.);
    if(m==17||m==18)glow=base*(m==18?1.55:.26+1.65*night);
    float grain=cityNoise(floor(uv*25)+seed)-.5;
    float2 grid=uv/max(in.span,float2(.001));
    bool vertical=abs(n.y)<.45;
    if(m==1){
        float2 brick=uv*float2(2.6,6.4);
        brick.x+=.5*fmod(floor(brick.y),2.);
        float mortar=step(min(fract(brick.x),fract(brick.y)),.083);
        base*=1+.21*nearFade*(cityNoise(floor(brick))-.5);
        base=mix(base,float3(.67,.61,.52),nearFade*mortar*.62);
    }else if(m==3){
        base*=float3(.96,.83,.68);
        base+=nearFade*(.09*sin(uv.y*36+sin(uv.x*3)*.64)-.105*step(fract(uv.y*4.4),.075));
    }else if(m==5){
        float2 tile=uv*float2(3.6,4.4);tile.x+=.5*fmod(floor(tile.y),2.);
        base*=1+nearFade*(.11*cos(tile.x*6.283)-.19*step(fract(tile.y),.11)+.08*cityNoise(floor(tile)));
    }else if(m==8||m==2||m==15){
        base+=nearFade*(.105*grain+.036*(cityNoise(floor(uv*2))-.5)-.064*step(min(fract(uv.x/2),fract(uv.y/1.6)),.013));
    }else if(m==9||m==13){
        base*=1+.12*sin(uv.x*28)*nearFade;
        base+=.15*powr(saturate(dot(n,normalize(view+f.light.xyz))),12.);
    }else if(m==16||m==10){
        base+=nearFade*(.133*grain+.065*cityNoise(floor(uv*7)));
        if(m==16)base*=.91+.09*sin(uv.x*3.);
    }else if(m==14&&n.y>.5){
        float stripe=min(fract(uv.x/2.48)*2.48,abs(uv.y-.29));
        base=mix(base,float3(.96,.93,.78),1-smoothstep(.069,.069+aa,stripe));
    }
    float glass=0;float2 pane=float2(0);
    if(vertical&&in.detail.x>0){
        float bays=max(1.,round(in.span.x/(m==4?1.58:2.34+.34*style)));
        float2 projected=grid*float2(bays,in.detail.x);
        float2 offset=abs(fract(projected)-.5);
        pane=floor(projected);
        bool big=m==4||m==12;
        float2 limit=big?float2(.452,.448):float2(.253+.029*style,m==9?.12:.29);
        float2 gap=(offset-limit)*in.span/float2(bays,in.detail.x);
        float dist=max(gap.x,gap.y);
        glass=1-smoothstep(-aa*.45,aa*.55,dist);
        float rim=1-smoothstep(.04,.105+aa,abs(dist));
        base=mix(base,float3(.74,.71,.64),rim*.84*nearFade);
        float frame=1-smoothstep(.025,.048+aa,offset.x*in.span.x/bays);
        glass*=1-.92*frame*nearFade;
        base=mix(base,float3(.63,.663,.67),frame*nearFade);
        if(m==12)base*=.6;
    }
    float4 relief=mineral.sample(detailSampler,uv/11.f);
    if(m==1||m==2||m==8||m==9||m==15){
        float3 t=abs(n.y)<.98?normalize(cross(float3(0,1,0),n)):float3(1,0,0);
        n=normalize(n+(t*(relief.x-.5)+cross(n,t)*(relief.y-.5))*.44*nearFade*(1-glass));
        base*=1+nearFade*(relief.w-.94)*.5;
    }
    if(m==6)glass=vertical?1.:0.;
    if(m==11&&vertical){
        float2 edge=abs(grid-.5);
        glass=step(edge.x,.395)*step(edge.y,.39)*step(.035,edge.x);
        if(length((grid-float2(.64,.44))*in.span)<.057)base=float3(.95,.74,.29);
    }
    if(glass>.001){
        float3 r=reflect(-view,n);
        float fresnel=powr(saturate(1.-abs(dot(n,view))),3.);
        float3 reflected=mix(float3(.088,.16,.18),skyColor(r,f),smoothstep(-.22,.24,r.y));
        float skyBand=smoothstep(.0,.12,r.y)*(1.-smoothstep(.12,.4,r.y));
        float variation=cityNoise(floor(pane)+seed);
        reflected+=float3(.05,.085,.12)*skyBand*(.4+.6*variation)*f.sun.w;
        reflected*=1.-nearFade*.16*step(.79,fract(uv.y*.72+seed));
        float light=cityNoise(pane+float2(seed,style*43));
        float3 paneTint=mix(float3(.22,.39,.485),reflected,.29+.37*fresnel+.14*light);
        paneTint+=float3(.031,.051,.065)*light;
        float blind=step(.72,light)*(1.-smoothstep(.35,.49,fract(uv.y*.6)));
        paneTint=mix(paneTint,float3(.66,.605,.49),.28*blind*nearFade);
        paneTint*=1.-.12*nearFade*blind*step(.68,fract(uv.y*9.));
        glow+=paneTint*(.18+.14*night)*glass;
        base=mix(base,paneTint,glass);
        float power=windowEmission(m,light,f.sun.w);
        float3 lamp=mix(float3(1.0,.593,.239),float3(.59,.82,1.),m==4?.74:light*.31);
        float roomShade=.74+.26*smoothstep(.06,.74,fract(uv.y*.31+light));
        glow+=lamp*glass*power*(.35+1.3*f.quality[22])*roomShade;
    }
    if(m==7){
        float band=step(.2,grid.y)*step(grid.y,.8)*step(.28,fract(grid.x*15));
        glow=(base*.83+band*.45)*night;
        base+=band*.38;
    }
    if(m==9||glass>.01){
        float3 halfDir=normalize(view+f.light.xyz);
        float metal=m==9?.73:.09;
        float roughness=m==9?(.16+.48*relief.z):.20;
        float spec=pow(saturate(dot(halfDir,n)),2./(roughness*roughness));
        float3 F0=mix(float3(.04),base,metal);
        float3 F=F0+(1.-F0)*pow(saturate(1.-dot(halfDir,view)),5.);
        glow+=F*spec*f.sun.w*(m==9?1.:glass)*f.quality[21]*2.;
    }
    float direct=saturate(dot(n,f.light.xyz))*visibility(in.world,n,f,shadowTex);
    float3 sky=mix(float3(.135,.19,.32),float3(.55,.61,.68),f.sun.w);
    float3 sun=mix(float3(.1,.15,.25),float3(.82,.71,.57),f.sun.w);
    if(in.detail.w<0)glow=float3(0);
    float3 c=base*(sky*(.84+.16*n.y)*(.65+.7*f.quality[23])+direct*sun)+glow;
    if(in.detail.w>=0)c=mix(c,float3(.83,.88,.92)*(.34+.66*f.sun.w),f.weather.z*smoothstep(.6,.95,n.y)*.86);
    return float4(haze(c,in.world,f),1);
}

struct MotionPart {float4 origin,x,y,z,color;};
vertex CityRaster motionVS(uint i [[vertex_id]],uint j [[instance_id]],
    device const CityVertex *mesh [[buffer(0)]],constant Frame &f [[buffer(1)]],
    device const MotionPart *parts [[buffer(3)]]){
    MotionPart a=parts[j];float3 v=float3(mesh[i].p),normal=float3(mesh[i].n);
    float3 p=a.origin.xyz+a.x.xyz*v.x+a.y.xyz*v.y+a.z.xyz*v.z;
    float3 n=normalize(normal.x*normalize(a.x.xyz)+normal.y*normalize(a.y.xyz)+normal.z*normalize(a.z.xyz));
    float4 screen=f.vp*float4(p,1);
    if(int(a.color.w+.5)==19)screen.z*=.975;
    return {screen,p,n,v.xy+float2(.5,0),float2(1),a.color,float4(0)};
}
