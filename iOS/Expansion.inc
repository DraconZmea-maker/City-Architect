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
-(void)openCity{[self utilityPage:32];}
-(void)showCityCatalog{[self closeExtra];[self openLibrary];}
-(void)rememberModel{
    NSNumber *n=@(ca::metro::code(engine->placement.choice));
    [recentIDs removeObject:n];[recentIDs insertObject:n atIndex:0];if(recentIDs.count>30)[recentIDs removeLastObject];
    [NSUserDefaults.standardUserDefaults setObject:recentIDs forKey:@"recent12"];
}
-(void)setCityParameter:(int)code value:(int)n{
    auto &x=engine->growth;auto &l=engine->draftLine;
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
    UIAlertController *a=[UIAlertController alertControllerWithTitle:kind==0?@"Поиск по названию":kind==1?@"Название линии":@"Ответ администрации" message:nil preferredStyle:UIAlertControllerStyleAlert];
    [a addTextFieldWithConfigurationHandler:^(UITextField *f){f.placeholder=kind==0?@"Оставьте пустым для сброса":@"Введите текст";}];
    [a addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
    [a addAction:[UIAlertAction actionWithTitle:@"Готово" style:UIAlertActionStyleDefault handler:^(UIAlertAction *v){
        NSString *s=a.textFields.firstObject.text?:@"";
        if(kind==0)self->cityQuery=s;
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
    u.inspected=0;u.inspection.clear();layerText.hidden=n==0;
    layerText.text=[NSString stringWithFormat:@"%@\n%@",CAString(ca::metro::layers[n]),(t.layer==1||ca::utility::groundLayer(u.layer))?@"Жёлтый · высокая концентрация":n==7||n==8?@"Длина стрелки · сила ветра":@"Красный · низко     Зелёный · высоко"];
    [self closeFinance];
}
-(void)cityAction:(UIButton*)sender{
    namespace ex=ca::metro;
    int k=int(sender.tag);auto &x=engine->growth;auto &l=engine->draftLine;auto &tr=x.transit;
    auto w=engine->civicWorld();
    if(k>=70000){
        int idx=(k-70000)/5,cmd=(k-70000)%5;if(idx>=int(x.feed.size()))return;
        auto &m=x.feed[idx];
        if(cmd==0&&w.p.alive(m.author)){[self closeFinance];[self showPerson:m.author];return;}
        if(cmd==1&&w.d.lots.count(m.site)){auto p=w.d.lots.at(m.site).center;engine->target.x=p.x;engine->target.z=p.z;engine->target.distance=128;[self closeFinance];return;}
        if(cmd==2)m.likes^=1;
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
        surveyCaption.text=(@[@"",@"Коснитесь земли для предпросмотра",@"Выберите место удаления",@"Расставьте вершины границы по порядку",@"Оптика · начало и конец у улиц",@"ВПП от 120 м · два конца и перрон",@"Укажите изгиб после последней остановки",@"Выберите городскую улицу с 2, 4 или 6 полосами"])[cityTool];return;
    }else if(k>=1000){[self utilityPage:k-1000];return;}
    else switch(k){
        case 1:[self cityInput:0 index:0];return;
        case 2:citySort=(citySort+1)%4;break;
        case 3:cityDensity=(cityDensity+1)%4;break;
        case 4:cityShelf=(cityShelf+1)%3;break;
        case 5:cityTopic=(cityTopic+1)%3;break;
        case 6:x.publish=!x.publish;break;
        case 7:{int mode=(l.mode+1)%7;l={};l.mode=mode;}l.color=l.mode;break;
        case 8:l.period=(l.period+1)%5;break;
        case 9:l.color=(l.color+1)%7;break;
        case 10:l.variant=(l.variant+1)%(l.mode==0?8:l.mode==1?5:4);break;
        case 11:l.shared=!l.shared;break;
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
        case 18:if(x.land.areas.erase(cityKey)&&w.d.lots.count(cityKey))w.d.lots.at(cityKey).areaYield=0;break;
        case 19:cityPeriod=(cityPeriod+1)%5;break;
        case 20:cityGroup=cityDensity=cityFilter=cityShelf=citySort=0;cityQuery=nil;break;
        case 22:tr.corridor=(tr.corridor+1)%5;break;
        case 23:l.reverseStops();break;
        case 24:{
            ca::metro::Line copy;
            copy.mode=l.mode;copy.color=(l.color+1)%7;copy.stops=l.stops;copy.bends=l.bends;
            copy.shared=l.shared;copy.period=l.period;copy.count=l.count;copy.variant=l.variant;
            copy.name=l.name+" · 2";copy.interval=l.interval;copy.fare=l.fare;l=std::move(copy);
            break;
        }
        case 25:tr.chartMode=(tr.chartMode+1)%7;break;
        case 26:tr.span=tr.span==1?7:tr.span==7?30:tr.span==30?365:1;break;
        case 21:if(l.stops.size()>2)std::swap(l.stops[l.stops.size()-1],l.stops[l.stops.size()-2]);break;
    }
    CGPoint offset=financeBody.contentOffset;[self showFinance];if(k>=60000||k==5||k==6||k==25||k==26||k==22)financeBody.contentOffset=offset;
}
-(void)markCity:(ca::V)point{
    auto &pts=engine->survey;auto &land=engine->growth.land;auto w=engine->civicWorld();
    if(cityTool<=2||cityTool==6||cityTool==7)pts.clear();
    if(cityTool==4&&pts.size()==2)pts.clear();
    if(cityTool==5&&pts.size()==3)pts.clear();
    pts.push_back(point);
    if(cityTool==7){
        auto h=w.g.closest(point,14,true);
        int mode=engine->growth.transit.corridor;
        if(h.index<0||w.g.edges[h.index].type>2){surveyCaption.text=@"Выберите обычную городскую улицу";return;}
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
    auto &pts=engine->survey;auto &x=engine->growth;auto &land=x.land;auto w=engine->civicWorld();
    if(!b.tag){if(!pts.empty())pts.pop_back();land.preview.clear();surveyCaption.text=[NSString stringWithFormat:@"Осталось точек · %zu",pts.size()];return;}
    if(b.tag==1){
        if(pts.empty())return;
        if(cityTool==7){
            auto h=w.g.closest(pts[0],14,true);
            if(h.index<0||w.g.edges[h.index].type>2)return;
            auto &edge=w.g.edges[h.index];int mode=x.transit.corridor;
            if(edge.corridor!=mode){
                if(!w.e.spend(llround(ca::road::metres(edge.path)*(mode>=3?27:mode?7:0)),ca::money::Road)){
                    surveyCaption.text=@"Недостаточно денег";return;
                }
                edge.corridor=mode;engine->rebuildStreets();
            }
        }
        if(cityTool==1&&!land.plant(w)){surveyCaption.text=@"Нет места или средств";return;}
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
    int page=(cityTool==4?37:cityTool>=5?38:39);cityTool=0;pts.clear();land.preview.clear();[self syncPanels];[self utilityPage:page];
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
    if(x.publish&&!x.feed.empty()&&x.feed.front().when==w.now()&&noticeEnd<CACurrentMediaTime()){
        noticeText.text=CAString(x.feed.front().text.c_str());noticeEnd=CACurrentMediaTime()+3;
    }
    CGSize size=canvas.bounds.size;auto camera=engine->camera.frame(engine->surface,size.width/size.height);
    CGRect safe=UIEdgeInsetsInsetRect(self.view.bounds,self.view.safeAreaInsets);int count=0;
    NSArray *symbols=@[@"bolt.slash.fill",@"drop",@"water.waves",@"drop.triangle",@"trash.fill",@"flame.fill",@"cross.fill",@"shield.fill",@"wifi.slash",@"envelope",@"book",@"person.2",@"cart",@"shippingbox",@"truck.box",@"parkingsign",@"speaker.wave.3",@"smoke",@"rublesign.circle",@"road.lanes",@"hammer",@"bus"];
    for(int priority=0;priority<2;priority++)for(auto &entry:x.sites){
        int kind=entry.second.problem;
        if(kind<0||(kind<8?0:1)!=priority||!w.d.lots.count(entry.first))continue;
        auto &site=w.d.lots.at(entry.first);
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
