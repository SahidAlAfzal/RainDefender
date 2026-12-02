#include "Profile.h"
#include <QFile>
#include <QDir>
#include <QSaveFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSettings>
#include <QStandardPaths>
#include <algorithm>

const QList<QStringList> &Profile::catalog(){
    static const QList<QStringList> items={
        {"Male Skin1","Male Skin2","Male Skin3","Male Skin4","Male Skin5"},
        {"Male Hair1","Male Hair2","Male Hair3","Male Hair4","Male Hair5"},
        {"Shirt","Shirt v2","Blue Shirt v2","Green Shirt v2","orange Shirt v2","Purple Shirt v2"},
        {"Pants","Blue Pants","Green Pants","Orange Pants","Purple Pants"},
        {"Shoes","Boots"},{"Traveler's Flask","Swift Boots Charm"},{"None","Chaperon","Farming Hat M","Guard Helmet","Male Blue cap","Male Green cap","Male Hat1","Male Hat10","Male Hat2","Male Hat3","Male Hat4","Male Hat5","Male Hat6","Male Hat7","Male Hat8","Male Hat9","Male Mining Helmet","Male Orange cap","Male Purple cap","Male Red cap","Male Santa hat","Pumpkin hat","Viking Helmet with horns","Viking Helmet"},{"None","GandalfHardcore doggy sheet 2","GandalfHardcore doggy sheet 3","GandalfHardcore doggy sheet 4","GandalfHardcore doggy sheet 5","GandalfHardcore doggy sheet","GandalfHardcore fat cat","GandalfHardcore fox","Wisp with outline"}};
    return items;
}
Profile::Profile(){for(int c=0;c<5;++c)outfit<<catalog()[c][0];}
int Profile::price(int c,int i){
    if(c==5)return 150;
    if(c==0 || i==0 || ((c==1 || c==2) && i==1))return 0;
    return c==4?120:c==1?60:90;
}
bool Profile::owns(int c,int i) const{return !price(c,i)||owned.contains(catalog()[c][i]);}
bool Profile::buy(int c,int i){
    if(owns(c,i)||coins<price(c,i))return false;
    coins-=price(c,i);owned<<catalog()[c][i];return true;
}
int Profile::stars() const{int n=0;for(auto r:records)n+=r.stars;return n;}
int Profile::points() const{int n=endlessBest;for(auto r:records)n+=r.score;return n;}
bool Profile::unlocked(int) const{return true;}
Reward Profile::clear(int c,double t,int hp,int maxHp,int d){
    constexpr int fast[]={100,115,112,105}, payout[]={0,50,100,175};
    auto &record=records[c];Reward r;
    r.stars=t<=fast[c] && hp*4>=maxHp*3?3:t<=fast[c]*1.65 && hp*2>=maxHp?2:1;
    r.timeBonus=std::max(0,int(2*fast[c]-t))*5;r.hpBonus=hp*5;r.dodges=d;
    r.coins=std::max(0,payout[r.stars]-payout[record.stars])+(record.stars?20:0);
    r.coins=qRound(r.coins*(difficulty==0?.8:difficulty==2?1.35:1.));
    coins+=r.coins;record.stars=std::max(record.stars,r.stars);
    record.score=std::max(record.score,r.score());
    if(!record.seconds || t<record.seconds)record.seconds=t;
    return r;
}
QString Profile::path(){
    const QString directory=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if(directory.isEmpty() || !QDir().mkpath(directory)) return {};
    return QDir(directory).filePath("save_data.json");
}
bool Profile::save() const{
    const QString savePath=path();
    if(savePath.isEmpty()) return false;
    QJsonArray results;
    for(auto r:records)results.append(QJsonObject{{"stars",r.stars},{"bestScore",r.score},{"bestSeconds",r.seconds}});
    QJsonObject data{{"playerName",name},{"serverUrl",url},{"audio",audio},{"unlockAll",unlockAll},{"coins",coins},
        {"endlessBest",endlessBest},{"legacyChapter",legacyChapter},{"owned",QJsonArray::fromStringList(owned)},
        {"difficulty",difficulty},{"equippedHat",equippedHat},{"equippedCompanion",equippedCompanion},{"outfit",QJsonArray::fromStringList(outfit)},{"chapters",results}};
    QSaveFile f(savePath);
    auto bytes=QJsonDocument(data).toJson();return f.open(QIODevice::WriteOnly)&&f.write(bytes)==bytes.size()&&f.commit();
}
void Profile::load(){
    const QString savePath=path();
    if(savePath.isEmpty()) return;
    QFile f(savePath);
    if(!f.exists()){
        QSettings old;legacyChapter=std::clamp(old.value("story/highestChapter",1).toInt()-1,0,3);
        endlessBest=std::max(0,old.value("endless/banked",0).toInt());return;
    }
    if(!f.open(QIODevice::ReadOnly))return;
    auto o=QJsonDocument::fromJson(f.readAll()).object();
    difficulty=std::clamp(o["difficulty"].toInt(1),0,2);
    name=o["playerName"].toString(name);url=o["serverUrl"].toString(url);
    audio=o["audio"].toBool(true);unlockAll=true;coins=std::max(0,o["coins"].toInt());
    endlessBest=std::max(0,o["endlessBest"].toInt());legacyChapter=std::clamp(o["legacyChapter"].toInt(),0,3);
    for(auto v:o["owned"].toArray())owned<<v.toString();
    for(int c:{6,7}){
        QString id=o[c==6?"equippedHat":"equippedCompanion"].toString("None");
        int i=catalog()[c].indexOf(id);
        if(i>=0 && owns(c,i))(c==6?equippedHat:equippedCompanion)=id;
    }
    auto saved=o["outfit"].toArray();
    for(int c=0;c<std::min(5,int(saved.size()));++c){
        int i=catalog()[c].indexOf(saved[c].toString());if(i>=0&&owns(c,i))outfit[c]=saved[c].toString();
    }
    auto rows=o["chapters"].toArray();
    for(int i=0;i<std::min(4,int(rows.size()));++i){auto r=rows[i].toObject();
        records[i]={std::clamp(r["stars"].toInt(),0,3),std::max(0,r["bestScore"].toInt()),std::max(0.,r["bestSeconds"].toDouble())};}
}
