#pragma once
#include <QObject>
#include <QVector>
#include <QNetworkAccessManager>
#include <QWebSocket>
#include <QJsonObject>
#include <QPointer>
#include <functional>

struct RankEntry {QString name,platform; int stars; qint64 points;};
struct ChatLine {QString sender,platform,text,timestamp; qint64 id;};

class NetworkService: public QObject {
    Q_OBJECT
public:
    ~NetworkService() override;
    void configure(QString server,QString player,int totalStars,int storyScore,int endlessBest);
    void connectChat();
    void submitScore();
    void fetchLeaderboard();
    void sendChatMessage(const QString &text);
    bool online() const;
    int active=0;
signals:
    void leaderboardReady(QVector<RankEntry> rows);
    void chatReset();
    void messageReceived(ChatLine line);
private:
    QNetworkAccessManager http;
    QPointer<QWebSocket> socket;
    QUrl base;
    QString name;
    int stars=0,story=0,endless=0;
    quint64 generation=0,boardRequest=0;
    bool loadingHistory=false;
    qint64 lastMessage=0;
    QVector<ChatLine> pending;
    QUrl url(QString path) const;
    using Callback=std::function<void(QJsonObject)>;
    void request(QString path,Callback done,QJsonObject body={});
    void preview();
    void loadHistory();
    void receive(QString text);
    void disconnectChat();
};
