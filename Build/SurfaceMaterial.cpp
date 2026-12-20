// Periodic mineral grain. XY normal, perceptual roughness, cavity visibility.
// Store the smallest mip first so low-memory presets read only a prefix.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <vector>
namespace {
constexpr int N=4096;
using Pixel=uint8_t;
float hash(int x,int y,int scale){
    uint32_t v=uint32_t(x&(scale-1))*1580030173u+uint32_t(y&(scale-1))*1013904223u;
    v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;v^=v>>16;
    return (v&65535)/65535.f;
}
float smooth(float v){return v*v*(3.f-2.f*v);}
float noise(int x,int y,int step){
    float u=smooth(float(x%step)/step),v=smooth(float(y%step)/step);
    int i=x/step,j=y/step,n=N/step;
    auto row=[&](int t){return hash(i,t,n)*(1-u)+hash(i+1,t,n)*u;};
    return row(j)*(1-v)+row(j+1)*v;
}
int indexOf(int x,int y){return (x&(N-1))+N*(y&(N-1));}
Pixel byte(float x){return Pixel(std::clamp(x*255.f+.5f,0.f,255.f));}
}
int main(int argc,char **argv){
    if(argc!=2)return 1;
    std::vector<Pixel> height(N*N),pixels(4*N*N);
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        float grain=noise(x,y,1)*.14f+noise(x,y,4)*.24f+noise(x,y,8)*.24f;
        float strata=noise(x,y,32)*.22f+noise(x,y,128)*.16f;
        height[indexOf(x,y)]=byte(grain+strata);
    }
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        int i=indexOf(x,y);
        float dx=(height[indexOf(x-1,y)]-height[indexOf(x+1,y)])*.012f;
        float dy=(height[indexOf(x,y-1)]-height[indexOf(x,y+1)])*.012f;
        float r=.5f/std::sqrt(1+dx*dx+dy*dy),h=height[i]/255.f;
        pixels[4*i]=byte(.5f+dx*r);pixels[4*i+1]=byte(.5f+dy*r);
        pixels[4*i+2]=byte(.39f+.55f*h);pixels[4*i+3]=byte(.56f+.63f*h);
    }
    std::ofstream out(argv[1],std::ios::binary);
    for(int n=N;n>=1;n/=2){
        out.seekp(4*((n*n-1)/3));
        out.write(reinterpret_cast<const char*>(pixels.data()),n*n*4);
        for(int y=0;y<n/2;y++)for(int x=0;x<n/2;x++)for(int c=0;c<4;c++){
            int k=4*(y*2*n+x*2)+c;
            pixels[4*(y*n/2+x)+c]=Pixel((pixels[k]+pixels[k+4]+pixels[k+4*n]+pixels[k+4*n+4]+2)/4);
        }
    }
    out.close();return out?0:1;
}
