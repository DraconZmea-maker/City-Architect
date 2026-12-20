#pragma once
#include "ExpansionView.hpp"
namespace ca::metro {
struct Entry {int code,section,density,size,capacity,level;long long price;zone::Blueprint plan;string name;};
inline vector<Entry> directory(money::Economy &e){
    vector<Entry> out;
    auto add=[&](int code,int group,string title,zone::Blueprint plan){
        city::Placement p;p.choice=plan;auto a=p.sample();
        int cap=a.units(true)+a.units(false);
        if(plan.project>=0)cap=list[plan.project].capacity;
        if(plan.plant>=0)cap=utility::catalog[plan.plant].cap;
        if(plan.parking)cap=a.bays();
        out.push_back({code,group,int(zone::catalog[int(a.use)].density),int(a.width),cap,e.required(a),e.quote(a).price,plan,title});
    };
    for(int i=0;i<city::Count*4;i++){
        zone::Blueprint b;b.model=i;
        add(i,city::category(i),string(city::types[i/4].title)+" «"+city::series[i%4]+"»",b);
        b.arcade=true;
        add(6000+i,city::category(i),string(city::types[i/4].title)+" «"+city::series[i%4]+" · Аркада»",b);
    }
    for(int i=0;i<trade::plants;i++){
        zone::Blueprint b;b.recipe=i;b.model=city::Plant*4+i%4;add(1000+i,7,trade::recipes[i].title,b);
    }
    for(int i=1;i<=3;i++){zone::Blueprint b;b.parking=i;b.model=city::Plant*4;add(2000+i,6,city::parkingNames[i],b);}
    for(int i=0;i<utility::Count;i++){zone::Blueprint b;b.plant=i;b.model=city::Plant*4+i%4;add(3000+i,8+utility::group(i),utility::catalog[i].title,b);}
    for(int i=0;i<civic::count;i++){
        zone::Blueprint b;b.civic=i;b.model=city::Plant*4+i%4;add(4000+i,11+civic::catalog[i].branch,civic::catalog[i].name,b);
    }
    for(int i=0;i<Count;i++){
        zone::Blueprint b;b.project=i;b.model=city::modelFor(i);add(5000+i,20+list[i].group,list[i].name,b);
    }
    return out;
}
inline int code(const zone::Blueprint &b){
    return b.project>=0?5000+b.project:b.civic>=0?4000+b.civic:b.plant>=0?3000+b.plant:b.parking?2000+b.parking:b.recipe>=0?1000+b.recipe:b.arcade?6000+b.model:b.model;
}
}
