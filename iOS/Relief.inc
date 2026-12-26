-(void)reliefMenu{
    auto &t=engine->earth;
    NSArray *modes=@[@"Выровнять",@"Поднять",@"Опустить",@"Сгладить",@"Склон",@"Плато",@"Насыпь",@"Выемка",@"Восстановить"];
    NSArray *refs=@[@"Первая точка",@"Средняя высота",@"Задать высоту",@"По дороге"];
    NSArray *shapes=@[@"Кисть",@"Прямоугольник",@"Контур"];
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"Ландшафт · Рельеф" message:@"Радиус (м), высота (м), сила (м), плавность (%)" preferredStyle:UIAlertControllerStyleAlert];
    for(NSNumber *n in @[@(t.radius),@(t.height),@(t.strength),@(int(t.feather*100))]){
        [a addTextFieldWithConfigurationHandler:^(UITextField *f){f.text=n.stringValue;f.keyboardType=UIKeyboardTypeDecimalPad;f.clearButtonMode=UITextFieldViewModeAlways;}];
    }
    NSArray<UITextField*> *fields=a.textFields;
    NSArray *names=@[modes[t.mode],shapes[t.shape],refs[t.reference],@"Выбрать участок"];
    for(int j=0;j<4;j++)[a addAction:[UIAlertAction actionWithTitle:names[j] style:UIAlertActionStyleDefault handler:^(UIAlertAction *x){
        auto &r=self->engine->earth;
        NSArray<UITextField*> *v=fields;
        r.radius=std::clamp(v[0].text.intValue,8,160);r.height=std::clamp(v[1].text.floatValue,1.f,950.f);
        r.strength=std::clamp(v[2].text.floatValue,.25f,30.f);r.feather=std::clamp(v[3].text.floatValue*.01f,0.f,.95f);
        if(j==0)r.mode=(r.mode+1)%9;
        if(j==1)r.shape=(r.shape+1)%3;
        if(j==2)r.reference=(r.reference+1)%4;
        if(j<3){[self reliefMenu];return;}
        self->cityTool=15;self->engine->survey.clear();r.clear();
        [self closeFinance];[self syncPanels];[self.view bringSubviewToFront:self->surveyBar];
        self->surveyCaption.text=[NSString stringWithFormat:@"%@ · %@ · коснитесь земли",modes[r.mode],shapes[r.shape]];
    }]];
    [a addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:nil]];
    [self presentViewController:a animated:YES completion:nil];
}
-(void)reliefPreview{
    auto &r=*engine;auto &t=r.earth;
    t.plan(r.surface,r.editor.graph,r.district,r.survey,r.economy.unlimited());
    r.previewEarth();
    if(!t.ready()){surveyCaption.text=CAString(t.error.c_str());return;}
    auto [index,newY]=t.patch.front();
    surveyCaption.text=[NSString stringWithFormat:@"%.1f → %.1f м · перепад до %.1f м\n%.0f м³ · %lld ₽ · защищено точек %d",r.surface.land.vertices[index].p.y,newY,t.delta,t.volume,t.cost,t.protectedCount];
}
-(void)finishRelief:(NSInteger)tag{
    auto &r=*engine;auto &t=r.earth;
    if(!tag){if(!r.survey.empty())r.survey.pop_back();[self reliefPreview];return;}
    if(tag==1){
        if(!t.ready())return;
        if(!t.apply(r.surface,r.zones,r.district,r.editor.graph,r.economy)){
            surveyCaption.text=t.error.empty()?@"Недостаточно средств":CAString(t.error.c_str());return;
        }
        r.afterEarth();[self updateCash];
    }
    t.clear();r.survey.clear();r.previewEarth();cityTool=0;[self syncPanels];
}
