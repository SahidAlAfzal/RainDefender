#include "GameWidget.h"
#include <QApplication>
#include <QMouseEvent>
#include <QUrl>
#include <QFileInfo>
#include <cmath>
#include <QDateTime>

void GameWidget::setupMenu(){
    audio.load(assets.rootDir,assets.audio);profile.load();assets.equip(profile.outfit+QStringList{profile.equippedHat});setMouseTracking(true);
    QPixmap tip(24,24);tip.fill(Qt::transparent);QPainter pen(&tip);
    pen.setPen(QPen(QColor("#211c23"),2));pen.setBrush(QColor("#f4c979"));
    pen.drawPolygon(QPolygon{{1,1},{2,20},{7,15},{12,22},{16,19},{11,13},{20,12}});
    pen.fillRect(4,6,2,7,QColor("#fff5c6"));pen.end();setCursor(QCursor(tip,1,1));
    auto line=[this](int limit){auto *w=new QLineEdit(this);w->setMaxLength(limit);return w;};
    nameField=line(24);urlField=line(256);chatField=line(200);feed=new QPlainTextEdit(this);feed->setReadOnly(true);
    setStyleSheet("QLineEdit,QPlainTextEdit{background:#152831;color:#f4e6c8;border:2px solid #857650;padding:5px;selection-background-color:#586d72}QLineEdit:focus{border-color:#ecc180}");
    connect(&network,&NetworkService::leaderboardReady,this,[this](auto rows){ranks=rows;rankPage=std::min(rankPage,std::max(0,(int(rows.size())-1)/5));update();});
    connect(&network,&NetworkService::chatReset,this,[this]{feed->clear();});
    feed->setMaximumBlockCount(400);
    connect(&network,&NetworkService::messageReceived,this,[this](ChatLine m){
        QString stamp=QDateTime::fromString(m.timestamp,Qt::ISODateWithMs).toLocalTime().toString("HH:mm");
        feed->appendPlainText(QString("%1   [%2] %3   %4").arg(stamp,m.platform,m.sender,m.text));
    });
    connect(chatField,&QLineEdit::returnPressed,this,[this]{activate(2);});
    connect(nameField,&QLineEdit::returnPressed,this,[this]{activate(0);});
    connect(urlField,&QLineEdit::returnPressed,this,[this]{activate(0);});
    configureNetwork();
    if(!QFileInfo::exists(Profile::path()))saveProfile();
    rebuildMenu();
}
void GameWidget::configureNetwork(){
    network.configure(profile.url,profile.name,profile.stars(),profile.points()-profile.endlessBest,profile.endlessBest);
}
void GameWidget::saveProfile(){
    if(!profile.save())notice="Could not write save_data.json";
    configureNetwork();
    bool mission=campaign.playing() || campaign.screen==Screen::StoryCard || campaign.screen==Screen::StageClear;
    audio.select(!mission?"menu":campaign.endless || campaign.chapter==0?"survival":campaign.chapter==3?"siege":"frontier",profile.audio);
}
void GameWidget::launch(int chapter){
    campaign.start(chapter<0);if(chapter>=0)campaign.chapter=chapter;
    resetStage();rebuildMenu();
}
void GameWidget::home(){
    campaign=Campaign{};resetStage();confirmReset=false;notice.clear();rebuildMenu();
}
void GameWidget::activate(int index){
    if(index<0 || index>=buttons.size() || !buttons[index].enabled)return;
    audio.play("ui_click");auto fn=buttons[index].action;fn();
}
int GameWidget::buttonAt(QPointF pos) const{
    double z=std::min(width()/1280.,height()/720.);
    QPoint pt(qFloor((pos.x()-(width()-1280*z)/2)/z),qFloor((pos.y()-(height()-720*z)/2)/z));
    for(int i=0;i<buttons.size();++i)if(buttons[i].rect.contains(pt))return i;
    return -1;
}
void GameWidget::mouseMoveEvent(QMouseEvent *event){if(!campaign.playing())focusButton=buttonAt(event->position());}
void GameWidget::resizeEvent(QResizeEvent *){if(nameField)layoutFields();}
void GameWidget::layoutFields(){
    double z=std::min(width()/1280.,height()/720.);
    auto place=[&](QWidget *w,int x,int y,int width,int height){
        w->setGeometry(qRound((this->width()-1280*z)/2+x*z),qRound((this->height()-720*z)/2+y*z),qRound(width*z),qRound(height*z));
        QFont f("Alegreya");f.setPixelSize(std::max(9,qRound(17*z)));w->setFont(f);
    };
    place(nameField,120,229,450,44);place(urlField,120,322,450,44);
    place(feed,120,270,1040,235);place(chatField,120,518,799,48);
}
bool GameWidget::menuKey(int k){
    if(k==Qt::Key_Escape){home();return true;}
    if(k>=Qt::Key_1 && k<=Qt::Key_6 && (campaign.screen==Screen::Menu || campaign.screen==Screen::ChapterSelect)){
        int i=k-Qt::Key_1;if(campaign.screen==Screen::Menu || i<4)activate(i);return true;
    }
    if(buttons.empty())return false;
    if(k==Qt::Key_Up || k==Qt::Key_Left || k==Qt::Key_Down || k==Qt::Key_Right || k==Qt::Key_Tab){
        int step=(k==Qt::Key_Up || k==Qt::Key_Left)?-1:1;
        do{focusButton=(focusButton+step+buttons.size())%buttons.size();}while(!buttons[focusButton].enabled);
    }else if(k==Qt::Key_Space || k==Qt::Key_Return || k==Qt::Key_Enter)activate(std::max(0,focusButton));
    return true;
}
void GameWidget::rebuildMenu(){
    buttons.clear();pressedButton=-1;focusButton=0;
    Screen screen=campaign.screen;
    nameField->setVisible(screen==Screen::Settings);urlField->setVisible(screen==Screen::Settings);
    chatField->setVisible(screen==Screen::Community && chatTab);feed->setVisible(chatField->isVisibleTo(this));
    layoutFields();setFocus();
    bool mission=campaign.playing() || campaign.screen==Screen::StoryCard || campaign.screen==Screen::StageClear;
    audio.select(!mission?"menu":campaign.endless || campaign.chapter==0?"survival":campaign.chapter==3?"siege":"frontier",profile.audio);
    auto button=[&](int x,int y,int w,int h,QString label,std::function<void()> action,bool enabled=true){
        buttons.push_back({{x,y,w,h},label,action,enabled});
    };
    auto page=[this](Screen dest){notice.clear();confirmReset=false;campaign.screen=dest;rebuildMenu();};
    if(campaign.playing())return;
    if(screen==Screen::Menu){
        QStringList names={"Story Mode","Endless Mode","Wardrobe & Shop","Community","Settings","Quit"};
        for(int i=0;i<6;++i)button(744,182+70*i,389,54,names[i],[=]{
            switch(i){case 0:page(Screen::ChapterSelect);break;case 1:launch(-1);break;
            case 2:page(Screen::Wardrobe);break;case 3:rankPage=0;page(Screen::Community);network.connectChat();break;
            case 4:nameField->setText(profile.name);urlField->setText(profile.url);page(Screen::Settings);break;default:close();}
        });
        return;
    }
    if(screen==Screen::ChapterSelect){
        for(int i=0;i<4;++i)
            button(120+(i%2)*532,211+(i/2)*161,507,136,chapters[i].title,[=]{launch(i);},profile.unlocked(i));
        for(int d=0;d<3;++d)button(132+175*d,529,160,44,(profile.difficulty==d?"✓ ":"")+QStringList{"Easy","Medium","Hard"}[d],[this,d]{profile.difficulty=d;saveProfile();rebuildMenu();});
    }else if(screen==Screen::Wardrobe){
        QStringList tabs={"Skin","Hair","Shirt","Pants","Footwear","Gear","Hat","Companion"};
        for(int c=0;c<8;++c)button(410+c*98,198,95,45,tabs[c],[=]{
            category=c;choice=c<5?Profile::catalog()[c].indexOf(profile.outfit[c]):0;notice.clear();rebuildMenu();});
        const auto &items=Profile::catalog()[category];
        auto preview=profile.outfit+QStringList{category==6?items[choice]:profile.equippedHat};if(category<5)preview[category]=items[choice];
        previewGrid=assets.composite(preview);
        int first=choice/6*6;
        if(items.size()>6){
            button(800,501,125,48,"Previous",[this,first]{choice=first-6;rebuildMenu();},first>0);
            button(940,501,125,48,"Next",[this,first]{choice=first+6;rebuildMenu();},first+6<items.size());
        }
        auto wearing=[&](int i){return category==6?items[i]==profile.equippedHat:category==7?items[i]==profile.equippedCompanion:category<5 && profile.outfit[category]==items[i];};
        for(int i=first;i<std::min(first+6,int(items.size()));++i){
            bool equipped=wearing(i);
            QString status=equipped?"Equipped":profile.owns(category,i)?"Owned":QString("%1 coins").arg(Profile::price(category,i));
            button(420+(i%3)*260,281+((i-first)/3)*78,245,70,items[i]+"\n"+status,[=]{choice=i;notice.clear();rebuildMenu();});
        }
        bool owned=profile.owns(category,choice),equipped=wearing(choice);
        button(420,500,345,52,owned?(equipped?"Equipped":category==5?"Owned":"Equip"):
            QString("Buy · %1 coins").arg(Profile::price(category,choice)),[this,owned]{
                if(!owned && !profile.buy(category,choice)){notice="More coins needed";return;}
                if(!owned){audio.play("coin");effect="stars white";effectStart=elapsed;}
                if(category==7)profile.equippedCompanion=Profile::catalog()[7][choice];
                if(category==6){profile.equippedHat=Profile::catalog()[6][choice];assets.equip(profile.outfit+QStringList{profile.equippedHat});}
                if(category<5){profile.outfit[category]=Profile::catalog()[category][choice];assets.equip(profile.outfit+QStringList{profile.equippedHat});}
                notice.clear();saveProfile();rebuildMenu();
            },!equipped && !(category==5 && owned));
        button(125,500,210,52,runningPreview?"Preview: Run":"Preview: Idle",[this]{runningPreview=!runningPreview;rebuildMenu();});
    }else if(screen==Screen::Settings){
        button(120,385,450,48,"Save name and server",[this]{
            QString n=nameField->text().trimmed();QUrl u(urlField->text().trimmed());
            if(n.isEmpty()||u.host().isEmpty()||(u.scheme()!="http" && u.scheme()!="https")){notice="Enter a name and a valid HTTP(S) server URL";return;}
            bool changed=n!=profile.name || u.toString()!=profile.url;
            profile.name=n;profile.url=u.toString();notice="Settings saved";saveProfile();if(changed)network.connectChat();setFocus();});
        button(650,212,495,48,profile.audio?"Game audio   On":"Game audio   Off",[this]{profile.audio=!profile.audio;saveProfile();rebuildMenu();});
        button(650,279,495,48,confirmReset?"Confirm reset · erase local progress":"Reset save",[this]{
            if(!confirmReset){confirmReset=true;notice="Press again to erase your save";rebuildMenu();return;}
            profile=Profile{};assets.equip(profile.outfit+QStringList{profile.equippedHat});feed->clear();saveProfile();home();});
    }else if(screen==Screen::Community){
        for(int i=0;i<2;++i)button(120+i*270,196,253,48,i?"Live Chat":"Leaderboard",[=]{chatTab=i;notice.clear();rebuildMenu();});
        if(chatTab){chatField->setPlaceholderText("Write a message…");
            button(942,518,218,48,"Send",[this]{auto msg=chatField->text().trimmed();if(msg.isEmpty())return;
                network.sendChatMessage(msg);chatField->clear();notice=network.online()?QString():"Offline message · Reconnect to chat live";chatField->setFocus();});
        }else{
            button(930,196,230,48,"Refresh",[this]{notice.clear();network.connectChat();});
            button(850,557,142,40,"Previous",[this]{rankPage=std::max(0,rankPage-1);});
            button(1007,557,153,40,"Next",[this]{if((rankPage+1)*5<ranks.size())++rankPage;});
        }
        button(700,196,210,48,"Reconnect",[this]{notice.clear();network.connectChat();});
    }else if(screen==Screen::StoryCard){
        button(405,505,470,52,"Begin chapter   ·   Space",[this]{campaign.advance();dialogue=0;reveal=0;rebuildMenu();}); 
    }else if(screen==Screen::StageClear){
        button(375,499,290,52,campaign.chapter==3?"Victory":"Next chapter",[this]{if(campaign.chapter<3){travel=0;held.clear();}else nextCard();});
        button(685,499,220,52,"Replay",[this]{launch(campaign.chapter);});
    }
    button(100,614,200,46,"Menu",[this]{home();});
}
