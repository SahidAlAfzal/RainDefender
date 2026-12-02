#include "GameWidget.h"
#include <QKeyEvent>
#include <QMouseEvent>
#include <QApplication>
#include <QSettings>
#include <limits>
#include "Harvest.h"
#include "ForgeTerrain.h"
#include <cmath>
#include <algorithm>

GameWidget::GameWidget() {
    setWindowTitle("Rain Defender: The Broken Seasons");
    setMinimumSize(640,360); resize(1280,720); setFocusPolicy(Qt::StrongFocus);
    setupMenu();
    timer.setTimerType(Qt::PreciseTimer);
    connect(&timer,&QTimer::timeout,this,&GameWidget::frame);
    timer.setSingleShot(true);
    clock.start(); timer.start(0);
}
int GameWidget::direction() const {
    return int(held.contains(Qt::Key_Right)||held.contains(Qt::Key_D))
         - int(held.contains(Qt::Key_Left)||held.contains(Qt::Key_A));
}
void GameWidget::resetStage() {
    dialogue=-1;travel=-1;effectStart=-10;player=Player{}; items=ItemSystem{}; rain=RainSystem{};
    player.hp=player.maxHp=profile.owned.contains("Traveler's Flask")?115:100;
    const double pressure[2][3]={{.60,.78,1.},{.70,1.,1.28}};
    player.hazard=campaign.endless?1.:pressure[campaign.chapter!=0][profile.difficulty];
    player.recharge=profile.owned.contains("Swift Boots Charm")?1.10:1.;
    stageStart=campaign.time;stageDodges=campaign.dodged;
    camera=loadTime=0; loading=false;
    pass=FrozenPass{}; passUse=false;player.passTerrain=passChapter();
    if(passChapter()){player.x=Pass::fire-30;player.feetY=Pass::groundY(player.x);}
    forge=ForgeStage{}; forgeUse=false; player.forgeTerrain=forgeChapter();
    if (hauling() || forgeChapter() || passChapter()) {player.worldWidth=hauling()?Harvest::width:passChapter()?Pass::width:Forge::width; items.items.clear(); items.supplyOnly=true;}
    siege=SiegeStage{};siegeUse=false;mouseShield=false;
    if(siegeChapter()){
        player.siegeTerrain=true;player.worldWidth=Siege::width;player.x=Siege::camp;
        player.feetY=Siege::groundY(player.x);items.items.clear();items.supplyOnly=true;
    }
    petX=player.x-45;flash=popupTime=warm=screenTime=0; held.clear();
}
void GameWidget::keyPressEvent(QKeyEvent *e) {
    if (e->isAutoRepeat()) return;
    const int key=e->key();
    if(dialogue>=0 || travel>=0){
        if(key==Qt::Key_Space || key==Qt::Key_E || key==Qt::Key_Escape)advanceIntro(key==Qt::Key_Escape);
        return;
    }
    if(!campaign.playing()){menuKey(key);return;}
    if(key==Qt::Key_Escape){home();return;}
    if (forge.flying) return;
    held.insert(key);
    if(key==Qt::Key_E && siegeChapter())siegeUse=true;
    if(key==Qt::Key_E && passChapter()) passUse=true;
    if (key==Qt::Key_E && forgeChapter()) forgeUse=true;
    if (key==Qt::Key_E && hauling()) {
        if (Harvest::atSupply(player.x) && player.carried<3) {++player.carried;audio.play("pickup");}
        if (Harvest::atBoat(player.x) && player.carried>0) loading=true;
    }
    if (key==Qt::Key_Shift){auto before=player.dashTime;player.dash(direction());if(player.dashTime>before){audio.play("dash");effect="lines";effectStart=elapsed;}}
    if (key==Qt::Key_W || key==Qt::Key_Up || key==Qt::Key_Space) {bool grounded=player.grounded;player.jump();if(grounded&&!player.grounded)audio.play("jump");}
}
namespace {
constexpr std::array<int,3> puddles={320,604,880};
constexpr int puddleWidth=120;
}
void GameWidget::simulate(double dt) {
    int season=campaign.chapter;
    rain.configure(season,campaign.intensity(player.banked),
                   campaign.endless?1+std::log1p(int(campaign.time/45))*.55:player.hazard,player.worldWidth);
    rain.speedScale=campaign.endless?1.+.07*std::log1p(campaign.time/45):hauling() && profile.difficulty==1?.90:player.hazard;
    rain.damageScale=player.hazard;
    warm=player.sheltered()?4:std::max(0.,warm-dt);
    player.terrainSpeed=1;
    if (forgeChapter() && Forge::flooded(player.x) && player.feetY>=Forge::waterY) player.terrainSpeed=.6;
    if (season==1 && campaign.endless) for (int left:puddles)
        if (player.x>=left && player.x<=left+puddleWidth) player.terrainSpeed=.6;
    if (rain.blizzard && warm==0 && !player.ward && player.canopy<=0) player.terrainSpeed=.65;
    const int cargo=player.carried,ward=player.ward;const bool flying=forge.flying;
    const int shield=player.durability;const double warmth=pass.warmth;
    const int hp=player.hp, dodged=rain.dodged, bank=player.banked;
    if (forgeUse) {forge.interact(player,campaign.stage().quota); forgeUse=false;}
    if(siegeChapter()){
        player.shieldUp=player.durability>0 && (mouseShield || held.contains(Qt::Key_F));
        if(player.shieldUp)player.dashTime=0;
    }
    if (!forge.flying) player.tick(dt,direction());
    if (forgeChapter()) forge.tick(dt,player,held.contains(Qt::Key_E),campaign.stage().quota,rain.wind);
    const double target=std::clamp(player.x-Arena::width*.5,0.,double(player.worldWidth-Arena::width));
    camera+=(target-camera)*(-std::expm1(-8*dt));
    if(siegeChapter()){
        const bool lowered=player.bridgeDown;
        const int oldBroken=siege.broken;
        siege.leafDrift+=dt*rain.windAt(rain.seasonTime)*85;
        siege.tick(dt,player,held.contains(Qt::Key_E),siegeUse);siegeUse=false;
        if(siege.broken!=oldBroken)audio.play("wrench-snap");
        if(!lowered && player.bridgeDown)audio.play("bridge-lock");
        player.banked=int(siege.progress);
        player.fireCover=Siege::tent(player.x) || player.x>=Siege::courtyard;
    }
    if(passChapter()) player.fireCover=pass.inGlow(player);
    rain.tick(dt,player,items,camera,forge.flying,!passChapter() || campaign.storm>dt);
    if(passChapter() && player.hp>0) {
        bool use=passUse || held.contains(Qt::Key_E); passUse=false;
        bool stoke=use && pass.atFire(player);
        if (stoke && !pass.stoking) pass.stoke(player);
        pass.stoking=stoke;
        pass.tick(dt,player,use,campaign.storm,rain.chillHit);
    }
    flash=std::max(0.,flash-dt); popupTime=std::max(0.,popupTime-dt);
    if (hp>player.hp) flash=.22;
    if (player.hp>0 && !forge.flying) {
        items.tick(dt,player,campaign.endless?std::numeric_limits<int>::max():campaign.stage().quota);
        if (!held.contains(Qt::Key_E) || !Harvest::atBoat(player.x) || !player.carried) loading=false;
        loadTime=loading?loadTime+dt:0;
        if (loading && loadTime+1e-9>=Harvest::loadSeconds) {
            player.banked=std::min(campaign.stage().quota,player.banked+player.carried);
            player.carried=0; loading=false; loadTime=0;
        }
        if (items.lastPickup!=-2) {
            const QStringList names={"Skyward Canopy","Aegis Ward","Crimson Elixir","Swiftwind Tonic"};
            popup=items.lastPickup<0?QString("+1 %1").arg(campaign.stage().item):names[items.lastPickup];
            popupX=player.x; popupTime=.9;
        }
    }
    QString burst;
    if(player.hp<hp)burst="blood";
    if(items.lastPickup>=0)burst=items.lastPickup==2?"hearts pink":"buff blue";
    if(player.hp>hp || (passChapter() && pass.warmth>warmth && elapsed-effectStart>1))burst="hearts";
    if(passChapter() && pass.warmth==0 && elapsed-effectStart>1)burst="debuff";
    if(player.durability>shield)burst="buff blue";
    if(shield && !player.durability)burst="debuff black";
    if(!burst.isEmpty()){effect=burst;effectStart=elapsed;}
    petX+=(player.x-player.facing*52-petX)*(-std::expm1(-6*dt));
    if(player.hp<hp)audio.play("hurt");
    if(player.carried>cargo)audio.play("pickup");
    if((!forge.flying && items.lastPickup>=0) || player.hp>hp)audio.play("heal");
    if(rain.shieldImpact || player.durability<shield || player.ward<ward)audio.play(shield>0 && !player.durability?"shield_break":"shield_block");
    if(player.durability>shield || (forgeChapter() && player.banked>bank))audio.play("work");
    if((forge.mining>0 || pass.chop>0 || siege.cranking) && elapsed>=workAt){audio.play("work");workAt=elapsed+.5;}
    if((!siegeChapter() && player.banked>bank) || (!flying && forge.flying))audio.play("deposit");
    int delivered=player.banked-bank;
    campaign.banked+=siegeChapter()?siege.delivered:delivered;
    siege.delivered=0;
    campaign.dodged+=rain.dodged-dodged;
    if (delivered && !siegeChapter()) {
        popup=QString("+%1 banked").arg(delivered); popupX=player.x; popupTime=.9;
    }
    campaign.tick(dt,player.hp,player.banked,player.x);
    if (forge.flying && forge.flight>=Forge::flightTime) campaign.finishFlight();
    if(campaign.screen==Screen::StageClear){
        audio.play("stage_clear");reward=profile.clear(season,campaign.time-stageStart,player.hp,player.maxHp,campaign.dodged-stageDodges);
        saveProfile();network.submitScore();
    }else if(campaign.endless && campaign.screen==Screen::GameOver){
        endlessScore=int(campaign.time)+campaign.banked*50+campaign.dodged;
        endlessCoins=endlessScore/10;profile.coins+=endlessCoins;
        profile.endlessBest=std::max(profile.endlessBest,endlessScore);saveProfile();network.submitScore();
    }
    if (campaign.chapter!=season) {
        if(campaign.endless){items=ItemSystem{}; player.carried=0;} else resetStage();
    }
    if (!campaign.playing()) {screenTime=0; held.clear(); rebuildMenu();}
}
void GameWidget::keyReleaseEvent(QKeyEvent *e) {if (!e->isAutoRepeat()) {held.remove(e->key()); if (e->key()==Qt::Key_E) {pass.stoking=false; pass.chop=0; pass.chopping=-1; forge.mining=0; loading=false; loadTime=0;}}}
void GameWidget::mousePressEvent(QMouseEvent *e) {
    if((dialogue>=0 || travel>=0) && e->button()==Qt::LeftButton){
        double z=std::min(width()/1280.,height()/720.);
        QPointF pt=(e->position()-QPointF((width()-1280*z)/2,(height()-720*z)/2))/z;
        advanceIntro(QRectF(995,615,155,65).contains(pt));return;
    }
    if(!campaign.playing() && e->button()==Qt::LeftButton){pressedButton=buttonAt(e->position());return;}
    if(e->button()==Qt::RightButton && siegeChapter() && campaign.playing()) mouseShield=true;
}
void GameWidget::mouseReleaseEvent(QMouseEvent *e) {
    if(!campaign.playing() && e->button()==Qt::LeftButton){
        int i=buttonAt(e->position());bool click=i>=0 && i==pressedButton;pressedButton=-1;
        if(click)activate(i);
    }
    if(e->button()==Qt::RightButton)mouseShield=false;
}
void GameWidget::focusOutEvent(QFocusEvent *e) {held.clear(); mouseShield=false;siegeUse=false; passUse=false; pass.stoking=false; pass.chop=0; pass.chopping=-1; forge.mining=0; forgeUse=false; loading=false; loadTime=0; QWidget::focusOutEvent(e);}
void GameWidget::frame() {
    const qint64 now=clock.nsecsElapsed();
    double dt=std::min(.08,(now-lastTick)*1e-9); lastTick=now;
    // Bound collision travel even after a delayed paint or timer callback.
    for(int i=0;i<buttons.size();++i)buttons[i].glow+=(double(i==focusButton)-buttons[i].glow)*(1-std::exp(-14*dt));
    elapsed+=dt; screenTime+=dt;
    if(travel>=0){travel+=dt;if(travel>=6)nextCard();}
    if(dialogue>=0)reveal+=dt;
    while (dialogue<0 && dt>0 && campaign.playing()) {
        double step=std::min(dt,1./120);
        simulate(step); dt-=step;
    }
    update();
    constexpr qint64 period=1000000000 / 60;
    nextFrame+=period;
    if (nextFrame<=now) nextFrame=now+period;
    timer.start(int(std::max<qint64>(0,(nextFrame-clock.nsecsElapsed()+999999)/1000000)));
}
void GameWidget::arena(QPainter &p) const {
    bool clear=campaign.screen==Screen::Victory;
    int season=clear?0:campaign.chapter;
    const auto &sky=assets.skies[season==3?0:season];
    for (int i=0;i<sky.size();++i) {
        int offset=qRound((hauling() || forgeChapter() || passChapter() || siegeChapter())?(camera*(.035+i*.105)+elapsed*.35*i):(player.x*.018+elapsed*1.3)*i)%2048;
        p.drawImage(QRect(-offset,-48,2048,692),sky[i]);
        if (2048-offset<1280) p.drawImage(QRect(2048-offset,-48,2048,692),sky[i]);
        if (i==0 && clear) {
            p.drawImage(QRect(952,60,80,80),assets.sun);
            for (int b=0;b<4;++b) {
                const auto &bird=assets.birds[b];
                int x=int(std::fmod(elapsed*(24+3*b)+300*b,1380.))-60;
                p.drawImage(QRect(QPoint(x,72+16*b+int(6*std::sin(elapsed*3+b))),bird.size()*3),bird);
            }
        }
        if (i==0 && !clear && season!=0 && season!=3) for (int j=0;j<assets.clouds.size();++j) {
            const auto &cloud=assets.clouds[j];
            int x=int(std::fmod(190+j*253+elapsed*(8+j),1580.))-200;
            p.drawImage(QRect(QPoint(x,65+(j%3)*52),cloud.size()*2),cloud);
        }
    }
    if(campaign.endless)p.fillRect(QRect(0,0,1280,640),QColor(20,29,48,std::min(70,int(campaign.time/4))));
    if (clear) {
        p.fillRect(QRect(0,644,1280,76),sky.back().pixelColor(0,sky.back().height()-1));
        return;
    }
    if(season==3){
        p.fillRect(QRect(0,0,1280,720),QColor(22,21,49,181));
        p.translate(-qRound(camera),0);siege.drawWorld(p,assets,camera);return;
    }
    if(passChapter()) {
        double fade=std::min(1.,pass.clearAge/3.);
        QLinearGradient dusk(0,0,0,650);dusk.setColorAt(0,QColor(14,31,58,qRound(206*(1-fade))));dusk.setColorAt(1,QColor(37,58,84,qRound(157*(1-fade))));p.fillRect(QRect(0,0,1280,720),dusk);
        p.fillRect(QRect(0,0,1280,720),QColor(255,245,209,qRound(28*fade)));
        p.translate(-qRound(camera),0);pass.drawWorld(p,assets,player,elapsed);return;
    }
    if (forgeChapter()) p.fillRect(QRect(0,0,1280,720),QColor(161,86,31,48));
    p.translate(-qRound(camera),0);
    if (forgeChapter()) {forge.drawWorld(p,assets,player,elapsed); return;}
    if (season==0 && campaign.playing()) {
        for (int k=0;k<rain.cloudCount();++k) {
            const auto &cloud=assets.stormClouds[k%assets.stormClouds.size()];
            const QPointF center=rain.cloudCenter(k);
            int w=rain.cloudWidth(k);
            p.drawImage(QRect(qRound(center.x())-w/2,qRound(center.y())-26,w,42),cloud);
        }
    }
    auto prop=[&](const QImage &img,int x,int w,int h,int lift=0) {
        p.drawImage(QRect(x,Arena::ground-h-lift,w,h),img);
    };
    const bool ready=!campaign.endless && player.banked>=campaign.stage().quota;
    if (season==0) {
        p.save();p.setOpacity(.55);
        prop(assets.cottage,245,105,100);
        static constexpr int grove[][3]={{337,0,112},{412,1,91},{453,3,86},{664,2,108},{733,1,96},{897,0,113},{1218,3,89},{1360,1,92},{1419,2,114},{1503,0,99},{1724,3,109},{1771,1,85},{1922,0,103}};
        for(const auto &tree:grove){
            const int x=tree[0],scale=tree[2];const auto &im=assets.riverTrees[tree[1]];
            int h=scale*3/2,w=h*im.width()/im.height();
            p.save();p.translate(x,Arena::ground);p.scale(x%2?-1:1,1);
            p.drawImage(QRect(-w/2,-h,w,h),im);p.restore();
            prop(assets.shrub,x+18,38,24);prop(assets.grass,x-36,31,19);
        }
        for(int x:{58,hauling()?Harvest::boat-45:Arena::dock-45})prop(assets.torch[int(elapsed*8)%6],x,40,52);
        if(rain.beatTime()<4.5)for(int i=0;i<4;++i)p.drawImage(QRect(int(camera)+int(std::fmod(elapsed*42+i*148,1450.))-70,105+14*i,40,26),assets.birds[i]);
        p.restore();
        int boatX=hauling()?Harvest::boat:Arena::dock;
        for (int x:{42,185,284,540,802,1250,1680,1990}) prop(assets.grass,x,45,32);
        prop(assets.tent,Arena::tentLeft,192,192);
        if (hauling()) for (int n=0;n<7;++n) prop(assets.bundle,Harvest::supply+(n%4)*10,20,25,(n/4)*10);
        if (ready) {
            QRadialGradient glow(boatX+80,590,102); glow.setColorAt(0,QColor(255,207,62,230));
            glow.setColorAt(1,Qt::transparent); p.fillRect(QRect(boatX-22,488,204,134),glow);
        }
        prop(assets.boat,boatX,160,64);
        for (int n=0;n<std::min(12,player.banked);++n)
            prop(assets.bundle,boatX+25+(n%6)*14,16,20,8+(n/6)*8);
    } else if (season==1) {
        for (int i=0;i<3;++i) prop(assets.willow,240+i*270,200,180);
        prop(assets.furnace[int(elapsed*8)%6],740,144,144);
        prop(assets.largeTent,Arena::tentLeft,192,224);
        prop(assets.bench,1010,112,112);
        int lift=campaign.screen==Screen::StageClear?int(std::min(520.,screenTime*85)):0;
        prop(assets.balloon,1160,76,133,lift);
    } else {
        for (int x:{255,510,820}) prop(assets.pine,x,120,240);
        prop(assets.torch[int(elapsed*9)%6],56,74,74);
        prop(assets.angel,990,126,126);

    }
    const auto &fire=assets.sheets.constFind(season==2?"campfire":"campfire_with_food").value();
    int f=int(elapsed*12)%(fire.size()*fire.front().size());
    prop(fire[f/fire.front().size()][f%fire.front().size()],season==2?122:208,64,64);
    p.fillRect(QRect(0,Arena::ground,player.worldWidth,98),QColor("#29251f"));
    const auto &ground=assets.sheets.constFind("floor").value()[season*6][1];
    for (int x=0;x<player.worldWidth;x+=64) p.drawImage(QRect(x,Arena::ground,64,64),ground);
    if (season==1) {
        const auto &water=assets.sheets.constFind("animated_water_tiles").value()[2];
        for (int left:puddles) for (int col=0;col<3;++col)
            p.drawImage(QRect(left+40*col,Arena::ground-3,40,14),water[(int(elapsed*9)+col)%water.size()]);
    }
    auto sign=[&](int center,QString label) {
        p.setFont(QFont("Alegreya",10,QFont::Bold));
        QRect rect(center-60,Arena::ground+14,120,26);
        p.fillRect(rect,QColor(30,27,27,220));p.setPen(QColor("#f2dfac"));p.drawText(rect,Qt::AlignCenter,label);
    };
    sign(121,season==2?"WARMTH":"SHELTER"); sign(hauling()?Harvest::boat+80:season==0?1130:1055,campaign.stage().destination);
}
void GameWidget::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::SmoothPixmapTransform,false);
    p.fillRect(rect(),Qt::black);
    double scale=std::min(width()/1280.,height()/720.);
    p.translate(qRound((width()-1280*scale)/2),qRound((height()-720*scale)/2));
    p.scale(scale,scale); p.setClipRect(QRect(0,0,1280,720));
    if(travel>=0){drawTravel(p);return;}
    p.save();
    if (flash>0 && campaign.playing()) p.translate(qRound(5*flash/.22*std::sin(elapsed*94)),qRound(3*std::cos(elapsed*100)));
    if(siegeChapter() && siege.shake>0)p.translate(qRound(5*std::sin(elapsed*90)),qRound(3*std::cos(elapsed*82)));
    p.save(); arena(p); p.restore();
    p.translate(-qRound(camera),0);
    if (campaign.playing()) {
        auto floor=[&](double x){return forgeChapter()?Forge::groundY(x):passChapter()?Pass::groundY(x):siegeChapter()?Siege::groundY(x):double(Arena::ground);};
        paintPet(p,profile.equippedCompanion,petX,profile.equippedCompanion=="Wisp with outline"?player.feetY:floor(petX),std::abs(player.velocity)>5,player.facing);
        if(!campaign.endless){
            int x=Harvest::supply;
            if(hauling())x=player.banked>=12?Harvest::boarding:player.carried?Harvest::boat:Harvest::supply;
            if(forgeChapter())x=player.banked>=12?Forge::balloon:player.carried?Forge::bench:2208;
            if(passChapter()){
                x=Pass::exit;
                if(campaign.storm>0){x=Pass::fire;if(!player.carried){if(!pass.logs.empty())x=pass.logs.front();else for(auto tree:pass.grove)if(!tree.cut){x=tree.x;break;}}}
            }
            if(siegeChapter()){x=player.bridgeDown?Siege::exit:Siege::crank;if(!player.bridgeDown && !player.carried)for(int i=0;i<3;++i)if(siege.available[i]){x=Siege::toolSpots[i];break;}}
            p.drawImage(QRect(x-24,int(floor(x)-146+4*std::sin(elapsed*3)),48,48),assets.sheets["Quest marker"][0][int(elapsed*9)%16]);
        }
        items.draw(p,assets,campaign.chapter); player.draw(p,assets,campaign.chapter);
        if(elapsed-effectStart<.5)p.drawImage(QRect(player.x-80,player.feetY-128,160,128),assets.sheets["Character effects "+effect][0][int((elapsed-effectStart)*10)%5]);
        if(passChapter()) pass.drawAxe(p,assets,player);
        rain.draw(p);
        if(siegeChapter())siege.drawAction(p,player,assets);
        if (forgeChapter()) forge.drawAction(p,assets,player,campaign.stage().quota);
        if (rain.blizzard) p.fillRect(QRect(qRound(camera),0,1280,720),QColor(157,186,213,40));
        if (hauling() && (Harvest::atSupply(player.x) || (Harvest::atBoat(player.x) && player.carried))) {
            bool tent=Harvest::atSupply(player.x);
            QRect prompt(qRound(player.x)-80,487,160,32);
            p.setFont(QFont("Alegreya",11,QFont::Bold));
            p.fillRect(prompt,QColor(22,30,33,235)); p.setPen(QColor("#ffe6a5"));
            p.drawText(prompt,Qt::AlignCenter,tent?(player.carried==3?"Cargo full":"[E] Take Wheat"):"[E] Load Boat");
            if (!tent) {
                p.fillRect(prompt.left(),prompt.bottom()-2,prompt.width(),3,QColor("#6e634c"));
                p.fillRect(prompt.left(),prompt.bottom()-2,qRound(prompt.width()*loadTime/Harvest::loadSeconds),3,QColor("#efc671"));
            }
        }
        if (popupTime>0) {
            QRect box(qRound(popupX)-90,(forgeChapter()?Forge::floorY(popupX)-192:430)+int(popupTime*30),180,28);
            p.setFont(QFont("Alegreya",11,QFont::Bold)); p.fillRect(box,QColor(25,27,32,185));
            p.setPen(QColor("#ffe5a1")); p.drawText(box,Qt::AlignCenter,popup);
        }
    }
    p.restore();
    if (campaign.playing()) {
        if(siegeChapter() && siege.bolt>.13)p.fillRect(QRect(0,0,1280,720),QColor(231,226,255,98));
        if (flash>0) p.fillRect(QRect(0,0,1280,720),QColor(210,38,42,int(95*flash/.22)));
        if (!forge.flying || player.hp<=20) hud.draw(p,assets,player,rain,campaign);
        if(passChapter()) pass.drawHud(p,campaign.storm);
        if (player.hp<=20) hud.drawLowHealth(p,elapsed);
        if(!campaign.endless){p.fillRect(812,92,105,29,QColor("#203239"));p.setPen(Qt::white);p.drawText(QRect(812,92,105,29),Qt::AlignCenter,profile.difficultyName());}
        if(dialogue>=0)paintIntro(p);
    } else drawScreen(p);
}
