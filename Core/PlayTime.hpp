#pragma once
#include <array>
#include <cmath>
#include <map>
#include <algorithm>
namespace ca {
struct PlayTime {
    double total=0,active=0,paused=0,building=0,panels=0,current=0,previous=0,longest=0,tracked=0;
    int launches=0;
    std::array<double,5> speeds{};
    std::map<int,double> days;
    template<class A> void visit(A &a){
        a.fields(total,active,paused,building,panels,current,previous,longest,tracked,launches,speeds,days);
    }
    void open(){
        previous=current;current=0;++launches;
    }
    void add(double dt,int day,int speed,bool build,bool panel){
        if(!(dt>0)||!std::isfinite(dt))return;
        total+=dt;tracked+=dt;current+=dt;longest=std::max(current,longest);
        if(speed){active+=dt;speeds[speed==1?0:speed==2?1:speed==3?2:speed==5?3:4]+=dt;}
        else paused+=dt;
        if(build)building+=dt;
        if(panel)panels+=dt;
        days[day]+=dt;
        while(days.size()>30)days.erase(days.begin());
    }
    double period(int day,int span)const{
        if(!span)return total;
        double seconds=0;
        for(auto [key,value]:days)if(key>day-span&&key<=day)seconds+=value;
        return seconds;
    }
    bool valid()const{
        if(launches<0||launches>100000000||days.size()>30)return false;
        for(double t:{total,active,paused,building,panels,current,previous,longest,tracked})
            if(!(t>=0&&t<=1e11))return false;
        double sum=0;
        for(double t:speeds){if(t<0)return false;sum+=t;}
        for(auto [day,t]:days)if(t<0||t>total)return false;
        return std::abs(sum-active)<.1&&std::abs(active+paused-tracked)<.1&&tracked<=total+.1;
    }
};
}
