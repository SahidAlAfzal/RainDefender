#include "ForgeStage.h"
#include "ForgeTerrain.h"
#include <QRandomGenerator>
#include <cmath>

void ForgeStage::scatter(double x,double y,bool embers) {
    auto rng=QRandomGenerator::global();
    for (int n=0;n<9;++n) chips.push_back({x,y,double(rng->bounded(160)-80),
        -double(45+rng->bounded(110)),.24+.22*rng->generateDouble(),
        embers?(n%2?QColor("#ffb342"):QColor("#ffdc93")):(n%2?QColor("#bbe3dc"):QColor("#d5b787"))});
}
void ForgeStage::interact(Player &p,int quota) {
    if (!p.grounded || flying) return;
    if (Forge::near(p.x,Forge::bench) && p.carried && p.banked<quota) {
        p.banked=std::min(quota,p.banked+p.carried); p.carried=0;
        flare=.7; scatter(Forge::bench,Arena::ground-49,true);
    } else if (Forge::near(p.x,Forge::balloon) && p.banked>=quota) {
        flying=true; flight=0; p.velocity=0; p.ghosts.clear();
    }
}
void ForgeStage::tick(double dt,Player &p,bool use,int quota,int wind) {
    leafWind+=wind*dt*58;
    shudder=std::max(0.,shudder-dt);
    flare=std::max(0.,flare-dt);
    if (flying) {
        flight=std::min(Forge::flightTime,flight+dt);
        double t=flight/Forge::flightTime;
        p.x+=(Forge::balloon-p.x)*(-std::expm1(-12*dt));
        p.feetY=Arena::ground-58*std::min(1.,flight*3)-660*t*t;
    } else if (use && p.grounded && Forge::atQuarry(p.x) && p.carried<3 && p.banked<quota && std::abs(p.velocity)<20) {
        int index=Forge::nearestVein(p.x);
        const auto vein=Forge::veins[index];
        if (std::abs(vein.x-p.x)>1) p.facing=vein.x>p.x?1:-1;
        double before=mining; mining+=dt;
        if (before<.45 && mining>=.45) {
            struckVein=index; shudder=.10;
            double impact=std::clamp(p.x+p.facing*32.,vein.x-vein.w*.4,vein.x+vein.w*.4);
            scatter(impact,vein.bottom-vein.h*.5,false);
            chips.push_back({impact,vein.bottom-vein.h*.5,0,0,.05,Qt::white});
        }
        if (mining>=Forge::mineTime) {++p.carried; mining=0;}
    } else mining=0;
    for (auto &c:chips) {c.life-=dt; c.x+=c.vx*dt; c.y+=c.vy*dt; c.vy+=320*dt;}
    chips.erase(std::remove_if(chips.begin(),chips.end(),[](const Chip &c){return c.life<=0;}),chips.end());
}
void ForgeStage::drawWorld(QPainter &p,const Assets &a,const Player &player,double t) const {
    auto prop=[&](const QImage &img,int center,int bottom,int w,int h) {
        p.drawImage(QRect(center-w/2,bottom-h,w,h),img);
    };
    prop(a.sawmill[int(t*8)%6],1670,Forge::floorY(1670),66,63);
    for (int x:{620,1510,1970}) prop(a.willow,x,Forge::floorY(x),234,202);
    for (int x:{862,1410,1820}) prop(a.birch,x,Forge::floorY(x),90,148);
    for (int x:{232,717,990,1435,1856,2000}) prop(a.shrub,x,Forge::floorY(x),62,32);
    prop(a.garden,184,Arena::ground,28,94);
    for (int x:{270,601,670,753,824,920,973,1374,1425,1581,1693,1800,1938,1975})
        prop(a.grass,x,Forge::floorY(x)+1,24+(x%11),16+(x%8));
    for (int x:{690,974,1482,1890}) prop(a.rocks,x,Forge::floorY(x),68,36);

    // Recessed rock wall, with a broken silhouette above the timber lintel.
    const int roof=Forge::roofY, left=Forge::roofLeft, right=Forge::roofRight;
    p.setPen(Qt::NoPen); p.setBrush(QColor("#493e37"));
    p.drawPolygon(QPolygon{{left+41,roof+36},{left+86,roof+6},{left+133,roof-14},
        {left+191,roof-9},{left+221,roof-30},{right-38,roof-39},
        {right+34,roof-18},{2400,roof+5},{2400,530},{left+36,530}});
    p.setBrush(QColor("#332e2b"));
    p.drawPolygon(QPolygon{{left+18,roof+26},{left+125,roof+13},{right-47,roof+11},
        {right-24,roof+59},{right-35,520},{left+18,526}});
    for (int i=0;i<10;++i) {
        int x=left+69+i*31, y=roof+19+(i*17)%74;
        p.setPen(QPen(QColor("#4d443d"),2));
        p.drawPolyline(QPolygon{{x,y},{x+8,y-5},{x+19,y-4},{x+26,y-10}});
    }
    for (int i=0;i<3;++i) {
        int x=left+128+i*83;
        prop(a.rocks,x,roof+5,87+i*11,26+i*6);
    }
    // Recess the front support so the left mouth stays open to angled rain.
    auto beam=[&](QPoint from,QPoint to,int thickness) {
        QLineF line(from,to);
        p.save();p.translate(from);p.rotate(-line.angle());
        for (int x=0;x<qRound(line.length());x+=42)
            p.drawImage(QRect(x,-thickness/2,std::min(42,qRound(line.length())-x),thickness),a.timber);
        p.restore();
    };
    for (int x:{left+60,right-14}) {
        beam({x,roof+6},{x,526},13);
        beam({x,roof+40},{x+(x<2200?30:-30),roof+9},8);
    }
    beam({left,roof+7},{right,roof+7},14);
    prop(a.torch[int(t*9)%a.torch.size()],left+94,Forge::floorY(left+94),48,48);
    for (int i=0;i<int(Forge::veins.size());++i) {
        auto v=Forge::veins[i];
        int dx=i==struckVein && shudder>0?(int(shudder*60)%2?2:-2):0;
        prop(a.veins[v.art],v.x+dx,v.bottom,v.w,v.h);
    }
    for (int x:{2024,2058,2155,2249,2324}) prop(a.rocks,x,Forge::floorY(x),16+(x%12),9+(x%6));

    // Pier posts reach the basin floor; the water passes in front of their submerged ends.
    for (auto pier:Forge::ledges) {
        for (int x:{pier.x+10,pier.x+pier.width-10})
            beam({x,pier.y+4},{x,Forge::floorY(x)+3},11);
        beam({pier.x+9,pier.y+34},{pier.x+pier.width-9,pier.y+9},6);
        beam({pier.x,pier.y+5},{pier.x+pier.width,pier.y+5},10);
        p.fillRect(pier.x,pier.y,pier.width,2,QColor("#ba9868"));
    }
    const auto &water=a.sheets.constFind("animated_water_tiles").value()[2];
    for (int x=Forge::waterLeft;x<Forge::waterRight;x+=32) {
        p.fillRect(x,Forge::waterY,32,44,QColor(24,87,94,174));
        p.drawImage(QRect(x,Forge::waterY,32,18),water[(int(t*8)+x/32)%water.size()]);
    }
    for (auto pier:Forge::ledges) for (int x:{pier.x+10,pier.x+pier.width-10}) {
        int ripple=3+int(t*7+x)%6;
        p.fillRect(x-ripple,Forge::waterY+3,2*ripple,1,QColor("#a9d6c7"));
    }
    p.drawImage(0,0,a.forgeGround);
    prop(a.largeTent,122,Arena::ground,192,224);
    const auto &fire=a.sheets.constFind("campfire").value();
    int f=int(t*12)%(fire.size()*fire.front().size());
    prop(fire[f/fire.front().size()][f%fire.front().size()],222,Arena::ground,52,52);
    prop(a.sawmill[int(t*8)%6],333,Arena::ground,92,92);
    if (flare>0) {
        QRadialGradient glow(284,Arena::ground-50,75);
        glow.setColorAt(0,QColor(255,153,45,int(flare*250))); glow.setColorAt(1,Qt::transparent);
        p.fillRect(QRect(208,Arena::ground-125,152,125),glow);
    }
    prop(a.furnace[int(t*8)%6],283,Arena::ground,94,94);
    prop(a.bench,Forge::bench,Arena::ground,88,88);
    int tier=std::min(3,player.banked/4);
    double up=flight/Forge::flightTime;
    int bottom=Arena::ground-tier*18-qRound(660*up*up);
    int w=90+tier*12,h=140+tier*18;
    if (!flying) {
        p.setPen(QPen(QColor("#66513d"),3));
        for (int sign:{-1,1}) {
            int peg=Forge::balloon+sign*48;
            p.drawLine(peg,Arena::ground-6,Forge::balloon+sign*8,bottom-21);
            p.fillRect(QRect(peg-3,Arena::ground-10,6,10),QColor("#594432"));
        }
    }
    prop(a.balloon,Forge::balloon,bottom,w,h);
    for (int i=0;i<2+tier;++i) {
        double phase=std::fmod(t*1.8+i*.23,1.);
        p.fillRect(Forge::balloon-4+(i*7)%10,bottom-14-int(phase*22),2,3,QColor("#ffd372"));
    }
    for (int i=0;i<26;++i) {
        double x=std::fmod(i*307+leafWind+12*std::sin(t+i),Forge::width);
        if (x<0) x+=Forge::width;
        int y=25+int(std::fmod(i*137+t*(25+i%9),570.));
        p.fillRect(qRound(x),y,5,2,i%2?QColor("#d39753"):QColor("#ab6038"));
        p.fillRect(qRound(x)+2,y+2,3,1,QColor("#865438"));
    }
}
void ForgeStage::drawAction(QPainter &p,const Assets &a,const Player &player,int quota) const {
    if (mining>0) {
        // The head holds at the contact angle before the handle recovers.
        auto ease=[](double t){return t*t*(3-2*t);};
        double angle=-55*ease(std::min(1.,mining/.32));
        if (mining>=.32) angle=-55+100*ease(std::min(1.,(mining-.32)/.13));
        if (mining>.52) angle=45*(1-ease((mining-.52)/.18));
        p.save(); p.translate(qRound(player.x)+player.facing*13,qRound(player.feetY)-43);
        p.scale(player.facing,1); p.rotate(angle);
        p.drawImage(QRect(-16,-28,32,32),a.pickaxe); p.restore();
    }
    for (const auto &c:chips) p.fillRect(qRound(c.x),qRound(c.y),3,3,c.color);
    if (flying) {
        int bottom=Arena::ground-54-qRound(660*std::pow(flight/Forge::flightTime,2));
        QRect basket(Forge::balloon-22,bottom-16,44,19);
        p.fillRect(basket,QColor("#64452f"));
        for (int y=basket.top()+3;y<basket.bottom();y+=5) {
            p.fillRect(basket.left()+2,y,40,2,QColor("#aa7846"));
            for (int x=basket.left()+4+(y%2)*3;x<basket.right()-1;x+=8)
                p.fillRect(x,y,2,3,QColor("#745036"));
        }
        return;
    }
    if (!player.grounded) return;
    QString label;
    if (Forge::atQuarry(player.x) && player.banked<quota) label=player.carried==3?"Cargo full":"[E] Mine Ore";
    if (Forge::near(player.x,Forge::bench) && player.carried) label="[E] Forge Ore";
    if (Forge::near(player.x,Forge::balloon) && player.banked>=quota) label="[E] Board & Launch";
    if (label.isEmpty()) return;
    QRect rect(qRound(player.x)-98,qRound(player.feetY)-132,196,30);
    p.fillRect(rect,QColor(35,29,28,230));p.setPen(QColor("#ffe4af"));
    p.setFont(QFont("Alegreya",11,QFont::Bold));p.drawText(rect,Qt::AlignCenter,label);
    if (mining>0) p.fillRect(rect.left(),rect.bottom()-2,int(rect.width()*mining/Forge::mineTime),3,QColor("#eac174"));
}
