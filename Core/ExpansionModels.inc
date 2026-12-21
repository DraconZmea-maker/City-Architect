        if(a.design.project>=0){
            int t=a.design.project;auto &spec=metro::list[t];int g=spec.group;
            V band=V{.12f+.17f*(g%4),.37f+.15f*(g%3),.73f-.13f*(g%5)};
            if(t==metro::Park||t==metro::Square||t==metro::Court||t==metro::Stadium){
                add(0,.01f,0,width-.5f,.14f,depth-.5f,{.23f,.58f,.26f},Lawn);
                for(float s:{-1.f,1.f}){
                    add(s*width*.35f,.2f,0,.5f,.22f,depth*.8f,white);
                    if(g==metro::Sport)add(s*width*.41f,.15f,0,width*.12f,t==metro::Court?1:4,depth*.65f,band);
                    else for(float i:{-1.f,0.f,1.f})add(s*width*.32f,1,i*depth*.31f,2.4f,3,2.4f,{.14f,.47f,.23f},Leaf,Crown);
                }
                return;
            }
            if(!spec.jobs||t==metro::TramStop){
                add(0,0,0,.19f,3,.19f,iron);add(0,2.2f,0,1.4f,1,.28f,band,Sign);
                if(t==metro::Shelter||t==metro::TramStop||t==metro::Locker){
                    add(0,0,1.6f,5,2.6f,.15f,glass,Window);add(0,2.6f,.7f,5.4f,.25f,2.4f,band);
                    add(0,.48f,1,4,.21f,.54f,wood);
                }
                return;
            }
            float wide=width*.81f,deep=depth*.58f,y=4+float(t%3)*1.3f+(g==metro::School?4:0);
            bool garage=metro::depot(t)||g==metro::Auto;
            add(0,0,depth*.1f,wide,y,deep,tint,g==metro::School?Brick:Render);
            add(0,y,depth*.1f,wide+.5f,.38f,deep+.6f,coal,Roof);
            add(0,y-.92f,-depth*.194f,wide+.09f,.76f,.23f,band,Sign);
            if(!lod)for(int j=0;j<4;j++){
                float xx=wide*(j-1.5f)*.225f;
                add(xx,.1f,-depth*.2f,wide*.192f,y-1.35f,.18f,garage?iron:glass,garage?Sheet:Window,Block,1+(g==metro::School));
            }
            add(0,.06f,-depth*.2f-.04f,1.52f,2.4f,.19f,glass,Door);
            if(g==metro::Radio||t==metro::Tower){
                float height=8+t%4*5;
                add(0,y,0,.76f,height,.76f,iron,Sheet,Tube);
                for(int j=0;j<3;j++)add(0,y+height-j*1.8f,0,3+j*.4f,.57f,3+j*.4f,white,Solid,Tube);
                add(0,y+height+.6f,0,.37f,.87f,.37f,{1,.16f,.12f},Sign);
            }else if(g==metro::Compute){
                for(int j=-2;j<3;j++)add(j*wide*.16f,y+.4f,0,wide*.14f,2,wide*.14f,iron,Sheet,Tube);
            }else if(g==metro::Sea){
                add(4,y,-1,.8f,10,.8f,amber);add(4,y+10,-5,.9f,.8f,14,amber);add(4,y+5,-11,.14f,5,.14f,iron);
            }else if(g==metro::Air||g==metro::Rail||g==metro::Metro){
                add(0,y+.34f,1,wide*.79f,3.8f,deep*.78f,glass,Curtain,Gable);
            }else if(g==metro::School){
                add(-wide*.3f,y+.32f,1,4,2.6f,4,white,Render);
                add(-wide*.3f,y+2.9f,1,5,2,5,band,Roof,Hip);
            }
            return;
        }
