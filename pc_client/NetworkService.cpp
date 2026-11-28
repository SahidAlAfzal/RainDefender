#include "NetworkService.h"
#include <QNetworkReply>
#include <QJsonArray>
#include <QJsonDocument>
#include <QUrlQuery>
#include <QDateTime>
#include <QTimer>

#include <algorithm>

namespace {
ChatLine lineFrom(const QJsonObject &o){
    return {o["sender"].toString(),o["platform"].toString(),o["text"].toString(),
            o["timestamp"].toString(),o["id"].toInteger()};
}
}
NetworkService::~NetworkService(){disconnectChat();}
QUrl NetworkService::url(QString path) const{
    QUrl u=base;QString prefix=u.path();while(prefix.endsWith('/'))prefix.chop(1);
    u.setPath(prefix+path);u.setQuery(QString());u.setFragment(QString());return u;
}
bool NetworkService::online() const{return socket && socket->state()==QAbstractSocket::ConnectedState;}
void NetworkService::disconnectChat(){
    ++generation;
    if(socket){socket->disconnect(this);socket->abort();socket->deleteLater();socket=nullptr;}
    active=0;loadingHistory=false;pending.clear();
}
void NetworkService::configure(QString server,QString player,int totalStars,int storyScore,int endlessBest){
    if(base!=QUrl(server)||name!=player){disconnectChat();base=QUrl(server);name=player;emit chatReset();}
    stars=totalStars;story=storyScore;endless=endlessBest;
}
void NetworkService::request(QString path,Callback done,QJsonObject body){
    QNetworkRequest req(url(path));req.setTransferTimeout(3500);
    req.setHeader(QNetworkRequest::ContentTypeHeader,"application/json");
    auto *reply=body.isEmpty()?http.get(req):http.post(req,QJsonDocument(body).toJson(QJsonDocument::Compact));
    QTimer::singleShot(3500,reply,[reply]{if(reply->isRunning())reply->abort();});
    connect(reply,&QNetworkReply::finished,this,[this,reply,token=generation,done]{
        reply->deleteLater();if(token!=generation)return;
        done(reply->error()==QNetworkReply::NoError?QJsonDocument::fromJson(reply->readAll()).object():QJsonObject{});
    });
}
void NetworkService::preview(){
    QVector<RankEntry> rows={{"Juniper","MOB",7,7700},{"Northwind","PC",3,3350},{"Bracken","MOB",1,1220}};
    rows.erase(std::remove_if(rows.begin(),rows.end(),[this](const auto &r){return r.name==name && r.platform=="PC";}),rows.end());
    rows.append({name,"PC",stars,qint64(story)+endless+500*stars});
    std::stable_sort(rows.begin(),rows.end(),[](auto &a,auto &b){return a.points>b.points;});
    emit leaderboardReady(rows);
}
void NetworkService::submitScore(){
    request("/api/score",[this](QJsonObject){fetchLeaderboard();},
        {{"player_name",name},{"platform","PC"},{"total_stars",stars},{"story_score",story},{"endless_best",endless}});
}
void NetworkService::fetchLeaderboard(){
    if(!online()){preview();return;}
    request("/api/leaderboard",[this,seq=++boardRequest](QJsonObject o){
        if(seq!=boardRequest)return;
        if(!o["entries"].isArray()){disconnectChat();preview();return;}
        QVector<RankEntry> rows;
        for(auto v:o["entries"].toArray()){auto e=v.toObject();
            rows.append({e["player_name"].toString(),e["platform"].toString(),e["total_stars"].toInt(),e["total_points"].toInteger()});}
        emit leaderboardReady(rows);
    });
}
void NetworkService::connectChat(){
    if(online()){submitScore();return;}
    if(socket && socket->state()==QAbstractSocket::ConnectingState)return;
    disconnectChat();preview();submitScore();socket=new QWebSocket(QString(),QWebSocketProtocol::VersionLatest,this);
    auto *ws=socket.data();
    connect(ws,&QWebSocket::connected,this,[this]{loadHistory();fetchLeaderboard();});
    connect(ws,&QWebSocket::textMessageReceived,this,&NetworkService::receive);
    connect(ws,&QWebSocket::disconnected,this,[this]{++generation;active=0;loadingHistory=false;pending.clear();preview();});
    auto u=url("/ws/chat");u.setScheme(base.scheme()=="https"?"wss":"ws");
    QUrlQuery query;query.addQueryItem("player",name);query.addQueryItem("platform","PC");u.setQuery(query.toString(QUrl::FullyEncoded).replace("+","%2B"),QUrl::StrictMode);
    ws->open(u);
    QTimer::singleShot(3500,ws,[ws]{if(ws->state()==QAbstractSocket::ConnectingState)ws->abort();});
}
void NetworkService::loadHistory(){
    loadingHistory=true;pending.clear();
    request("/api/chat/history",[this](QJsonObject o){
        lastMessage=0;emit chatReset();
        for(auto v:o["messages"].toArray()){auto m=lineFrom(v.toObject());lastMessage=std::max(lastMessage,m.id);emit messageReceived(m);}
        for(auto &m:pending)if(m.id>lastMessage){lastMessage=m.id;emit messageReceived(m);}
        pending.clear();loadingHistory=false;
    });
}
void NetworkService::receive(QString text){
    auto o=QJsonDocument::fromJson(text.toUtf8()).object();auto type=o["type"].toString();
    if(type=="presence")active=o["online"].toInt();
    else if(type=="leaderboard_update")fetchLeaderboard();
    else if(type=="chat"){auto m=lineFrom(o);if(loadingHistory)pending.append(m);else if(m.id>lastMessage){lastMessage=m.id;emit messageReceived(m);}}
}
void NetworkService::sendChatMessage(const QString &text){
    QString trimmed=text.trimmed();if(trimmed.isEmpty()||trimmed.size()>200)return;
    if(online())socket->sendTextMessage(QString::fromUtf8(QJsonDocument(QJsonObject{{"type","chat"},{"text",trimmed}}).toJson(QJsonDocument::Compact)));
    else emit messageReceived({name,"PC",trimmed,QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs),0});
}
