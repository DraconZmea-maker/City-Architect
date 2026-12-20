-(void)buildUtilities{
    utilityEntry=[self button:@"ЖКХ" symbol:@"bolt.fill" action:@selector(openUtilities) primary:YES];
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
    financeTab=page;[self openFinance];
    for(UIView *v in financeTabs.subviews)if(v.tag==page)[financeTabs scrollRectToVisible:v.frame animated:NO];
}
-(void)openUtilities{[self utilityPage:21];}
-(void)tapUtility:(ca::V)point{
    auto &u=engine->networks;
    if(u.tool==7){
        u.selection=-1;float range=14;
        for(int i=0;i<int(u.runs.size());i++){
            auto &r=u.runs[i];
            float dist=ca::road::flat(point-r.a-(r.b-r.a)*ca::road::fraction(point,r.a,r.b));
            if(dist<range){u.selection=i;range=dist;}
        }
        utilityHint.text=u.selection<0?@"Коснитесь ручного участка сети":[NSString stringWithFormat:@"Снос · %@ · %.0f м\nПодтвердите галочкой",CAString(ca::utility::lines[u.runs[u.selection].type].name),u.runs[u.selection].length()];
        return;
    }
    auto &profile=ca::utility::lines[u.tool];
    auto snapped=u.net.snap(point,profile.channel);
    if(!u.start){u.start=snapped;utilityHint.text=@"Выберите конечный узел";return;}
    u.end=snapped;
    ca::utility::Run run{*u.start,*u.end,u.tool,u.depth};
    auto reason=u.validateRun(run,engine->district,engine->editor.graph);
    utilityHint.text=reason?[NSString stringWithUTF8String:reason]:[NSString stringWithFormat:@"%@ · %.0f м · %lld ₽\nПодтвердите или измените конец",CAString(profile.name),run.length(),run.quote(engine->economy)];
}
-(void)wireAction:(UIButton*)sender{
    auto &u=engine->networks;
    if(sender.tag==0){[self closeExtra];[self utilityPage:22];return;}
    if(sender.tag==3){[self closeExtra];return;}
    if(sender.tag==1){u.resetTool();utilityHint.text=u.tool==7?@"Выберите участок":@"Коснитесь начала линии";return;}
    if(u.tool==7&&u.selection>=0){
        int idx=u.selection;
        auto count=ca::utility::affected(u,idx);
        [self confirmMoney:@"Удалить линию?" detail:[NSString stringWithFormat:@"Под угрозой отключения до %d объектов. Постройки сохранятся.",count] run:^{
            auto &n=self->engine->networks;
            if(idx<int(n.runs.size())){n.runs.erase(n.runs.begin()+idx);n.changed=true;}
            n.resetTool();self->utilityHint.text=@"Участок удалён";
        }];
        return;
    }
    if(u.tool>=7||!u.start||!u.end)return;
    ca::utility::Run r{*u.start,*u.end,u.tool,u.depth};
    if(u.install(r,engine->district,engine->editor.graph,engine->economy)){
        u.start=u.end;u.end.reset();utilityHint.text=@"Готово · продолжите от узла или нажмите отмену";
    }else if(!engine->economy.afford(r.quote(engine->economy)))utilityHint.text=@"Недостаточно средств";
}
-(void)utilityAction:(UIButton*)b{
    int tag=int(b.tag);auto &u=engine->networks;auto &g=engine->editor;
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
        u.layer=tag-700;u.painted=-1;engine->resourceDay=-1;
        engine->industry.layer=engine->economy.layer=0;
        engine->economy.paint(engine->population,engine->district);
        layerText.hidden=!u.layer;
        NSString *hint=ca::utility::networkLayer(u.layer)?@"⚡ жёлтый · 💧 синий · ◉ оранжевый · перегрузка красная":ca::utility::groundLayer(u.layer)?@"Жёлтый — высокое значение":@"Красный — низкое · зелёный — высокое";
        layerText.text=[NSString stringWithFormat:@"%@\n%@",b.configuration.title,hint];
        [self closeFinance];return;
    }else if(tag>=600){
        if(tag==600)u.buy=!u.buy;if(tag==601)u.sell=!u.sell;if(tag==602)u.localFirst=!u.localFirst;
        if(tag==603)u.depth=(u.depth+1)%3;
        if(tag>=610&&tag<=612)g.services^=(1u<<(tag-610));
    }else if(tag>=500){
        u.tool=tag-500;if(u.tool==1||u.tool==2)u.depth=0;u.resetTool();[self closeFinance];[self syncPanels];
        utilityHint.text=u.tool==7?@"Снос · коснитесь независимой линии":[NSString stringWithFormat:@"%@ · коснитесь начала\n⚡ жёлтый · 💧 синий · ◉ оранжевый",CAString(ca::utility::lines[u.tool].name)];
        [self.view bringSubviewToFront:utilityPanel];return;
    }else if(tag>=400){
        int type=tag-400;
        auto &c=engine->placement.choice;c={};c.plant=type;
        c.model=ca::city::Plant*4+type%4;
        [self closeFinance];[self placeModel];return;
    }else if(tag>=300){[self utilityPage:tag-300];return;}
    CGPoint offset=financeBody.contentOffset;[self showFinance];financeBody.contentOffset=offset;
}
