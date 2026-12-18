#pragma once
#include "RoadMesh.hpp"
namespace ca::road {
struct Illumination {
    vector<vector<F4>> buckets=vector<vector<F4>>(128*128);
    static int index(float p){return clamp(int((p+2048)/32),0,127);}
    void add(F4 lamp){
        for(int z=index(lamp.z-22);z<=index(lamp.z+22);z++)
            for(int x=index(lamp.x-22);x<=index(lamp.x+22);x++)
                buckets[128*z+x].push_back(lamp);
    }
    vector<F4> pack()const{
        vector<F4> out(buckets.size());
        for(size_t i=0;i<buckets.size();i++){
            out[i]={float(out.size()),float(buckets[i].size()),0,0};
            out.insert(out.end(),buckets[i].begin(),buckets[i].end());
        }
        return out;
    }
    float sample(V p)const{
        float sum=0;
        for(auto l:buckets[index(p.z)*128+index(p.x)]){
            V d=p-V{l.x,l.y,l.z};d.y*=2.5f;sum+=lampFalloff(dot(d,d),l.w);
        }
        return sum;
    }
};
}
