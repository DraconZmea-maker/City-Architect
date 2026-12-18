#pragma once
// 0 red, 1 amber, 2 green. Both vehicle groups stop for the walk interval.
inline int roadAspect(float cycle,int group){
    float t=cycle-(group?10.f:0.f);
    return t>=0.f&&t<7.5f?2:t>=7.5f&&t<9.f?1:0;
}
inline bool walkAspect(float cycle){return cycle>=20.f&&cycle<26.f;}
inline float lampFalloff(float squared,float strength){
    float t=1.f-squared/484.f;
    return t<=0.f?0.f:t*t/(1.f+strength*squared);
}
