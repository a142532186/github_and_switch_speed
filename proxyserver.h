#ifndef PROXYSERVER_H
#define PROXYSERVER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QMap>
#include <QHash>
#include <QList>
#include <QPointer>
#include <QStringList>
#include <QAbstractSocket>

class Socks5Connector;

/* 本地 HTTP 代理（支持 CONNECT 隧道与普通 HTTP 转发）
 * 命中域名规则的请求经 SOCKS5 节点转发（带故障切换），未命中的直接连接目标 */
class ProxyServer : public QObject
{
    Q_OBJECT
public:
    struct Node
    {
        QString name;
        QString host;
        quint16 port = 0;
        QString user;
        QString pass;
    };
    struct Stats
    {
        quint64 bytesUp = 0;
        quint64 bytesDown = 0;
        quint64 requests = 0;
        quint64 failed = 0;
        int active = 0;
    };

    explicit ProxyServer(QObject *parent = nullptr);
    ~ProxyServer();

    void setNodes(const QList<Node> &nodes, int activeIndex);
    void setActiveIndex(int index);
    int activeIndex() const { return m_activeIndex; }
    void setDomains(const QStringList &domains);
    void setSiteRoute(const QString &site, const QString &mode);      // auto | node | direct
    void setSiteOverride(const QString &site, const QString &mode);  // 测速期间临时覆盖
    void clearSiteOverrides();

    bool start(quint16 port, QString *error = nullptr);
    void stop();
    bool isRunning() const { return m_server && m_server->isListening(); }
    quint16 port() const { return m_port; }

    Stats stats() const;
    void resetStats();

signals:
    void logMessage(const QString &msg);
    void connectionOpened(int id, const QString &host, quint16 port,
                          const QString &nodeName, const QString &type);
    void connectionClosed(int id, quint8 status, quint64 up, quint64 down,
                          bool ok, const QString &err);
    void failover(int newIndex, const QString &newName, const QString &reason);

private slots:
    void onNewConnection();

private:
    struct Conn
    {
        int id = 0;
        QTcpSocket *client = nullptr;
        QTcpSocket *up = nullptr;
        QString host;
        quint16 port = 0;
        QString type;                    // CONNECT / GET / POST ...
        QString nodeName;
        QByteArray buf;
        QByteArray pendingToUp;
        QByteArray requestToUpstream;
        bool headerDone = false;
        bool connected = false;
        bool refused = false;
        quint64 upBytes = 0;
        quint64 downBytes = 0;
        QList<int> triedNodes;
        int retries = 0;
        int tunnelRetries = 0;
        bool tunnelEstablished = false;  // 已向客户端回复 200
        bool gotUpData = false;          // 是否已收到远端首个字节
        QByteArray replayBuf;            // 收到远端数据前缓存的客户端数据，用于隧道重连重放
        quint64 respGen = 0;             // 响应超时计时器代号
        /* 任天堂香港官网“节点 + 直连”双路竞速状态 */
        bool raceMode = false;           // 竞速进行中
        bool raceDecided = false;        // 已选出胜者
        bool raceDirectStarted = false;
        int raceRound = 0;               // 竞速轮次，用于丢弃过期回调
        int racePending = 0;             // 仍在连接中的候选数量
        int raceRestarts = 0;            // 双路均失败后重启直连的次数
        int directStalls = 0;            // 直连无首字节重试次数
        QHash<QTcpSocket *, QString> raceSocks;  // 已接通但尚未返回数据的候选
        QPointer<Socks5Connector> raceNodeConn;
        QTcpSocket *raceDirectSock = nullptr;
    };

    void onClientData(int id);
    void onUpstreamData(int id);
    void onUpstreamDisconnected(int id);
    void armResponseTimer(int id);
    void onResponseTimeout(int id, quint64 gen);
    void parseHeader(int id);
    void connectViaNode(int id, int nodeIndex);
    void connectDirect(int id);
    void establish(int id, QTcpSocket *up, const QByteArray &earlyData);
    void refuse(int id, const QString &err);
    void closeConn(int id, bool error, const QString &reason);
    int pickNode(Conn *c);
    bool domainMatched(const QString &host) const;
    bool isNintendoHost(const QString &host) const;
    bool isGithubHost(const QString &host) const;
    QString siteKeyForHost(const QString &host) const;

    /* 任天堂站点专用：节点与直连同时建链，谁先返回上游字节谁生效 */
    void startNintendoRace(int id);
    void startRaceNode(int id, int nodeIndex, int round);
    void startRaceDirect(int id, int round);
    void addRaceCandidate(int id, QTcpSocket *sock, const QString &name,
                          int round, const QByteArray &earlyData);
    void onRaceData(int id, QTcpSocket *sock, const QByteArray &firstData = QByteArray());
    void onRaceClosed(int id, QTcpSocket *sock);
    void finishRace(int id, QTcpSocket *winner, const QString &name, const QByteArray &firstData);
    void checkRaceFailure(int id, int round);
    void fallbackRaceToDirect(int id, int round);

    QTcpServer *m_server = nullptr;
    quint16 m_port = 0;
    int m_nextId = 1;
    QList<Node> m_nodes;
    int m_activeIndex = 0;
    QStringList m_domains;
    QMap<QString, QString> m_siteRoutes;     // nintendo/github -> auto|node|direct
    QMap<QString, QString> m_siteOverrides;  // 测速期间临时强制路线
    QMap<int, Conn *> m_conns;
    quint64 m_bytesUp = 0;
    quint64 m_bytesDown = 0;
    quint64 m_requests = 0;
    quint64 m_failed = 0;
    qint64 m_nodeCooldownUntil = 0;  // 节点连续失败后的冷却截止时间（毫秒时间戳）
};

#endif // PROXYSERVER_H