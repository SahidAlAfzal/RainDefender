#include "FrozenPass.h"
#include <QRandomGenerator>
#include <algorithm>

bool FrozenPass::atFire(const Player &p) const {
    return p.grounded && std::abs(p.x-Pass::fire)<67;
}
bool FrozenPass::inGlow(const Player &p) const {
    return fuel>0 && std::hypot(p.x-Pass::fire,p.feetY-Pass::groundY(Pass::fire))<radius();
}
FrozenPass::FrozenPass() {
    std::array<int,10> candidates{520,648,790,916,1050,1190,1320,1452,1586,1720};
    std::shuffle(candidates.begin(),candidates.end(),*QRandomGenerator::global());
    logs.assign(candidates.begin(),candidates.begin()+4);
}
int FrozenPass::nearbyLog(const Player &p) const {
    if(p.grounded) for(int i=0;i<int(logs.size());++i)
        if(std::abs(p.x-logs[i])<35) return i;
    return -1;
}
int FrozenPass::nearbyTree(const Player &p) const {
    if(p.grounded) for(int i=0;i<int(grove.size());++i)
        if(!grove[i].cut && std::abs(p.x-grove[i].x)<=38) return i;
    return -1;
}
void FrozenPass::burst(double x,double y,bool ember) {
    auto rng=QRandomGenerator::global();
    for (int i=0;i<10;++i) particles.push_back({x,y,double(rng->bounded(95)-47),
        -double(25+rng->bounded(85)),.3+.25*rng->generateDouble(),ember});
}
void FrozenPass::stoke(Player &p) {
    if (!atFire(p) || !p.carried || fuel>=100) return;
    int used=std::min(p.carried,int(std::ceil((100-fuel)/35)));
    fuel=std::min(100.,fuel+35*used); p.carried-=used; p.banked+=used;
    flare=.55; burst(Pass::fire,Pass::groundY(Pass::fire)-20,true);
}
void FrozenPass::tick(double dt,Player &p,bool use,double storm,int chill) {
    if (storm>0) fuel=std::max(0.,fuel-dt*100/30);
    else clearAge+=dt;
    warmth=std::max(0.,warmth-chill);
    warmth=std::clamp(warmth+dt*(inGlow(p)?22.:storm>0?-2.8*p.hazard:2.8),0.,100.);
    if (warmth==0) {
        coldDamage+=dt*6;
        int loss=int(coldDamage);p.hp=std::max(0,p.hp-loss);coldDamage-=loss;
    } else coldDamage=0;
    int log=nearbyLog(p), tree=nearbyTree(p);
    if (use && log>=0 && p.carried<3) {
        burst(logs[log],Pass::groundY(logs[log])-10,false);
        logs.erase(logs.begin()+log); ++p.carried;
    }
    if (!use || tree<0 || p.carried==3 || std::abs(p.velocity)>25) {
        chopping=-1; chop=0;
    } else {
        if (chopping!=tree) chop=0;
        chopping=tree;
        const int x=grove[tree].x;
        p.facing=p.x<=x?1:-1;
        double before=chop; chop+=dt;
        for(double strike:{.36,.87}) if(before<strike && chop>=strike)
            burst(x-5*p.facing,Pass::groundY(x)-41,false);
        if (chop+1e-9>=1.1) {
            grove[tree].cut=true;
            for(int i=0;i<p.carried;++i) logs.push_back(x+(i?20:-20));
            p.carried=3; chopping=-1; chop=0;
        }
    }
    flare=std::max(0.,flare-dt);
    for (auto &q:particles) {q.life-=dt;q.x+=q.vx*dt;q.y+=q.vy*dt;q.vy+=(q.ember?-20:260)*dt;}
    particles.erase(std::remove_if(particles.begin(),particles.end(),[](auto &q){return q.life<=0;}),particles.end());
}
void FrozenPass::drawWorld(QPainter &p,const Assets &a,const Player &player,double t) const {
    auto prop=[&](const QImage &im,int x,int w,int h,int lift=0){
        p.drawImage(QRect(x-w/2,qRound(Pass::groundY(x))-h-lift,w,h),im);
    };
    prop(a.largePine,1285,65,110);prop(a.snowRocks,1323,49,24);
    for (int x:{30,490,885,1380}) {
        int h=128+x%83;
        prop(x%3?a.pine:a.largePine,x,h*2/3,h);
    }
    for (int x:{395,1040,1620}) prop(a.largePine,x,104+x%28,148+x%62);
    for (int x:{180,846,1158,1470,1935,2220}) prop(a.snowRocks,x,55+x%56,27+x%23);

    p.drawImage(0,0,a.passGround);
    const int base=qRound(Pass::groundY(90));
    p.setPen(QPen(QColor("#584b48"),2));
    for(int side:{-1,1}) {
        int peg=90+side*51;
        p.drawLine(90+side*12,base-40,peg,base-6);
        p.fillRect(peg-2,base-12,5,12,QColor("#645348"));
    }
    prop(a.balloon,90,104,182);
    prop(a.winterTent,Pass::tentX,Pass::tentSize,Pass::tentSize);
    for(int x:logs) {
        prop(a.firewood,x,42,24);
        p.fillRect(x-10,qRound(Pass::groundY(x))-20,15,2,QColor("#dceaf1"));
    }
    for(int i=0;i<int(grove.size());++i) {
        const auto &tree=grove[i];
        if(tree.cut) {
            int y=qRound(Pass::groundY(tree.x));
            p.fillRect(tree.x-9,y-15,18,15,QColor("#695246"));
            p.fillRect(tree.x-11,y-16,22,4,QColor("#dcecf4"));
        } else {
            bool impact=chopping==i && ((chop>=.36 && chop<.45)||(chop>=.87 && chop<.96));
            int dx=impact?(int(chop*80)%2?2:-2):0;
            prop(i%2?a.pine:a.largePine,tree.x+dx,tree.height*2/3,tree.height);
        }
    }
    int y=qRound(Pass::groundY(Pass::fire));
    if (fuel>0) {
        double r=radius();QRadialGradient glow(Pass::fire,y-18,r);
        glow.setColorAt(0,QColor(255,155,54,155));glow.setColorAt(.68,QColor(242,124,35,63));glow.setColorAt(1,Qt::transparent);
        p.fillRect(QRectF(Pass::fire-r,y-18-r,2*r,2*r),glow);
        const auto &fire=a.sheets.constFind("campfire").value();
        int f=int(t*12)%(fire.size()*fire.front().size()),size=qRound(30+fuel*.54+flare*20);
        prop(fire[f/fire.front().size()][f%fire.front().size()],Pass::fire,size,size);
    } else {
        prop(a.fallenLog,Pass::fire,45,13);
        for(int i=0;i<4;++i) {
            double u=std::fmod(t*.62+i*.25,1.);
            p.fillRect(Pass::fire-6+i*3+int(u*9),y-9-int(32*u),4,3,QColor(127,136,143,int(110*(1-u))));
        }
        p.fillRect(Pass::fire-6,y-6,9,2,QColor("#a35437"));
    }
    prop(a.torch[int(t*9)%a.torch.size()],Pass::fire-52,55,55);
    p.setFont(QFont("Alegreya",9,QFont::Bold));p.setPen(QColor("#ffe2b5"));
    QRect fuelLabel(Pass::fire-43,y+7,86,20);
    p.fillRect(fuelLabel,QColor("#283039"));p.drawText(fuelLabel,Qt::AlignCenter,QString("Fuel %1%").arg(qRound(fuel)));
    p.fillRect(Pass::fire-36,y+27,72,8,QColor("#252e37"));
    p.fillRect(Pass::fire-34,y+29,qRound(.68*fuel),4,QColor("#efad64"));
    prop(a.snowRocks,Pass::exit,82,43);
    int signY=qRound(Pass::groundY(Pass::exit))-62;
    p.fillRect(Pass::exit-4,signY,8,53,QColor("#66554c"));
    p.fillRect(Pass::exit-55,signY-12,110,25,QColor("#433e3d"));
    p.setFont(QFont("Alegreya",10,QFont::Bold));p.setPen(QColor("#f6ebe0"));
    p.drawText(QRect(Pass::exit-55,signY-12,110,25),Qt::AlignCenter,"Fortress →");
    for (auto &q:particles) p.fillRect(qRound(q.x),qRound(q.y),3,2,q.ember?QColor("#ffb04f"):QColor("#be9670"));
    QString prompt;
    if (nearbyLog(player)>=0) prompt=player.carried==3?"Cargo full":"[E] Take Log";
    else if (nearbyTree(player)>=0) prompt=player.carried==3?"Cargo full":"[E] Chop Pine (+3 Logs)";
    if (atFire(player) && player.carried && fuel<100) prompt="[E] Stoke Bonfire";
    if (!prompt.isEmpty()) {
        QRect box(qRound(player.x)-114,qRound(player.feetY)-131,228,29);
        p.fillRect(box,QColor(25,36,46,225));p.drawText(box,Qt::AlignCenter,prompt);
        if(chop>0)p.fillRect(box.left(),box.bottom()-2,int(box.width()*chop/1.1),3,QColor("#f1bd7d"));
    }
}
void FrozenPass::drawAxe(QPainter &p,const Assets &a,const Player &player) const {
    if(chopping<0) return;
    double phase=std::fmod(chop+.15,.51)/.51;
    double angle=phase<.70?65-120*phase/.70:-55+120*(phase-.70)/.30;
    p.save();p.translate(qRound(player.x)+player.facing*13,qRound(player.feetY)-43);
    p.scale(player.facing,1);p.rotate(angle);
    p.drawImage(QRect(-10,-29,24,30),a.axe);p.restore();
}
void FrozenPass::drawHud(QPainter &p,double storm) const {
    if (warmth<=25) {
        p.save();p.translate(640,360);p.scale(640,360);QRadialGradient frost(0,0,1.4);
        frost.setColorAt(.54,Qt::transparent);frost.setColorAt(1,QColor(154,216,247,int(85+(25-warmth)*2)));
        p.fillRect(QRectF(-1,-1,2,2),frost);p.restore();
    }
    p.setPen(Qt::white);p.setFont(QFont("Alegreya",12,QFont::Bold));
    QRect title(storm>0?458:372,20,storm>0?364:536,48);
    p.fillRect(title,QColor(24,40,53,228));
    int sec=qCeil(storm);
    QString label=storm>0?QString("Blizzard Passing: %1:%2").arg(sec/60,2,10,QChar('0')).arg(sec%60,2,10,QChar('0')):
        "Blizzard Cleared — Walk East to the Fortress →";
    p.drawText(title,Qt::AlignCenter,label);
    if(storm<=0)p.drawText(QRect(1212,300,54,50),Qt::AlignCenter,"→");
    QRect box(20,152,225,39); p.fillRect(box,QColor(25,39,51,225));
    p.setFont(QFont("Alegreya",10));p.drawText(29,170,QString("Warmth  %1%").arg(qRound(warmth)));
    double w=warmth*.01;
    p.fillRect(29,176,206,6,QColor("#445460"));
    p.fillRect(29,176,qRound(206*w),6,QColor(118+int(125*w),209-int(38*w),235-int(130*w)));
}
