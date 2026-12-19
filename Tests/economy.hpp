#pragma once
#include "../Core/Economy.hpp"
#include <cassert>
#include <cstdio>
inline void economyTests(const ca::Surface &surface){
    using namespace ca;
    using namespace ca::money;
    auto pt=[&](float x){return road::onGround(surface,{x-430,0,300});};
    Money expected[]={5000000,1000000,500000,1000000};
    Money costs[4]={};
    for(int i=0;i<4;i++){
        Economy e;e.begin(Difficulty(i));e.begin(Normal);
        assert(e.cash==expected[i]&&e.total()==e.initial);
        road::Editor r;r.tap(surface,pt(-125),3);r.tap(surface,pt(125),3);
        auto q=e.quote(r,surface);costs[i]=q.price;r.reset();
        assert(e.cash==expected[i]&&q.price>0&&!e.build(r,surface));
        r.tap(surface,pt(-125),3);r.tap(surface,pt(125),3);
        assert(e.build(r,surface)&&e.cash==expected[i]-q.price);
        e.roadsChanged(r.graph,surface);assert(e.infrastructure()>0);
        auto monthly=e.infrastructure();
        e.funding(0,50);assert(e.infrastructure()<monthly);
        e.funding(1,10);assert(e.fund[1]==100&&e.efficiency(1)==0);
        assert(e.undo(r,surface)&&e.cash==e.initial&&!e.undo(r,surface));
        e.roadsChanged(r.graph,surface);assert(e.infrastructure()==0);
        e.spend(e.cash,Road);r.tap(surface,pt(-125),3);r.tap(surface,pt(125),3);
        assert(e.build(r,surface)==(i==3));assert(e.total()==e.initial);
    }
    assert(costs[0]<costs[1]&&costs[1]<costs[2]);
    Economy bank;bank.begin(Normal);auto maximum=bank.limit();
    assert(bank.borrow(maximum,6)&&!bank.borrow(10000,1));
    assert(bank.cash==bank.initial+maximum&&bank.debt()==maximum&&bank.month.result()==0);
    bank.now=30*1440;assert(bank.repay(0,false)&&!bank.repay(0,false));
    assert(bank.repay(0,true)&&!bank.repay(0,true)&&!bank.debt()&&bank.cash<bank.initial);
    assert(bank.total()==bank.initial);
    for(int speed=1;speed<=3;speed++){
        Population clock;clock.speed=speed;traffic::Simulation empty;District bare;Economy timer;timer.begin(Normal);timer.roads=720000;
        for(int i=0;i<300;i++){clock.advance(empty,bare,clock.elapsed(.1,true),{});timer.tick(clock,bare,empty);}
        assert(timer.month.lines[Maintenance]==-20*speed);
    }
    for(int i=0;i<6;i++){bank.tax(i,45);assert(bank.rates[i]==30);bank.tax(i,-1);assert(!bank.rates[i]);}
    life::Population p;District d;zone::Grid z;road::Editor editor;traffic::Simulation sim;
    Economy e;e.begin(Normal);e.attach(p,d);
    editor.tap(surface,pt(-130),3);editor.tap(surface,pt(130),3);
    assert(e.build(editor,surface));auto &g=editor.graph;
    e.roadsChanged(g,surface);z.rebuild(surface,g);
    city::Placement manual;manual.choice.model=0;
    for(auto &plot:z.plots){
        if(plot.depth!=1)continue;
        manual.aim(plot.center,surface,z,d,g);if(manual.valid)break;
    }
    auto cash=e.cash;auto key=manual.preview.key;
    auto price=e.quote(manual.preview).price;
    assert(e.place(manual,z,d,surface,true)&&d.lots.at(key).municipal&&e.cash==cash-price);
    assert(!e.place(manual,z,d,surface,true)&&e.cash==cash-price);
    cash=e.cash;manual.choice.model=city::Store*4;
    for(auto &plot:z.plots){
        if(plot.depth!=1||plot.center.x<-410)continue;
        manual.aim(plot.center,surface,z,d,g);if(manual.valid)break;
    }
    Key shop=manual.preview.key;
    assert(e.place(manual,z,d,surface,false)&&e.cash==cash);
    for(int i=0;i<300;i++)d.advance(z,.1);
    sim.rebuild(surface,g,z,d);p.sync(sim,d);
    assert(p.places.count(shop)&&p.places.count(key));
    life::Family family;family.id=1;family.home=key;family.cars=1;
    Id person=p.create(family,24,true,life::Solo);p.families.push_back(family);p.settle(p.families[1],key);
    auto &worker=p.people[person];worker.work=shop;p.places.at(shop).workers.push_back(person);
    e.sync(p,d,sim);assert(e.facilities()>0&&e.total()==e.initial);
    assert(e.improveParking(sim.net)&&!e.improveParking(sim.net));
    auto &f=e.firms.at(shop);auto initial=f.cash;
    e.firms.at(shop).goods.qty[trade::Bread]=1;
    auto &familyBook=e.budgets[1];auto wallet=familyBook.cash;
    p.receipts.push_back({person,shop,life::Groceries,false});
    e.tick(p,d,sim);assert(f.current.sales==wallet-familyBook.cash&&f.current.sales>0);
    auto sales=f.current.sales;e.tick(p,d,sim);assert(f.current.sales==sales);
    for(int h=0;h<60;h++){p.minute++;e.tick(p,d,sim);}
    auto &record=e.personal[person];
    assert(record.gross>0&&record.withheld==record.gross/10);
    assert(f.current.payroll==record.gross&&familyBook.net==record.gross-record.withheld);
    assert(f.cash==initial+f.current.profit()&&e.month.lines[Commerce]==sales/10);
    for(int m=0;m<240;m++){++p.minute;e.tick(p,d,sim);}
    assert(e.month.lines[Maintenance]<0&&e.cash==e.initial+e.month.change()&&e.total()==e.initial);
    e.subsidy(0,100);e.subsidy(1,800);assert(e.aid[1]==500);
    while(p.minute<1440){++p.minute;e.tick(p,d,sim);}
    assert(e.month.lines[Grant]==-600&&familyBook.rent&&familyBook.tax&&e.total()==e.initial);
    assert(e.stats.price>0&&e.stats.pay>0&&e.forecast()>0);
    for(int layer=1;layer<=5;layer++){
        e.layer=layer;e.paint(p,d);
        assert(d.lots.at(layer<4?key:shop).overlay>=0);
    }
    e.subsidy(1,0);e.transfer(f.cash,e.external,f.cash,Import);
    e.closeFirm(shop,p,d);assert(f.failed&&e.failed==1&&!worker.work&&p.places.at(shop).closed);
    e.now+=7*1440;d.pressure[3]=70;e.closeFirm(shop,p,d);
    assert(!p.places.at(shop).closed&&f.cash>0&&e.total()==e.initial);
    printf("Economy | prices %lld / %lld / %lld | taxes %lld | sales %lld | debt, parking, grants, bankruptcy, reopening and balanced books OK\n",costs[0],costs[1],costs[2],e.month.taxes(),sales);
}
