#pragma once
// This part of the lighting model is also compiled by the CPU regression tests.
inline float windowEmission(int material,float variation,float daylight){
    float gate=material==12||material==11?1.f:(variation>=(material==4?.68f:.49f)?1.f:0.f);
    return gate*(1.f-daylight)*(.46f+.44f*variation);
}
