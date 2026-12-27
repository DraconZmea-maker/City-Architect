-(BOOL)protectStop:(uint64_t)key{
    if(!engine->growth.transit.serves(key))return NO;
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"Объект входит в маршрут" message:@"Перед сносом отключите линию, дождитесь возврата транспорта и удалите линию в разделе «Город → Транспорт»." preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"Закрыть" style:UIAlertActionStyleCancel handler:nil]];
    [self presentViewController:a animated:YES completion:nil];
    return YES;
}
-(void)setupExpansion{
    cityMenu=[self button:@"Город" symbol:@"square.grid.2x2.fill" action:@selector(openCity) primary:YES];
    [self.view addSubview:cityMenu];cityMenu.hidden=YES;
    sectionStars=[[NSUserDefaults.standardUserDefaults arrayForKey:@"sectionStars"] mutableCopy]?:[NSMutableArray array];
    sectionRecent=[[NSUserDefaults.standardUserDefaults arrayForKey:@"sectionRecent"] mutableCopy]?:[NSMutableArray array];
    riftArchive=[[NSUserDefaults.standardUserDefaults arrayForKey:@"rift.saved"] mutableCopy]?:[NSMutableArray array];
    personGroup=8;
    pins=[NSMutableArray array];cityKeys=[NSMutableArray array];
    recentIDs=[[NSUserDefaults.standardUserDefaults arrayForKey:@"recent12"] mutableCopy]?:[NSMutableArray array];
    starIDs=[[NSUserDefaults.standardUserDefaults arrayForKey:@"stars12"] mutableCopy]?:[NSMutableArray array];
    surveyBar=plate();[self.view addSubview:surveyBar];surveyBar.hidden=YES;
    surveyCaption=label(nil,14,UIFontWeightBold,cloud());surveyCaption.numberOfLines=3;place(surveyBar,surveyCaption,10,1,428,58);
    NSArray *symbols=@[@"arrow.uturn.backward",@"checkmark",@"xmark"];
    for(int i=0;i<3;i++){
        UIButton *b=[self button:nil symbol:symbols[i] action:@selector(endSurvey:) primary:i==1];b.tag=i;
        place(surveyBar,b,447+i*57,6,51,48);
    }
}
-(NSString*)riftID:(int)i{
    auto &m=engine->growth.feed.at(i);
    return [NSString stringWithFormat:@"%d/%u/%llu/%@",m.when,m.author,(unsigned long long)m.site,CAString(m.text.c_str())];
}
-(void)openForecast{[self utilityPage:52];}
-(void)openRift{riftStart=0;[self utilityPage:36];}
-(void)signalTool{
    [self closePopups];editingRoads=NO;[self closeFinance];[self openFlow];
    flowHint.text=@"Синий · автоматический, зелёный · ручной";
}
-(void)openCity{[self utilityPage:32];}
-(void)showCityCatalog{[self closeExtra];[self openLibrary];}
-(void)rememberModel{
    NSNumber *n=@(ca::metro::code(engine->placement.choice));
    [recentIDs removeObject:n];[recentIDs insertObject:n atIndex:0];if(recentIDs.count>30)[recentIDs removeLastObject];
    [NSUserDefaults.standardUserDefaults setObject:recentIDs forKey:@"recent12"];
}
-(void)setCityParameter:(int)code value:(int)n{
    auto &x=engine->growth;auto &l=engine->draftLine;
    auto &c=engine->economy.council;
    if(code>=590&&code<=595)engine->climate.visuals[code-590]=n;
    if(code==596)engine->climate.custom=n;
    if(code==597)engine->climate.severity=n;
    if(code>=580&&code<=585){
        auto &g=engine->editor.graph;auto &q=g.programs[signalKey];
        if(code==580)q.green=n;if(code==581)q.cross=n;if(code==582)q.yellow=n;
        if(code==583)q.guard=n;if(code==584)q.walkTime=n;if(code==585)q.offset=n;
        auto &net=engine->trafficSim.net;
        if(net.junctionMap.count(signalKey)){auto &node=net.nodes.at(net.junctionMap.at(signalKey));node.plan=q;node.bias=0;node.lastCycle=-1;}
    }
    if(code==509)x.heatTariff=n;
    if(code==510&&c.areas.count(districtID))c.areas.at(districtID).tax=n;
    if(code>=540&&code<543)c.brackets[code-540]=n;
    if(code>=543&&code<547)c.extra[code-543]=n;
    if(code>=550&&code<555)c.relief[code-550]=n;
    if(code>=560&&code<566)c.benefits[code-560]=n;
    if(code==570)c.towFee=n;
    if(code==571)c.parkingFee=n;
    if(code==500)x.tariff=n;
    if(code==501)l.count=n;
    if(code==502)l.interval=n;
    if(code==503)l.fare=n;
    if(code==504)x.land.radius=n;
    if(code==505)x.land.density=n;
    if(code==506)x.transparency=n;
    if(code==507){engine->networks.accidentRate=n;[NSUserDefaults.standardUserDefaults setInteger:n forKey:@"utilityIncidents"];}
    if(code==508){x.transit.cabFare=n;[NSUserDefaults.standardUserDefaults setInteger:n forKey:@"cabFare"];}
    if(code>=520&&code<532){
        engine->networks.priority[code-520]=n;
        [NSUserDefaults.standardUserDefaults setInteger:n forKey:[NSString stringWithFormat:@"priority.%d",code-520]];
    }
}
-(void)cityInput:(int)kind index:(int)index{
    UIAlertController *a=[UIAlertController alertControllerWithTitle:kind==3?@"Название района":kind>=4||kind==0?@"Поиск":kind==1?@"Название линии":@"Ответ администрации" message:nil preferredStyle:UIAlertControllerStyleAlert];
    [a addTextFieldWithConfigurationHandler:^(UITextField *f){f.placeholder=kind==0?@"Оставьте пустым для сброса":@"Введите текст";}];
    [a addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
    [a addAction:[UIAlertAction actionWithTitle:@"Готово" style:UIAlertActionStyleDefault handler:^(UIAlertAction *v){
        NSString *s=a.textFields.firstObject.text?:@"";
        if(kind==0)self->cityQuery=s;
        if(kind==3&&s.length&&self->engine->economy.council.areas.count(index))self->engine->economy.council.areas.at(index).name=s.UTF8String;
        if(kind==4){self->personQuery=s;self->rosterOffset=0;}
        if(kind==7)self->layerQuery=s;
        if(kind==5)self->sectionQuery=s;
        if(kind==6){self->riftQuery=s;self->riftStart=0;}
        if(kind==1)self->engine->draftLine.name=s.UTF8String;
        if(kind==2&&s.length&&index<int(self->engine->growth.feed.size()))self->engine->growth.feed[index].replies.emplace_back(0,s.UTF8String);
        [self showFinance];
    }]];
    [self presentViewController:a animated:YES completion:nil];
}
-(void)cityLayer:(int)n{
    auto &x=engine->growth;auto &u=engine->networks;auto &t=engine->industry;auto &d=engine->response;
    engine->economy.layer=u.layer=d.layer=t.layer=0;engine->overlayMinute=u.painted=d.painted=t.visualMinute=engine->resourceDay=-1;
    engine->economy.paint(engine->population,engine->district);x.layer=n;
    if(n>=50||!n)engine->terrainOverlay=n;
    if(n==35){[self closeFinance];x.layer=0;[self toggleZones];return;}
    if((n>=1&&n<=5)||(n>=36&&n<=38)){
        int resource[]={0,0,2,4,3,1};t.layer=1;t.resource=n>35?n-31:resource[n];
    }
    if(n==6)u.layer=11;if(n>=9&&n<=11)u.layer=n==9?8:n==10?10:9;
    if(n>=13&&n<=15)u.layer=2*(n-13)+1;
    if(n==18)d.layer=12;if(n==20)t.layer=9;
    if(n>=22&&n<=26){int ids[]={9,1,2,3,5};d.layer=ids[n-22];}
    if(n==28)d.layer=11;if(n==32)engine->economy.layer=3;
    if(n==39)u.layer=13;
    if(t.layer==1||ca::utility::groundLayer(u.layer))engine->terrainOverlay=0;
    u.inspected=0;u.inspection.clear();layerText.hidden=n==0;
    layerText.text=[NSString stringWithFormat:@"%@\n%@",CAString(ca::metro::layers[n]),n==50?@"Высота · 0–400 м":n==51?@"Уклон · 0–100%":n==52?@"Жёлтый · ровная суша":(t.layer==1||ca::utility::groundLayer(u.layer))?@"Жёлтый · высокая концентрация":n==7||n==8?@"Длина стрелки · сила ветра":@"Красный · низко     Зелёный · высоко"];
    if(n<50&&engine->showTerrain())layerText.text=[NSString stringWithFormat:@"%@ + %@",CAString(ca::metro::layers[n]),CAString(ca::metro::layers[engine->terrainOverlay])];
    [self closeFinance];
}
-(void)cityAction:(UIButton*)sender{
    namespace ex=ca::metro;
    int k=int(sender.tag);auto &x=engine->growth;auto &l=engine->draftLine;auto &tr=x.transit;
    auto w=engine->civicWorld();
    auto &c=w.e.council;
    auto &weather=engine->climate;
    if(k>=2000000&&financeTab==50){
        int i=k-2000000;if(i>=int(cityKeys.count))return;
        signalKey=cityKeys[i].unsignedLongLongValue;
        auto &ids=w.sim.net.junctionMap;
        if(ids.count(signalKey)){
            auto pos=w.g.nodes[ids.at(signalKey)].p;
            engine->target.x=pos.x;engine->target.z=pos.z;engine->target.distance=130;
        }
        [self showFinance];financeBody.contentOffset=CGPointZero;return;
    }
    if(k>=2000000&&financeTab==54){
        int i=k%1000000;if(i>=int(cityKeys.count))return;
        if(k>=3000000){auto road=cityKeys[i].unsignedLongLongValue;weather.manualRoad=weather.manualRoad==road?0:road;[self showFinance];return;}
        auto &v=weather.streets[cityKeys[i].unsignedLongLongValue];v.priority=!v.priority;
        [self showFinance];return;
    }
    if(k>=65&&k<=92){
        if(k==91)weather.lockedSeason=(weather.lockedSeason+2)%5-1;
        if(k==92){
            UIAlertController *form=[UIAlertController alertControllerWithTitle:@"Температура воздуха" message:@"Ручная установка от −50 до +55 °C" preferredStyle:UIAlertControllerStyleAlert];
            [form addTextFieldWithConfigurationHandler:^(UITextField *field){
                field.text=[NSString stringWithFormat:@"%.0f",self->engine->climate.now.temp];field.keyboardType=UIKeyboardTypeNumbersAndPunctuation;
            }];
            UITextField *field=form.textFields.firstObject;
            for(int i=0;i<2;i++)[form addAction:[UIAlertAction actionWithTitle:i?@"Вернуться к климатической норме":@"Установить вручную" style:UIAlertActionStyleDefault handler:^(UIAlertAction *action){
                auto &m=self->engine->climate;
                NSScanner *scanner=[NSScanner scannerWithString:field.text?:@""];int temp=0;
                if(!i&&(![scanner scanInt:&temp]||!scanner.isAtEnd||temp< -50||temp>55)){[self projectNotice:@"Нужно целое число от −50 до +55"];return;}
                m.lockedTemp=i?99:temp;m.last=-1;m.now=m.forecast(self->engine->population.minute);[self showFinance];
            }]];
            [form addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
            [self presentViewController:form animated:YES completion:nil];return;
        }
        if(k==65)weather.changing=!weather.changing;
        if(k==66)weather.forceSky=(weather.forceSky+2)%17-1;
        if(k==67)weather.seasonDays=weather.seasonDays==0?7:weather.seasonDays==7?14:weather.seasonDays==14?30:0;
        if(k==68)weather.evacuation=!weather.evacuation;
        if(k==69)weather.frequency=(weather.frequency+1)%6;
        if(k>=70&&k<75){weather.layer=k-70;[self closeFinance];return;}
        if(k>=75&&k<80)weather.notifications^=1<<(k-75);
        if(k==91||k==92||k==65||k==66){weather.last=-1;weather.now=weather.forecast(w.now());}
        if(k>=80&&k<=90&&w.e.unlimited()&&!weather.live(w.now())){
            UIAlertController *a=[UIAlertController alertControllerWithTitle:CAString(ex::disasters[k-80]) message:@"Запустить событие? Повреждения сохранятся в городе." preferredStyle:UIAlertControllerStyleAlert];
            [a addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
            [a addAction:[UIAlertAction actionWithTitle:@"Запустить" style:UIAlertActionStyleDestructive handler:^(UIAlertAction *action){
                auto &engineRef=*self->engine;
                engineRef.climate.event.center=engineRef.target.focus(engineRef.surface);engineRef.climate.manual=k-80;
                [self closeFinance];
            }]];
            [self presentViewController:a animated:YES completion:nil];return;
        }
        [self showFinance];return;
    }
    if(k<=-1&&k>=-500){
        NSUInteger n=-1-k;if(n>=riftArchive.count)return;
        [riftArchive removeObjectAtIndex:n];[NSUserDefaults.standardUserDefaults setObject:riftArchive forKey:@"rift.saved"];
        [self showFinance];return;
    }
    if(k<=-1001){districtID=-k-1000;[self showFinance];return;}
    if(k>=1000000){[self closeFinance];[self showPerson:k-1000000];return;}
    if(k>=70000){
        int idx=(k-70000)/5,cmd=(k-70000)%5;if(idx>=int(x.feed.size()))return;
        auto &m=x.feed[idx];
        if(cmd==0&&w.p.alive(m.author)){[self closeFinance];[self showPerson:m.author];return;}
        if(cmd==1&&w.d.lots.count(m.site)){auto p=w.d.lots.at(m.site).center;engine->target.x=p.x;engine->target.z=p.z;engine->target.distance=128;[self closeFinance];return;}
        if(cmd==2){
            m.likes^=1;NSString *ident=[self riftID:idx];
            for(NSDictionary *item in riftArchive.copy)if([item[@"id"] isEqual:ident])[riftArchive removeObject:item];
            if(m.likes){
                NSString *author=w.p.alive(m.author)?CAString(w.p.people.at(m.author).name().c_str()):@"Городские службы";
                [riftArchive insertObject:@{@"id":ident,@"name":author,@"body":CAString(m.text.c_str()),@"when":@(m.when)} atIndex:0];
                if(riftArchive.count>500)[riftArchive removeLastObject];
            }
            [NSUserDefaults.standardUserDefaults setObject:riftArchive forKey:@"rift.saved"];
        }
        if(cmd==3){[self cityInput:2 index:idx];return;}
    }else if(k>=60000){
        int code=k-60000;
        NSNumber *v=@(code);if([starIDs containsObject:v])[starIDs removeObject:v];else [starIDs addObject:v];
        [NSUserDefaults.standardUserDefaults setObject:starIDs forKey:@"stars12"];
    }else if(k>=50000){
        for(auto &entry:ex::directory(w.e))if(entry.code==k-50000){
            engine->placement.choice=entry.plan;[self closeFinance];engine->gallery=true;[self syncPanels];[self describeModel];return;
        }
    }else if(k>=40000){
        if(k-40000>=int(cityKeys.count))return;
        cityKey=cityKeys[k-40000].unsignedLongLongValue;
        if(financeTab==38){
            int t=ex::project(w,cityKey);
            if(t<0)return;
            if(ex::depot(t)){l={};l.mode=ex::list[t].group-ex::Bus;l.color=l.mode;}
            if(l.stops.empty()&&!ex::depot(t)){forecastText.text=@"Сначала выберите депо";return;}
            l.stops.push_back(cityKey);
        }
    }else if(k>=30000){
        if(k-30000>=int(cityKeys.count))return;
        int idn=int(cityKeys[k-30000].unsignedLongLongValue);
        if(tr.lines.count(idn))l=tr.lines.at(idn);
    }else if(k>=20000){[self cityLayer:k-20000];return;}
    else if(k>=10000){cityGroup=k-10000;cityFilter=0;}
    else if(k>=9000){cityFilter=k-9000;}
    else if(k>=8000){cityChart=k-8000;}
    else if(k>=7000){x.land.kind=k-7000;}
    else if(k>=6000){
        int idx=k-6000;if(idx<int(l.stops.size()))l.stops.erase(l.stops.begin()+idx);
        l.bends.clear();
    }else if(k>=5000){
        cityTool=k-5000;engine->survey.clear();
        if(cityTool==3&&x.land.areas.count(cityKey))engine->survey=x.land.areas.at(cityKey).points;
        [self closeFinance];[self syncPanels];[self.view bringSubviewToFront:surveyBar];
        surveyCaption.text=(@[@"",@"Коснитесь земли для предпросмотра",@"Выберите место удаления",@"Расставьте вершины границы по порядку",@"Оптика · начало и конец у улиц",@"ВПП от 120 м · два конца и перрон",@"Укажите изгиб после последней остановки",@"Выберите городскую улицу",@"Район · укажите не менее трёх вершин",@"Теплосеть · соедините две улицы",@"Касайтесь клеток для добавления",@"Касайтесь клеток для удаления",@"Выделите часть района многоугольником",@"Выберите улицу для отключения или включения света",@"Выберите здание у дороги для установки гидранта"])[cityTool];return;
    }else if(k>=1000){
        if(financeTab==32){
            NSNumber *page=@(k-1000);[sectionRecent removeObject:page];[sectionRecent insertObject:page atIndex:0];
            if(sectionRecent.count>12)[sectionRecent removeLastObject];
            [NSUserDefaults.standardUserDefaults setObject:sectionRecent forKey:@"sectionRecent"];
        }
        if(k==1051){[self closeFinance];[self myCities];return;}
        [self utilityPage:k-1000];return;
    }else if(k>=400&&k<500){
        NSNumber *page=@(k-400);if([sectionStars containsObject:page])[sectionStars removeObject:page];else [sectionStars addObject:page];
        [NSUserDefaults.standardUserDefaults setObject:sectionStars forKey:@"sectionStars"];
    }else if(k>=200&&k<=208){
        personGroup=k-200;rosterOffset=0;[self utilityPage:49];return;
    }else if(k>=101&&k<=160){
        if(!c.toggle(k-100,districtID,w.now())){forecastText.text=@"Сначала отмените несовместимую льготу";return;}
        bool enabled=districtID?bool(c.areas.at(districtID).rules&c.bit(k-100)):c.on(k-100);
        x.message(0,0,w.now(),1,std::string(enabled?"Введено · ":"Отменено · ")+ca::money::laws[k-101].name);
        w.e.tune(w.sim);
    }
    else switch(k){
        case 99:x.autoTowers=!x.autoTowers;[NSUserDefaults.standardUserDefaults setBool:!x.autoTowers forKey:@"disableRadioLink"];break;
        case 98:{
            int moving=0,cars=0;unsigned long long passed=0;
            for(auto &v:w.sim.agents)if(!v.foot&&v.step!=ca::traffic::Done&&v.step!=ca::traffic::Parked){cars++;moving+=v.speed>.15f;}
            for(auto &n:w.sim.net.nodes)passed+=n.passed;
            NSString *info=[NSString stringWithFormat:@"%.1f FPS · %.1f мс/кадр · ×%.2f\nПамять %@\nМашин в движении %d из %d\nПроездов через узлы %llu\n%@",deviceFPS,1000./std::max(1.,deviceFPS),actualRate,footprint?[NSByteCountFormatter stringFromByteCount:footprint countStyle:NSByteCountFormatterCountStyleMemory]:@"—",moving,cars,passed,[[techLog.reverseObjectEnumerator allObjects] componentsJoinedByString:@"\n"]];
            UIAlertController *log=[UIAlertController alertControllerWithTitle:@"Последний замер и события" message:info preferredStyle:UIAlertControllerStyleAlert];
            [log addAction:[UIAlertAction actionWithTitle:@"Закрыть" style:UIAlertActionStyleCancel handler:nil]];
            [self presentViewController:log animated:YES completion:nil];return;
        }
        case 96:showPlayTime=!showPlayTime;financeBody.contentOffset=CGPointZero;break;
        case 97:timeWindow=(timeWindow+1)%4;break;
        case 93:[self cityInput:7 index:0];return;
        case 94:riftCategory=(riftCategory+1)%11;riftStart=0;break;
        case 95:[self closeFinance];[self openFlow];engine->stopMap=true;return;
        case 59:[self reliefMenu];return;
        case 60:[self signalTool];return;
        case 61:case 62:case 63:case 64:{
            auto &g=w.g;auto &net=w.sim.net;
            if(!net.junctionMap.count(signalKey))return;
            auto &q=g.programs[signalKey];
            if(k==61)g.signals[signalKey]=!net.nodes.at(net.junctionMap.at(signalKey)).signal;
            if(k==62)g.signals.erase(signalKey);
            if(k==63)q.mode=(q.mode+1)%7;
            if(k==64){
                int kind=(q.kind+1)%6;q={};q.kind=kind;
                if(kind==1){q.green=16;q.cross=10;q.guard=2;}
                if(kind==2){q.walkTime=17;q.cross=4;}
                if(kind==3){q.mode=5;q.green=21;q.guard=3;}
                if(kind==4){q.mode=2;q.green=18;q.cross=8;}
                if(kind==5){q.green=q.cross=12;q.guard=5;}
            }
            engine->rebuildStreets(true);break;
        }
        case 30:x.autoFiber=!x.autoFiber;break;
        case 31:x.autoHeat=!x.autoHeat;break;
        case 32:if(!x.heatRuns.empty())x.heatRuns.pop_back();break;
        case 33:[self closeFinance];[self openLibrary];[self resetShelf];selectedCategory=@"Отопление";[self applyShelf];return;
        case 34:districtID=0;break;
        case 35:[self cityInput:3 index:districtID];return;
        case 36:if(c.areas.count(districtID)){auto &d=c.areas.at(districtID);d.type=(d.type+1)%9;}break;
        case 37:if(c.areas.count(districtID)){auto &d=c.areas.at(districtID);d.color=(d.color+1)%6;}break;
        case 38:case 39:{
            if(!c.areas.count(districtID))return;
            auto alert=[UIAlertController alertControllerWithTitle:k==38?@"К какому району присоединить?":@"Удалить границы и правила района?" message:@"Здания и жители сохранятся" preferredStyle:UIAlertControllerStyleAlert];
            auto add=[&](int dst,NSString *title){
                int src=districtID;
                [alert addAction:[UIAlertAction actionWithTitle:title style:UIAlertActionStyleDestructive handler:^(UIAlertAction *a){
                    auto &bank=self->engine->economy.council;bank.merge(src,dst);bank.index(self->engine->district);self->districtID=dst;[self showFinance];
                }]];
            };
            if(k==39)add(0,@"Удалить");else for(auto &entry:c.areas)if(entry.first!=districtID)add(entry.first,CAString(entry.second.name.c_str()));
            [alert addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
            [self presentViewController:alert animated:YES completion:nil];return;
        }
        case 40:c.advanced=!c.advanced;break;
        case 41:showPlayTime=false;cityChart=0;[self utilityPage:41];return;
        case 42:[self closeFinance];[self lifeView:1];return;
        case 43:[self cityInput:4 index:0];return;
        case 44:educationFilter=(educationFilter+1)%8;rosterOffset=0;break;
        case 45:happyFilter=(happyFilter+20)%120;rosterOffset=0;break;
        case 46:if(!districtID){[self utilityPage:44];return;}filterDistrict=!filterDistrict;rosterOffset=0;break;
        case 47:rosterOffset=std::max(0,rosterOffset-20);break;
        case 48:rosterOffset+=20;break;
        case 49:[self cityInput:5 index:0];return;
        case 50:sectionShelf=(sectionShelf+1)%3;break;
        case 51:[self cityInput:6 index:0];return;
        case 52:riftMode=(riftMode+1)%7;riftStart=0;break;
        case 58:riftStart=std::max(0,riftStart-12);break;
        case 54:riftStart+=12;break;
        case 55:case 56:case 57:x.notifications^=1<<(k-55);break;
        case 53:engine->networks.lightPolicy=(engine->networks.lightPolicy+1)%4;break;
        case 1:[self cityInput:0 index:0];return;
        case 2:citySort=(citySort+1)%4;break;
        case 3:cityDensity=(cityDensity+1)%4;break;
        case 4:cityShelf=(cityShelf+1)%3;break;
        case 5:riftStart=0;cityTopic=(cityTopic+1)%3;break;
        case 6:x.publish=!x.publish;break;
        case 7:{int mode=(l.mode+1)%7;l={};l.mode=mode;}l.color=l.mode;break;
        case 8:l.period=(l.period+1)%5;break;
        case 9:l.color=(l.color+1)%7;break;
        case 10:l.variant=(l.variant+1)%(l.mode==0?8:l.mode==1?5:4);break;
        case 11:
            if(l.mode==4&&l.shared){l.shared=false;l.streetRail=true;}
            else if(l.streetRail)l.streetRail=false;
            else l.shared=!l.shared;break;
        case 12:[self cityInput:1 index:0];return;
        case 13:{
            if(!tr.build(l,w,engine->surface)){forecastText.text=CAString(tr.error.c_str());return;}
            long long price=tr.price(l);
            [self confirmMoney:@"Подтвердить маршрут?" detail:[NSString stringWithFormat:@"Пути · %lld ₽. Остановок · %zu",price,l.stops.size()-1] run:^{
                auto &system=self->engine->growth.transit;
                if(system.commit(self->engine->draftLine,self->engine->civicWorld(),self->engine->surface)){
                    self->engine->draftLine={};[self showFinance];
                }else self->forecastText.text=CAString(system.error.c_str());
            }];return;
        }
        case 14:if(tr.lines.count(l.id)){auto &v=tr.lines.at(l.id);l.enabled=v.enabled=!v.enabled;}break;
        case 15:if(!tr.busy(l.id)){tr.lines.erase(l.id);l={};}else{forecastText.text=@"Дождитесь завершения рейсов";return;}break;
        case 16:l={};break;
        case 17:x.land.brush=(x.land.brush+1)%3;break;
        case 18:w.market.fieldSize.erase(cityKey);w.market.passes.erase(cityKey);if(x.land.areas.erase(cityKey)&&w.d.lots.count(cityKey))w.d.lots.at(cityKey).areaYield=0;break;
        case 19:cityPeriod=(cityPeriod+1)%5;break;
        case 20:cityGroup=cityDensity=cityFilter=cityShelf=citySort=0;cityQuery=nil;break;
        case 22:tr.corridor=(tr.corridor+1)%10;break;
        case 23:l.reverseStops();break;
        case 24:{
            ca::metro::Line copy;
            copy.mode=l.mode;copy.color=(l.color+1)%7;copy.stops=l.stops;copy.bends=l.bends;
            copy.shared=l.shared;copy.streetRail=l.streetRail;copy.period=l.period;copy.count=l.count;copy.variant=l.variant;
            copy.name=l.name+" · 2";copy.interval=l.interval;copy.fare=l.fare;l=std::move(copy);
            break;
        }
        case 25:tr.chartMode=(tr.chartMode+1)%7;break;
        case 26:tr.span=tr.span==1?7:tr.span==7?30:tr.span==30?365:1;break;
        case 21:if(l.stops.size()>2)std::swap(l.stops[l.stops.size()-1],l.stops[l.stops.size()-2]);break;
    }
    CGPoint offset=financeBody.contentOffset;[self showFinance];if(k==97||k>=60000||(k>=101&&k<=160)||k==5||k==6||k==25||k==26||k==22)financeBody.contentOffset=offset;
}
-(void)markCity:(ca::V)point{
    auto &pts=engine->survey;auto &land=engine->growth.land;auto w=engine->civicWorld();
    if(cityTool==15){
        int shape=engine->earth.shape;
        if(!shape||(shape==1&&pts.size()==2))pts.clear();
        if(pts.size()<96)pts.push_back(point);
        [self reliefPreview];return;
    }
    if(cityTool<=2||cityTool==6||cityTool==7)pts.clear();
    if(cityTool>=13)pts.clear();
    if((cityTool==4||cityTool==9)&&pts.size()==2)pts.clear();
    if(cityTool==5&&pts.size()==3)pts.clear();
    pts.push_back(point);
    if(cityTool>=8){
        if(cityTool==9&&pts.size()==2)surveyCaption.text=[NSString stringWithFormat:@"Теплопровод · %.0f м · %.0f ₽",ca::road::flat(pts[1]-pts[0]),14*ca::road::flat(pts[1]-pts[0])];
        else if(cityTool==13)surveyCaption.text=@"Подтвердите переключение освещения улицы";
        else if(cityTool==14)surveyCaption.text=@"Гидрант у здания · наземный → подземный → снять";
        else surveyCaption.text=[NSString stringWithFormat:@"Отмечено точек · %zu",pts.size()];
    }
    if(cityTool==7){
        auto h=w.g.closest(point,14,true);
        int mode=engine->growth.transit.corridor;
        if(h.index<0||w.g.edges[h.index].type>3||(mode>=5&&(w.g.edges[h.index].type==0||w.g.edges[h.index].type==3))){surveyCaption.text=@"Для ЖД нужна улица на 4 или 6 полос";return;}
        auto &edge=w.g.edges[h.index];
        surveyCaption.text=edge.corridor==mode?@"Профиль уже установлен":[NSString stringWithFormat:@"Переоборудование · %lld ₽ · подтвердите",llround(ca::road::metres(edge.path)*(mode>=3?27:mode?7:0))];
    }
    if(cityTool==1){
        land.scatter(w,engine->surface,point);
        surveyCaption.text=[NSString stringWithFormat:@"Посадка · %zu шт. · %zu ₽",land.preview.size(),land.preview.size()*(land.kind<16?32:11)];
    }else if(cityTool==3){
        ca::metro::Area a;a.points=pts;auto why=land.survey(cityKey,a,w,engine->surface);
        surveyCaption.text=why.empty()?[NSString stringWithFormat:@"%.2f га · %zu клеток · ресурс %d%%",a.hectares,a.cells.size(),a.richness]:CAString(why.c_str());
    }else if(cityTool==4&&pts.size()==2)surveyCaption.text=[NSString stringWithFormat:@"Оптика · %.0f м · %d ₽",ca::road::flat(pts[1]-pts[0]),int(9*ca::road::flat(pts[1]-pts[0]))];
    else if(cityTool==5&&pts.size()==3)surveyCaption.text=[NSString stringWithFormat:@"ВПП с рулёжными путями · %d ₽",int(300*ca::road::flat(pts[1]-pts[0]))];
}
-(void)endSurvey:(UIButton*)b{
    if(cityTool==15){[self finishRelief:b.tag];return;}
    auto &pts=engine->survey;auto &x=engine->growth;auto &land=x.land;auto w=engine->civicWorld();
    if(!b.tag){if(!pts.empty())pts.pop_back();land.preview.clear();surveyCaption.text=[NSString stringWithFormat:@"Осталось точек · %zu",pts.size()];return;}
    if(b.tag==1){
        if(pts.empty())return;
        auto &c=w.e.council;
        if(cityTool==13){
            auto hit=w.g.closest(pts[0],14,true);
            if(hit.index<0||!ca::road::types[w.g.edges[hit.index].type].lights){surveyCaption.text=@"Выберите улицу с фонарями";return;}
            auto key=w.g.edges[hit.index].uid;auto &dark=engine->networks.darkStreets;
            if(!dark.erase(key))dark.insert(key);
        }
        if(cityTool==14){
            float best=26;uint64_t key=0;
            for(auto &item:w.d.lots){float dist=ca::road::flat(item.second.streetGate-pts[0]);if(dist<best){key=item.first;best=dist;}}
            if(!key){surveyCaption.text=@"Укажите вход со стороны улицы";return;}
            auto &svc=engine->response;svc.hydrants[key]=(svc.hydrant(w,key)+1)%3;svc.painted=-1;
        }
        if(cityTool==9){
            if(pts.size()!=2||w.g.closest(pts[0],18,true).index<0||w.g.closest(pts[1],18,true).index<0){surveyCaption.text=@"Укажите две точки у улиц";return;}
            if(!w.e.spend(llround(14*ca::road::flat(pts[1]-pts[0])),ca::money::Networks)){surveyCaption.text=@"Недостаточно денег";return;}
            x.heatRuns.emplace_back(pts[0],pts[1]);
        }
        if(cityTool==8||cityTool==12){
            if(pts.size()<3){surveyCaption.text=@"Укажите хотя бы три вершины";return;}
            std::vector<int> cells;
            for(int j=0;j<16384;j++)if(ca::metro::inside(c.center(j),pts)&&(cityTool==8||c.district(c.center(j))==districtID))cells.push_back(j);
            if(cells.empty()||(cityTool==12&&(!c.areas.count(districtID)||cells.size()==c.areas.at(districtID).cells.size()))){surveyCaption.text=@"Измените контур района";return;}
            districtID=c.create();for(int j:cells)c.paint(districtID,j);
        }
        if((cityTool==10||cityTool==11)&&c.areas.count(districtID)){
            for(auto pt:pts)if(cityTool==10||c.district(pt)==districtID)c.paint(cityTool==10?districtID:0,c.cell(pt));
        }
        if(cityTool>=8){c.index(w.d);engine->overlayMinute=-1;}
        if(cityTool==7){
            auto h=w.g.closest(pts[0],14,true);
            if(h.index<0||w.g.edges[h.index].type>3)return;
            auto &edge=w.g.edges[h.index];int mode=x.transit.corridor;
            if(mode>=5&&(edge.type==0||edge.type==3))return;
            if(edge.corridor!=mode){
                if(!w.e.spend(llround(ca::road::metres(edge.path)*(mode>=3?27:mode?7:0)),ca::money::Road)){
                    surveyCaption.text=@"Недостаточно денег";return;
                }
                edge.corridor=mode;engine->rebuildStreets();
            }
        }
        if(cityTool==1&&!land.plant(w)){surveyCaption.text=@"Нет места или средств";return;}
        if(cityTool==2&&c.on(19)){surveyCaption.text=@"Действует защита лесов";return;}
        if(cityTool==2)land.erase(pts[0]);
        if(cityTool==3){
            ca::metro::Area a;a.points=pts;auto why=land.survey(cityKey,a,w,engine->surface);
            if(!why.empty()){surveyCaption.text=CAString(why.c_str());return;}
            land.areas[cityKey]=std::move(a);land.geology(w,engine->surface);
        }
        if(cityTool==4){
            if(pts.size()!=2||w.g.closest(pts[0],18,true).index<0||w.g.closest(pts[1],18,true).index<0){surveyCaption.text=@"Укажите две точки у улиц";return;}
            if(!w.e.spend(int(9*ca::road::flat(pts[1]-pts[0])),ca::money::Networks))return;
            land.fiber.emplace_back(pts[0],pts[1]);
        }
        if(cityTool==5){
            if(pts.size()!=3||!w.p.places.count(cityKey)||ca::road::flat(pts[1]-pts[0])<120||ca::road::flat(pts[2]-ca::metro::gate(w,cityKey))>75){surveyCaption.text=@"ВПП от 120 м и перрон до 75 м от терминала";return;}
            if(!w.e.spend(int(300*ca::road::flat(pts[1]-pts[0])),ca::money::Road))return;
            x.transit.strips[cityKey]={cityKey,pts[0],pts[1],pts[2]};
        }
        if(cityTool==6&&!engine->draftLine.stops.empty()){
            auto &l=engine->draftLine;l.bends.resize(l.stops.size());l.bends.back()=pts[0];
        }
    }
    int page=cityTool==14?27:cityTool==13?21:cityTool==9?43:cityTool>=8?44:(cityTool==4?37:cityTool>=5?38:39);cityTool=0;pts.clear();land.preview.clear();[self syncPanels];[self utilityPage:page];
}
-(void)hidePins{
    for(UIButton *b in pins)b.hidden=YES;
    pinTime=0;
}
-(void)updatePins{
    if(inMenu||photoMode||self.presentedViewController||!settings.hidden||!financePanel.hidden||
       !propertyPanel.hidden||!lifePanel.hidden||!flowSettings.hidden||hud.hidden||cityMenu.hidden||
       engine->gallery||engine->placement.active||engine->trafficMap||cityTool){
        if(pinTime)[self hidePins];return;
    }
    if(!engine||CACurrentMediaTime()<pinTime)return;
    pinTime=CACurrentMediaTime()+.12;
    for(UIButton *b in pins)b.hidden=YES;
    if(cityMenu.hidden||!financePanel.hidden||!propertyPanel.hidden||!lifePanel.hidden)return;
    auto &x=engine->growth;auto w=engine->civicWorld();
    if(shownLevel!=w.e.level){
        shownLevel=w.e.level;
        UIButtonConfiguration *cfg=cityMenu.configuration;cfg.title=[NSString stringWithFormat:@"Город %d",shownLevel];cityMenu.configuration=cfg;
        [UIView animateWithDuration:.18 animations:^{self->cityMenu.transform=CGAffineTransformMakeScale(1.09,1.09);} completion:^(BOOL ok){self->cityMenu.transform=CGAffineTransformIdentity;}];
    }
    riftCount.hidden=!x.unread||!x.publish;
    if(!riftCount.hidden)riftCount.text=[NSString stringWithFormat:@"%d",x.unread];
    if(!x.feed.empty()&&x.notifies(x.feed.front().topic)&&x.feed.front().when==w.now()&&noticeEnd<CACurrentMediaTime()){
        noticeText.text=CAString(x.feed.front().text.c_str());noticeEnd=CACurrentMediaTime()+3;
    }
    CGSize size=canvas.bounds.size;auto camera=engine->camera.frame(engine->surface,size.width/size.height);
    CGRect safe=UIEdgeInsetsInsetRect(self.view.bounds,self.view.safeAreaInsets);int count=0;
    NSArray *symbols=@[@"bolt.slash.fill",@"drop",@"water.waves",@"drop.triangle",@"trash.fill",@"flame.fill",@"cross.fill",@"shield.fill",@"wifi.slash",@"envelope",@"book",@"person.2",@"cart",@"shippingbox",@"truck.box",@"parkingsign",@"speaker.wave.3",@"smoke",@"rublesign.circle",@"road.lanes",@"hammer",@"bus"];
    for(int priority=0;priority<2;priority++)for(auto &entry:x.sites){
        int kind=entry.second.problem;
        if(kind<0||(kind<8?0:1)!=priority||!w.d.lots.count(entry.first))continue;
        auto &site=w.d.lots.at(entry.first);
        if(kind<=2&&!site.meter.fault&&site.meter.ratio(kind)>=.999f)continue;
        auto rel=site.center+ca::V{0,site.height()+6,0}-camera.eye;
        float z=ca::dot(rel,camera.forward);if(z<=0||z>880)continue;
        CGFloat sx=(.5+.5*ca::dot(rel,camera.right)/(z*camera.tx))*size.width;
        CGFloat sy=(.5-.5*ca::dot(rel,camera.up)/(z*camera.ty))*size.height;
        if(sy<safe.origin.y+78||sy>CGRectGetMaxY(safe)-80||sx<safe.origin.x+26||sx>CGRectGetMaxX(safe)-26||CGRectContainsPoint(cityMenu.frame,CGPointMake(sx,sy))||CGRectContainsPoint(financeButton.frame,CGPointMake(sx,sy)))continue;
        CGFloat side=MAX(31.,44.-z*.016);CGRect rect=CGRectMake(sx-side/2,sy-side/2,side,side);
        bool skip=false;for(int j=0;j<count;j++)if(CGRectIntersectsRect(rect,pins[j].frame)){skip=true;break;}
        if(skip)continue;
        if(count==int(pins.count)){
            UIButton *b=[UIButton buttonWithType:UIButtonTypeCustom];[b addTarget:self action:@selector(openPin:) forControlEvents:UIControlEventTouchUpInside];[self.view addSubview:b];[pins addObject:b];
        }
        UIButton *b=pins[count++];b.tag=(NSInteger)entry.first;b.frame=rect;b.layer.cornerRadius=side*.45;b.hidden=NO;
        b.tintColor=priority?UIColor.systemYellowColor:UIColor.systemOrangeColor;b.backgroundColor=ink();
        [b setImage:[UIImage systemImageNamed:symbols[kind]]?:[UIImage systemImageNamed:@"exclamationmark.triangle"] forState:UIControlStateNormal];
        b.accessibilityLabel=CAString(ca::metro::issues[kind]);if(count>=20)return;
    }
}
-(void)openPin:(UIButton*)b{cityKey=uint64_t(b.tag);[self utilityPage:42];}
