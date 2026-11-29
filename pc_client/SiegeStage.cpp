#include "SiegeStage.h"
#include <QRandomGenerator>
#include <QPainterPath>

namespace {
double randomBetween(double a,double b){return a+(b-a)*QRandomGenerator::global()->generateDouble();}
}
void SiegeStage::effect(QPointF point,bool wood) {
    for(int i=0;i<10;++i) sparks.push_back({point,{randomBetween(-96,96),randomBetween(-165,-35)},.22+i*.024,wood});
}
void SiegeStage::damageShield(Player &p,int cost) {
    p.durability=std::max(0,p.durability-cost);
    effect({p.x+14*p.facing,p.feetY-51});
    if(!p.durability){p.shieldUp=false;effect({p.x,p.feetY-46},true);}
}
void SiegeStage::tickLightning(double dt,Player &p) {
    bolt=std::max(0.,bolt-dt);
    if(progress>=100) {warning=-1;return;}
    if(warning<0) {
        nextStrike-=dt;
        if(nextStrike<=0 && !Siege::tent(p.x) && p.x<Siege::courtyard) {
            target=std::clamp(p.x+randomBetween(-28,28),310.,Siege::moat-30.);
            warning=0;
        }
        return;
    }
    warning+=dt;
    if(warning+1e-9<4) return;
    bolt=.23;shake=.24;warning=-1;nextStrike=randomBetween(7,11);
    effect({target,Siege::groundY(target)});
    if(std::abs(p.x-target)<=40+p.hitbox().width()/2 && !Siege::tent(p.x) && p.x<Siege::courtyard) {
        bool guarded=p.shieldUp && p.durability;
        p.hp=std::max(0,p.hp-(guarded?15:38));
        if(guarded)damageShield(p,2);
    }
}
void SiegeStage::tickArchers(double dt,Player &p) {
    if(progress>=100) return;
    for(auto &tower:towers) {
        double dx=p.x-tower.x, distance=std::abs(dx);
        tower.release=std::max(0.,tower.release-dt);
        tower.next-=dt;
        if(tower.next>0) continue;
        tower.draw+=dt;
        if(tower.draw<.72) continue;
        tower.draw=0;tower.release=.24;
        double travel=std::max(.3,distance/610);
        QPointF velocity(dx/travel,(p.feetY-44-tower.y)/travel- .5*125*travel);
        double spread=distance>1000?18:distance>500?10:2.5;
        double tilt=randomBetween(-spread,spread)*.01745329252;
        QPointF v(velocity.x()*std::cos(tilt)-velocity.y()*std::sin(tilt),
                  velocity.x()*std::sin(tilt)+velocity.y()*std::cos(tilt));
        arrows.push_back({QPointF(tower.x,tower.y),v,distance>1000?10:distance>500?15:24});
        tower.next=distance>1000?randomBetween(6,10):distance>500?randomBetween(2,3):randomBetween(.85,1.55);
    }
    for(auto it=arrows.begin();it!=arrows.end();) {
        QPointF old=it->pos,contact;it->vel.ry()+=125*dt;it->pos+=it->vel*dt;
        auto pos=it->pos;
        bool stop=Siege::cover(old,pos,contact) || pos.y()>Siege::groundY(pos.x()) || pos.x()<0 || pos.x()>Siege::width;
        for(int x:Siege::crates) if(QRectF(x-24,Siege::groundY(x)-38,48,38).contains(pos))stop=true;
        if(!stop && p.hitbox().contains(pos)) {
            stop=true;
            if((p.shieldUp || cranking) && p.durability) damageShield(p,1);
            else if(p.ward && !cranking){--p.ward;effect(pos);}
            else {
                p.hp=std::max(0,p.hp-it->damage);
                if(cranking){interrupted=true;cranking=false;}
            }
        }
        if(stop)it=arrows.erase(it);else ++it;
    }
}
void SiegeStage::tick(double dt,Player &p,bool use,bool pressed) {
    breakBanner=std::max(0.,breakBanner-dt);
    clock+=dt;shake=std::max(0.,shake-dt);
    if(!use)interrupted=false;
    if(Siege::near(p.x,Siege::camp) && Siege::tent(p.x) && p.grounded) {
        heal+=dt*12;int hp=int(heal);p.hp=std::min(p.maxHp,p.hp+hp);heal-=hp;
    }
    if(pressed && p.grounded) {
        if(Siege::near(p.x,Siege::repair)){p.durability=5;effect({Siege::repair,566});}
        for(size_t i=0;i<available.size();++i){
            if(!p.carried && available[i] && Siege::near(p.x,Siege::toolSpots[i])){
                available[i]=false;p.carried=1;break;
            }
        }
    }
    cranking=use && !interrupted && p.carried && progress<100 && Siege::near(p.x,Siege::crank) && p.grounded;
    tickLightning(dt,p);tickArchers(dt,p);
    if(cranking && p.hp>0) {
        double limit=broken==0?33:broken==1?66:100;
        progress=std::min(limit,progress+dt*10);
        if(progress==limit) {
            cranking=false;effect({Siege::crank,540});
            p.carried=0;++delivered;
            if(limit<100){++broken;breakBanner=4;shake=.24;}
            else {arrows.clear();warning=-1;p.bridgeDown=true;shake=.36;}
        }
    }
    if(progress>=100)gate=std::min(1.,gate+dt*.8);
    for(auto &s:sparks){s.life-=dt;s.pos+=s.vel*dt;s.vel.ry()+=270*dt;}
    sparks.erase(std::remove_if(sparks.begin(),sparks.end(),[](auto &s){return s.life<=0;}),sparks.end());
}

void SiegeStage::drawWorld(QPainter &p,const Assets &a,double camera) const {
    auto prop=[&](const QImage &im,int x,int w,int h,int lift=0){
        p.drawImage(QRect(x-w/2,qRound(Siege::groundY(x))-h-lift,w,h),im);
    };
    for(int i=0;i<8;++i){
        int x=int(std::fmod(320*i+clock*(60+i*3),3000.))-200;
        p.drawImage(QRect(x,44+i%3*40,210+(i%3)*41,52),a.stormClouds[i%6]);
    }
    // Stagger silhouettes behind the playable road, leaving sightlines at each station.
    const int treeline[]={28,237,401,565,655,808,886,1106,1194,1328,1465,1542,1724,1848,1944,2011};
    for(int i=0;i<16;++i){
        const auto &tree=a.siegeTrees[(i*5+i/3)%a.siegeTrees.size()];
        int h=140+(i*67)%118, x=treeline[i];
        prop(tree,x,h*tree.width()/tree.height(),h,3+i%4);
    }
    p.drawImage(0,0,a.siegeGround);
    for(int i=0;i<42;++i){
        int x=32+i*49+(i*11)%23;
        if(i%7==4)prop(a.rocks,x,55,28);
        else if(i%5==1)prop(a.shrub,x,48,32);
        else prop(a.grass,x,25+i%13,20+i%11);
    }
    for(int i=0;i<27;++i){
        int x=int(std::fmod(32000+i*163+leafDrift,2180.));
        int y=int(Siege::groundY(x))-26-(i*73)%125+qRound(7*std::sin(clock*2+i));
        p.fillRect(x,y,5,2,QColor(137,137,95,148));
    }
    auto stone=[&](QRect rect){p.fillRect(rect,QBrush(a.masonry));};
    auto beam=[&](int x,int y,int x2,int y2,int thickness){
        p.setPen(QPen(QColor("#332b30"),thickness,Qt::SolidLine,Qt::FlatCap));p.drawLine(x,y,x2,y2);
        p.setPen(QPen(QColor("#715747"),std::max(2,thickness/3),Qt::SolidLine,Qt::FlatCap));p.drawLine(x-2,y,x2-2,y2);
    };
    auto lantern=[&](int x,int y){
        QRadialGradient halo(x,y,51);halo.setColorAt(0,QColor(255,171,66,92));halo.setColorAt(1,Qt::transparent);
        p.fillRect(x-51,y-51,102,102,halo);
        p.fillRect(x-5,y-8,10,16,QColor("#392e31"));p.fillRect(x-3,y-5,6,10,QColor("#ffcb70"));
    };
    for(int x:{544,1130,1460,1860}){
        int end=x+66,y=qRound(Siege::groundY(x)),farY=qRound(Siege::groundY(end));
        beam(x,y-21,end,farY-21,6);beam(x,y-11,end,farY-11,4);
        for(int post:{x,x+33,end}){
            int base=qRound(Siege::groundY(post));beam(post,base,post,base-29,6);
        }
        prop(a.firewood,end+16,38,19);
        prop(a.garden,x-14,16,46);
    }
    for(int x:Siege::sheds){
        int y=qRound(Siege::groundY(x));
        beam(x-50,y,x-50,y-134,12);beam(x+52,y,x+52,y-120,13);
        beam(x-49,y-85,x-18,y-131,7);beam(x+49,y-79,x+17,y-123,7);
        beam(x-67,y-135,x+67,y-117,15);
        p.setPen(QPen(QColor("#62616b"),4));p.drawLine(x-67,y-141,x+67,y-123);
        for(int k=-56;k<60;k+=15){int top=y-132+k*18/134;p.drawLine(x+k,top-5,x+k-3,top+3);}
        beam(x+28,y-121,x+28,y-99,3);lantern(x+28,y-91);
        prop(a.barrel,x+56,35,41);prop(a.crate,x-50,39,32);
    }
    prop(a.siegeTent,166,205,199);
    prop(a.cooking[int(clock*8)%a.cooking.size()],Siege::camp+24,90,90);
    prop(a.bench,Siege::repair,96,96);
    prop(a.crate,78,49,41);
    beam(437,617,437,567,7);beam(484,617,484,567,7);beam(431,570,491,570,9);
    for(size_t i=0;i<available.size();++i) if(available[i]){
        int x=Siege::toolSpots[i], y=617-(i==1?70:62);
        p.drawImage(QRect(x-12,y,25,25),a.wrench);
        if(std::fmod(clock+i*.47,1.6)<.4){
            p.fillRect(x+10,y-4,2,10,Qt::white);p.fillRect(x+7,y,8,2,Qt::white);
        }
    }
    for(int x:Siege::crates)prop(a.crate,x,48,38);
    int frame=int(clock*8);
    const auto &water=a.sheets.constFind("animated_water_tiles").value()[2];
    p.fillRect(Siege::moat,594,200,71,QColor("#294554"));
    for(int x=Siege::moat;x<Siege::hinge;x+=20) {
        int height=std::max(0,qRound(Siege::groundY(x+10))-594);
        p.drawImage(QRect(x,594,20,height),water[(frame+x/20)%water.size()]);
    }
    p.fillRect(Siege::moat,594,200,71,QColor(22,26,50,118));
    stone({Siege::moat-12,Siege::deckY,12,92});stone({Siege::hinge,Siege::deckY,15,92});
    // Warm paving and cottages continue past the gate to the eastern enclosure.
    stone({2520,Siege::deckY,300,20});
    QRadialGradient warmth(2670,525,235);
    warmth.setColorAt(0,QColor(255,178,75,80+int(42*gate)));warmth.setColorAt(1,Qt::transparent);
    p.fillRect(2470,295,350,285,warmth);
    prop(a.cottage,2620,154,154);prop(a.cottage,2758,124,124);
    prop(a.flowering,2702,136,158);prop(a.bonsai,2784,68,66);prop(a.garden,2569,39,82);
    for(int x:{2556,2660,2799}){beam(x,579,x,514,5);lantern(x,514);}
    stone({2335,391,185,30});stone({2440,415,80,164});
    for(int x=2338;x<2520;x+=24)stone({x,380,13,15});
    for(size_t i=0;i<towers.size();++i){
        const auto &tower=towers[i];
        int top=tower.y+32;
        stone({tower.x-32,top,64,Siege::deckY-top});
        stone({tower.x-39,top-6,78,13});
        for(int j=0;j<4;++j)stone({tower.x-37+j*21,top-17,11,14});
        for(int y=top+33;y<515;y+=62)p.fillRect(tower.x-4,y,7,20,QColor("#191e29"));
        const auto &grid=a.sheets.constFind(i?"archer_black":"archer_red").value();
        int row=(tower.draw>0 || tower.release>0) && progress<100?1:0;
        int col=row==0?int(clock*6+i)%grid[0].size():
            tower.release>0?std::clamp(8+int((.24-tower.release)/.08),8,10):std::min(7,int(tower.draw/.09));
        p.save();p.translate(tower.x+42,top-5);p.scale(-1.6,1.6);
        p.drawImage(0,-64,grid[row][col]);p.restore();
        lantern(tower.x+16,483);prop(a.torch[int(clock*9)%6],tower.x+16,46,46,76);
    }
    stone({2350,385,98,22});
    p.save();p.setClipRect(QRect(2362,405,80,174),Qt::IntersectClip);
    for(int i=0;i<7;++i)p.fillRect(2364+i*11,400-int(185*gate),5,179,QColor("#39383e"));
    for(int i=0;i<4;++i)p.fillRect(2362,415+i*41-int(185*gate),80,7,QColor("#49494c"));
    p.restore();
    p.drawImage(QRect(2381,316,60,74),a.angel);
    p.save();p.translate(Siege::hinge,Siege::deckY);p.rotate(90*(1-progress/100));
    p.fillRect(-200,0,202,14,QColor("#493932"));
    for(int i=0;i<16;++i)p.drawImage(QRect(-200+i*13,0,12,11),a.timber);
    p.restore();
    int x=Siege::crank,y=Siege::deckY;
    const double angle=(1-progress/100)*1.57079632679;
    QPoint tip(qRound(Siege::hinge-198*std::cos(angle)),qRound(y-198*std::sin(angle)));
    p.setPen(QPen(QColor("#272a34"),5));p.drawLine(x,y-49,tip.x(),tip.y());
    p.setPen(QPen(QColor("#91919a"),2,Qt::DashLine));p.drawLine(x,y-50,tip.x(),tip.y()-1);
    beam(x-29,y,x-2,y-62,12);beam(x+27,y,x-2,y-62,12);beam(x-21,y-17,x+20,y-17,7);
    p.save();p.translate(x,y-45);p.rotate(progress*16);
    p.setPen(QPen(QColor("#a2a1a3"),2));p.setBrush(QColor("#474957"));
    p.drawEllipse(QPoint(0,0),13,13);
    for(int i=0;i<8;++i){p.fillRect(-3,-16,6,5,QColor("#777781"));p.rotate(45);}
    p.setPen(QPen(QColor("#b49e81"),4));p.drawLine(0,0,16,-12);p.fillRect(13,-16,12,6,QColor("#684e3b"));p.restore();
    if(progress>=100){
        QRect bubble(2260,282,207,30);p.fillRect(bubble,QColor("#ece3cc"));
        p.setPen(QColor("#312d36"));p.drawText(bubble,Qt::AlignCenter,"Hold fire! Survivor!");
    }
    if(std::fmod(clock,13.7)<.09 || (warning>2.5 && std::fmod(warning,.48)<.04))
    {
        QRadialGradient light(camera+710,54,580);
        light.setColorAt(0,QColor(219,223,252,70));light.setColorAt(1,Qt::transparent);
        p.fillRect(QRect(qRound(camera),0,1280,640),light);
    }
}
void SiegeStage::drawAction(QPainter &p,const Player &player,const Assets &assets) const {
    if(player.shieldUp || (cranking && player.durability)){
        p.save();p.translate(qRound(player.x)+18*player.facing,qRound(player.feetY)-49);
        p.scale(player.facing,1);p.rotate(-16);
        p.setPen(QPen(QColor("#b8c4cd"),3));p.setBrush(QColor("#755038"));
        p.drawPolygon(QPolygon{{-11,-21},{10,-19},{13,-9},{10,12},{0,22},{-10,13}});
        p.setPen(QPen(QColor("#463831"),2));p.drawLine(-5,-15,-5,12);p.drawLine(4,-15,4,12);
        p.fillRect(-3,-4,7,8,QColor("#a3b0ba"));p.restore();
    }
    for(auto &a:arrows){
        p.save();p.translate(a.pos);p.rotate(std::atan2(a.vel.y(),a.vel.x())*180/3.14159265);
        p.drawImage(QRect(-36,-3,36,6),assets.sheets.constFind("archer_arrow").value()[0][0]);p.restore();
    }
    if(warning>=0){
        int x=qRound(target),y=qRound(Siege::groundY(target));
        QColor ink=warning<2.5?QColor("#aedcf6"):QColor("#ffe4a0");
        QRect ring(x-40,y-10,80,15);p.setBrush(Qt::NoBrush);
        p.setPen(QPen(ink,2,Qt::DashLine));p.drawEllipse(ring);
        p.setPen(QPen(ink,3));p.drawArc(ring.adjusted(-2,-2,2,2),90*16,-qRound(warning/4*5760));
        for(int i=0;i<(warning<2.5?5:12);++i){
            int px=x-37+(i*27+int(warning*39))%75;
            int py=qRound(Siege::groundY(px))-int(4+8*std::abs(std::sin(warning*14+i)));
            p.fillRect(px,py,2,4,ink);
        }
        p.setPen(ink);p.drawText(QRect(x-33,y-55,66,25),Qt::AlignCenter,QString::number(4-warning,'f',1));
    }
    if(bolt>0){
        QPolygon line;int bottom=qRound(Siege::groundY(target));
        for(int i=0;i<=12;++i)line<<QPoint(qRound(target)+(i==12?0:(i*71)%83-41),bottom*i/12);
        p.setPen(QPen(QColor("#b6baff"),9));p.drawPolyline(line);
        p.setPen(QPen(Qt::white,3));p.drawPolyline(line);
    }
    for(auto &s:sparks)p.fillRect(qRound(s.pos.x()),qRound(s.pos.y()),3,3,s.wood?QColor("#ba8c5c"):QColor("#fff3bc"));
    QString label;
    if(Siege::near(player.x,Siege::repair))label="[E] Repair Battle Shield";
    for(size_t i=0;i<available.size();++i)
        if(available[i] && !player.carried && Siege::near(player.x,Siege::toolSpots[i]))
            label=i==1?"[E] Take Wrench + Repair Shield":"[E] Take Wrench";
    if(Siege::near(player.x,Siege::crank) && progress<100)
        label=!player.carried?"Need a Wrench from Camp ←":interrupted?"Release E to regain grip":"[Hold E] Lower Drawbridge";
    if(breakBanner>0)label="Wrench Broke! Grab another Wrench at Camp ←";
    if(!label.isEmpty()){
        p.setFont(QFont("Alegreya",11,QFont::Bold));int w=p.fontMetrics().horizontalAdvance(label)+20;
        QRect r(qRound(player.x)-w/2,qRound(player.feetY)-126,w,28);
        p.fillRect(r,QColor(27,26,35,230));p.setPen(QColor("#f9e5be"));p.drawText(r,Qt::AlignCenter,label);
    }
}
