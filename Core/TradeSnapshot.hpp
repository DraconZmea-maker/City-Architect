#pragma once
#include "Industry.hpp"
#include <sstream>
#include <iomanip>
namespace ca::trade {
// Versioned stream for the city archive. Lane indices refer to the same ordered
// graph snapshot. The top-level save manager must restore that graph first.
inline string snapshot(const Industry &m,const Economy &e,const Simulation &sim,const Population &p){
    ostringstream o;o<<setprecision(9);
    auto row=[&](const auto &...values){((o<<values<<' '),...);o<<'\n';};
    auto vector3=[&](V v){row(v.x,v.y,v.z);};
    auto port=[&](Port x){row(x.track,x.d,x.site,x.space);};
    auto list=[&](auto &v){o<<v.size();for(auto &x:v)o<<' '<<x;o<<'\n';};
    row("CA-TRADE",11,Count,plants,m.serial,sim.serial,p.minute,m.marketDay,e.escrow,m.resources.seed);
    list(m.quota);row(m.resources.changed.size());
    for(auto &it:m.resources.changed)row(it.first,it.second.density,it.second.remaining,it.second.last);
    for(auto &r:recipes)row(r.product,r.source,r.a,r.b,r.second,r.output,r.minutes,r.staff,r.cost,r.unitsA,r.unitsB,r.power,r.water,r.effluent,r.pollution);
    auto accounts=[&](auto &c){row(c.sales,c.payroll,c.supplies,c.care,c.tax,c.grant);};
    row(e.firms.size());
    for(auto &it:e.firms){
        auto &b=it.second;auto &f=b.goods;
        row(it.first,b.cash,b.capacity,b.losses,b.wins,b.failed,b.reopen);accounts(b.current);accounts(b.last);
        row(f.recipe,f.limit,f.produced,f.cycles,f.next,f.state,f.returnSpace,f.retail);
        list(f.qty);list(f.reserved);list(f.incoming);list(f.unitCost);
    }
    row(m.orders.size());
    for(auto &it:m.orders){
        auto &j=it.second;
        row(j.id,j.vehicle,j.from,j.to,j.good,j.n,j.rig,j.created,j.due,j.eta,j.value,j.fee,j.phase);
    }
    row(sim.net.spaces.size());
    for(auto &sp:sim.net.spaces){
        vector3(sp.p);vector3(sp.axis);vector3(sp.gate);port(sp.entry);
        row(sp.owner,sp.sidewalk,sp.curb,sp.municipal,sp.dock,sp.parking);
    }
    row(sim.agents.size());
    for(auto &a:sim.agents){
        row(a.id,a.person,a.driverOf,a.family,a.passengers,a.kind,a.foot,a.rig,a.freight,a.step,a.hop,a.returning,a.unit,a.special,a.urgent,a.standby,a.disabled,a.loaded);vector3(a.pullOff);
        vector3(a.p);vector3(a.heading);vector3(a.trailer);port(a.goal);port(a.onward);list(a.route);
        row(a.speed,a.travelled,a.distance,a.pause,a.wait,a.previous,a.blend,a.onRoad,a.crossing,a.reverseEnd,a.reversing);
        row(a.connector.p.size());for(auto &pt:a.connector.p)vector3(pt);
        row(a.connector.crossings.size());for(auto &x:a.connector.crossings)row(x.first,x.second);
    }
    row(p.ticket,p.pending.size());for(auto &v:p.pending)row(v.first,v.second.key,v.second.kind,v.second.size,v.second.seed,v.second.car,v.second.started,v.second.progress,v.second.distance);
    row(p.boarding.size());for(auto &v:p.boarding){row(v.first,v.second.car);port(v.second.exit);port(v.second.target);list(v.second.path);}
    list(e.purchasing);
    auto journal=[&](auto &entries){row(entries.size());for(auto &v:entries)row(v.minute,v.reason,v.amount,v.ref);};
    journal(e.ledger);journal(e.privateLog);
    auto point=[&](auto &t){
        row(t.spent,t.revenue,t.shipping,t.mined,t.madeCount,t.delivered,t.late,t.consumed);
        list(t.imports);list(t.exports);list(t.made);
    };
    point(m.totals);row(m.history.size());for(auto &v:m.history)point(v);
    row("END");
    return o.str();
}
}
