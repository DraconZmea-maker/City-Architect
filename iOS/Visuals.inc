-(void)storeVisuals{
    NSMutableArray *values=[NSMutableArray array];
    for(float value:engine->quality)[values addObject:@(value)];
    [values addObject:@(adaptiveScale)];[values addObject:@(frameLimit)];
    [values addObject:@(engine->textureTier)];[values addObject:@(performanceMode)];
    [NSUserDefaults.standardUserDefaults setObject:values forKey:@"visuals14"];
}
-(void)setupVisuals{
    NSArray *prefs=[NSUserDefaults.standardUserDefaults arrayForKey:@"mix18"];
    for(int i=0;i<12;i++)preferences[i]=prefs.count==12?std::clamp([prefs[i] floatValue],0.f,1.f):i>=9?.5f:i==6?.5625f:1.f;
    performanceMode=2;frameLimit=60;adaptiveScale=YES;renderRatio=1;
    NSArray *values=[NSUserDefaults.standardUserDefaults arrayForKey:@"visuals14"];
    if(values.count==28){
        engine->textureTier=std::clamp([values[26] intValue],0,3);
        performanceMode=std::clamp([values[27] intValue],0,4);
        for(int i=0;i<24;i++)engine->quality[i]=std::clamp([values[i] floatValue],0.f,1.f);
        adaptiveScale=[values[24] boolValue];frameLimit=std::clamp([values[25] intValue],20,60);
    }
    [NSUserDefaults.standardUserDefaults registerDefaults:@{@"buildingRange19":@1.0}];
    engine->buildingRange([NSUserDefaults.standardUserDefaults floatForKey:@"buildingRange19"]);
    place(settings,[self button:@"Экран и звук" symbol:@"slider.horizontal.3" action:@selector(showVisuals) primary:NO],237,8,172,40);
    visuals=[UIScrollView new];visuals.backgroundColor=ink();visuals.layer.cornerRadius=16;
    visuals.hidden=YES;visuals.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;
    [self.view addSubview:visuals];
}
-(void)showVisuals{
    for(UIView *v in visuals.subviews.copy)if(v.tag>=100)[v removeFromSuperview];
    [self.view bringSubviewToFront:visuals];visuals.hidden=NO;
    auto btn=[&](NSString *title,int tag,int x,int y,int w){
        UIButton *b=[self button:title symbol:nil action:@selector(visualAction:) primary:tag==100];
        b.tag=tag;place(visuals,b,x,y,w,42);
    };
    btn(@"Назад",100,285,8,128);
    auto heading=label(@"Экран и звук",19,UIFontWeightBold,cloud());heading.tag=198;
    place(visuals,heading,14,9,258,41);
    NSArray *names=@[@"Минимальный",@"Низкий",@"Средний",@"Высокий",@"Ультра",@"Максимальный"];
    for(int i=0;i<6;i++)btn(names[i],110+i,12+204*(i%2),56+46*(i/2),200);
    btn(adaptiveScale?@"✓ Авторазрешение":@"Авторазрешение",120,12,198,200);
    btn([NSString stringWithFormat:@"До %d FPS",frameLimit],121,216,198,200);
    btn(engine->target.street?@"Вид сверху":@"Уровень улицы",122,12,244,200);
    btn(orbitMovie?@"Остановить облёт":@"Облёт города",123,216,244,200);
    if(!inMenu)btn(@"Скрыть интерфейс · двойное касание для выхода",124,12,290,404);
    int y0=inMenu?296:342;
    btn([NSString stringWithFormat:@"Материалы · %d × %d",512<<engine->textureTier,512<<engine->textureTier],125,12,y0,404);
    NSArray *modes=@[@"Максимальное качество",@"Приоритет графики",@"Сбалансированный",@"Приоритет скорости",@"Энергосбережение"];
    btn([NSString stringWithFormat:@"Режим · %@",modes[performanceMode]],126,12,y0+46,404);
    NSArray *parameters=@[@"Детализация зданий",@"Дальность теней",@"Густота леса",@"Дальность леса",@"Движение ветвей",
        @"Облачность",@"Звёзды",@"Мягкость теней",@"Плотность теней",@"Дымка",@"Насыщенность",@"Экспозиция",
        @"Сжатие светов",@"Детали рельефа",@"Скалы",@"Береговые переходы",@"Высота волн",@"Искажение отражений",
        @"Пена",@"Блики на воде",@"Износ асфальта",@"Блеск материалов",@"Подсветка окон",@"Рассеянный свет"];
    CGFloat y=y0+92;
    parameters=[parameters arrayByAddingObjectsFromArray:@[@"Общий звук",@"Транспорт",@"Природа · ветер",@"Осадки и гроза",@"Службы",@"Оповещения",@"Масштаб разделов",@"Фон разделов",@"Фон жителей",@"Прокрутка города",@"Приближение",@"Наклон и поворот",@"Дальность зданий"]];
    btn(settingQuery.length?settingQuery:@"Поиск параметров",127,12,y,251);btn(@"Сброс звука",128,269,y,147);y+=46;
    btn(@"Сброс интерфейса",129,12,y,195);btn(@"Сброс жестов",130,212,y,204);y+=46;
    for(int i=0;i<37;i++){
        if(settingQuery.length&&![parameters[i] localizedCaseInsensitiveContainsString:settingQuery])continue;
        UILabel *title=label(parameters[i],14,UIFontWeightMedium,cloud());title.tag=200+i;
        place(visuals,title,14,y,174,42);
        UISlider *slider=[UISlider new];slider.tag=300+i;slider.value=i==36?[NSUserDefaults.standardUserDefaults floatForKey:@"buildingRange19"]:i<24?engine->quality[i]:preferences[i-24];slider.minimumTrackTintColor=mint();
        [slider addTarget:self action:@selector(adjustVisual:) forControlEvents:UIControlEventValueChanged];
        place(visuals,slider,192,y,214,42);y+=45;
    }
    btn(@"Готово",100,12,y,404);visuals.contentSize=CGSizeMake(430,y+54);
}
-(void)saveMix{
    NSMutableArray *values=[NSMutableArray array];
    for(float f:preferences)[values addObject:@(f)];
    [NSUserDefaults.standardUserDefaults setObject:values forKey:@"mix18"];
    [self.view setNeedsLayout];
}
-(void)adjustVisual:(UISlider*)slider{
    if(slider.tag==336){engine->buildingRange(slider.value);[NSUserDefaults.standardUserDefaults setFloat:slider.value forKey:@"buildingRange19"];return;}
    if(slider.tag>=324){preferences[slider.tag-324]=slider.value;[self saveMix];return;}
    engine->quality[slider.tag-300]=slider.value;[self storeVisuals];
}
-(void)visualAction:(UIButton*)sender{
    int key=int(sender.tag);
    if(key==127){
        UIAlertController *q=[UIAlertController alertControllerWithTitle:@"Найти параметр" message:@"Пустая строка показывает все параметры" preferredStyle:UIAlertControllerStyleAlert];
        [q addTextFieldWithConfigurationHandler:^(UITextField *f){f.text=self->settingQuery;}];
        UITextField *f=q.textFields.firstObject;
        [q addAction:[UIAlertAction actionWithTitle:@"Найти" style:UIAlertActionStyleDefault handler:^(UIAlertAction *a){self->settingQuery=f.text;[self showVisuals];}]];
        [q addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
        [self presentViewController:q animated:YES completion:nil];return;
    }
    if(key==129||key==130){
        if(key==129){preferences[6]=.5625f;preferences[7]=preferences[8]=1;}
        else for(int i=9;i<12;i++)preferences[i]=.5f;
        [self saveMix];[self showVisuals];return;
    }
    if(key==128){for(int i=0;i<6;i++)preferences[i]=1;[self saveMix];[self showVisuals];return;}
    if(key==100){visuals.hidden=YES;return;}
    if(key>=110&&key<=115){
        int n=key-110;engine->textureTier=n==5?3:n>=3?2:n>=2?1:0;
        resolution=n/2;engine->shadows=n==0?0:n<3?1:2;engine->mirrors=n<2?0:n<4?1:2;
        for(int i=0;i<24;i++)engine->quality[i]=.15f+.17f*n;
        engine->quality[5]=n?.18f+.13f*n:0;engine->quality[13]=n?.2f+.16f*n:0;
        engine->quality[10]=engine->quality[11]=engine->quality[12]=engine->quality[23]=.5f;
        engine->quality[9]=.53f;
        for(UIView *view in settings.subviews)if([view isKindOfClass:UISegmentedControl.class]){
            UISegmentedControl *s=(UISegmentedControl*)view;
            s.selectedSegmentIndex=s.tag==0?resolution:s.tag==1?engine->shadows:engine->mirrors;
            [self quality:s];
        }
    }
    if(key==120)adaptiveScale=!adaptiveScale;
    if(key==121)frameLimit=frameLimit==60?30:frameLimit==30?20:60;
    if(key==122){engine->target.street=!engine->target.street;engine->target.pitch=.61f;orbitMovie=NO;}
    if(key==123){orbitMovie=!orbitMovie;engine->target.street=false;}
    if(key==125)engine->textureTier=(engine->textureTier+1)%4;
    if(key==126){
        performanceMode=(performanceMode+1)%5;
        adaptiveScale=performanceMode>0;
        frameLimit=performanceMode==4?20:performanceMode==2?30:60;
    }
    if(key==124){
        visuals.hidden=YES;[self closeSettings];photoMode=YES;
        for(UIView *view in self.view.subviews)if(view!=canvas&&!view.hidden){view.hidden=YES;[hiddenViews addObject:view];}
        return;
    }
    renderRatio=1;slowSamples=0;[self storeVisuals];[self.view setNeedsLayout];[self showVisuals];
}
