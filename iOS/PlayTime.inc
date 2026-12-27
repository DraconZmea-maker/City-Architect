-(void)recordEvent:(NSString*)event{
    NSString *stamp=[NSDateFormatter localizedStringFromDate:NSDate.date dateStyle:NSDateFormatterNoStyle timeStyle:NSDateFormatterMediumStyle];
    if(techLog.count>=40)[techLog removeObjectAtIndex:0];
    [techLog addObject:[NSString stringWithFormat:@"%@ · %@",stamp,event]];
}
-(int)localDay{
    NSDate *date=NSDate.date;
    return int(floor((date.timeIntervalSince1970+[NSTimeZone.localTimeZone secondsFromGMTForDate:date])/86400.));
}
-(ca::PlayTime)readTime:(NSString*)key{
    ca::PlayTime value;
    NSData *data=[NSUserDefaults.standardUserDefaults dataForKey:key];
    if(!data)return value;
    try{
        ca::projects::Archive a;a.input=(const uint8_t*)data.bytes;a.left=data.length;
        value.visit(a);
        if(!a.left&&value.valid())return value;
    }catch(...){}
    return ca::PlayTime{};
}
-(void)writeTime:(ca::PlayTime&)value key:(NSString*)key{
    ca::projects::Archive a;value.visit(a);
    [NSUserDefaults.standardUserDefaults setObject:[NSData dataWithBytes:a.out.data() length:a.out.size()] forKey:key];
}
-(void)flushTime{
    [self writeTime:appTime key:@"app.time19"];
    [self writeTime:allCities key:@"cities.time19"];
    if(projectID)[self writeTime:cityTime key:[@"play." stringByAppendingString:projectID]];
}
-(void)pauseTracking:(NSNotification*)notification{
    lastPlaySample=0;last=0;[self flushTime];
}
-(void)trackTime:(double)now{
    if(UIApplication.sharedApplication.applicationState!=UIApplicationStateActive){lastPlaySample=0;return;}
    if(now>=dayCheck){realDay=[self localDay];dayCheck=now+1;}
    double delta=lastPlaySample?now-lastPlaySample:0;lastPlaySample=now;
    appTime.add(delta,realDay,0,false,false);
    if(projectID&&!inMenu){
        bool build=editingRoads||zoningUI||engine->placement.active||engine->grading||engine->networks.tool>=0;
        bool panel=projectShelf||self.presentedViewController||!financePanel.hidden||!settings.hidden||!flowSettings.hidden||!lifePanel.hidden||engine->gallery;
        int speed=engine->clock.running?engine->population.speed:0;
        cityTime.add(delta,realDay,speed,build,panel);allCities.add(delta,realDay,speed,build,panel);
        projectSeconds=cityTime.total;
    }
    if(now>=nextTimeSave){nextTimeSave=now+15;[self flushTime];}
}
-(NSString*)durationText:(double)seconds{
    long long n=(long long)seconds;
    return [NSString stringWithFormat:@"%lld ч %02lld мин %02lld с",n/3600,n/60%60,n%60];
}
