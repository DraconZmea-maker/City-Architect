        if(a.design.civic>=0){
            int t=a.design.civic;auto &v=civic::catalog[t];
            V colors[]={{.08f,.28f,.61f},{.025f,.62f,.57f},{.82f,.16f,.16f},{.83f,.15f,.065f},amber,{.29f,.42f,.34f},{.99f,.49f,.07f},{.36f,.56f,.15f},iron};
            V stripe=colors[v.branch];
            float height=5.5f+min(4,v.jobs/10)*2.8f;
            add(0,.01f,-8,23,.06f,7,coal,Concrete);
            add(-5,.08f,-8,7,.025f,5,gray,Sheet);
            if(a.bays())add(width*.264f,.08f,-2-depth*.25f,7.44f,.025f,5,gray,Parking);
            if(v.role==civic::Grave){
                add(0,0,3,23,.13f,16,stripe,Lawn);
                add(0,.14f,3,1.3f,.03f,16,gray);
                for(float dx:{-6.f,6.f})for(int j=0;j<(lod==2?1:3);j++){
                    float dz=1+j*3;
                    add(dx,.15f,dz,9,.36f,.8f,white,Concrete);
                    if(!lod)for(int r=-3;r<=3;r+=2)add(dx+r,.51f,dz,.8f,.55f,.39f,gray);
                }
                add(5,0,-3,6,3,4,white,Render);add(5,3,-3,6.5f,1.9f,4.6f,iron,Roof,Hip);return;
            }
            add(-5,0,2,10,height,13,white,v.branch==civic::Fire?Brick:Render);
            add(-5,height,2,10.4f,.42f,13.4f,stripe,Sheet);
            add(5.2f,0,2,10.4f,5.1f,13,stripe,Sheet);
            add(5.2f,5.1f,2,10.8f,.26f,13.4f,iron,Roof);
            add(-5,.03f,-4.58f,2.4f,2.7f,.17f,glass,Door);
            add(-5,2.9f,-5.1f,4.1f,.26f,1.45f,stripe);
            int bays=min(3,v.fleet);
            for(int j=0;j<bays;j++){
                float x=(j+.5f)*10/bays;
                add(x,.05f,-4.57f,9.f/bays,3.8f,.11f,iron,Sheet);
                if(!lod)add(x,2.5f,-4.66f,8.f/bays,.57f,.09f,glass,Window);
            }
            for(float y=3.55f;y<height-.9f;y+=2.8f)add(-5,y,-4.58f,8.7f,1.25f,.2f,glass,Window);
            if(v.branch==civic::Medicine||v.branch==civic::Medic){
                add(-5,height+.42f,2,7,2.6f,7,glass,Curtain);
                add(-5,height+1.6f,-1.7f,2,.61f,.2f,stripe,Sign);
                add(-5,height+1.6f,-1.72f,.62f,2,.25f,stripe,Sign);
            }else if(v.branch==civic::Fire||v.branch==civic::Prison){
                add(8,5.4f,5,3.5f,9,3.6f,gray,Brick);
                add(8,14.4f,5,4,1.5f,4,stripe,Window);
            }else if(v.branch==civic::Waste||v.role==civic::Furnace){
                for(int j=0;j<=t%3;j++)add(2+j*3,5.4f,5,1.5f,5+j*3,1.5f,gray,Sheet,Tube);
            }else{
                add(-7,height+.43f,4,.21f,5,.21f,iron);
                add(-6,height+4,4,2,1.15f,.1f,stripe);
            }
            if(lod==0)for(int i:{-1,1})add(i*11.4f,0,0,.16f,1.7f,22,iron,Fence);
            return;
        }
