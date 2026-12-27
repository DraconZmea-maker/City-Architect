            int mode=financeTab==42?2:riftMode;
            NSArray *modes=@[@"Лента",@"Популярное",@"Жалобы",@"Похвала",@"Обсуждения",@"Новости",@"Избранное"];
            NSArray *topics=@[@"Все темы",@"ЖКХ",@"Транспорт",@"Экология",@"Работа",@"Безопасность",@"Жильё",@"Здоровье",@"Образование",@"Досуг",@"Погода"];
            NSArray *terms=@[@"",@"вод|электр|свет|отоп|канализ|связ|интернет",@"авто|трамв|пробк|дорог|метро|поезд|линия",@"воздух|шум|мусор|загряз",@"работ|зарплат|ваканс",@"полици|пожар|дтп|преступ|опасн",@"дом|квартир|жиль|аренд",@"врач|боле|больниц|скорая|здоров",@"школ|учё|университет|образован",@"парк|досуг|кино|отдых",@"осадк|снег|жар|гроз|шторм|ветер|погод|мороз|дожд"];
            NSArray *words=[terms[riftCategory] componentsSeparatedByString:@"|"];
            if(financeTab==36){
                full(topics[riftCategory],94);
                btn(modes[mode],52,12,175,@"chevron.down");
                btn(riftQuery.length?riftQuery:@"Поиск",51,194,225,@"magnifyingglass");
                btn((@[@"Все",@"Жители",@"Службы"])[cityTopic],5,426,182,@"person.2");y+=49;
            }
            auto account=[&](const ex::Message &msg)->NSString*{
                if(msg.author)return p.alive(msg.author)?str(p.people[msg.author].name().c_str()):@"Бывший житель";
                for(NSString *name in @[@"Пожарная охрана",@"Полиция",@"ЖКХ",@"Скорая помощь",@"Спасатели"])
                    if([str(msg.text.c_str()) hasPrefix:name])return name;
                return [str(msg.text.c_str()) hasPrefix:@"Открыта линия"]?@"Городской транспорт":@"Администрация";
            };
            auto districtName=[&](const ex::Message &msg)->NSString*{
                int idn=e.council.area(msg.site);
                if(e.council.areas.count(idn))return str(e.council.areas.at(idn).name.c_str());
                return w.d.lots.count(msg.site)?[self addressName:msg.site]:@"Весь город";
            };
            std::vector<int> order;
            for(int i=0;i<int(x.feed.size());i++){
                auto &post=x.feed[i];
                if((mode==2&&post.topic<10)||(mode==3&&post.topic!=3)||(mode==4&&post.replies.empty())||
                   (mode==5&&post.author)||(mode==6&&!post.likes))continue;
                if(financeTab==36){
                    if((cityTopic==1&&!post.author)||(cityTopic==2&&post.author))continue;
                    NSString *body=[NSString stringWithFormat:@"%@ %@ %@",account(post),districtName(post),str(post.text.c_str())];
                    if(riftCategory){
                        BOOL match=NO;
                        for(NSString *term in words)if([body localizedCaseInsensitiveContainsString:term]){match=YES;break;}
                        if(!match)continue;
                    }
                    if(riftQuery.length&&![body localizedCaseInsensitiveContainsString:riftQuery])continue;
                }
                order.push_back(i);
            }
            if(mode==1)std::stable_sort(order.begin(),order.end(),[&](int a,int b){
                return x.feed[a].likes+x.feed[a].replies.size()>x.feed[b].likes+x.feed[b].replies.size();
            });
            if(riftStart>=int(order.size()))riftStart=0;
            if(riftStart)full(@"Новее",58);
            if(mode==6&&riftArchive.count){
                NSMutableSet *live=[NSMutableSet set];
                for(int i:order)[live addObject:[self riftID:i]];
                for(int i=0;i<int(riftArchive.count);i++){
                    NSDictionary *item=riftArchive[i];if([live containsObject:item[@"id"]])continue;
                    NSString *body=item[@"body"],*author=item[@"name"];
                    if(riftQuery.length&&![[author stringByAppendingString:body] localizedCaseInsensitiveContainsString:riftQuery])continue;
                    row(author,date([item[@"when"] intValue]),YES);note(body);full(@"Убрать из архива",-1-i);
                }
            }
            if(order.empty()&&!(mode==6&&riftArchive.count))note(@"Пока нет записей по этому запросу.");
            for(int j=riftStart;j<std::min(riftStart+12,int(order.size()));j++){
                int i=order[j],code=70000+5*i;auto &msg=x.feed[i];
                NSString *author=account(msg);
                UILabel *avatar=label(author.length?[author substringToIndex:1]:@"•",17,UIFontWeightBold,UIColor.whiteColor);
                avatar.textAlignment=NSTextAlignmentCenter;avatar.backgroundColor=[UIColor colorWithHue:(msg.author%19)/19. saturation:.61 brightness:.75 alpha:1];
                avatar.layer.cornerRadius=17;avatar.clipsToBounds=YES;place(financeBody,avatar,12,y+4,34,34);
                place(financeBody,label(author,15,UIFontWeightSemibold,mint()),55,y,338,24);
                place(financeBody,label(date(msg.when),13,UIFontWeightRegular,cloud()),447,y,168,24);
                NSString *category=msg.topic>=10?(msg.done?@"Решено":@"Открытая жалоба"):msg.topic==3?@"Хорошие новости":msg.author?@"Обсуждение":@"Новости";
                place(financeBody,label([NSString stringWithFormat:@"%@  ·  %@",category,districtName(msg)],13,UIFontWeightRegular,cloud()),55,y+22,540,21);y+=46;
                note(str(msg.text.c_str()));
                if(msg.author&&p.alive(msg.author))btn(@"Автор",code,12,128,@"person");
                if(w.d.lots.count(msg.site))btn(@"Место",code+1,148,133,@"mappin");
                btn(msg.likes?@"1":@"0",code+2,287,100,msg.likes?@"heart.fill":@"heart");
                btn([NSString stringWithFormat:@"Ответить · %zu",msg.replies.size()],code+3,393,214,@"bubble.right");y+=47;
                for(auto &reply:msg.replies)note([NSString stringWithFormat:@"↳ %@ · %@",p.alive(reply.first)?str(p.people[reply.first].name().c_str()):@"Администрация",str(reply.second.c_str())]);
                y+=12;
            }
            if(riftStart+12<int(order.size()))full(@"Ранее",54);
            if(financeTab==36){
                full(x.publish?@"Уведомления включены":@"Уведомления выключены",6);
                if(x.publish)for(int i=0;i<3;i++)full([NSString stringWithFormat:@"%@ %@",(x.notifications&(1<<i))?@"✓":@"○",(@[@"Жалобы",@"Положительные отзывы",@"Городские новости"])[i]],55+i);
            }
