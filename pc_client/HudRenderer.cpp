#include "HudRenderer.h"
#include <algorithm>
#include <cmath>
#include <QRadialGradient>

void HudRenderer::draw(QPainter &p,const Assets &a,const Player &s,const RainSystem &rain,const Campaign &run) const {
    p.save(); p.translate(20,18); p.scale(2,2);
    auto fill=[&](QPoint origin,const QImage &im,double fraction,bool vertical) {
        QRect clip(origin,im.size());
        if (vertical) clip.setTop(clip.bottom()+1-qRound(im.height()*fraction));
        else clip.setWidth(qRound(im.width()*fraction));
        p.save(); p.setClipRect(clip); p.drawImage(origin,im); p.restore();
    };
    fill({3,5},a.red,double(s.hp)/s.maxHp,true);
    fill({63,54},a.blue,s.canopy>0?s.canopy/8:1-s.cooldown/1.65,false);
    fill({65,46},a.yellow,std::min(1.,s.passTerrain?1.-run.storm/Pass::duration:run.endless?std::fmod(run.time,45.)/45.:double(s.banked)/run.stage().quota),false);
    p.drawImage(0,0,a.hud); p.restore();

    p.setPen(QColor("#fff0ce")); p.setFont(QFont("Alegreya",12,QFont::Bold));
    p.setBrush(QColor(20,28,34,190)); p.setPen(Qt::NoPen);
    p.drawRoundedRect(QRect(47,85,50,24),6,6);
    p.drawRoundedRect(QRect(140,78,109,26),6,6);
    p.setPen(QColor("#fff0ce"));
    p.drawText(QRect(24,80,97,36),Qt::AlignCenter,QString::number(s.hp));
    p.drawText(148,98,s.siegeTerrain?QString("%1%").arg(s.banked):s.passTerrain?QString("%1 logs").arg(s.banked):run.endless?QString("%1 banked").arg(run.banked):QString("%1 / %2").arg(s.banked).arg(run.stage().quota));
    const char *names[]={"Cursed Drizzle","Gale Needles","Heavy Deluge","Rolling Squall"};
    p.fillRect(QRect(990,20,265,66),QColor(23,32,43,211));
    p.drawText(1010,47,s.siegeTerrain?"Black cyclone":s.passTerrain?(run.storm>0?"Snow & sleet":"Clear skies"):rain.blizzard?"Blizzard surge":run.chapter==2?(rain.phase==2?"Heavy hail":"Fast sleet"):names[rain.phase]);
    double heading=rain.windAt(rain.seasonTime+1.5);
    p.save();p.translate(1220,40);p.rotate(90*(1-heading));
    p.setPen(QPen(QColor("#bed6d8"),2));p.drawLine(-13,0,13,0);p.drawLine(13,0,7,-5);p.drawLine(13,0,7,5);p.restore();
    p.setFont(QFont("Alegreya",10));
    p.drawText(1010,71,s.passTerrain && run.storm==0?"Storm passed":rain.beatName());
    const QStringList phases={"Gathering storm","Rising storm","Final Surge"};
    QString objective=run.endless?QString("Endless  ·  Season %1").arg(1+int(run.time/45)):QString::fromUtf8(run.stage().title);
    QString action=phases[run.intensity(s.banked)];
    if (!s.passTerrain) {
        if (s.siegeTerrain) action=s.bridgeDown?"Enter the courtyard →":QString("Bridge %1%").arg(s.banked);
        else if (!run.endless && s.banked>=run.stage().quota) action=run.chapter==1?"Board the balloon at camp":"Board the boat →";
        p.fillRect(QRect(388,20,504,56),QColor(23,32,43,211));
        p.drawText(QRect(388,20,504,56),Qt::AlignCenter,objective+"  /  "+action);
    }
    QStringList status;
    if(s.siegeTerrain)status<<QString("Battle Shield  %1/5").arg(s.durability);
    if (s.sheltered()) status<<(s.passTerrain?"In firelight":"Under cover");
    if (s.canopy>0) status<<QString("Canopy %1s").arg(qCeil(s.canopy));
    if (s.ward) status<<QString("Ward ×%1").arg(s.ward);
    if (s.swift>0) status<<QString("Swiftwind %1s").arg(qCeil(s.swift));
    if (!status.isEmpty()) {
        p.setPen(Qt::white);
        QString label=status.join("  ·  ");
        QRect box(22,s.passTerrain?197:157,p.fontMetrics().horizontalAdvance(label)+20,28);
        p.fillRect(box,QColor(24,39,43,210)); p.drawText(box,Qt::AlignCenter,label);
    }
    p.fillRect(QRect(0,675,1280,45),QColor("#182128"));
    p.setPen(QColor("#e5dbbc")); p.drawText(28,703,"A/D or ← → Move   W/↑/Space Jump   Shift Dash");
    p.drawText(550,703,"Cargo");
    for (int i=0;i<(s.siegeTerrain?1:3);++i) {
        QRect slot(606+i*34,682,29,29);
        p.setPen(QColor("#85775e")); p.setBrush(QColor("#282e30")); p.drawRect(slot);
        if (i<s.carried) p.drawImage(slot.adjusted(1,1,-1,-1),s.siegeTerrain?a.wrench:s.passTerrain?a.firewood:run.chapter==0?a.bundle:a.cargo[run.chapter]);
    }
    QString hint=!run.endless && run.chapter==0 ?
        (s.carried?"Hold E at boat   →":"E at tent   ·   Take wheat") : QString("%1 →").arg(run.stage().destination);
    if(s.siegeTerrain)hint="F / RMB  Shield   ·   E  Interact";
    if(s.passTerrain) hint=run.storm<=0?"Eastern pass →":s.carried?"← Bonfire   ·   E to stoke":"E: Take log / chop pine →";
    if (!run.endless && run.chapter==1) {
        if (s.banked>=run.stage().quota) hint="← Camp   ·   E to launch";
        else hint=s.carried?"← Workbench   ·   E to forge":"Hold E at the quarry   →";
    }
    p.setPen(QColor("#e5dbbc")); p.drawText(QRect(740,675,510,45),Qt::AlignRight|Qt::AlignVCenter,hint);
}

void HudRenderer::drawLowHealth(QPainter &p,double time) const {
    // Two soft beats per cycle, with a longer rest after the second.
    double phase=std::fmod(time,1.32);
    auto beat=[&](double center,double width) {
        double distance=(phase-center)/width;
        return std::exp(-distance*distance);
    };
    double pulse=beat(.23,.10)+.68*beat(.49,.12);
    p.save();
    p.translate(640,360); p.scale(640,360);
    QRadialGradient edge(0,0,1.42);
    edge.setColorAt(.51,Qt::transparent);
    edge.setColorAt(.74,QColor(88,5,22,qRound(19+41*pulse)));
    edge.setColorAt(1,QColor(77,2,18,qRound(38+65*pulse)));
    p.fillRect(QRectF(-1,-1,2,2),edge);
    p.restore();

    p.save();
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(255,52,68,qRound(80+145*pulse)),3));
    p.drawEllipse(QRect(23,22,114,116));
    QRect tag(151,42,78,24);
    p.fillRect(tag,pulse>.4?QColor("#aa2339"):QColor("#4a1720"));
    p.setPen(pulse>.4?Qt::white:QColor("#ffabb2"));
    p.setFont(QFont("Alegreya",10,QFont::Bold));
    p.drawText(tag,Qt::AlignCenter,"LOW HP");
    p.restore();
}
