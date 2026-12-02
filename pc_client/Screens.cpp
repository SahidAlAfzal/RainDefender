#include "GameWidget.h"
#include <cmath>

void GameWidget::drawScreen(QPainter &p) const {
    const QColor gold("#edc883"),paper("#f4ead5"),muted("#c0cdca");
    auto text=[&](QRect r,const QString &s,int px,QColor ink,int align=Qt::AlignLeft|Qt::AlignVCenter,bool title=false){
        QFont f(title?"Almendra":"Alegreya");f.setPixelSize(px);f.setBold(title);p.setFont(f);p.setPen(ink);
        p.drawText(r,align|Qt::TextWordWrap,s);
    };
    auto panel=[&](QRect r){
        p.fillRect(r.translated(5,6),QColor(8,15,22,120));p.fillRect(r,QColor(18,33,42,235));
        p.setPen(QColor("#697369"));p.setBrush(Qt::NoBrush);p.drawRect(r.adjusted(1,1,-2,-2));
        for(int x:{r.left()+1,r.right()-8})for(int y:{r.top()+1,r.bottom()-4})p.fillRect(x,y,8,4,gold);
    };
    auto time=[](double t){return QString("%1:%2").arg(int(t)/60).arg(int(t)%60,2,10,QChar('0'));};
    Screen s=campaign.screen;
    p.fillRect(QRect(0,0,1280,720),QColor(10,21,35,s==Screen::Menu?107:84));
    if(s==Screen::Menu){
        p.setPen(QPen(QColor(191,216,232,86),2));
        for(int i=0;i<77;++i){
            int x=int(std::fmod(i*211+elapsed*80,1320.))-20,y=int(std::fmod(i*83+elapsed*(290+i%17),750.))-15;
            p.drawLine(x,y,x+3,y+12);
        }
    }
    panel({70,30,1140,73});
    const auto &sprite=assets.sheets.constFind("p1").value()[assets.idle][0];

    // The character head occupies the central portion of the padded 80 px cell.
    p.drawImage(QRect(91,36,58,58),sprite,QRect(28,17,25,25));
    text({161,40,475,50},profile.name,23,paper);
    text({655,40,520,50},QString("%1 coins     %2 / 12 ★").arg(profile.coins).arg(profile.stars()),21,gold,Qt::AlignRight|Qt::AlignVCenter);
    p.drawImage(QRect(930,53,25,25),assets.sheets["Coin"][0][int(elapsed*8)%12]);
    if(s==Screen::Menu){
        panel({696,135,481,505});panel({70,280,588,203});
        text({107,296,508,43},"THE BROKEN SEASONS",18,gold);
        text({103,332,540,75},"Rain Defender",59,paper,Qt::AlignLeft|Qt::AlignVCenter,true);
        text({108,409,500,40},QString("Endless best    %1 pts").arg(profile.endlessBest),18,muted);
    }else{
        panel({70,126,1140,551});
        QString title;
        switch(s){
        case Screen::ChapterSelect:title="Chapter Select";break;
        case Screen::Wardrobe:title="Wardrobe & Shop";break;
        case Screen::Settings:title="Settings";break;
        case Screen::Community:title="Community";break;
        case Screen::StoryCard:title=QString("Chapter %1   ·   %2").arg(campaign.chapter+1).arg(campaign.stage().title);break;
        case Screen::StageClear:title=QString("%1   ·   Chapter clear").arg(campaign.stage().title);break;
        case Screen::Victory:title="Victory   ·   The seasons return";break;
        default:title="Lost to the storm";break;
        }
        if(s==Screen::StoryCard || s==Screen::StageClear)title+="   ·   "+profile.difficultyName();
        text({119,137,1050,52},title,34,paper,Qt::AlignLeft|Qt::AlignVCenter,true);
        if(s==Screen::Wardrobe){
            QRect stage(122,245,225,226);p.fillRect(stage,QColor("#263b46"));
            p.fillRect(138,439,195,17,QColor("#69736c"));p.fillRect(145,456,181,9,QColor("#424d50"));
            const auto &row=previewGrid[runningPreview?assets.run:assets.idle];
            p.drawImage(QRect(73,439-4*assets.feet[runningPreview?assets.run:assets.idle][int(elapsed*(runningPreview?11:6))%row.size()],320,256),row[int(elapsed*(runningPreview?11:6))%row.size()]);
            paintPet(p,category==7?Profile::catalog()[7][choice]:profile.equippedCompanion,165,439,runningPreview,1);
            if(effect=="stars white" && elapsed-effectStart<.5)p.drawImage(stage,assets.sheets["Character effects stars white"][0][int((elapsed-effectStart)*10)%5]);
            QString label=Profile::catalog()[category][choice];
            if(category==5)label+=choice?"   ·   Dash recharge +10%":"   ·   Starting max HP +15";
            text({420,444,760,48},label,20,gold);
        }else if(s==Screen::Settings){
            text({120,192,460,32},"Player name",18,gold);text({120,285,460,32},"Server URL",18,gold);
            text({650,416,510,120},"Controls\nA/D or ← →   Move     W/↑/Space   Jump\nShift   Dash     E   Interact\nF / Right mouse   Battle Shield",17,muted);
        }else if(s==Screen::Community){
            QRect pill(906,142,254,38);p.fillRect(pill,network.online()?QColor("#245349"):QColor("#57452c"));
            text(pill,network.online()?QString("Online • %1 active").arg(network.active):"Offline Mode",17,paper,Qt::AlignCenter);
            if(!chatTab){
                const int x[]={143,247,670,842,968};const int w[]={85,400,150,110,180};
                auto row=[&](int y,const QStringList &cells,QColor ink){
                    for(int i=0;i<5;++i)text({x[i],y,w[i],44},cells[i],17,ink);};
                row(267,{"Rank","Player","Platform","Stars","Total Points"},gold);
                for(int i=rankPage*5;i<std::min(int(ranks.size()),(rankPage+1)*5);++i){const auto &r=ranks[i];int y=313+(i%5)*48;
                    p.fillRect(120,y,1040,44,r.name==profile.name && r.platform=="PC"?QColor("#635535"):i%2?QColor("#263740"):QColor("#30424a"));
                    row(y,{QString::number(i+1),r.name,"["+r.platform+"]",QString("%1/12").arg(r.stars),QString::number(r.points)},paper);}
            }
        }else if(s==Screen::StoryCard){
            for(int i=0;i<3;++i)text({165,215+i*86,950,76},campaign.stage().story[i],22,muted,Qt::AlignCenter);
        }else if(s==Screen::StageClear){
            p.drawImage(QRect(857,402,30,30),assets.sheets["Coin"][0][int(elapsed*8)%12]);
            p.drawImage(QRect(515,170,250,135),assets.sheets["Character effects stars white"][0][int(elapsed*10)%5]);
            int lit=std::min(reward.stars,1+int(screenTime*3));
            text({320,215,640,90},QString(lit,QChar(0x2605))+QString(3-lit,QChar(0x2606)),59,gold,Qt::AlignCenter);
            text({150,315,980,65},QString("Time bonus  %1     HP bonus  %2     Drops dodged  %3").arg(reward.timeBonus).arg(reward.hpBonus).arg(reward.dodges),22,muted,Qt::AlignCenter);
            text({150,390,980,55},QString("%1 points     +%2 coins").arg(reward.score()).arg(reward.coins),28,paper,Qt::AlignCenter);
        }else if(s==Screen::GameOver || s==Screen::Victory){
            text({180,240,920,120},QString("Time   %1      Drops dodged   %2      Items banked   %3").arg(time(campaign.time)).arg(campaign.dodged).arg(campaign.banked),23,paper,Qt::AlignCenter);
            if(campaign.endless)text({180,375,920,65},QString("Score %1     Best %2     +%3 coins").arg(endlessScore).arg(profile.endlessBest).arg(endlessCoins),24,gold,Qt::AlignCenter);
        }
    }
    for(int i=0;i<buttons.size();++i){
        const auto &b=buttons[i];bool chosen=(s==Screen::Wardrobe && (i==category || i==6+choice))||(s==Screen::Community && i==int(chatTab));
        QRect r=b.rect.translated(0,i==pressedButton?2:0);
        int v=int(b.glow*32);p.fillRect(r,b.enabled?QColor(42+v,59+v,65+v):QColor("#2b3439"));
        p.setBrush(Qt::NoBrush);p.setPen(QPen(chosen || i==focusButton?gold:QColor("#718082"),chosen?3:1));p.drawRect(r.adjusted(1,1,-2,-2));
        p.fillRect(r.left(),r.top()+5,4,r.height()-10,s==Screen::ChapterSelect && i<4?
            QColor(QStringList{"#bc9f58","#b5744c","#8ebcc7","#9589a7"}[i]):chosen?gold:QColor("#8e8064"));
        if(s==Screen::ChapterSelect && i<4){
            // A cropped landscape and stage prop distinguish each destination at a glance.
            QRect thumb(r.left()+8,r.top()+6,120,r.height()-12);
            p.save();p.setClipRect(thumb,Qt::IntersectClip);
            auto &sky=assets.skies[i==3?0:i];
            for(const auto &layer:sky)p.drawImage(QRect(thumb.left()-96,thumb.top(),326,thumb.height()),layer);
            if(i==3)p.fillRect(thumb,QColor(26,23,51,120));
            const auto &prop=i==0?assets.boat:i==1?assets.balloon:i==2?assets.winterTent:assets.angel;
            QSize size=prop.size().scaled(97,89,Qt::KeepAspectRatio);
            p.drawImage(QRect(QPoint(thumb.center().x()-size.width()/2,thumb.bottom()-size.height()),size),prop);p.restore();
            QRect info=r.adjusted(145,8,-10,-8);
            text({info.x(),info.y(),info.width(),40},QString("%1. %2").arg(i+1).arg(chapters[i].title),22,paper,Qt::AlignLeft|Qt::AlignVCenter,true);
            const auto &record=profile.records[i];
            text({info.x(),info.y()+41,info.width(),30},QString(record.stars,QChar(0x2605))+QString(3-record.stars,QChar(0x2606))+
                (b.enabled?"":"     Locked"),20,gold);
            text({info.x(),info.y()+77,info.width(),32},QString("Best %1    Time %2").arg(record.score).arg(record.seconds?time(record.seconds):"—"),16,muted);
        }else {if(s==Screen::Wardrobe && b.label.contains("coins"))p.drawImage(QRect(r.left()+8,r.center().y()-8,16,16),assets.sheets["Coin"][0][0]);
        text(r.adjusted(8,3,-8,-3),b.label,18,b.enabled?paper:muted,Qt::AlignCenter,true);}
    }
    if(!notice.isEmpty())text({320,604,845,60},notice,17,gold,Qt::AlignRight|Qt::AlignVCenter);
}
