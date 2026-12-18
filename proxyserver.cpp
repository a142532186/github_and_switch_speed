#include "proxyserver.h"
#include "socks5.h"
#include <QHostAddress>
#include <QUrl>
#include <QTimer>
#include <QDateTime>

ProxyServer::ProxyServer(QObject *parent) : QObject(parent)
{
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &ProxyServer::onNewConnection);
}

ProxyServer::~ProxyServer()
{
    stop();
}

void ProxyServer::setNodes(const QList<Node> &nodes, int activeIndex)
{
    m_nodes = nodes;
    if (activeIndex >= 0 && activeIndex < m_nodes.size())
        m_activeIndex = activeIndex;
    else
        m_activeIndex = 0;
}

void ProxyServer::setActiveIndex(int index)
{
    if (index >= 0 && index < m_nodes.size())
        m_activeIndex = index;
}

void ProxyServer::setDomains(const QStringList &domains)
{
    m_domains = domains;
}

void ProxyServer::setSiteRoute(const QString &site, const QString &mode)
{
    if (mode == "node" || mode == "direct" || mode == "auto")
        m_siteRoutes.insert(site, mode);
    else
        m_siteRoutes.remove(site);
}

void ProxyServer::setSiteOverride(const QString &site, const QString &mode)
{
    if (mode.isEmpty())
        m_siteOverrides.remove(site);
    else
        m_siteOverrides.insert(site, mode);
}

void ProxyServer::clearSiteOverrides()
{
    m_siteOverrides.clear();
}

bool ProxyServer::start(quint16 port, QString *error)
{
    stop();
    if (!m_server->listen(QHostAddress::LocalHost, port)) {
        if (error)
            *error = m_server->errorString();
        return false;
    }
    m_port = m_server->serverPort();
    return true;
}

void ProxyServer::stop()
{
    if (m_server->isListening())
        m_server->close();
    QList<int> ids = m_conns.keys();
    for (int id : ids)
        closeConn(id, false, "服务停止");
}

ProxyServer::Stats ProxyServer::stats() const
{
    Stats s;
    s.bytesUp = m_bytesUp;
    s.bytesDown = m_bytesDown;
    s.requests = m_requests;
    s.failed = m_failed;
    s.active = m_conns.size();
    return s;
}

void ProxyServer::resetStats()
{
    m_bytesUp = 0;
    m_bytesDown = 0;
    m_requests = 0;
    m_failed = 0;
}

void ProxyServer::onNewConnection()
{
    while (m_server->hasPendingConnections()) {
        QTcpSocket *client = m_server->nextPendingConnection();
        Conn *c = new Conn;
        c->id = m_nextId++;
        c->client = client;
        int id = c->id;
        m_conns.insert(id, c);

        connect(client, &QTcpSocket::readyRead, this, [this, id]() { onClientData(id); });
        connect(client, &QTcpSocket::disconnected, this, [this, id]() { closeConn(id, false, "客户端关闭"); });
    }
}

void ProxyServer::onClientData(int id)
{
    Conn *c = m_conns.value(id);
    if (!c || !c->client)
        return;
    QByteArray data = c->client->readAll();
    if (data.isEmpty())
        return;

    if (c->connected) {
        if (c->raceMode && !c->raceDecided) {
            /* 竞速阶段：客户端数据（TLS ClientHello 等）同时发给所有已接通候选，
             * 并缓存到 replayBuf，供稍后接通的候选补发，保证不丢字节 */
            for (QTcpSocket *s : c->raceSocks.keys()) {
                s->write(data);
                s->flush();
            }
        } else if (c->up) {
            c->up->write(data);
            c->up->flush();
        }
        if (!c->gotUpData && c->replayBuf.size() < 512 * 1024)
            c->replayBuf.append(data);
        c->upBytes += (quint64)data.size();
        m_bytesUp += (quint64)data.size();
        return;
    }

    if (!c->headerDone) {
        c->buf += data;
        int idx = c->buf.indexOf("\r\n\r\n");
        if (idx < 0) {
            if (c->buf.size() > 65536)
                refuse(id, "请求头过长");
            return;
        }
        c->pendingToUp = c->buf.mid(idx + 4);
        parseHeader(id);
    } else {
        c->pendingToUp += data;
    }
}

void ProxyServer::parseHeader(int id)
{
    Conn *c = m_conns.value(id);
    if (!c)
        return;

    int idx = c->buf.indexOf("\r\n\r\n");
    QByteArray head = c->buf.left(idx);
    c->buf.clear();

    int eol = head.indexOf("\r\n");
    QByteArray first = (eol >= 0) ? head.left(eol) : head;
    QByteArray rest = (eol >= 0) ? head.mid(eol + 2) : QByteArray();

    QList<QByteArray> parts = first.split(' ');
    if (parts.size() < 3) {
        refuse(id, "请求行格式错误");
        return;
    }

    QString method = QString::fromLatin1(parts.at(0)).toUpper();
    QString target = QString::fromLatin1(parts.at(1));
    c->type = method;
    c->headerDone = true;
    ++m_requests;

    if (method == "CONNECT") {
        int p = target.lastIndexOf(':');
        if (p <= 0) {
            refuse(id, "CONNECT 目标格式错误");
            return;
        }
        c->host = target.left(p);
        c->port = target.mid(p + 1).toUShort();
        if (c->port == 0) {
            refuse(id, "目标端口无效");
            return;
        }
    } else {
        QUrl u(target);
        if (!u.isValid() || u.host().isEmpty()) {
            refuse(id, "仅支持代理 HTTP / HTTPS 请求");
            return;
        }
        c->host = u.host();
        c->port = (quint16)u.port(80);
        QString rel = u.path();
        if (rel.isEmpty())
            rel = "/";
        if (u.hasQuery())
            rel += "?" + u.query(QUrl::FullyEncoded);
        c->requestToUpstream = method.toLatin1() + " " + rel.toUtf8() + " HTTP/1.1\r\n"
                               + rest + "\r\n\r\n";
    }

    if (!domainMatched(c->host)) {
        connectDirect(id);
        return;
    }

    const QString siteKey = siteKeyForHost(c->host);
    QString route = m_siteOverrides.value(siteKey);
    if (route.isEmpty())
        route = m_siteRoutes.value(siteKey, QStringLiteral("auto"));

    /* V7 智能选路：
     * - direct：已测出直连更稳/更快，直接走直连，不绕节点；
     * - node：已测出节点更快，优先节点（带重试与直连兜底）；
     * - auto：尚未测速时，任天堂用节点+直连竞速，其它站点节点优先。 */
    if (route == "direct") {
        connectDirect(id);
        return;
    }
    if (c->type == "CONNECT" && isNintendoHost(c->host) && route == "auto") {
        startNintendoRace(id);
        return;
    }

    int nodeIdx = pickNode(c);
    if (nodeIdx < 0)
        connectDirect(id);
    else
        connectViaNode(id, nodeIdx);
}

int ProxyServer::pickNode(Conn *c)
{
    int n = m_nodes.size();
    if (n == 0)
        return -1;
    /* 先尝试当前节点，失败后依次尝试其它启用节点 */
    for (int k = 0; k < n; ++k) {
        int i = (m_activeIndex + k) % n;
        if (i < 0 || i >= n)
            continue;
        const Node &nd = m_nodes.at(i);
        if (nd.host.isEmpty() || nd.port == 0)
            continue;
        /* 公共免费备用节点只用于任天堂站点；GitHub 等站点保持只用原节点，避免被公共代理拖慢 */
        if (!isNintendoHost(c->host) && nd.name.startsWith(QStringLiteral("公共-")))
            continue;
        if (c->triedNodes.contains(i))
            continue;
        c->triedNodes.append(i);
        return i;
    }
    return -1;
}

void ProxyServer::connectViaNode(int id, int nodeIndex)
{
    Conn *c = m_conns.value(id);
    if (!c)
        return;
    if (nodeIndex < 0 || nodeIndex >= m_nodes.size()) {
        connectDirect(id);
        return;
    }

    Node nd = m_nodes.at(nodeIndex);
    QString nodeName = nd.name.isEmpty() ? nd.host : nd.name;
    c->nodeName = nodeName;

    Socks5Connector *sc = Socks5Connector::connectTo(nd.host, nd.port, nd.user, nd.pass,
                                                      c->host, c->port, this);

    connect(sc, &Socks5Connector::ready, this, [this, id](QTcpSocket *sock, const QByteArray &early) {
        if (!m_conns.contains(id)) {
            sock->abort();
            sock->deleteLater();
            return;
        }
        establish(id, sock, early);
    });

    connect(sc, &Socks5Connector::failed, this, [this, id, nodeIndex, nd, nodeName](const QString &reason) {
        Conn *cc = m_conns.value(id);
        if (!cc)
            return;
        int next = pickNode(cc);
        if (next >= 0) {
            QString nextName = m_nodes.at(next).name.isEmpty() ? m_nodes.at(next).host
                                                               : m_nodes.at(next).name;
            m_activeIndex = next;
            emit failover(next, nextName, QString("节点 %1 连接失败: %2").arg(nodeName, reason));
            connectViaNode(id, next);
        } else if (cc->retries < 2) {
            /* 单节点偶发抖动时对同一节点重试（最多 3 次），提高节点路径成功率 */
            ++cc->retries;
            cc->triedNodes.clear();
            emit logMessage(QString("节点 %1 握手失败(%2)，第 %3/3 次尝试")
                            .arg(nodeName, reason).arg(cc->retries + 1));
            QTimer::singleShot(120, this, [this, id]() {
                Conn *c2 = m_conns.value(id);
                if (!c2)
                    return;
                int ni = pickNode(c2);
                if (ni >= 0)
                    connectViaNode(id, ni);
                else
                    closeConn(id, true, "没有可用节点");
            });
        } else {
            const bool strictNode = (m_siteOverrides.value(siteKeyForHost(cc->host)) == "node");
            if (strictNode) {
                /* 测速时强制走节点：节点失败就如实记为失败，不偷偷回落直连虚增加速成绩 */
                closeConn(id, true, QString("节点 %1 连接失败: %2").arg(nodeName, reason));
            } else if (!cc->gotUpData) {
                /* 只要客户端还没收到任何远端字节，都可以透明切到直连并重放已缓存的数据 */
                emit logMessage(QString("节点 %1 多次握手失败，切换直连: %2").arg(nodeName, cc->host));
                connectDirect(id);
            } else {
                closeConn(id, true, QString("节点 %1 连接失败: %2").arg(nodeName, reason));
            }
        }
    });
}

void ProxyServer::connectDirect(int id)
{
    Conn *c = m_conns.value(id);
    if (!c)
        return;
    c->nodeName = "直连";

    QTcpSocket *up = new QTcpSocket(this);
    c->up = up;

    connect(up, &QTcpSocket::connected, this, [this, id]() {
        Conn *cc = m_conns.value(id);
        if (!cc || cc->up != sender())
            return;
        establish(id, cc->up, QByteArray());
    });
    connect(up, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, [this, id](QAbstractSocket::SocketError) {
        Conn *cc = m_conns.value(id);
        if (!cc)
            return;
        QString es = cc->up ? cc->up->errorString() : QString("连接失败");
        closeConn(id, true, "直连目标失败: " + es);
    });

    up->connectToHost(c->host, c->port);
}

void ProxyServer::establish(int id, QTcpSocket *up, const QByteArray &earlyData)
{
    Conn *c = m_conns.value(id);
    if (!c) {
        if (up) {
            up->abort();
            up->deleteLater();
        }
        return;
    }

    c->up = up;
    if (!up)
        return;
    up->setParent(this);

    connect(up, &QTcpSocket::readyRead, this, [this, id]() { onUpstreamData(id); });
    connect(up, &QTcpSocket::disconnected, this, [this, id]() { onUpstreamDisconnected(id); });

    if (c->type == "CONNECT") {
        if (!c->tunnelEstablished) {
            c->client->write("HTTP/1.1 200 Connection Established\r\n"
                             "Proxy-agent: SpeedQt/1.0\r\n\r\n");
            c->tunnelEstablished = true;
        }
    } else {
        if (!c->tunnelEstablished) {
            up->write(c->requestToUpstream);
            c->replayBuf += c->requestToUpstream;
            c->tunnelEstablished = true;
        }
    }

    if (!earlyData.isEmpty()) {
        c->client->write(earlyData);
        c->downBytes += (quint64)earlyData.size();
        m_bytesDown += (quint64)earlyData.size();
        c->gotUpData = true;
        c->replayBuf.clear();
    }
    if (!c->pendingToUp.isEmpty()) {
        c->replayBuf += c->pendingToUp;
        c->upBytes += (quint64)c->pendingToUp.size();
        m_bytesUp += (quint64)c->pendingToUp.size();
        c->pendingToUp.clear();
    }
    if (!c->gotUpData && !c->replayBuf.isEmpty()) {
        up->write(c->replayBuf);
        up->flush();
    }
    if (!c->gotUpData && c->nodeName == "直连") {
        /* 直连也可能遇到慢边缘节点长时间不回包：8 秒无首字节自动重试一次，避免浏览器一直等到超时 */
        const quint64 gen = ++c->respGen;
        QTimer::singleShot(8000, this, [this, id, gen]() {
            Conn *cc = m_conns.value(id);
            if (!cc || cc->respGen != gen || cc->gotUpData || cc->nodeName != "直连")
                return;
            QTcpSocket *old = cc->up;
            cc->up = nullptr;
            cc->connected = false;
            if (old) {
                old->disconnect(this);
                old->abort();
                old->deleteLater();
            }
            if (cc->directStalls < 1) {
                ++cc->directStalls;
                emit logMessage(QString("直连 8 秒无回包，重试一次: %1").arg(cc->host));
                connectDirect(id);
            } else {
                closeConn(id, true, "直连响应超时");
            }
        });
    }
    if (up->bytesAvailable() > 0) {
        QByteArray d = up->readAll();
        c->client->write(d);
        c->downBytes += (quint64)d.size();
        m_bytesDown += (quint64)d.size();
        c->gotUpData = true;
        c->replayBuf.clear();
    }

    c->connected = true;
    if (c->nodeName != "直连" && !c->gotUpData)
        armResponseTimer(id);      // 节点建立隧道后 1.5 秒内无任何回包即判定假连通
    emit connectionOpened(id, c->host, c->port, c->nodeName, c->type);
}

void ProxyServer::onUpstreamData(int id)
{
    Conn *c = m_conns.value(id);
    if (!c || !c->up || !c->client)
        return;
    QByteArray d = c->up->readAll();
    if (d.isEmpty())
        return;
    c->client->write(d);
    c->downBytes += (quint64)d.size();
    m_bytesDown += (quint64)d.size();
    if (!c->gotUpData) {
        c->gotUpData = true;
        c->replayBuf.clear();
    }
}

void ProxyServer::armResponseTimer(int id)
{
    Conn *c = m_conns.value(id);
    if (!c)
        return;
    const quint64 gen = ++c->respGen;
    QTimer::singleShot(1500, this, [this, id, gen]() { onResponseTimeout(id, gen); });
}

void ProxyServer::onResponseTimeout(int id, quint64 gen)
{
    Conn *c = m_conns.value(id);
    if (!c || c->respGen != gen || c->gotUpData || c->nodeName == "直连" || !c->tunnelEstablished)
        return;
    if (c->replayBuf.isEmpty()) {
        /* 客户端还没发出任何数据（例如浏览器刚拿到 200），继续等 */
        armResponseTimer(id);
        return;
    }

    /* SOCKS5 握手成功但节点不回包：这是“假连通”，继续等只会让浏览器卡死。
     * 先对同一节点快速重试（最多 2 次），仍无响应再透明切直连重放缓存数据。 */
    QTcpSocket *old = c->up;
    c->up = nullptr;
    c->connected = false;
    if (old) {
        old->disconnect(this);
        old->abort();
        old->deleteLater();
    }
    if (c->tunnelRetries < 2) {
        ++c->tunnelRetries;
        c->triedNodes.clear();
        int ni = pickNode(c);
        if (ni >= 0) {
            emit logMessage(QString("节点隧道无回包，重试 %1/2: %2").arg(c->tunnelRetries).arg(c->host));
            connectViaNode(id, ni);
            return;
        }
    }
    if (m_siteOverrides.value(siteKeyForHost(c->host)) == "node") {
        closeConn(id, true, "节点隧道多次无回包");
        return;
    }
    emit logMessage(QString("节点隧道多次无回包，切换直连: %1").arg(c->host));
    connectDirect(id);
}

void ProxyServer::onUpstreamDisconnected(int id)
{
    Conn *c = m_conns.value(id);
    if (!c || !c->up)
        return;
    if (sender() && sender() != c->up)
        return;

    QTcpSocket *old = c->up;
    c->up = nullptr;
    c->connected = false;
    old->disconnect(this);
    old->abort();
    old->deleteLater();

    if (!c->gotUpData && c->tunnelEstablished) {
        /* 远端在返回任何数据前断开：客户端还没收到任何响应字节，
         * 换一条上游隧道并把缓存的请求数据原样重放，对客户端完全透明。 */
        if (c->tunnelRetries < 3) {
            ++c->tunnelRetries;
            c->triedNodes.clear();
            int ni = pickNode(c);
            if (ni >= 0) {
                emit logMessage(QString("隧道在响应前断开，重连 %1/3: %2").arg(c->tunnelRetries).arg(c->host));
                connectViaNode(id, ni);
                return;
            }
        }
        if (m_siteOverrides.value(siteKeyForHost(c->host)) == "node") {
            closeConn(id, true, "节点隧道多次断开");
            return;
        }
        emit logMessage(QString("节点隧道多次断开，切换直连: %1").arg(c->host));
        connectDirect(id);
        return;
    }
    closeConn(id, false, "远端关闭");
}

/* ===================== 任天堂香港官网：节点 + 直连双路竞速 ===================== */

bool ProxyServer::isNintendoHost(const QString &host) const
{
    QString h = host.trimmed().toLower();
    while (h.endsWith('.'))
        h.chop(1);
    static const char *const suffixes[] = {
        "nintendo.com", "nintendo.com.hk", "nintendo.net",
        "nintendo.co.jp", "nintendo.hk", "i3.ytimg.com"
    };
    for (const char *suf : suffixes) {
        QString d = QString::fromLatin1(suf);
        if (h == d || h.endsWith("." + d))
            return true;
    }
    return false;
}

bool ProxyServer::isGithubHost(const QString &host) const
{
    QString h = host.trimmed().toLower();
    while (h.endsWith('.'))
        h.chop(1);
    static const char *const suffixes[] = {
        "github.com", "githubusercontent.com", "githubassets.com", "github.io"
    };
    for (const char *suf : suffixes) {
        QString d = QString::fromLatin1(suf);
        if (h == d || h.endsWith("." + d))
            return true;
    }
    return false;
}

QString ProxyServer::siteKeyForHost(const QString &host) const
{
    if (isNintendoHost(host))
        return QStringLiteral("nintendo");
    if (isGithubHost(host))
        return QStringLiteral("github");
    return QStringLiteral("default");
}

void ProxyServer::startNintendoRace(int id)
{
    Conn *c = m_conns.value(id);
    if (!c)
        return;
    int nodeIdx = pickNode(c);
    if (nodeIdx < 0) {
        connectDirect(id);
        return;
    }

    c->raceMode = true;
    c->raceDecided = false;
    c->raceDirectStarted = false;
    const int round = ++c->raceRound;
    c->racePending = 2;              // 1 个节点候选 + 1 个直连候选
    c->connected = true;
    c->tunnelEstablished = true;
    c->nodeName = "双路竞速";

    /* 先回复浏览器 200，让它立刻发送 TLS ClientHello；后续数据在竞速期间双发/缓存 */
    if (c->client) {
        c->client->write("HTTP/1.1 200 Connection Established\r\n"
                         "Proxy-agent: SpeedQt/4.0\r\n\r\n");
        c->client->flush();
    }

    /* 兜底超时：客户端已发数据但 8 秒内两路都没有任何回包，避免无限等待 */
    QTimer::singleShot(8000, this, [this, id, round]() {
        Conn *cc = m_conns.value(id);
        if (!cc || !cc->raceMode || cc->raceDecided || cc->raceRound != round)
            return;
        if (!cc->replayBuf.isEmpty()) {
            emit logMessage(QString("任天堂双路竞速 8 秒无回包，改为纯直连重试: %1").arg(cc->host));
            fallbackRaceToDirect(id, round);
        }
    });

    startRaceNode(id, nodeIdx, round);

    /* 仅给节点 150ms 先发优势；真正选路由测速结果（稳定吞吐中位数）决定，
     * 未测速时避免节点仅凭低延迟抢先、却以较低持续速度拖慢整条连接。 */
    QTimer::singleShot(150, this, [this, id, round]() {
        Conn *cc = m_conns.value(id);
        if (!cc || !cc->raceMode || cc->raceDecided || cc->raceRound != round)
            return;
        if (!cc->raceDirectStarted)
            startRaceDirect(id, round);
    });
}

void ProxyServer::startRaceNode(int id, int nodeIndex, int round)
{
    Conn *c = m_conns.value(id);
    if (!c || nodeIndex < 0 || nodeIndex >= m_nodes.size())
        return;
    Node nd = m_nodes.at(nodeIndex);
    QString nodeName = nd.name.isEmpty() ? nd.host : nd.name;

    Socks5Connector *sc = Socks5Connector::connectTo(nd.host, nd.port, nd.user, nd.pass,
                                                      c->host, c->port, this);
    c->raceNodeConn = sc;

    connect(sc, &Socks5Connector::ready, this, [this, id, round, nodeName](QTcpSocket *sock, const QByteArray &early) {
        Conn *cc = m_conns.value(id);
        if (!cc || !cc->raceMode || cc->raceDecided || cc->raceRound != round) {
            sock->disconnect(this);
            sock->abort();
            sock->deleteLater();
            return;
        }
        cc->raceNodeConn = nullptr;
        if (cc->racePending > 0)
            --cc->racePending;
        addRaceCandidate(id, sock, nodeName, round, early);
    });

    connect(sc, &Socks5Connector::failed, this, [this, id, round, nodeName](const QString &reason) {
        Q_UNUSED(nodeName);
        Q_UNUSED(reason);
        Conn *cc = m_conns.value(id);
        if (!cc || !cc->raceMode || cc->raceDecided || cc->raceRound != round)
            return;
        cc->raceNodeConn = nullptr;
        if (cc->racePending > 0)
            --cc->racePending;
        /* 节点握手失败时不等待，立刻让直连候选上 */
        if (!cc->raceDirectStarted)
            startRaceDirect(id, round);
        checkRaceFailure(id, round);
    });
}

void ProxyServer::startRaceDirect(int id, int round)
{
    Conn *c = m_conns.value(id);
    if (!c || !c->raceMode || c->raceDecided || c->raceRound != round || c->raceDirectStarted)
        return;
    c->raceDirectStarted = true;

    QTcpSocket *ds = new QTcpSocket(this);
    c->raceDirectSock = ds;

    connect(ds, &QTcpSocket::connected, this, [this, id, round, ds]() {
        Conn *cc = m_conns.value(id);
        if (!cc || cc->raceRound != round || cc->raceDecided) {
            ds->disconnect(this);
            ds->abort();
            ds->deleteLater();
            return;
        }
        if (cc->raceDirectSock == ds)
            cc->raceDirectSock = nullptr;
        if (cc->racePending > 0)
            --cc->racePending;
        addRaceCandidate(id, ds, QStringLiteral("直连"), round, QByteArray());
    });

    connect(ds, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, [this, id, round, ds](QAbstractSocket::SocketError) {
        Conn *cc = m_conns.value(id);
        if (!cc || cc->raceRound != round || cc->raceDecided)
            return;
        if (cc->raceSocks.contains(ds))
            return;                  // 已接通后的错误由 onRaceClosed 统一处理
        if (cc->raceDirectSock == ds) {
            cc->raceDirectSock = nullptr;
            if (cc->racePending > 0)
                --cc->racePending;
            ds->disconnect(this);
            ds->abort();
            ds->deleteLater();
            checkRaceFailure(id, round);
        }
    });

    ds->connectToHost(c->host, c->port);
}

void ProxyServer::addRaceCandidate(int id, QTcpSocket *sock, const QString &name,
                                   int round, const QByteArray &earlyData)
{
    Conn *c = m_conns.value(id);
    if (!c || !c->raceMode || c->raceDecided || c->raceRound != round) {
        if (sock) {
            sock->disconnect(this);
            sock->abort();
            sock->deleteLater();
        }
        return;
    }

    sock->setParent(this);
    c->raceSocks.insert(sock, name);
    connect(sock, &QTcpSocket::readyRead, this, [this, id, sock]() { onRaceData(id, sock); });
    connect(sock, &QTcpSocket::disconnected, this, [this, id, sock]() { onRaceClosed(id, sock); });

    if (!earlyData.isEmpty()) {
        onRaceData(id, sock, earlyData);
        return;
    }
    if (!c->replayBuf.isEmpty()) {
        sock->write(c->replayBuf);
        sock->flush();
    }
    if (sock->bytesAvailable() > 0)
        onRaceData(id, sock);
}

void ProxyServer::onRaceData(int id, QTcpSocket *sock, const QByteArray &firstData)
{
    Conn *c = m_conns.value(id);
    if (!c || !c->raceMode || c->raceDecided || !c->raceSocks.contains(sock))
        return;
    QString name = c->raceSocks.value(sock);
    QByteArray d = firstData;
    if (d.isEmpty())
        d = sock->readAll();
    if (d.isEmpty())
        return;
    finishRace(id, sock, name, d);
}

void ProxyServer::onRaceClosed(int id, QTcpSocket *sock)
{
    Conn *c = m_conns.value(id);
    if (!c || !c->raceMode || c->raceDecided || !c->raceSocks.contains(sock))
        return;
    c->raceSocks.remove(sock);
    sock->disconnect(this);
    sock->abort();
    sock->deleteLater();
    checkRaceFailure(id, c->raceRound);
}

void ProxyServer::finishRace(int id, QTcpSocket *winner, const QString &name,
                             const QByteArray &firstData)
{
    Conn *c = m_conns.value(id);
    if (!c || !winner || c->raceDecided)
        return;

    c->raceDecided = true;
    c->raceMode = false;
    c->nodeName = name;
    c->up = winner;
    c->raceSocks.remove(winner);

    /* 立刻释放落败路径，避免继续占用带宽/节点连接 */
    const QList<QTcpSocket *> losers = c->raceSocks.keys();
    c->raceSocks.clear();
    for (QTcpSocket *s : losers) {
        s->disconnect(this);
        s->abort();
        s->deleteLater();
    }
    if (c->raceNodeConn) {
        c->raceNodeConn->abort();
        c->raceNodeConn = nullptr;
    }
    if (c->raceDirectSock) {
        c->raceDirectSock->disconnect(this);
        c->raceDirectSock->abort();
        c->raceDirectSock->deleteLater();
        c->raceDirectSock = nullptr;
    }

    winner->disconnect(this);
    winner->setParent(this);
    connect(winner, &QTcpSocket::readyRead, this, [this, id]() { onUpstreamData(id); });
    connect(winner, &QTcpSocket::disconnected, this, [this, id]() { onUpstreamDisconnected(id); });

    c->gotUpData = true;
    c->replayBuf.clear();

    if (c->client) {
        c->client->write(firstData);
        c->client->flush();
    }
    c->downBytes += (quint64)firstData.size();
    m_bytesDown += (quint64)firstData.size();

    emit connectionOpened(id, c->host, c->port, name, c->type);
}

void ProxyServer::fallbackRaceToDirect(int id, int round)
{
    Conn *c = m_conns.value(id);
    if (!c || !c->raceMode || c->raceDecided || c->raceRound != round)
        return;

    /* 若直连候选已经接通（只是还没回包），直接把它提升为正式上游继续等，不要打断已发送的 TLS 握手 */
    QTcpSocket *directSock = nullptr;
    for (auto it = c->raceSocks.constBegin(); it != c->raceSocks.constEnd(); ++it) {
        if (it.value() == QStringLiteral("直连")) {
            directSock = it.key();
            break;
        }
    }

    c->raceMode = false;
    c->raceDecided = true;
    c->raceDirectStarted = false;
    const QList<QTcpSocket *> socks = c->raceSocks.keys();
    c->raceSocks.clear();
    for (QTcpSocket *s : socks) {
        if (s == directSock)
            continue;
        s->disconnect(this);
        s->abort();
        s->deleteLater();
    }
    if (c->raceNodeConn) {
        c->raceNodeConn->abort();
        c->raceNodeConn = nullptr;
    }
    if (c->raceDirectSock) {
        c->raceDirectSock->disconnect(this);
        c->raceDirectSock->abort();
        c->raceDirectSock->deleteLater();
        c->raceDirectSock = nullptr;
    }

    if (directSock) {
        directSock->disconnect(this);
        directSock->setParent(this);
        connect(directSock, &QTcpSocket::readyRead, this, [this, id]() { onUpstreamData(id); });
        connect(directSock, &QTcpSocket::disconnected, this, [this, id]() { onUpstreamDisconnected(id); });
        c->up = directSock;
        c->connected = true;
        c->nodeName = QStringLiteral("直连");
        emit logMessage(QString("任天堂双路竞速超时，改由已建立的直连继续: %1").arg(c->host));
        emit connectionOpened(id, c->host, c->port, c->nodeName, c->type);
        /* 给已提升的直连一个响应看门狗（复用 establish 的 8 秒逻辑由 connectDirect 负责，这里再兜底 10 秒） */
        const quint64 gen = ++c->respGen;
        QTimer::singleShot(10000, this, [this, id, gen, directSock]() {
            Conn *cc = m_conns.value(id);
            if (!cc || cc->respGen != gen || cc->gotUpData || cc->up != directSock || cc->nodeName != "直连")
                return;
            QTcpSocket *old = cc->up;
            cc->up = nullptr;
            cc->connected = false;
            old->disconnect(this);
            old->abort();
            old->deleteLater();
            if (cc->directStalls < 1) {
                ++cc->directStalls;
                emit logMessage(QString("直连 10 秒无回包，重试一次: %1").arg(cc->host));
                connectDirect(id);
            } else {
                closeConn(id, true, "直连响应超时");
            }
        });
        return;
    }

    /* 没有可提升的直连候选：重启一次纯直连，重放已缓存的客户端数据 */
    if (c->raceRestarts >= 2) {
        closeConn(id, true, "节点与直连均不可用");
        return;
    }
    ++c->raceRestarts;
    c->connected = false;
    c->nodeName = QStringLiteral("直连");
    emit logMessage(QString("任天堂双路竞速均失败，切换直连重试 %1/2: %2").arg(c->raceRestarts).arg(c->host));
    /* tunnelEstablished 已为 true（已回过 200），connectDirect -> establish 会重放 replayBuf */
    connectDirect(id);
}

void ProxyServer::checkRaceFailure(int id, int round)
{
    Conn *c = m_conns.value(id);
    if (!c || !c->raceMode || c->raceDecided || c->raceRound != round)
        return;
    if (c->raceSocks.isEmpty() && c->racePending <= 0) {
        emit logMessage(QString("任天堂双路竞速均失败，尝试直连重试: %1").arg(c->host));
        fallbackRaceToDirect(id, round);
    }
}

void ProxyServer::refuse(int id, const QString &err)
{
    Conn *c = m_conns.value(id);
    if (!c)
        return;
    c->refused = true;
    if (c->client && c->client->state() == QAbstractSocket::ConnectedState) {
        QByteArray body = err.toUtf8();
        c->client->write("HTTP/1.1 400 Bad Request\r\n"
                         "Content-Type: text/plain; charset=utf-8\r\n"
                         "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                         "Connection: close\r\n\r\n" + body);
        c->client->flush();
        c->client->waitForBytesWritten(200);
    }
    closeConn(id, true, err);
}

void ProxyServer::closeConn(int id, bool error, const QString &reason)
{
    Conn *c = m_conns.take(id);
    if (!c)
        return;
    if (error)
        ++m_failed;

    bool wasConnected = c->connected;

    if (c->client) {
        c->client->disconnect(this);
        if (c->client->state() == QAbstractSocket::ConnectedState) {
            if (!wasConnected && error && !c->refused && !c->tunnelEstablished) {
                QByteArray body = reason.toUtf8();
                c->client->write("HTTP/1.1 502 Bad Gateway\r\n"
                                 "Content-Type: text/plain; charset=utf-8\r\n"
                                 "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                                 "Connection: close\r\n\r\n" + body);
                c->client->flush();
                c->client->waitForBytesWritten(200);
            }
            if (c->client->bytesToWrite() > 0)
                c->client->waitForBytesWritten(500);
            c->client->disconnectFromHost();
        }
        c->client->deleteLater();
    }
    if (c->up) {
        c->up->disconnect(this);
        c->up->abort();
        c->up->deleteLater();
    }
    if (c->raceNodeConn) {
        c->raceNodeConn->abort();
        c->raceNodeConn = nullptr;
    }
    if (c->raceDirectSock) {
        c->raceDirectSock->disconnect(this);
        c->raceDirectSock->abort();
        c->raceDirectSock->deleteLater();
        c->raceDirectSock = nullptr;
    }
    const QList<QTcpSocket *> raceSocks = c->raceSocks.keys();
    for (QTcpSocket *s : raceSocks) {
        s->disconnect(this);
        s->abort();
        s->deleteLater();
    }
    c->raceSocks.clear();

    quint64 upBytes = c->upBytes;
    quint64 downBytes = c->downBytes;
    emit connectionClosed(id, wasConnected ? 2 : 1, upBytes, downBytes, !error, reason);
    delete c;
}

bool ProxyServer::domainMatched(const QString &host) const
{
    QString h = host.trimmed().toLower();
    while (h.endsWith('.'))
        h.chop(1);
    if (h.isEmpty())
        return false;
    if (h == "localhost" || h == "127.0.0.1" || h == "::1")
        return false;
    /* 空列表 = 全部走代理 */
    if (m_domains.isEmpty())
        return true;
    for (const QString &raw : m_domains) {
        QString d = raw.trimmed().toLower();
        while (d.endsWith('.'))
            d.chop(1);
        if (d.startsWith("*."))
            d = d.mid(2);
        if (d.isEmpty())
            continue;
        if (h == d || h.endsWith("." + d))
            return true;
    }
    return false;
}