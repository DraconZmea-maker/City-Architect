#include "../Core/Economy.hpp"
#include <chrono>
#include <cstdio>
#include <cassert>
using namespace ca;
int main(){
    for(int count:{100,1000,10000,50000,100000}){
        life::Population p;city::District d;traffic::Simulation sim;money::Economy e;
        e.begin(money::Normal);e.attach(p,d);
        for(int i=0;i<count;i+=4){
            life::Family h;h.id=p.families.size();h.home=1+2*(i/100);
            for(int n=0;n<4;n++){
                auto id=p.create(h,n<2?28:7,n%2,n<2?life::Married:life::Child);
                if(n<2){
                    auto &q=p.people[id];q.work=q.where=h.home+1;q.doing=life::Job;
                    p.places[q.work].workers.push_back(id);
                }
            }
            if(i%100==0){
                for(int u=0;u<2;u++){
                    auto &b=d.lots[h.home+u];b.key=h.home+u;b.phase=city::Phase::Ready;
                    b.kind=u?city::HighOffice:city::Condo;b.use=city::types[b.kind].use;
                    b.width=b.depth=24;
                    auto &a=p.places[b.key];a.capacity=b.units(true);a.apartments=40;a.jobs=b.units(false);
                }
            }
            p.families.push_back(h);p.settle(p.families.back(),h.home);
        }
        e.sync(p,d,sim);
        auto start=chrono::steady_clock::now();
        for(int j=0;j<1440;j++){
            ++p.minute;e.tick(p,d,sim);
        }
        double ms=chrono::duration<double,milli>(chrono::steady_clock::now()-start).count();
        assert(e.total()==e.initial&&e.month.taxes()>0&&e.cash==e.initial+e.month.change());
        printf("Economy %d residents, %zu firms, 24h %.2f ms, ledger %zu, drift %lld\n",count,e.firms.size(),ms,e.ledger.size(),e.total()-e.initial);
    }
}
