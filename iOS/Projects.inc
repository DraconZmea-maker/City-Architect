// Documents are independent UUID slots. Metadata and thumbnails are expendable.
-(NSURL*)cityFolder{
    NSFileManager *fm=NSFileManager.defaultManager;
    NSURL *root=[[fm URLsForDirectory:NSApplicationSupportDirectory inDomains:NSUserDomainMask].firstObject URLByAppendingPathComponent:@"Cities" isDirectory:YES];
    [fm createDirectoryAtURL:root withIntermediateDirectories:YES attributes:nil error:nullptr];
    return root;
}
-(NSURL*)slot:(NSString*)key suffix:(NSString*)extension{
    return [[[self cityFolder] URLByAppendingPathComponent:key] URLByAppendingPathExtension:extension];
}
-(void)projectNotice:(NSString*)text{
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"Мои города" message:text preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"Хорошо" style:UIAlertActionStyleDefault handler:nil]];
    [self presentViewController:a animated:YES completion:nil];
}
-(void)projectName:(NSString*)name completion:(void (^)(NSString*))done{
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"Название города" message:nil preferredStyle:UIAlertControllerStyleAlert];
    [a addTextFieldWithConfigurationHandler:^(UITextField *t){t.text=name;}];
    [a addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
    [a addAction:[UIAlertAction actionWithTitle:@"Готово" style:UIAlertActionStyleDefault handler:^(UIAlertAction *action){
        NSString *s=[a.textFields.firstObject.text stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
        if(s.length)done(s);
    }]];
    [self presentViewController:a animated:YES completion:nil];
}
-(void)backgroundCity:(NSNotification*)notification{
    if(saveMinutes&&!writingCity&&projectID&&!inMenu)[self saveCity];
}
-(void)saveCity{[self storeCity:projectID title:projectName];}
-(void)saveSeparate{
    [self projectName:projectName completion:^(NSString *name){[self storeCity:NSUUID.UUID.UUIDString title:name];}];
}
-(void)storeCity:(NSString*)key title:(NSString*)title{
    if(writingCity||!engine->economy.begun||!key)return;
    lastAutosave=CACurrentMediaTime();double started=lastAutosave;
    std::shared_ptr<ca::projects::State> city;
    try{city=std::make_shared<ca::projects::State>();city->capture(*engine);city->played=projectSeconds;city->play=cityTime;}
    catch(...){[self projectNotice:@"Не удалось создать снимок города"];return;}
    writingCity=YES;
    BOOL doubleBackup=[NSUserDefaults.standardUserDefaults boolForKey:@"doubleBackup"];
    NSURL *older=[self slot:key suffix:@"bak2"];
    NSURL *dest=[self slot:key suffix:@"city"],*backup=[self slot:key suffix:@"bak"];
    NSURL *meta=[self slot:key suffix:@"plist"],*image=[self slot:key suffix:@"jpg"];
    if(!engine->gallery&&UIApplication.sharedApplication.applicationState==UIApplicationStateActive){
        canvas.framebufferOnly=NO;
        engine->snapshot=^(NSData *jpg){[jpg writeToURL:image atomically:YES];};
    }
    auto date=ca::life::calendar(city->population.day());
    NSString *summary=[NSString stringWithFormat:@"%@ · %d жителей · Ур. %d · %lld ₽\n%@ · %02d.%02d.%d · %d ч %02d мин · 0.21",[self regionNames][city->region.kind],
        int(city->population.activeCount),city->economy.level,city->economy.cash,
        [difficulty titleForSegmentAtIndex:city->economy.mode],date.day,date.month,date.year,int(projectSeconds/3600),int(projectSeconds/60)%60];
    NSDictionary *info=@{@"title":title,@"summary":summary};
    if(projectShelf)[self myCities];
    UIBackgroundTaskIdentifier task=[UIApplication.sharedApplication beginBackgroundTaskWithExpirationHandler:nil];
    dispatch_async(fileQueue,^{
        @autoreleasepool {
            BOOL ok=NO;
            try{
                auto bytes=ca::projects::encode(*city);
                NSData *payload=[NSData dataWithBytesNoCopy:bytes.data() length:bytes.size() freeWhenDone:NO];
                NSURL *temporary=[dest URLByAppendingPathExtension:@"writing"];
                if([payload writeToURL:temporary options:NSDataWritingAtomic error:nullptr]){
                    NSData *check=[NSData dataWithContentsOfURL:temporary options:NSDataReadingMappedIfSafe error:nullptr];
                    if(check&&[check isEqualToData:payload]&&ca::projects::intact(check.bytes,check.length)){
                        NSData *old=[NSData dataWithContentsOfURL:dest options:NSDataReadingMappedIfSafe error:nullptr];
                        if(doubleBackup&&old&&ca::projects::intact(old.bytes,old.length)){
                            NSData *prior=[NSData dataWithContentsOfURL:backup options:NSDataReadingMappedIfSafe error:nullptr];
                            if(prior&&ca::projects::intact(prior.bytes,prior.length))[prior writeToURL:older atomically:YES];
                        }
                        if(!old||!ca::projects::intact(old.bytes,old.length)||[old writeToURL:backup atomically:YES]){
                            ok=[check writeToURL:dest options:NSDataWritingAtomic error:nullptr];
                            if(ok)[info writeToURL:meta atomically:YES];
                        }
                    }
                    [NSFileManager.defaultManager removeItemAtURL:temporary error:nullptr];
                }
            }catch(...){ok=NO;}
            dispatch_async(dispatch_get_main_queue(),^{
                self->writingCity=NO;
                [self recordEvent:[NSString stringWithFormat:@"Запись %@ · %.0f мс",ok?@"завершена":@"не удалась",(CACurrentMediaTime()-started)*1000]];
                if(ok){self->projectPage=0;[NSUserDefaults.standardUserDefaults setObject:key forKey:@"lastSavedProject"];self->projectID=key;self->projectName=title;}
                else [self projectNotice:@"Запись не завершена. Проверьте свободное место."];
                if(self->projectShelf)[self myCities];
                if(task!=UIBackgroundTaskInvalid)[UIApplication.sharedApplication endBackgroundTask:task];
            });
        }
    });
}
-(void)loadingStep:(NSString*)title{
    UILabel *status=(UILabel*)[projectShelf viewWithTag:7301];
    if(writingCity&&[status isKindOfClass:UILabel.class])status.text=title;
}
-(void)closeProjects{[projectShelf removeFromSuperview];projectShelf=nil;}
-(void)toggleBackups{
    NSUserDefaults *defaults=NSUserDefaults.standardUserDefaults;
    [defaults setBool:![defaults boolForKey:@"doubleBackup"] forKey:@"doubleBackup"];[self myCities];
}
-(void)selectInterval{
    int times[]={0,1,5,10,15,30};
    for(int i=0;i<6;i++)if(times[i]==saveMinutes){saveMinutes=times[(i+1)%6];break;}
    [NSUserDefaults.standardUserDefaults setInteger:saveMinutes forKey:@"saveMinutes"];[self myCities];
}
-(void)installCity:(ca::projects::State*)state key:(NSString*)key name:(NSString*)name prepared:(ca::city::CityRenderer*)cache{
    [self closeProjects];[self closeFinance];
    [self endFollow];followUnit=followTruck=0;following=editingRoads=zoningUI=NO;cityTool=0;
    state->apply(*engine);engine->response.follow=0;engine->growth.autoTowers=![NSUserDefaults.standardUserDefaults boolForKey:@"disableRadioLink"];engine->resetDisplay();engine->zones.fullUpload=true;
    [self flushTime];lastPlaySample=0;
    cityTime=state->play;
    auto recent=[self readTime:[@"play." stringByAppendingString:key]];
    if(recent.total>cityTime.total)cityTime=recent;
    cityTime.open();lastAutosave=CACurrentMediaTime();showPlayTime=false;
    projectID=key;projectName=name;projectSeconds=cityTime.total;
    difficulty.enabled=!engine->economy.begun;
    if(engine->economy.begun)difficulty.selectedSegmentIndex=engine->economy.mode;
    UIButtonConfiguration *cfg=speedButton.configuration;
    cfg.title=[NSString stringWithFormat:@"×%d",engine->population.speed];speedButton.configuration=cfg;
    UIButtonConfiguration *pc=pauseButton.configuration;
    pc.image=[UIImage systemImageNamed:engine->clock.running?@"pause.fill":@"play.fill"];pauseButton.configuration=pc;
    if(cache)engine->restoreBuildings(*cache);
    [self start];[self updateCash];
}
-(void)beforeSwitch:(void (^)(void))action{
    if(writingCity)return;
    if(!projectID){action();return;}
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"Сменить город?" message:@"Несохранённые изменения пропадут. Ранее записанные города останутся на устройстве." preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
    [a addAction:[UIAlertAction actionWithTitle:@"Продолжить" style:UIAlertActionStyleDefault handler:^(UIAlertAction *x){action();}]];
    [self presentViewController:a animated:YES completion:nil];
}
-(void)continueProject{
    if(projectID&&engine->economy.begun){[self start];return;}
    NSString *key=[NSUserDefaults.standardUserDefaults stringForKey:@"lastSavedProject"];
    if(!key){[self myCities];return;}
    NSDictionary *meta=[NSDictionary dictionaryWithContentsOfURL:[self slot:key suffix:@"plist"]];
    [self loadProject:[self slot:key suffix:@"city"] key:key name:meta[@"title"]?:@"Мой город" importing:NO];
}
-(void)loadProject:(NSURL*)url key:(NSString*)key name:(NSString*)name importing:(BOOL)importing{
    [self beforeSwitch:^{
        double started=CACurrentMediaTime();self->writingCity=YES;[self myCities];
        NSURL *backup=[self slot:key suffix:@"bak"],*older=[self slot:key suffix:@"bak2"];
        [self loadingStep:@"Проверяем сохранение…"];
        id<MTLDevice> device=self->canvas.device;
        float aspect=self->canvas.bounds.size.width/MAX(1,self->canvas.bounds.size.height);
        dispatch_async(self->fileQueue,^{
            auto read=[](NSURL *path){
                NSData *raw=[NSData dataWithContentsOfURL:path options:NSDataReadingMappedIfSafe error:nullptr];
                return ca::projects::decode(raw.bytes,raw.length);
            };
            std::shared_ptr<ca::projects::State> state=read(url);
            BOOL restored=!state&&!importing;
            if(restored)state=read(backup);
            if(restored&&!state)state=read(older);
            auto cache=std::make_shared<ca::city::CityRenderer>();
            if(state)try{
                dispatch_async(dispatch_get_main_queue(),^{[self loadingStep:@"Восстанавливаем рельеф…"];});
                state->prepareTerrain();
                auto frame=state->target.frame(*state->prepared,aspect);
                auto controller=self;
                cache->sync(state->district,frame,device,[controller](int done,int total){
                    dispatch_async(dispatch_get_main_queue(),^{
                        [controller loadingStep:[NSString stringWithFormat:@"Здания · кварталы %d из %d",done,total]];
                    });
                });
                dispatch_async(dispatch_get_main_queue(),^{[self loadingStep:@"Восстанавливаем дороги и сети…"];});
            }catch(...){state.reset();}
            dispatch_async(dispatch_get_main_queue(),^{
                self->writingCity=NO;
                if(!state||!state->economy.begun){[self recordEvent:@"Невозможно прочитать город"];[self myCities];[self projectNotice:@"Город повреждён или формат несовместим. Текущий проект сохранён в памяти."];return;}
                if(cache->missing>=0){
                    [self recordEvent:[NSString stringWithFormat:@"Нет модели или буфера в квартале %d",cache->missing]];
                    [self myCities];[self projectNotice:@"Не удалось подготовить здания. Освободите память и повторите загрузку. Исходный город сохранён."];return;
                }
                [self installCity:state.get() key:key name:name prepared:cache.get()];
                [self recordEvent:[NSString stringWithFormat:@"Открытие %@ · %.0f мс до подготовки сцены",restored?@"из копии":@"города",(CACurrentMediaTime()-started)*1000]];
                if(importing)[self saveCity];
                if(restored)[self projectNotice:@"Открыта последняя исправная резервная копия."];
            });
        });
    }];
}
-(void)importProject{
    UIDocumentPickerViewController *p=[[UIDocumentPickerViewController alloc] initWithDocumentTypes:@[@"public.data"] inMode:UIDocumentPickerModeImport];
    p.delegate=self;[self presentViewController:p animated:YES completion:nil];
}
-(void)documentPicker:(UIDocumentPickerViewController*)picker didPickDocumentsAtURLs:(NSArray<NSURL*>*)urls{
    if(picker.documentPickerMode!=UIDocumentPickerModeImport||!urls.count)return;
    NSURL *file=urls.firstObject;
    [self loadProject:file key:NSUUID.UUID.UUIDString name:file.lastPathComponent.stringByDeletingPathExtension importing:YES];
}
-(void)projectOptions:(UIButton*)sender{
    NSString *key=sender.accessibilityIdentifier;
    NSURL *url=[self slot:key suffix:@"city"],*meta=[self slot:key suffix:@"plist"];
    NSMutableDictionary *m=[NSMutableDictionary dictionaryWithContentsOfURL:meta]?:[NSMutableDictionary dictionary];
    NSString *name=m[@"title"]?:@"Мой город";
    UIAlertController *a=[UIAlertController alertControllerWithTitle:name message:m[@"summary"] preferredStyle:UIAlertControllerStyleAlert];
    auto add=[&](NSString *label,void (^perform)(void)){
        [a addAction:[UIAlertAction actionWithTitle:label style:UIAlertActionStyleDefault handler:^(UIAlertAction *action){perform();}]];
    };
    add(@"Открыть",^{[self loadProject:url key:key name:name importing:NO];});
    if([NSFileManager.defaultManager fileExistsAtPath:[self slot:key suffix:@"bak"].path])
        add(@"Открыть резервную копию",^{[self loadProject:[self slot:key suffix:@"bak"] key:NSUUID.UUID.UUIDString name:[name stringByAppendingString:@" · резерв"] importing:YES];});
    if([NSFileManager.defaultManager fileExistsAtPath:[self slot:key suffix:@"bak2"].path])
        add(@"Открыть более раннюю копию",^{[self loadProject:[self slot:key suffix:@"bak2"] key:NSUUID.UUID.UUIDString name:[name stringByAppendingString:@" · архив"] importing:YES];});
    add(@"Переименовать",^{[self projectName:name completion:^(NSString *v){
        m[@"title"]=v;[m writeToURL:meta atomically:YES];if([self->projectID isEqual:key])self->projectName=v;[self myCities];
    }];});
    add(@"Создать копию",^{
        NSString *other=NSUUID.UUID.UUIDString;
        if(![NSFileManager.defaultManager copyItemAtURL:url toURL:[self slot:other suffix:@"city"] error:nullptr]){[self projectNotice:@"Ошибка копирования"];return;}
        m[@"title"]=[name stringByAppendingString:@" · копия"];[m writeToURL:[self slot:other suffix:@"plist"] atomically:YES];
        [NSFileManager.defaultManager copyItemAtURL:[self slot:key suffix:@"jpg"] toURL:[self slot:other suffix:@"jpg"] error:nullptr];self->projectPage=0;[self myCities];
    });
    add(@"Экспортировать",^{
        UIDocumentPickerViewController *p=[[UIDocumentPickerViewController alloc] initForExportingURLs:@[url] asCopy:YES];
        [self presentViewController:p animated:YES completion:nil];
    });
    [a addAction:[UIAlertAction actionWithTitle:@"Удалить…" style:UIAlertActionStyleDestructive handler:^(UIAlertAction *action){
        UIAlertController *confirm=[UIAlertController alertControllerWithTitle:@"Удалить город и резервную копию?" message:name preferredStyle:UIAlertControllerStyleAlert];
        [confirm addAction:[UIAlertAction actionWithTitle:@"Оставить" style:UIAlertActionStyleCancel handler:nil]];
        [confirm addAction:[UIAlertAction actionWithTitle:@"Удалить" style:UIAlertActionStyleDestructive handler:^(UIAlertAction *x){
            for(NSString *ext in @[@"city",@"bak",@"bak2",@"jpg",@"plist"])[NSFileManager.defaultManager removeItemAtURL:[self slot:key suffix:ext] error:nullptr];
            [NSUserDefaults.standardUserDefaults removeObjectForKey:[@"play." stringByAppendingString:key]];
            if([key isEqual:[NSUserDefaults.standardUserDefaults stringForKey:@"lastSavedProject"]])[NSUserDefaults.standardUserDefaults removeObjectForKey:@"lastSavedProject"];
            if([key isEqual:self->projectID])self->projectID=NSUUID.UUID.UUIDString;
            [self myCities];
        }]];[self presentViewController:confirm animated:YES completion:nil];
    }]];
    [a addAction:[UIAlertAction actionWithTitle:@"Назад" style:UIAlertActionStyleCancel handler:nil]];
    [self presentViewController:a animated:YES completion:nil];
}
-(void)projectPageChange:(UIButton*)sender{
    projectPage+=int(sender.tag);[self myCities];
}
-(void)myCities{
    [self closeProjects];projectShelf=plate();projectShelf.frame=UIEdgeInsetsInsetRect(self.view.bounds,self.view.safeAreaInsets);
    [self.view addSubview:projectShelf];CGFloat w=projectShelf.bounds.size.width;
    UILabel *status=label(writingCity?@"Мои города · запись или загрузка…":@"Мои города",21,UIFontWeightBold,mint());
    status.tag=7301;place(projectShelf,status,14,6,w-78,42);
    if(writingCity)return;
    place(projectShelf,[self button:nil symbol:@"xmark" action:@selector(closeProjects) primary:NO],w-56,6,46,42);
    if(writingCity)return;
    UIScrollView *scroll=[UIScrollView new];place(projectShelf,scroll,0,52,w,projectShelf.bounds.size.height-52);
    CGFloat cell=(w-32)/3;
    auto button=[&](NSString *title,SEL sel,int column,int row){
        place(scroll,[self button:title symbol:nil action:sel primary:column==0],10+column*(cell+6),row*48,cell,43);
    };
    button(@"Новый город",@selector(newProject),0,0);button(@"Импорт",@selector(importProject),1,0);
    button(saveMinutes?[NSString stringWithFormat:@"Автосохранение · %d мин",saveMinutes]:@"Автосохранение выкл.",@selector(selectInterval),2,0);
    CGFloat y=52;
    if(projectID){
        button(@"Сохранить город",@selector(saveCity),0,1);button(@"Сохранить как…",@selector(saveSeparate),1,1);
        place(scroll,label(projectName,15,UIFontWeightMedium,mint()),2*cell+22,y,cell,35);y+=48;
    }
    button([NSUserDefaults.standardUserDefaults boolForKey:@"doubleBackup"]?@"Обновлять две копии":@"Обновлять одну копию",@selector(toggleBackups),0,int(y/48));y+=48;
    NSFileManager *fm=NSFileManager.defaultManager;
    NSMutableArray<NSURL*> *slots=[NSMutableArray array];
    NSArray *keys=@[NSURLContentModificationDateKey];
    for(NSURL *file in [fm contentsOfDirectoryAtURL:[self cityFolder] includingPropertiesForKeys:keys options:0 error:nullptr])
        if([file.pathExtension isEqual:@"city"])[slots addObject:file];
    [slots sortUsingComparator:^NSComparisonResult(NSURL *left,NSURL *right){
        NSDate *a=nil,*b=nil;
        [left getResourceValue:&a forKey:NSURLContentModificationDateKey error:nullptr];
        [right getResourceValue:&b forKey:NSURLContentModificationDateKey error:nullptr];
        NSComparisonResult order=a&&b?[b compare:a]:NSOrderedSame;
        return order==NSOrderedSame?[left.path compare:right.path]:order;
    }];
    int pages=std::max(1,(int(slots.count)+7)/8);
    projectPage=std::clamp(projectPage,0,pages-1);
    if(pages>1){
        for(int j=0;j<2;j++){
            UIButton *arrow=[self button:j?@"Далее":@"Назад" symbol:nil action:@selector(projectPageChange:) primary:NO];
            arrow.tag=j?1:-1;arrow.enabled=j?projectPage+1<pages:projectPage>0;
            place(projectShelf,arrow,w-380+j*194,6,104,42);
        }
        place(projectShelf,label([NSString stringWithFormat:@"%d / %d",projectPage+1,pages],14,UIFontWeightMedium,mint()),w-266,6,78,42);
    }
    for(int idx=projectPage*8;idx<std::min(int(slots.count),projectPage*8+8);idx++){
        NSURL *file=slots[idx];
        NSString *key=file.lastPathComponent.stringByDeletingPathExtension;
        NSDictionary *info=[NSDictionary dictionaryWithContentsOfURL:[self slot:key suffix:@"plist"]];
        NSDictionary *attr=[fm attributesOfItemAtPath:file.path error:nullptr];
        UIImageView *preview=[[UIImageView alloc] initWithImage:[UIImage imageWithContentsOfFile:[self slot:key suffix:@"jpg"].path]];
        preview.contentMode=UIViewContentModeScaleAspectFill;preview.clipsToBounds=YES;preview.layer.cornerRadius=9;
        place(scroll,preview,10,y+4,152,78);
        place(scroll,label(info[@"title"]?:@"Мой город",17,UIFontWeightBold,mint()),174,y,w-304,21);
        UILabel *stats=label(info[@"summary"],13,UIFontWeightRegular,cloud());stats.numberOfLines=2;place(scroll,stats,174,y+21,w-298,39);
        NSString *stamp=[NSDateFormatter localizedStringFromDate:attr[NSFileModificationDate] dateStyle:NSDateFormatterShortStyle timeStyle:NSDateFormatterShortStyle];
        place(scroll,label([NSString stringWithFormat:@"%@ · %@",stamp,[NSByteCountFormatter stringFromByteCount:[attr[NSFileSize] longLongValue] countStyle:NSByteCountFormatterCountStyleFile]],12,UIFontWeightMedium,cloud()),174,y+61,w-298,20);
        UIButton *btn=[self button:@"Выбрать" symbol:@"ellipsis" action:@selector(projectOptions:) primary:NO];
        btn.accessibilityIdentifier=key;place(scroll,btn,w-120,y+18,108,44);y+=90;
    }
    scroll.contentSize=CGSizeMake(w,y+14);
}
