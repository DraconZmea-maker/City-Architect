struct Region {
    int kind=0,seed=0,relief=100,mountains=50,rivers=1,lakes=0,woods=100,fertility=100,ore=100,temperature=0;
    int extent=2048,connections=1;
    bool valid()const{
        return (extent==1024||extent==1536||extent==2048)&&connections>=1&&connections<=4&&unsigned(kind)<=10&&unsigned(seed)<=999999&&unsigned(relief)<=300&&unsigned(mountains)<=100&&
            unsigned(rivers)<=4&&unsigned(lakes)<=20&&unsigned(woods)<=200&&unsigned(fertility)<=200&&
            unsigned(ore)<=200&&abs(float(temperature))<=40;
    }
};
constexpr Region regions[]={
    {},{1,18,75,30,1,0,130,80,115,-9},{2,27,170,95,1,1,75,55,150,-4},
    {3,47,12,5,1,0,70,140,70,3},{4,52,65,35,0,0,110,80,85,7},
    {5,62,50,25,1,15,125,120,80,-3},{6,76,60,30,1,1,155,150,75,17},
    {7,83,45,35,1,0,5,32,145,20},{8,94,190,100,1,2,60,45,155,-18},
    {9,112,35,18,4,0,95,135,90,4}
};
