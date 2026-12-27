-(void)buildUtilities{
    utilityEntry=[self button:@"Разделы" symbol:@"square.grid.2x2.fill" action:@selector(openCity) primary:YES];
    [self.view addSubview:utilityEntry];
    utilityPanel=plate();[self.view addSubview:utilityPanel];
    utilityHint=label(nil,14,UIFontWeightSemibold,mint());utilityHint.numberOfLines=2;
    place(utilityPanel,utilityHint,12,4,375,57);
    NSArray *icons=@[@"list.bullet",@"arrow.uturn.backward",@"checkmark",@"xmark"];
    NSArray *names=@[@"Сети",@"Отменить",@"Подтвердить",@"Закрыть"];
    for(int i=0;i<4;i++){
        UIButton *b=[self button:nil symbol:icons[i] action:@selector(wireAction:) primary:i==2];
        b.tag=i;b.accessibilityLabel=names[i];place(utilityPanel,b,390+52*i,9,47,47);
    }
}
-(void)utilityPage:(int)page{
    priorTab=financePanel.hidden?32:financeTab;financeTab=page;[self openFinance];
    for(UIView *v in financeTabs.subviews)if(v.tag==page)[financeTabs scrollRectToVisible:v.frame animated:NO];
}
-(void)openUtilities{[self utilityPage:21];}
-(void)tapUtility:(ca::V)point{
    auto &u=engine->networks;
    u.sync(engine->editor.graph,engine->district,engine->trafficSim.topology);
    u.surface=&engine->surface;u.crossings.clear();
    for(auto &entry:engine->growth.transit.lines){
        auto &l=entry.second;if(l.mode!=3&&l.mode!=4)continue;
        for(auto &leg:l.legs)for(size_t i=1;i<leg.p.size();++i)
            u.crossings.push_back({leg.p[i-1],leg.p[i],l.mode==3?1:2});
    }
    if(u.tool==ca::utility::LineCount||u.replacement){
        u.selection=-1;float range=14;
        for(int i=0;i<int(u.runs.size());i++){
            auto &r=u.runs[i];
            if(u.tool!=ca::utility::LineCount&&ca::utility::lines[r.type].channel!=ca::utility::lines[u.tool].channel)continue;
            float dist=ca::road::flat(point-r.a-(r.b-r.a)*ca::road::fraction(point,r.a,r.b));
            if(dist<range){u.selection=i;range=dist;}
        }
        utilityHint.text=u.selection<0?@"Коснитесь ручного участка сети":[NSString stringWithFormat:@"Снос · %@ · %.0f м\nПодтвердите галочкой",CAString(ca::utility::lines[u.runs[u.selection].type].name),u.runs[u.selection].length()];
        if(u.replacement&&u.tool!=ca::utility::LineCount&&u.selection>=0){
            auto next=u.runs[u.selection];next.type=u.tool;next.depth=u.depth;
            utilityHint.text=[NSString stringWithFormat:@"Замена · %@ · %lld ₽\nПодтвердите галочкой",CAString(ca::utility::lines[u.tool].name),next.quote(engine->economy)];
        }
        return;
    }
    auto &profile=ca::utility::lines[u.tool];
    auto snapped=u.net.connect(point,profile.channel,engine->district);
    if(!u.start){u.start=snapped;utilityHint.text=@"Выберите конечный узел";return;}
    u.end=snapped;
    ca::utility::Run run{*u.start,*u.end,u.tool,u.depth};
    auto reason=u.plan(run,engine->district,engine->editor.graph);if(!reason)u.depth=run.depth;
    utilityHint.text=reason?[NSString stringWithUTF8String:reason]:[NSString stringWithFormat:@"%@ · %.0f м · %lld ₽\n%d %@ · %.0f м · подтвердите ✓",CAString(profile.name),run.length(),run.quote(engine->economy),profile.cap,profile.channel%3?@"м³/ч":@"кВт",profile.depth+4*run.depth];
}
-(void)wireAction:(UIButton*)sender{
    auto &u=engine->networks;
    if(sender.tag==0){[self closeExtra];[self utilityPage:22];return;}
    if(sender.tag==3){[self closeExtra];return;}
    if(sender.tag==1){u.resetTool();utilityHint.text=u.tool==ca::utility::LineCount?@"Выберите участок":@"Коснитесь начала линии";return;}
    if(u.tool==ca::utility::LineCount&&u.selection>=0){
        int idx=u.selection;
        auto count=ca::utility::affected(u,idx);
        [self confirmMoney:@"Удалить линию?" detail:[NSString stringWithFormat:@"Под угрозой отключения до %d объектов. Постройки сохранятся.",count] run:^{
            auto &n=self->engine->networks;
            if(idx<int(n.runs.size())){n.runs.erase(n.runs.begin()+idx);n.changed=true;}
            n.resetTool();self->utilityHint.text=@"Участок удалён";
        }];
        return;
    }
    if(u.replacement&&u.tool!=ca::utility::LineCount){
        bool ok=u.upgrade(u.selection,u.tool,u.depth,engine->district,engine->editor.graph,engine->economy);
        utilityHint.text=ok?@"Участок заменён":@"Проверьте участок, глубину, тип и бюджет";
        u.resetTool();return;
    }
    if(u.tool>=ca::utility::LineCount||!u.start||!u.end)return;
    ca::utility::Run r{*u.start,*u.end,u.tool,u.depth};
    if(u.install(r,engine->district,engine->editor.graph,engine->economy)){
        u.start=u.end;u.end.reset();if(!u.continuous)u.start.reset();utilityHint.text=u.continuous?@"Готово · продолжите от узла или нажмите отмену":@"Готово · выберите начало новой линии";
    }else if(!engine->economy.afford(r.quote(engine->economy)))utilityHint.text=@"Недостаточно средств";
}
-(void)utilityAction:(UIButton*)b{
    int tag=int(b.tag);auto &u=engine->networks;auto &g=engine->editor;
    if(tag==650)engine->growth.autoFiber=!engine->growth.autoFiber;
    if(tag==651)engine->growth.autoHeat=!engine->growth.autoHeat;
    if(tag==652){
        engine->growth.autoTowers=!engine->growth.autoTowers;
        [NSUserDefaults.standardUserDefaults setBool:!engine->growth.autoTowers forKey:@"disableRadioLink"];
    }
    if(tag==653){
        u.sync(g.graph,engine->district,engine->trafficSim.topology);
        int breaks=0,overloaded=0,shortage=0;
        for(auto &item:u.net.ports){
            auto &m=engine->district.lots.at(item.first).meter;
            if(m.need[0]<=0)continue;
            if(u.net.nodes[item.second.point[0]].arcs.empty())++breaks;
            else if(!u.awaitingFlow&&m.ratio(0)<.999f)++shortage;
        }
        for(auto &a:u.net.arcs)if((a.channel==0||a.channel==3)&&a.load()>.995f)++overloaded;
        [self projectNotice:[NSString stringWithFormat:@"Без кабеля · %d\nЛиний на пределе · %d\nНедостаточная подача · %d\n%@",breaks,overloaded,shortage,u.awaitingFlow?@"Подача ожидает расчёта.":@"Откройте слой электроснабжения для поиска участка."]];return;
    }
    if(tag==654){
        unsigned mask=g.services&7;
        if(!mask){[self projectNotice:@"Включите хотя бы одну сеть из первых трёх."];return;}
        long long price=u.retrofitCost(g.graph,engine->economy,mask);
        [self confirmMoney:@"Достроить сети?" detail:[NSString stringWithFormat:@"Недостающие кабели и трубы на улицах 1–4 · %lld ₽",price] run:^{
            auto &r=*self->engine;
            if(!r.networks.retrofit(r.editor.graph,r.economy,mask,price)){[self projectNotice:@"Недостаточно средств или изменилась смета."];return;}
            r.networks.sync(r.editor.graph,r.district,r.trafficSim.topology);
            [self showFinance];
        }];return;
    }
    if(tag>=2000){
        if(tag-2000>=int(u.displayed.size()))return;
        utilityKey=u.displayed[tag-2000];
        auto it=engine->district.lots.find(utilityKey);if(it==engine->district.lots.end())return;
        engine->target.x=it->second.center.x;engine->target.z=it->second.center.z;
        engine->target.distance=95;engine->target.limit();[self closeFinance];return;
    }
    if(tag>=900){
        int i=tag-900;if(i>=int(u.alerts.size()))return;
        auto it=engine->district.lots.find(u.alerts[i]);if(it==engine->district.lots.end())return;
        engine->target.x=it->second.center.x;engine->target.z=it->second.center.z;
        engine->target.distance=95;engine->target.limit();[self closeFinance];return;
    }
    if(tag>=800){
        auto it=engine->district.lots.find(utilityKey);if(it==engine->district.lots.end())return;
        auto &m=it->second.meter;
        if(tag==800)m.enabled=!m.enabled;
        if(tag==801){
            [self confirmMoney:@"Снести объект?" detail:@"Обслуживание прекратится. Повторно разрешить застройку можно в разделе «Зоны»." run:^{
                [self closeFinance];self->inspected=self->utilityKey;[self removeSite];self->utilityKey=0;self->financeTab=21;
            }];return;
        }
    }else if(tag>=700){
        u.inspected=0;u.inspection.clear();u.layer=tag-700;engine->growth.layer=u.layer==13||u.layer==14?39:0;u.painted=-1;engine->resourceDay=-1;
        engine->industry.layer=engine->economy.layer=0;
        engine->economy.paint(engine->population,engine->district);
        layerText.hidden=!u.layer;
        NSString *hint=ca::utility::networkLayer(u.layer)?@"⚡ жёлтый · 💧 синий · ◉ коричневый · перегрузка красная":ca::utility::groundLayer(u.layer)?@"Жёлтый — высокое значение":@"✓ зелёный · ~ жёлтый · ! оранжевый · × красный · серый без спроса";
        layerText.text=[NSString stringWithFormat:@"%@\n%@",b.configuration.title,hint];
        [self closeFinance];return;
    }else if(tag>=600){
        if(tag==600)u.buy=!u.buy;if(tag==601)u.sell=!u.sell;if(tag==602)u.localFirst=!u.localFirst;
        if(tag==603){u.depth=(u.depth+1)%3;u.automaticDepth=false;}
        if(tag==630)u.automaticDepth=!u.automaticDepth;
        if(tag>=631&&tag<=633)u.catalogGroup=tag-631;
        if(tag==634){u.filter=!u.filter;u.page=0;}
        if(tag>=640&&tag<=642){
            u.sync(g.graph,engine->district,engine->trafficSim.topology);
            u.inspect(utilityKey,tag-640,engine->district);
            u.layer=2+2*(tag-640);u.painted=-1;engine->growth.layer=0;
            engine->industry.layer=engine->economy.layer=0;
            layerText.text=CAString(u.diagnosis.c_str());layerText.hidden=NO;[self closeFinance];return;
        }
        if(tag==604)u.replacement=!u.replacement;
        if(tag==605)u.continuous=!u.continuous;
        if(tag>=610&&tag<=612){g.services^=(1u<<(tag-610));u.autoMask=g.services;[NSUserDefaults.standardUserDefaults setInteger:u.autoMask forKey:@"autoNetworks"];}
        if(tag==620)u.window=(u.window+1)%8;
        if(tag==621)u.metric=(u.metric+1)%12;
        if(tag==622){u.sortBy=(u.sortBy+1)%6;u.page=0;}
        if(tag==623){u.producers=!u.producers;u.page=0;}
        if(tag==624)u.page=std::max(0,u.page-1);
        if(tag==625)++u.page;
    }else if(tag>=500){
        u.tool=tag-500;if(u.tool<ca::utility::LineCount&&ca::utility::lines[u.tool].depth<0)u.depth=0;u.resetTool();[self closeFinance];[self syncPanels];
        utilityHint.text=u.tool==ca::utility::LineCount?@"Снос · коснитесь независимой линии":u.replacement?@"Замена · выберите совместимую ручную линию":[NSString stringWithFormat:@"%@ · коснитесь начала\n⚡ жёлтый · 💧 синий · ◉ коричневый",CAString(ca::utility::lines[u.tool].name)];
        [self.view bringSubviewToFront:utilityPanel];return;
    }else if(tag>=450){
        auto &c=engine->placement.choice;c={};c.civic=tag-450;c.model=ca::city::Plant*4;
        [self closeFinance];[self placeModel];return;
    }else if(tag>=400){
        int type=tag-400;
        auto &c=engine->placement.choice;c={};c.plant=type;
        c.model=ca::city::Plant*4+type%4;
        [self closeFinance];[self placeModel];return;
    }else if(tag>=300){[self utilityPage:tag-300];return;}
    CGPoint offset=financeBody.contentOffset;[self showFinance];financeBody.contentOffset=offset;
}
