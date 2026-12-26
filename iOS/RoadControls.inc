// Methods of Atlas. The editor never mutates the graph in a gesture callback.
-(void)buildRoadControls {
    roadEntry=[self button:@"Дороги" symbol:@"road.lanes" action:@selector(toggleRoads) primary:YES];
    [self.view addSubview:roadEntry];
    roadPanel=plate();[self.view addSubview:roadPanel];
    roadSelect=[self button:nil symbol:@"square.grid.2x2.fill" action:@selector(chooseRoad) primary:NO];
    roadSelect.accessibilityLabel=@"Каталог дорог";
    [roadPanel addSubview:roadSelect];
    roadStats=label(@"",14,UIFontWeightSemibold,cloud());
    roadHint=label(@"",13,UIFontWeightMedium,mint());
    roadQuote=label(@"",15,UIFontWeightBold,mint());
    roadQuote.textAlignment=NSTextAlignmentRight;
    [roadPanel addSubview:roadStats];[roadPanel addSubview:roadHint];[roadPanel addSubview:roadQuote];
    roadActions=[NSMutableArray array];
    NSArray *names=@[@"Траектория",@"Параметры",@"Ниже",@"Выше",@"Под землёй",@"Снос",@"Привязки",@"Отменить действие",@"Сбросить проект",@"Подтвердить",@"Закрыть"];
    NSArray *symbols=@[@"arrow.up.right",@"slider.horizontal.3",@"minus",@"plus",@"square.3.layers.3d",@"trash",@"scope",@"arrow.uturn.backward",@"xmark",@"checkmark",@"chevron.down"];
    for(int i=0;i<11;i++){
        UIButton *b=[self button:nil symbol:symbols[i] action:@selector(toolPress:) primary:i==9];
        b.accessibilityLabel=names[i];b.tag=i;
        UIButtonConfiguration *cfg=b.configuration;
        if(!cfg.image)cfg.image=[UIImage systemImageNamed:@"pencil"];
        if(i<7){
            cfg.attributedTitle=[[NSAttributedString alloc] initWithString:names[i] attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:10 weight:UIFontWeightMedium]}];
            cfg.imagePlacement=NSDirectionalRectEdgeTop;cfg.imagePadding=2;
            cfg.contentInsets=NSDirectionalEdgeInsetsMake(1,0,1,0);
        }
        b.configuration=cfg;
        [roadActions addObject:b];[roadPanel addSubview:b];
    }
    catalog=plate();[self.view addSubview:catalog];
    place(catalog,[self button:@"Дороги с рельсами" symbol:@"tram.fill" action:@selector(railTypes) primary:NO],7,184,252,42);
    place(catalog,[self button:@"Организация движения" symbol:@"trafficlight" action:@selector(signalTool) primary:NO],266,184,289,42);
    catalogItems=[NSMutableArray array];catalogIcons=[NSMutableArray array];
    for(int i=0;i<9;i++){
        auto profile=ca::road::types[i];
        NSString *name=[NSString stringWithUTF8String:profile.name];
        UIButton *b=[UIButton buttonWithType:UIButtonTypeCustom];b.tag=i;
        b.layer.cornerRadius=10;b.accessibilityLabel=name;
        [catalogIcons addObject:streetIcon(i)];
        place(b,[[UIImageView alloc] initWithImage:catalogIcons[i]],7,8,42,38);
        place(b,label(name,14,UIFontWeightSemibold,cloud()),56,5,118,22);
        NSString *info=[NSString stringWithFormat:@"%.0f м  ·  %d ₽/м",profile.width,profile.rate];
        place(b,label(info,12,UIFontWeightMedium,mint()),56,27,116,20);
        [b addTarget:self action:@selector(setRoadType:) forControlEvents:UIControlEventTouchUpInside];
        place(catalog,b,7+185*(i%3),7+59*(i/3),180,54);[catalogItems addObject:b];
    }
    snaps=plate();[self.view addSubview:snaps];
    NSArray *options=@[@"К дорогам",@"Сетка 8 м",@"Углы 15°",@"К узлам",@"Параллели и 90°",@"К высоте"];
    for(int i=0;i<6;i++){
        CGFloat x=13+(i%2)*202,y=10+(i/2)*44;
        place(snaps,label(options[i],14,UIFontWeightMedium,cloud()),x,y,135,33);
        UISwitch *sw=[UISwitch new];sw.tag=i;sw.on=i==0||i==3||i==5;sw.onTintColor=mint();
        [sw addTarget:self action:@selector(snapChange:) forControlEvents:UIControlEventValueChanged];
        place(snaps,sw,x+138,y,51,31);
    }
    [self buildTrajectory];
    plainButton=[self button:@"На равнину" symbol:@"mountain.2.fill" action:@selector(plainView) primary:NO];
    plainButton.backgroundColor=ink();plainButton.layer.cornerRadius=12;
    [self.view addSubview:plainButton];
    catalog.hidden=snaps.hidden=roadPanel.hidden=plainButton.hidden=YES;
    roadTap=[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(mapTap:)];
    trace=[[UILongPressGestureRecognizer alloc] initWithTarget:self action:@selector(tracePath:)];
    trace.minimumPressDuration=.32;trace.allowableMovement=7;
    trace.numberOfTouchesRequired=1;trace.delegate=self;
    [canvas addGestureRecognizer:roadTap];[canvas addGestureRecognizer:trace];
    roadTap.enabled=trace.enabled=NO;
}
-(void)layoutRoadControls:(CGRect)s {
    CGFloat cx=CGRectGetMidX(s),bot=CGRectGetMaxY(s)-6;
    CGFloat w=MIN(740.,s.size.width-12),h=103;
    roadEntry.frame=CGRectMake(cx-123,bot-51,118,48);
    roadPanel.frame=CGRectMake(cx-w/2,bot-h,w,h);
    roadSelect.frame=CGRectMake(7,5,61,44);
    roadStats.frame=CGRectMake(76,4,w-337,22);
    roadHint.frame=CGRectMake(76,25,w-92,21);
    roadQuote.frame=CGRectMake(w-257,4,244,22);
    CGFloat actionWidth=48,toolWidth=(w-14-4*actionWidth)/7;
    for(int i=0;i<11;i++){
        CGFloat x=7+MIN(i,7)*toolWidth+MAX(i-7,0)*actionWidth;
        roadActions[i].frame=CGRectMake(x,51,(i<7?toolWidth:actionWidth)-3,46);
    }
    plainButton.frame=CGRectMake(CGRectGetMaxX(s)-239,s.origin.y+10,142,44);
    catalog.frame=CGRectMake(cx-282,bot-h-242,564,232);
    snaps.frame=CGRectMake(cx+w/2-420,bot-h-154,417,142);
    trajectory.frame=CGRectMake(cx-296,bot-h-196,592,186);
    tune.frame=CGRectMake(cx-200,bot-h-195,400,184);
}
-(void)plainView{
    engine->target={-430,300,0,1.21f,!zoningUI&&engine->editor.mode>=ca::road::Clover?735.f:242.f};
    [self closePopups];
}
-(void)toggleRoads{
    editingRoads=!editingRoads;
    if(!editingRoads)engine->editor.reset();
    [self syncPanels];[self updateRoadUI];
}
-(void)chooseRoad{BOOL visible=catalog.hidden;[self closePopups];catalog.hidden=!visible;}
-(void)railTypes{
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"Дороги с рельсами" message:@"Для модернизации используйте режим замены. Количество полос указано с учётом путей." preferredStyle:UIAlertControllerStyleAlert];
    NSArray *names=@[@"Трамвай · 2 полосы",@"Трамвай · 4 полосы",@"Трамвай · 6 полос",@"Выделенное полотно",@"Совмещённые полосы",@"Односторонняя с трамваем",@"Пешеходная с трамваем",@"Отдельная линия трамвая",@"ЖД и 2 автомобильные полосы",@"ЖД и 4 автомобильные полосы",@"Промышленная с ЖД",@"Портовая с ЖД",@"Спецзона с ЖД"];
    for(int i=0;i<int(names.count);i++){
        [a addAction:[UIAlertAction actionWithTitle:names[i] style:UIAlertActionStyleDefault handler:^(UIAlertAction *v){
            self->catalog.hidden=YES;
            if(i==7){
                self->editingRoads=NO;self->engine->draftLine={};self->engine->draftLine.mode=1;
                [self syncPanels];[self utilityPage:38];return;
            }
            int profiles[]={0,1,2,1,1,3,0,0,1,2,1,2,1},rules[]={3,3,3,4,3,3,4,0,5,6,7,8,9};
            auto &r=self->engine->editor;r.kind=profiles[i];r.corridor=rules[i];
            if(r.mode==ca::road::Remove)r.mode=ca::road::Replace;
            r.refresh(self->engine->surface);[self updateRoadUI];
        }]];
    }
    [a addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
    [self presentViewController:a animated:YES completion:nil];
}
-(void)setRoadType:(UIButton*)sender{
    auto &r=engine->editor;r.kind=int(sender.tag);r.corridor=0;
    if(r.mode==ca::road::Remove)r.mode=ca::road::Replace;
    r.refresh(engine->surface);catalog.hidden=YES;[self updateRoadUI];
}
-(void)snapChange:(UISwitch*)sw{
    auto &r=engine->editor;
    if(sw.tag==0)r.snapRoad=sw.on;
    if(sw.tag==1)r.grid=sw.on;
    if(sw.tag==2)r.angles=sw.on;
    if(sw.tag==3)r.snapNode=sw.on;
    if(sw.tag==4)r.snapParallel=sw.on;
    if(sw.tag==5)r.snapHeight=sw.on;
    [self updateRoadUI];
}
-(void)toolPress:(UIButton*)sender{
    auto &r=engine->editor;
    int i=int(sender.tag);
    BOOL modesClosed=trajectory.hidden,optionsClosed=tune.hidden,snapsClosed=snaps.hidden;
    [self closePopups];
    if(i==0){trajectory.hidden=!modesClosed;return;}
    if(i==1){[self syncAdjust];tune.hidden=!optionsClosed;return;}
    if(i==6){snaps.hidden=!snapsClosed;return;}
    if(i==2||i==3){
        r.level=std::clamp(r.level+(i==2?-2.f:2.f),-36.f,36.f);
        r.refresh(engine->surface);
    }else if(i==4){
        if(r.level<0){r.underground=false;r.level=0;r.refresh(engine->surface);}
        else r.underground=!r.underground;
    }else if(i==5){
        r.reset();r.mode=ca::road::Remove;
    }else if(i==7){if(engine->economy.undo(r,engine->surface))engine->rebuildStreets();}
    else if(i==8)r.reset();
    else if(i==9){
        auto keys=engine->district.conflicts(r);
        for(auto key:keys)if([self protectStop:key])return;
        void (^apply)(void)=^{
            auto &world=*self->engine;
            bool graded=world.roadGrade.ready();
            if(world.roadGrade.buildRoad(world.surface,world.editor,world.economy)){
                if(graded)world.afterEarth();
                for(auto k:keys)world.district.retire(world.zones,k);
                world.rebuildStreets();
                [[[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleLight] impactOccurred];
            }
            [self updateRoadUI];
        };
        if(keys.empty()&&r.mode!=ca::road::Remove){apply();return;}
        if(r.mode==ca::road::Remove&&r.selected>=0){
            auto &edge=r.graph.edges[r.selected];int affected=0;
            for(auto &v:engine->district.lots)affected+=v.second.roadUID==edge.uid;
            NSString *detail=[NSString stringWithFormat:@"Участок и его сети будут удалены. Подключения под угрозой у %d зданий. Независимые линии сохранятся.\n%@ %@ %@",affected,edge.services&1?@"⚡ Кабель":@"",edge.services&2?@"💧 Вода":@"",edge.services&4?@"◉ Стоки":@""];
            [self confirmMoney:@"Снести дорогу?" detail:detail run:apply];return;
        }
        NSMutableString *detail=[NSMutableString stringWithString:@"Снос необратим. Затронуты здания"];
        for(auto k:keys){
            auto &b=engine->district.lots.at(k);
            [detail appendFormat:@"\n%@ «%@» №%llu",CAString(ca::city::types[b.kind].title),CAString(ca::city::series[b.style]),(unsigned long long)(k%10000)];
        }
        [self confirmMoney:@"Снести и построить дорогу?" detail:detail run:apply];
    }else if(i==10){[self toggleRoads];return;}
    [self updateRoadUI];
}
-(void)updateRoadUI{
    auto &r=engine->editor;
    auto &grade=engine->roadGrade;
    if(!grade.patch.empty()){grade.clear();r.refresh(engine->surface);}
    if(editingRoads&&trace.state!=UIGestureRecognizerStateChanged)
        grade.gradeRoad(engine->surface,r,engine->district,engine->economy.unlimited());
    engine->rebuildProposal(editingRoads);
    engine->showGrid=editingRoads&&r.grid;
    controlDrag.enabled=editingRoads;roadTap.enabled=editingRoads;
    trace.enabled=editingRoads&&r.mode==ca::road::Free;
    if(!editingRoads)return;
    for(int i=0;i<9;i++){
        catalogItems[i].backgroundColor=[mint() colorWithAlphaComponent:i==r.kind?.24:.045];
    }
    for(UIButton *item in modeItems)item.backgroundColor=[mint() colorWithAlphaComponent:item.tag==int(r.mode)?.26:.064];
    for(int i=0;i<7;i++){
        BOOL active=i==0||(i==4&&(r.underground||r.level<0))||(i==5&&r.mode==ca::road::Remove)
                   ||(i==6&&(r.snapRoad||r.grid||r.angles||r.snapNode||r.snapHeight||r.snapParallel));
        UIButton *b=roadActions[i];UIButtonConfiguration *cfg=b.configuration;
        if(i==0)cfg.image=[UIImage systemImageNamed:@"chevron.up.rectangle"];
        if(i==0)cfg.attributedTitle=[[NSAttributedString alloc] initWithString:[modeNames[int(r.mode)] stringByAppendingString:@" ⌄"] attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:10 weight:UIFontWeightBold]}];
        cfg.baseBackgroundColor=active?(i==5?UIColor.systemRedColor:mint()):[UIColor colorWithWhite:1 alpha:.105];
        cfg.baseForegroundColor=active&&i!=5?ink():cloud();b.configuration=cfg;
    }
    roadActions[2].enabled=roadActions[3].enabled=!r.structure()&&r.mode!=ca::road::Remove&&r.mode!=ca::road::Replace;
    roadActions[7].enabled=!r.history.empty()||!r.points.empty()||r.selected>=0||r.error;
    roadActions[8].enabled=!r.points.empty()||r.selected>=0||r.error;
    roadActions[9].enabled=r.ready()&&trace.state!=UIGestureRecognizerStateChanged&&trace.state!=UIGestureRecognizerStateBegan;
    int kind=r.mode==ca::road::Remove&&r.selected>=0?r.graph.edges[r.selected].type:r.kind;
    auto k=ca::road::types[kind];
    UIButtonConfiguration *cfg=roadSelect.configuration;
    cfg.image=catalogIcons[kind];cfg.title=r.corridor>=5?@"ЖД":r.corridor?@"Тр":@"⌄";cfg.imagePadding=2;roadSelect.configuration=cfg;
    NSString *name=[NSString stringWithUTF8String:k.name];
    roadStats.text=[NSString stringWithFormat:@"%@  ·  %.0f м  ·  %d км/ч  ·  %d ₽/м",name,k.width,k.speed,k.rate*engine->economy.factor()/100];
    if(r.structure()){
        if(r.mode==ca::road::Circle){
            int radii[]={14,22,34,48};
            roadStats.text=[NSString stringWithFormat:@"Кольцо    ·    радиус %d м",radii[r.ringSize]];
        }else roadStats.text=[NSString stringWithFormat:@"%@    ·    поворот %.0f°",modeNames[int(r.mode)],r.rotation*180/ca::pi];
    }else{
        NSString *height=[NSString stringWithFormat:@"%+.0f м",r.level];
        if(r.automatic)height=@"Автомост";
        if(r.mode==ca::road::Parallel)height=[NSString stringWithFormat:@"Сдвиг %+.0f м · выс. %+.0f м",r.offset,r.level];
        roadStats.text=[NSString stringWithFormat:@"%@   ·   %@",roadStats.text,height];
    }
    roadQuote.text=r.length>0?[NSString stringWithFormat:@"%.0f м  ·  %.0f°  ·  %d ₽",r.length,r.structure()?r.rotation*180/ca::pi:r.angle,r.cost]:@"";
    if(r.mode==ca::road::Circle&&r.length>0)roadQuote.text=[NSString stringWithFormat:@"%.0f м  ·  %d ₽",r.length,r.cost];
    roadHint.textColor=r.error?UIColor.systemOrangeColor:mint();
    NSString *hint=@"";
    if(r.error)hint=[NSString stringWithUTF8String:r.error];
    else if(r.mode==ca::road::Circle)hint=@"Коснитесь узла или свободного места. Размер — в параметрах";
    else if(r.structure())hint=@"Выберите центр, перетащите метку и настройте поворот";
    else if(r.mode==ca::road::Parallel)hint=@"Коснитесь участка. Смещение и сторона — в параметрах";
    else if(r.mode==ca::road::Complex)hint=@"Укажите три или больше точек. Тяните метки для правки";
    else if(r.mode==ca::road::Remove)hint=r.ready()?@"Снести выделенный участок? Подтвердите галочкой":@"Коснитесь дороги для сноса";
    else if(r.mode==ca::road::Replace)hint=r.ready()?@"Проверьте новый тип и подтвердите замену":@"Выберите тип слева и коснитесь дороги";
    else if(r.ready())hint=r.mode==ca::road::Free||r.mode==ca::road::Chain?
        @"Добавьте точки или нажмите ✓ для строительства":@"Перетащите любую точку или нажмите ✓ для строительства";
    else if(r.mode==ca::road::Free)hint=@"Зажмите и рисуйте или расставляйте точки касаниями";
    else if(r.points.empty())hint=@"Коснитесь карты для начала. Слева — каталог дорог";
    else if(r.mode==ca::road::Curve&&r.points.size()==1)hint=@"Задайте изгиб, затем укажите конец дороги";
    else hint=@"Укажите следующую точку на карте";
    auto &bank=engine->economy;
    if(r.ready()&&r.mode!=ca::road::Remove){
        auto q=bank.quote(r,engine->surface);
        if(grade.ready()){
            auto &s=engine->surface;ca::Surface::Changes old;
            for(auto [key,h]:grade.patch)old.emplace_back(key,s.land.vertices[key].p.y);
            s.deform(grade.patch);q=bank.quote(r,s);s.deform(old);q.price+=grade.cost;
        }
        roadQuote.text=[NSString stringWithFormat:@"%.0f м · %.0f° · %lld ₽",r.length,r.structure()?r.rotation*180/ca::pi:r.angle,q.price];
        hint=[self moneyQuote:q];
        if(bank.pipes(r))hint=[NSString stringWithFormat:@"Сети +%lld ₽ включены · %@",bank.pipes(r),hint];
        if(grade.ready())hint=[NSString stringWithFormat:@"Земляные работы %lld ₽ включены",grade.cost];
        if(!bank.afford(q.price))roadHint.textColor=UIColor.systemOrangeColor;
    }
    if(r.mode!=ca::road::Remove&&!bank.open(bank.roadLevel(r.kind))){
        hint=[NSString stringWithFormat:@"🔒 Дорога откроется на уровне %d",bank.roadLevel(r.kind)];roadActions[9].enabled=NO;
    }
    roadHint.text=hint;
}
-(BOOL)terrainPoint:(CGPoint)p result:(ca::V*)outPoint{
    CGSize size=canvas.bounds.size;
    if(size.width<=0||size.height<=0||!CGRectContainsPoint(canvas.bounds,p))return NO;
    auto f=engine->camera.frame(engine->surface,size.width/size.height);
    auto hit=ca::road::pick(engine->surface,f,p.x/size.width,p.y/size.height);
    auto &r=engine->editor;
    // Project grade-separated paths into screen space before terrain snapping.
    if(!r.structure()&&(r.selecting()||(r.snapHeight&&(r.snapRoad||r.snapNode)))){
        float best=11.f;
        bool below=r.underground||r.level<0;
        auto project=[&](ca::V v){
            ca::V d=v-f.eye;
            float z=ca::dot(d,f.forward);
            return ca::V{float(size.width*(.5f+.5f*ca::dot(d,f.right)/(z*f.tx))),z,
                         float(size.height*(.5f-.5f*ca::dot(d,f.up)/(z*f.ty)))};
        };
        for(const auto &edge:r.graph.edges){
            const auto &line=edge.path;
            for(size_t i=1;i<line.size();i++){
                float delta=line[i].y-engine->surface.ground(line[i].x,line[i].z);
                if(delta<-.5f&&!below)continue;
                if(!r.snapRoad&&!r.selecting()&&i!=1&&i+1!=line.size())continue;
                auto a=project(line[i-1]),b=project(line[i]);if(a.y<1||b.y<1)continue;
                ca::V point{float(p.x),0,float(p.y)};
                float t=ca::road::fraction(point,a,b);
                float d=ca::road::flat(a+(b-a)*t-point);
                if((below&&delta<-.5f)||(!below&&delta>.5f))d*=.74f;
                if(d<best){
                    best=d;hit=line[i-1]+(line[i]-line[i-1])*t;
                }
            }
        }
    }
    if(hit)*outPoint=*hit;
    return hit.has_value();
}
-(float)snapRadius{
    return std::clamp(engine->camera.distance*9.f/float(canvas.bounds.size.height),2.f,19.f);
}
-(void)mapTap:(UITapGestureRecognizer*)g{
    if(!editingRoads||g.state!=UIGestureRecognizerStateEnded)return;
    if(!catalog.hidden||!snaps.hidden||!trajectory.hidden||!tune.hidden){[self closePopups];return;}
    ca::V q;
    if([self terrainPoint:[g locationInView:canvas] result:&q])
        engine->editor.tap(engine->surface,q,[self snapRadius]);
    else engine->editor.error="Выберите точку на карте";
    [self updateRoadUI];
}
-(void)tracePath:(UILongPressGestureRecognizer*)g{
    if(!editingRoads||engine->editor.mode!=ca::road::Free)return;
    auto &r=engine->editor;
    if(g.state==UIGestureRecognizerStateCancelled||g.state==UIGestureRecognizerStateFailed){
        r.reset();[self updateRoadUI];return;
    }
    CGPoint point=[g locationInView:canvas];
    if(g.state==UIGestureRecognizerStateBegan){
        if(!r.carry)r.reset();
        r.carry=false;[self closePopups];
    }
    ca::V v;
    if(!CGRectContainsPoint(roadPanel.frame,point)&&[self terrainPoint:point result:&v]){
        bool end=g.state==UIGestureRecognizerStateEnded;
        float spacing=std::max(5.f,engine->camera.distance*.022f);
        if(r.points.empty()||ca::road::flat(v-r.points.back())>(end?2.f:spacing)){
            if(r.points.size()<128){
                ca::V q=r.snap(engine->surface,v,(r.points.empty()||end)?[self snapRadius]:0.f);
                if(r.points.empty()||ca::road::flat(q-r.points.back())>1.5f)r.points.push_back(q);
            }
        }
    }
    if(g.state==UIGestureRecognizerStateEnded){
        if(r.points.size()>1&&r.snapRoad){
            auto h=r.graph.closest(r.points.back(),[self snapRadius]);
            if(h.index>=0&&ca::road::flat(h.p-r.points[r.points.size()-2])>1.f)r.points.back()=h.p;
        }
        r.refresh(engine->surface);[self updateRoadUI];
    }else if(CACurrentMediaTime()-lastTrace>.045||g.state==UIGestureRecognizerStateBegan){
        lastTrace=CACurrentMediaTime();r.refresh(engine->surface);engine->rebuildProposal(true);
        roadActions[9].enabled=NO;
        roadQuote.text=[NSString stringWithFormat:@"%.0f м   ·   %lld ₽",r.length,engine->economy.quote(r,engine->surface).price];
    }
}
