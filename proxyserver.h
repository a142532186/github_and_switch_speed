#ifndef PROXYSERVER_H
#define PROXYSERVER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QMap>
#include <QList>
#include <QStringList>
#include <QAbstractSocket>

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

    QTcpServer *m_server = nullptr;
    quint16 m_port = 0;
    int m_nextId = 1;
    QList<Node> m_nodes;
    int m_activeIndex = 0;
    QStringList m_domains;
    QMap<int, Conn *> m_conns;
    quint64 m_bytesUp = 0;
    quint64 m_bytesDown = 0;
    quint64 m_requests = 0;
    quint64 m_failed = 0;
    qint64 m_nodeCooldownUntil = 0;  // 节点连续失败后的冷却截止时间（毫秒时间戳）
};

#endif // PROXYSERVER_H