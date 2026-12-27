-(void)controlDispatch:(UIButton*)sender{
    namespace cs=ca::civic;
    auto w=engine->civicWorld();auto &s=engine->response;int k=int(sender.tag);
    if(k<6){dispatchQuery=nil;callState=callType=callLevel=dispatchAge=0;dispatchDistrict=NO;dispatchTab=k;policeMode=dispatchView=0;dispatchTarget=0;}
    if(k>=10&&k<13)dispatchView=k-10;
    if(k==13){
        s.unitLayer=dispatchTab?dispatchTab:6;s.follow=0;s.focus=0;
        engine->growth.layer=0;s.layer=8;s.painted=-1;[self closeFinance];return;
    }
    if(k>=30&&k<35){policeMode=k-30;dispatchView=policeMode>=2?1:0;}
    if(k==20){
        UIAlertController *a=[UIAlertController alertControllerWithTitle:@"Поиск" message:@"Номер, служба, техника, район или адрес" preferredStyle:UIAlertControllerStyleAlert];
        [a addTextFieldWithConfigurationHandler:^(UITextField *f){f.text=self->dispatchQuery;}];
        [a addAction:[UIAlertAction actionWithTitle:@"Найти" style:UIAlertActionStyleDefault handler:^(UIAlertAction *v){
            self->dispatchQuery=a.textFields.firstObject.text;self->dispatchOffset=0;[self showFinance];
        }]];
        [a addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
        [self presentViewController:a animated:YES completion:nil];return;
    }
    if(k==21)s.automatic=!s.automatic;
    if(k==22){dispatchQuery=nil;callState=callType=callLevel=dispatchAge=policeMode=0;dispatchDistrict=NO;dispatchTarget=0;}
    if(k==23)dispatchTarget=0;
    if(k==24)dispatchAge=(dispatchAge+1)%3;
    if(k==25){if(!districtID){[self utilityPage:44];return;}dispatchDistrict=!dispatchDistrict;}
    if(k==26)dispatchOffset=std::max(0,dispatchOffset-12);
    else if(k==27)dispatchOffset+=12;
    else if(k<1000000)dispatchOffset=0;
    if(k>=1000000){
        int action=k/1000000;uint32_t key=k%1000000;bool ok=false;
        if(action==1&&s.calls.count(key)){dispatchTarget=key;dispatchTab=policeMode=dispatchOffset=0;dispatchView=1;dispatchQuery=nil;ok=true;}
        if(action==7&&s.calls.count(key)){auto &c=s.calls.at(key);c.manualPriority=c.priority()%5+1;ok=true;}
        if(action==2&&s.calls.count(key)){
            auto &c=s.calls.at(key);
            for(int task:{cs::Fight,cs::Help,cs::Law,cs::Aid,cs::Tow,cs::Fix,cs::Collect})
                if(c.need[task]&&s.request(w,key,task)){ok=true;break;}
        }
        if(action>=3&&action<=6&&s.units.count(key)){
            auto &u=s.units.at(key);
            if(action==3){
                bool wasFollowing=s.follow==key;[self endFollow];s.focus=u.call;s.follow=wasFollowing?0:key;engine->target.distance=92;
                [self closeFinance];return;
            }
            if(action==6){
                uint64_t dest=0;float best=1e9;
                for(auto &site:w.p.places)if(site.first!=u.base&&!site.second.closed&&(!districtID||w.e.council.area(site.first)==districtID)){
                    float distance=ca::road::flat(site.second.p-w.p.places.at(u.base).p);
                    if(distance<best&&distance>40){best=distance;dest=site.first;}
                }
                if(dest){
                    auto idn=s.report(w,cs::Beat,dest,1);
                    if(idn){ok=s.request(w,idn,cs::Law,key);if(!ok)s.close(s.calls.at(idn),w.now(),false);}
                }
            }else{
                uint32_t to=action==5?0:dispatchTarget;
                if(to&&!s.calls.count(to))return;
                if(u.stage!=cs::Idle&&s.canRelease(u)){
                    NSString *info=[NSString stringWithFormat:@"№%u (%@) → %@. Прежняя заявка вернётся в очередь, патруль завершится.",u.call,CAString(cs::priorityNames[s.calls.at(u.call).priority()-1]),to?[NSString stringWithFormat:@"№%u (%@)",to,CAString(cs::priorityNames[s.calls.at(to).priority()-1])]:@"База"];
                    [self confirmMoney:@"Изменить назначение?" detail:info run:^{
                        auto &hub=self->engine->response;
                        bool changed=hub.redirect(self->engine->civicWorld(),key,to);
                        [self showFinance];self->forecastText.text=changed?@"Маршрут обновлён":@"Смена маршрута сейчас невозможна";
                    }];return;
                }
                ok=s.redirect(w,key,to);
            }
        }
        CGPoint offset=financeBody.contentOffset;[self showFinance];
        if(action!=1)financeBody.contentOffset=offset;
        forecastText.text=!ok?@"Проверьте доступность, маршрут и потребность в экипаже":action==1?@"Выберите подходящую машину":@"Команда принята";
        return;
    }
    [self showFinance];
}
-(void)openServices{[self utilityPage:27];}
-(void)serviceSlider:(int)code value:(int)value{
    auto &s=engine->response;
    if(code>=110&&code<118)engine->economy.funding(code-100,value);
    if(code==90){engine->population.migration=value;engine->population.arrivalsEnabled=value>0;}
    if(code==97)engine->trafficSim.net.sensitivity=value*.01f;
    if(code==98)engine->trafficSim.recheckSeconds=value;
    if(code==91)s.intensity=value;
    if(code==92)s.patrol=value;
    if(code==93)s.volume=value;
    if(code==94)s.sounds=value;
    if(code==95&&engine->district.lots.count(postKey))engine->district.lots.at(postKey).meter.funding=value;
    if(code==96&&s.posts.count(postKey)){
        auto &post=s.posts.at(postKey);post.limit=(post.fleet*value+99)/100;
    }
}
-(void)serviceTap:(UIButton*)btn{
    auto &s=engine->response;auto &p=engine->population;
    int k=int(btn.tag);
    if(k<0){
        auto it=s.calls.find(-k);if(it==s.calls.end())return;
        auto &c=it->second;
        bool sent=s.request(engine->civicWorld(),c.id,c.fire>0?ca::civic::Fight:ca::civic::Tow);
        CGPoint offset=financeBody.contentOffset;[self showFinance];financeBody.contentOffset=offset;
        forecastText.text=sent?@"Экипаж выехал":CAString(ca::civic::reasons[c.why]);return;
    }
    if(k>=1000){
        auto it=s.calls.find(k-1000);ca::V pos{};bool found=false;
        if(it!=s.calls.end()){pos=it->second.pos;found=true;}
        else for(auto &c:s.journal)if(c.id==uint32_t(k-1000)){pos=c.pos;found=true;break;}
        if(found){s.follow=0;s.focus=k-1000;[self closeFinance];engine->target.x=pos.x;engine->target.z=pos.z;engine->target.distance=80;engine->target.limit();}
        return;
    }
    if(k>=500){
        int n=k-500;
        for(auto &entry:s.posts)if(!n--){postKey=entry.first;[self utilityPage:31];break;}
        return;
    }
    if(k>=400){
        engine->economy.layer=engine->industry.layer=engine->networks.layer=0;
        s.follow=s.focus=0;s.unitLayer=0;s.layer=k-400;s.painted=-1;engine->economy.paint(p,engine->district);
        layerText.hidden=!s.layer;
        layerText.text=[NSString stringWithFormat:@"%@\nКрасный — проблема · зелёный — норма",CAString(ca::civic::maps[s.layer])];
        [self closeFinance];return;
    }
    if(k>=300){
        auto &b=engine->placement.choice;b={};b.civic=k-300;b.model=ca::city::Plant*4+k%4;
        [self closeFinance];[self placeModel];return;
    }
    if(k>=200){serviceGroup=k-200;[self showFinance];return;}
    if(k>=100){[self utilityPage:k-100];return;}
    if(k==1){p.arrivalsEnabled=!p.arrivalsEnabled;if(!p.migration)p.migration=100;}
    if(k>=11&&k<=16){int rates[]={0,50,100,200,300,500};p.migration=rates[k-11];p.arrivalsEnabled=p.migration>0;}
    if(k==2)s.visible=!s.visible;
    if(k==3)s.effects=!s.effects;
    if(k==4)s.animations=!s.animations;
    if(k==5)callType=(callType+1)%(ca::civic::Types+1);
    if(k==6)callState=(callState+1)%8;
    if(k==7)callLevel=(callLevel+1)%6;
    if(k>=5&&k<=7)dispatchOffset=0;
    if(k==8&&engine->district.lots.count(postKey)){
        auto &m=engine->district.lots.at(postKey).meter;m.enabled=!m.enabled;
    }
    if(k==9){
        [self confirmMoney:@"Снести учреждение?" detail:@"Обслуживание прекратится. Экипажи будут сняты с вызовов." run:^{
            [self closeFinance];self->inspected=self->postKey;[self removeSite];self->postKey=0;self->financeTab=27;
        }];return;
    }
    if(k==10){[self closeFinance];roster=postKey;[self lifeView:2];return;}
    CGPoint offset=financeBody.contentOffset;[self showFinance];financeBody.contentOffset=offset;
}
// Generate short PCM loops locally. Reuse at most one player per sound family.
-(AVAudioPlayer*)tone:(int)kind{
    const int n=22050;
    NSMutableData *data=[NSMutableData dataWithLength:44+2*n];
    auto bytes=(uint8_t*)data.mutableBytes;
    auto word=[&](int i,int v){memcpy(bytes+i,&v,4);};
    memcpy(bytes,"RIFF",4);word(4,36+2*n);memcpy(bytes+8,"WAVEfmt ",8);word(16,16);
    word(20,65537);word(24,22050);word(28,44100);word(32,1048578);memcpy(bytes+36,"data",4);word(40,2*n);
    auto samples=(int16_t*)(bytes+44);float phase=0,noise=0;
    for(int i=0;i<n;++i){
        float t=float(i)/n;
        float freq=kind==0?770+225*sinf(12.56637f*t):kind==1?(t<.5f?920:670):kind==2?525+165*sinf(6.283185f*t):kind==3?87:49;
        phase+=6.283185f*freq/n;
        noise=.72f*noise+.28f*(float(ca::scramble(i)%2001)/1000-1);
        float signal=kind<3?sinf(phase)+.16f*sinf(3*phase):kind==5?noise*2:
            (sinf(phase)+noise)*(kind==3?(i%2205<660?.85f:.11f):.45f);
        if(kind==6)signal=noise*1.6f+(ca::scramble(i)%100<3?.65f:0);
        if(kind==7)signal=noise*(.42f+.18f*sinf(t*6.283f))+.11f*sinf(t*6.283f*126);
        if(kind==8)signal=(noise+sinf(phase)*.7f)*expf(-4*t);
        if(kind==9)signal=sinf(3619*t+64*sinf(t*6.283f));
        if(kind==10)signal=.37f*sinf(phase*2)+noise*(i%1830<110?.93f:.32f);
        if(kind==11)signal=noise*1.8f+.2f*sinf(phase*4);
        samples[i]=int16_t(6700*signal*std::min({1.f,t*90,(1-t)*90}));
    }
    AVAudioPlayer *player=[[AVAudioPlayer alloc] initWithData:data error:nullptr];
    player.numberOfLoops=-1;return player;
}
-(void)ambientAudio{
    auto &s=engine->response;float level[12]={};
    auto listener=engine->camera.frame(engine->surface,2);
    float pan[12]={};
    auto source=[&](int i,ca::V pos){
        auto delta=pos-listener.eye;float distance=ca::road::len(delta),gain=1.f-distance/310.f;
        if(gain>level[i]){level[i]=gain;pan[i]=std::clamp(ca::dot(delta,listener.right)/std::max(distance,1.f),-1.f,1.f);}
    };
    if(engine->clock.running&&engine->population.speed&&!inMenu){
        auto &weather=engine->climate;auto &sky=weather.now;
        level[6]=sky.snow()?0:sky.rain*.43f;level[7]=sky.windSpeed*.016f;
        level[8]=sky.sky==ca::metro::Thunder&&fmod(engine->clock.elapsed,9.)<1?.75f:0;
        level[9]=weather.warned>=0&&(weather.notifications&8)?.38f:0;
        level[11]=sky.sky==ca::metro::Blizzard?.28f:0;
        for(auto &a:engine->trafficSim.agents)if(a.unit){
            if(a.special>=32){source(10,a.p);continue;}
            if(a.urgent)source(a.special<5?0:a.special<9?1:2,a.p);
            else if(!a.standby)source(4,a.p);
        }else if(!a.foot&&a.speed>1&&a.step==ca::traffic::Travel)source(4,a.p);
        for(auto &it:s.calls){
            if(it.second.fire>0)source(5,it.second.pos);
            if(it.second.type==ca::civic::Repair&&it.second.arrived)source(3,it.second.pos);
        }
    }
    for(int i=0;i<12;++i){
        float gain=level[i]*(i<3?s.volume:s.sounds)*.01f;
        const int channel[]={4,4,4,4,1,4,3,2,3,5,1,3};
        gain*=preferences[0]*preferences[channel[i]];
        if(gain<=0){if(tones[i].playing)[tones[i] pause];continue;}
        if(!tones[i])tones[i]=[self tone:i];
        tones[i].pan=pan[i];tones[i].volume=gain;if(!tones[i].playing)[tones[i] play];
    }
}

-(void)openCrash:(UIButton*)sender{
    unsigned key=unsigned(sender.tag);
    auto &s=engine->response;
    if(!s.calls.count(key))return;
    auto &c=s.calls.at(key);
    s.focus=key;dispatchTab=2;policeMode=c.type==ca::civic::Crash?1:0;
    dispatchView=dispatchOffset=callType=callState=callLevel=dispatchAge=0;dispatchDistrict=NO;
    dispatchQuery=[NSString stringWithFormat:@"№%u ·",key];
    [self utilityPage:28];
}
-(void)crashMarkers{
    NSUInteger used=0;
    if(!inMenu&&!photoMode&&!projectShelf&&settings.hidden&&financePanel.hidden&&!engine->gallery&&!editingRoads&&!engine->placement.active&&engine->networks.tool<0){
        CGSize size=canvas.bounds.size;
        auto f=engine->camera.frame(engine->surface,size.width/size.height);
        CGRect safe=UIEdgeInsetsInsetRect(self.view.bounds,self.view.safeAreaInsets);
        for(auto &entry:engine->response.calls){
            auto &c=entry.second;
            if(!c.live()||(c.type!=ca::civic::Crash&&c.type!=ca::civic::Breakdown&&c.type!=ca::civic::CarFire))continue;
            auto rel=c.pos-f.eye;float z=ca::dot(rel,f.forward);if(z<=0)continue;
            CGFloat x=(.5+.5*ca::dot(rel,f.right)/(z*f.tx))*size.width;
            CGFloat y=(.5-.5*ca::dot(rel,f.up)/(z*f.ty))*size.height-26;
            if(!CGRectContainsPoint(CGRectInset(safe,24,42),CGPointMake(x,y)))continue;
            if(used==crashButtons.count){
                UIButton *b=[self button:nil symbol:@"exclamationmark.triangle.fill" action:@selector(openCrash:) primary:YES];
                [self.view insertSubview:b aboveSubview:canvas];[crashButtons addObject:b];
            }
            UIButton *b=crashButtons[used++];b.hidden=NO;b.tag=c.id;
            if(b.center.x!=x||b.center.y!=y)b.frame=CGRectMake(x-21,y-21,42,42);
            UIButtonConfiguration *cfg=b.configuration;
            UIColor *color=c.type==ca::civic::Crash?UIColor.systemRedColor:UIColor.systemOrangeColor;
            if(![cfg.baseBackgroundColor isEqual:color]){cfg.baseBackgroundColor=color;cfg.baseForegroundColor=UIColor.whiteColor;b.configuration=cfg;}
            b.accessibilityLabel=CAString(c.name());
        }
    }
    while(used<crashButtons.count)crashButtons[used++].hidden=YES;
}
