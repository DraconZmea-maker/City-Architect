#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
namespace ca {
using namespace std;
constexpr float pi=3.14159265f;
struct V {
    float x,y,z;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(float s)const{return {x*s,y*s,z*s};}
};
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V unit(V a){return a*(1.f/sqrtf(max(1e-12f,dot(a,a))));}
inline float mix(float a,float b,float f){return a+(b-a)*f;}
inline float smooth(float a,float b,float v){
    float f=clamp((v-a)/(b-a),0.f,1.f);return f*f*(3-2*f);
}
struct F4 {float x,y,z,w;};
inline F4 vec(V v,float w){return {v.x,v.y,v.z,w};}
struct Mat {
    F4 cols[4];
    static Mat rows(V a,V b,V c,V d,V eye,float offC=0,float offD=0){
        return {{{a.x,b.x,c.x,d.x},{a.y,b.y,c.y,d.y},{a.z,b.z,c.z,d.z},
            {-dot(a,eye),-dot(b,eye),offC-dot(c,eye),offD-dot(d,eye)}}};
    }
};
struct CameraFrame {
    V eye,right,up,forward;
    float tx,ty;
    Mat projection()const{
        constexpr float nearZ=1.5f,farZ=12500;
        float z=farZ/(farZ-nearZ);
        return Mat::rows(right*(1/tx),up*(1/ty),forward*z,forward,eye,-nearZ*z);
    }
    CameraFrame mirror()const{
        CameraFrame f=*this;
        f.eye.y*=-1;f.up.y*=-1;f.forward.y*=-1;f.right.y*=-1;
        return f;
    }
};
inline uint32_t scramble(uint32_t n){
    n^=n>>16;n*=0x7feb352dU;n^=n>>15;n*=0x846ca68bU;return n^(n>>16);
}
inline float hash2(int x,int z){return (scramble(x*1619u+z*31337u+17u)>>8)/16777216.f;}
inline float noise(float x,float z){
    int i=int(floorf(x)),j=int(floorf(z));
    float u=smooth(0,1,x-i),v=smooth(0,1,z-j);
    return mix(mix(hash2(i,j),hash2(i+1,j),u),mix(hash2(i,j+1),hash2(i+1,j+1),u),v);
}
struct Vertex { V p,n,color; };
struct Tree { F4 placement,variation; };
struct Mesh {
    vector<Vertex> vertices;
    vector<uint32_t> indices;
    void triangle(V a,V b,V c,V col){
        V n=unit(cross(b-a,c-a));
        uint32_t i=uint32_t(vertices.size());
        vertices.insert(vertices.end(),{{a,n,col},{b,n,col},{c,n,col}});
        indices.insert(indices.end(),{i,i+1,i+2});
    }
};
struct Surface {
    static constexpr int cells=512, step=8, half=cells*step/2;
    Mesh land, water, pine;
    vector<Tree> trees;
    static float river(float z){return 265*sinf(z*.0033f+.4f)+80*sinf(z*.0078f-1.3f);}
    static float height(float x,float z){
        float r=fabsf(x-river(z))-(63+23*sinf(.006f*z)+12*sinf(.014f*z));
        float branch=fabsf(z+510+120*sinf(x*.005f)+.28f*x)-34;
        float dist=min(r,max(branch,x-river(z)));
        float h=noise(x/380+11,z/380+43);
        float g=noise(x/148,z/148)+.44f*noise(x/68,z/68)+.16f*noise(x/29,z/29);
        float rim=smooth(490,1820,max(fabsf(x),fabsf(z)*.9f)+300*(h-.5f));
        float hills=powf(h,1.7f)*(26+rim*330)+rim*(72*g+26);
        float meadow=3.5f+4*g+1.4f*sinf(.011f*x);
        return -9+smooth(-36,19,dist)*(9+meadow*.58f)+smooth(14,280,dist)*(hills+meadow*.42f);
    }
    float at(int i,int j)const{return land.vertices[j*(cells+1)+i].p.y;}
    // Sample exactly the two triangles used by the GPU, in metres.
    float ground(float x,float z)const{
        float u=clamp((x+half)/step,0.f,float(cells)),v=clamp((z+half)/step,0.f,float(cells));
        int i=min(cells-1,int(u)),j=min(cells-1,int(v));u-=i;v-=j;
        float a=at(i,j),b=at(i+1,j),c=at(i,j+1),d=at(i+1,j+1);
        return u+v<=1?a+(b-a)*u+(c-a)*v:d+(b-d)*(1-v)+(c-d)*(1-u);
    }
    Surface(){
        land.vertices.reserve((cells+1)*(cells+1));land.indices.reserve(cells*cells*6);
        for(int j=0;j<=cells;j++)for(int i=0;i<=cells;i++){
            float x=i*step-half,z=j*step-half,y=height(x,z);
            float tint=noise(x/87+10,z/87)+.44f*noise(x/21,z/21);
            V col=V{.237f,.437f,.227f}+V{.158f,.123f,.028f}*tint;
            land.vertices.push_back({{x,y,z},{0,1,0},col});
        }
        for(int j=0;j<=cells;j++)for(int i=0;i<=cells;i++){
            uint32_t a=j*(cells+1)+i,b=a+1,c=a+cells+1,d=c+1;
            auto &v=land.vertices[a];
            v.n=unit({at(max(i-1,0),j)-at(min(i+1,cells),j),2*step,at(i,max(j-1,0))-at(i,min(j+1,cells))});
            float rock=max(smooth(.12f,.36f,1-v.n.y),smooth(223,384,v.p.y));
            v.color=v.color*(1-rock)+V{.52f,.51f,.469f}*rock;
            float grass=smooth(.3f,4.4f,v.p.y);
            v.color=v.color*grass+V{.78f,.705f,.50f}*(1-grass);
            if(i==cells||j==cells)continue;
            land.indices.insert(land.indices.end(),{a,c,b,b,c,d});
            if(min({at(i,j),at(i+1,j),at(i,j+1),at(i+1,j+1)})<0){
                uint32_t k=uint32_t(water.vertices.size());
                for(auto q:{a,b,c,d}){
                    V p=land.vertices[q].p;
                    water.vertices.push_back({{p.x,0,p.z},{0,1,0},{-p.y,0,0}});
                }
                water.indices.insert(water.indices.end(),{k,k+2,k+1,k+1,k+2,k+3});
            }
        }
        // Irregular stands, with open ground retained on the flood plain.
        for(int k=0;k<104000;k++){
            float x=(hash2(k,1)*2-1)*(half-4),z=(hash2(k,2)*2-1)*(half-4);
            float y=ground(x,z);
            float cover=noise(x/224+23,z/224)+.36f*noise(x/63,z/63);
            if(y<3.2f||y>290||cover<.61f+hash2(k,3)*.42f)continue;
            float angle=hash2(k,4)*2*pi;
            trees.push_back({{x,y-.65f,z,10+hash2(k,5)*14},
                {cosf(angle),sinf(angle),.72f+.48f*hash2(k,6),.72f+.56f*hash2(k,7)}});
        }
        auto cone=[&](float y,float r,float top,int n,V col,float phase){
            auto ring=[=](int i){
                float a=phase+(2*pi*i)/n;
                return V{r*cosf(a),y+.018f*(i%2),r*sinf(a)};
            };
            for(int i=0;i<n;i++)pine.triangle(ring(i),{0,top,0},ring((i+1)%n),col);
        };
        cone(-.065f,.036f,.59f,5,{.29f,.20f,.12f},0);
        cone(.155f,.226f,.685f,7,{.078f,.237f,.161f},.1f);
        cone(.37f,.187f,.817f,7,{.105f,.305f,.185f},.5f);
        cone(.55f,.145f,1,7,{.174f,.388f,.224f},.3f);
    }
};
struct Orbit {
    float x=30,z=40,yaw=-.39f,pitch=.61f,distance=690;
    bool street=false;
    void limit(){
        x=clamp(x,-1880.f,1880.f);z=clamp(z,-1880.f,1880.f);
        pitch=clamp(pitch,.18f,1.49f);distance=clamp(distance,38.f,3150.f);
    }
    void pan(float dx,float dy,float screenHeight){
        float s=(street?14.f:distance)*.82f/max(screenHeight,1.f);
        x-=s*(cosf(yaw)*dx+sinf(yaw)*dy);z-=s*(-sinf(yaw)*dx+cosf(yaw)*dy);limit();
    }
    void approach(Orbit b,float dt){
        street=b.street;float f=1-expf(-dt*13);
        x=mix(x,b.x,f);z=mix(z,b.z,f);pitch=mix(pitch,b.pitch,f);
        yaw+=remainderf(b.yaw-yaw,2*pi)*f;distance=mix(distance,b.distance,f);
    }
    V focus(const Surface& s)const{return {x,max(0.f,s.ground(x,z))+2,z};}
    CameraFrame frame(const Surface& s,float aspect)const{
        V t=focus(s),back={sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)};
        if(street){
            V f={-sinf(yaw),sinf(pitch-.61f),-cosf(yaw)},r={cosf(yaw),0,-sinf(yaw)};
            f=unit(f);return {t,r,cross(r,f),f,aspect*.414214f,.414214f};
        }
        V eye=t+back*distance;
        eye.y=max(eye.y,s.ground(eye.x,eye.z)+19);
        V f=unit(t-eye),r=unit(cross(f,{0,1,0}));
        return {eye,r,cross(r,f),f,aspect*.414214f,.414214f};
    }
};
struct Clock {
    double hour=8.5,elapsed=0,accumulator=0;
    bool running=true;
    void advance(double dt){
        elapsed+=dt;
        if(!running)return;
        accumulator+=dt;
        while(accumulator>=1./30){hour=fmod(hour+1./300,24.);accumulator-=1./30;}
    }
    V sun()const{
        float a=float((hour-6)*pi/12);
        return unit({cosf(a),sinf(a)*.86f,sinf(a)*.51f});
    }
};
inline Mat shadowMatrix(V focus,V light,float extent){
    V f=light*(-1),r=unit(cross(f,{0,1,0})),u=cross(r,f);
    return Mat::rows(r*(1/extent),u*(1/extent),f*(1.f/8000),{0,0,0},focus,.5f,1);
}
}
