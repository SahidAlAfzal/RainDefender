#include "GameWidget.h"
#include <cmath>

namespace {
const QString lines[][2]={
    {"The black rain is rising fast. I need to load the wheat onto the boat before the riverbank floods.","Stay under the tent when the squall peaks, then sprint for the dock."},
    {"That forge ridge is my only ticket over the mountains—if I can patch that balloon.","Mine iron in the eastern cave, forge the parts at camp, and lift off."},
    {"Made it over the peaks, but this blizzard cuts straight through the bone.","Keep the bonfire fed with fallen timber and eastern pines until the storm breaks."},
    {"The Sanctuary Fortress! Why are the watchtowers firing—they think I'm a storm-raider!","Keep the Battle Shield up, grab wrenches from camp, and lower that drawbridge."}
};
}
void GameWidget::nextCard(){
    travel=-1;campaign.advance();
    if(campaign.screen==Screen::StoryCard)resetStage();
    rebuildMenu();
}
void GameWidget::advanceIntro(bool skip){
    if(travel>=0){nextCard();return;}
    if(skip){dialogue=-1;return;}
    if(reveal*48<lines[campaign.chapter][dialogue].size()){reveal=10;return;}
    dialogue=dialogue==0?1:-1;reveal=0;
}
void GameWidget::paintIntro(QPainter &p) const{
    p.fillRect(100,480,1080,204,QColor("#4f3829"));
    p.fillRect(105,485,1070,194,QColor("#ba935c"));
    p.fillRect(109,489,1062,186,QColor("#f3dfb3"));
    p.fillRect(126,510,136,136,QColor("#6a5c51"));
    p.drawImage(QRect(130,514,128,128),assets.sheets["p1"][assets.idle][0],QRect(25,8,32,32));
    p.drawImage(QRect(238,611,36,36),assets.sheets["GandalfHardcore Emoji"][campaign.chapter][int(elapsed*7)%19]);
    p.setPen(QColor("#452d20"));p.setFont(QFont("Almendra",22,QFont::Bold));p.drawText(290,532,profile.name);
    p.setFont(QFont("Alegreya",18));p.drawText(QRect(290,542,840,86),Qt::TextWordWrap,lines[campaign.chapter][dialogue].left(int(reveal*48)));
    p.setFont(QFont("Alegreya",12));p.drawText(292,654,"Click / Space / E to continue");
    p.drawRect(995,624,155,42);p.drawText(QRect(995,624,155,42),Qt::AlignCenter,"Skip");
}
void GameWidget::paintPet(QPainter &p,QString id,double x,double y,bool moving,int facing) const{
    if(id=="None")return;
    const auto it=assets.sheets.constFind(id);if(it==assets.sheets.cend())return;
    bool floats=id=="Wisp with outline";
    const auto &row=it.value()[moving && !floats?1:0];
    p.save();p.translate(qRound(x),qRound(y));p.scale(facing,1);
    if(floats){p.translate(0,-72+4*std::sin(elapsed*3));p.setPen(Qt::NoPen);p.setBrush(QColor(81,220,242,48));p.drawEllipse(-22,-35,44,40);}
    p.drawImage(QRect(-32,-64,64,64),row[int(elapsed*(moving?10:6))%row.size()]);p.restore();
}
void GameWidget::drawTravel(QPainter &p) const{
    int ch=campaign.chapter;double t=travel/6;
    const auto &sky=assets.skies[ch==2?2:0];
    for(int i=0;i<sky.size();++i)p.drawImage(QRect(-int(t*(60+i*20)),0,1700,720),sky[i]);
    p.fillRect(0,0,1280,720,ch==1?QColor(175,205,225,int(145*t)):QColor(28,28,52,65+int(t*55)));
    for(int i=0;i<6;++i)p.drawImage(QRect(int(std::fmod(1600+i*266-travel*(18+i*8),1600.))-150,i%3*63,260,100),assets.clouds[i]);
    int x=160+int(t*840),y=470;
    if(ch==0){
        for(int i=-1;i<22;++i)p.drawImage(QRect(i*64-int(t*63),490,65,240),assets.sheets["animated_water_tiles"][2][int(travel*7)%20]);
        p.setPen(QColor("#9aaeba"));for(int i=0;i<75;++i){int xx=(i*73+int(travel*100))%1280,yy=(i*191+int(travel*360))%510;p.drawLine(xx,yy,xx-2,yy-10);}
        p.drawImage(QRect(x-104,y-40,210,95),assets.boat);
        for(int i=0;i<3;++i)p.drawImage(QRect(x+24+i*13,y,24,27),assets.bundle);
    }else if(ch==1){
        y-=int(t*180);p.drawImage(QRect(x-100,y-238,200,260),assets.balloon);
        p.setPen(QColor(235,250,255,int(240*t)));for(int i=0;i<70;++i)p.drawPoint((i*37+int(travel*66))%1280,(i*67+int(travel*44))%620);
    }else{
        p.fillRect(0,y,1280,250,QColor("#47515e"));p.fillRect(0,y,1280,7,QColor("#d7e6ee"));
        if(std::sin(travel*3)>0.99)p.fillRect(0,0,1280,720,QColor(225,230,255,48));
    }
    const auto &row=assets.sheets.constFind("p1").value()[ch==2?assets.run:assets.idle];
    p.drawImage(QRect(x-80,y-112,160,128),row[int(travel*9)%row.size()]);
    paintPet(p,profile.equippedCompanion,x-50,y,ch==2,1);
    p.fillRect(0,625,1280,95,QColor(20,26,35,215));p.setFont(QFont("Almendra",22,QFont::Bold));p.setPen(QColor("#f0d8a7"));
    p.drawText(80,680,QStringList{"River Passage","Above the Clouds","Approach to the Fortress"}[ch]);
    p.setFont(QFont("Alegreya",15));p.drawText(1010,678,"Skip [Space / Click] →");
}
