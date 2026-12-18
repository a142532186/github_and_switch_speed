#include "speedtest.h"
#include <QNetworkProxy>
#include <QNetworkRequest>
#include <QUrl>
#include <QHostAddress>
#include <algorithm>

SpeedTester::SpeedTester(QObject *parent) : QObject(parent)
{
    m_roundTimer = new QTimer(this);
    m_roundTimer->setSingleShot(true);
    connect(m_roundTimer, &QTimer::timeout, this, [this]() { endRound(); });
    m_setupTimer = new QTimer(this);
    m_setupTimer->setSingleShot(true);
    connect(m_setupTimer, &QTimer::timeout, this, [this]() {
        if (!m_active || m_roundFinishing || m_transferStarted)
            return;
        m_roundErrors.append(QStringLiteral("连接/首字节超时"));
        endRound();
    });
}

void SpeedTester::abort()
{
    ++m_gen;
    m_active = false;
    if (m_roundTimer)
        m_roundTimer->stop();
    if (m_setupTimer)
        m_setupTimer->stop();
    m_roundFinishing = false;
    m_transferStarted = false;
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    if (m_nam) {
        m_nam->deleteLater();
        m_nam = nullptr;
    }
}

void SpeedTester::start(const QList<SiteTarget> &sites, quint16 localProxyPort,
                        int rounds, int roundMs)
{
    abort();
    m_sites = sites;
    m_proxyPort = localProxyPort;
    m_rounds = qMax(1, rounds);
    m_roundMs = qMax(1000, roundMs);
    m_siteIndex = 0;
    m_phaseIndex = 0;
    m_directResult = Result();
    m_proxyResult = Result();
    if (m_sites.isEmpty()) {
        emit allFinished();
        return;
    }
    m_active = true;
    startSite();
}

void SpeedTester::startSite()
{
    if (!m_active)
        return;
    if (m_siteIndex >= m_sites.size()) {
        m_active = false;
        emit allFinished();
        return;
    }
    const SiteTarget &t = m_sites.at(m_siteIndex);
    m_siteKey = t.key;
    m_phaseIndex = 0;
    m_directResult = Result();
    m_proxyResult = Result();
    emit siteStarted(t.key, t.name, t.url);
    startPhase();
}

void SpeedTester::startPhase()
{
    if (!m_active)
        return;
    const SiteTarget &t = m_sites.at(m_siteIndex);
    m_phase = (m_phaseIndex == 0) ? "direct" : "proxy";
    m_phaseBytes = 0;
    m_phaseClock.restart();
    m_roundSpeeds.clear();
    m_roundTtfbs.clear();
    m_roundErrors.clear();
    startRound(0);
}

void SpeedTester::startRound(int round)
{
    if (!m_active)
        return;
    releaseRoundObjects();
    m_roundIndex = round;
    m_roundBytes = 0;
    m_roundFirstByteMs = -1;
    m_roundFinishing = false;
    m_transferStarted = false;
    const int gen = ++m_gen;

    m_nam = new QNetworkAccessManager(this);
    if (m_phase == "proxy")
        m_nam->setProxy(QNetworkProxy(QNetworkProxy::HttpProxy, QStringLiteral("127.0.0.1"), m_proxyPort));
    else
        m_nam->setProxy(QNetworkProxy(QNetworkProxy::NoProxy));

    const SiteTarget &t = m_sites.at(m_siteIndex);
    emit phaseStarted(t.key, m_phase, round + 1, m_rounds,
                      m_phase == "proxy"
                      ? QString("经本地代理 127.0.0.1:%1 持续下载").arg(m_proxyPort)
                      : QString("直连持续下载"));

    m_roundClock.restart();
    /* 每轮先给连接建立/重试/首字节最多 10 秒宽限（覆盖代理内部最多 3 次尝试）；收到首字节后才开始计 roundMs 稳态下载窗口，
     * 这样偶尔的 TLS/节点握手慢不会吞掉测量时间，首字节延迟单独以 ttfb 统计。 */
    m_setupTimer->start(10000);
    sendRequest(gen);
}

void SpeedTester::sendRequest(int gen)
{
    if (!m_active || gen != m_gen || !m_nam)
        return;
    const SiteTarget &t = m_sites.at(m_siteIndex);
    QUrl qurl(t.url);
    if (!qurl.isValid() || qurl.scheme().isEmpty()) {
        m_roundErrors.append("测速地址格式无效");
        m_roundTimer->stop();
        endRound();
        return;
    }
    QNetworkRequest req(qurl);
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    req.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    req.setAttribute(QNetworkRequest::CacheSaveControlAttribute, false);
    req.setHeader(QNetworkRequest::UserAgentHeader, "SpeedQt/7.0");
    req.setRawHeader("Cache-Control", "no-cache");
    /* 禁止 gzip 透明压缩，保证统计到的是真实网络传输字节数，避免压缩比虚增测速结果 */
    req.setRawHeader("Accept-Encoding", "identity");

    m_reply = m_nam->get(req);
    QNetworkReply *reply = m_reply;

    connect(reply, &QNetworkReply::readyRead, this, [this, gen, reply]() {
        if (!m_active || gen != m_gen || m_reply != reply)
            return;
        QByteArray d = reply->readAll();
        if (d.isEmpty())
            return;
        noteFirstByte();
        m_roundBytes += d.size();
        m_phaseBytes += d.size();
        emit progress(m_siteKey, m_phase, m_roundIndex + 1, m_rounds,
                      m_roundBytes, m_phaseBytes, (int)m_roundClock.elapsed(),
                      m_roundFirstByteMs >= 0);
    });

    connect(reply, &QNetworkReply::finished, this, [this, gen, reply]() {
        if (!m_active || gen != m_gen || m_reply != reply)
            return;
        QByteArray d = reply->readAll();
        if (!d.isEmpty()) {
            noteFirstByte();
            m_roundBytes += d.size();
            m_phaseBytes += d.size();
        }
        const QNetworkReply::NetworkError err = reply->error();
        const QString es = reply->errorString();
        m_reply = nullptr;
        reply->disconnect(this);
        reply->deleteLater();

        if (err != QNetworkReply::NoError) {
            if (m_roundErrors.size() < 6)
                m_roundErrors.append(es);
        }
        if (m_transferStarted && m_transferClock.elapsed() >= m_roundMs - 120) {
            endRound();
            return;
        }
        /* 文件提前下载完：短间隔后继续下一轮请求，填满本轮时间窗口，测持续稳定吞吐 */
        const int delay = (err == QNetworkReply::NoError) ? 12 : 160;
        QTimer::singleShot(delay, this, [this, gen]() {
            if (m_active && gen == m_gen && !m_roundFinishing)
                sendRequest(gen);
        });
    });
}

void SpeedTester::noteFirstByte()
{
    if (m_transferStarted)
        return;
    m_transferStarted = true;
    m_roundFirstByteMs = (int)m_roundClock.elapsed();
    m_setupTimer->stop();
    m_transferClock.restart();
    m_roundTimer->start(m_roundMs);
}

void SpeedTester::releaseRoundObjects()
{
    if (m_reply) {
        m_reply->disconnect(this);
        if (m_reply->isRunning())
            m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    if (m_nam) {
        m_nam->deleteLater();
        m_nam = nullptr;
    }
}

void SpeedTester::endRound()
{
    if (!m_active || m_roundFinishing)
        return;
    m_roundFinishing = true;
    m_roundTimer->stop();
    m_setupTimer->stop();
    ++m_gen;                          // 屏蔽旧回复/旧定时器回调
    releaseRoundObjects();

    const int elapsed = qMax(1, (int)(m_transferStarted ? m_transferClock.elapsed()
                                                        : m_roundClock.elapsed()));
    if (m_roundBytes > 0) {
        const double bps = (double)m_roundBytes * 1000.0 / (double)elapsed;
        m_roundSpeeds.append(bps);
        if (m_roundFirstByteMs >= 0)
            m_roundTtfbs.append(m_roundFirstByteMs);
    } else if (m_roundErrors.isEmpty()) {
        m_roundErrors.append(QString("本轮 %1 秒未收到数据").arg(m_roundMs / 1000.0, 0, 'f', 1));
    }
    m_transferStarted = false;
    m_roundFinishing = false;

    if (m_roundIndex + 1 < m_rounds) {
        const int nextRound = m_roundIndex + 1;
        QTimer::singleShot(80, this, [this, nextRound]() {
            if (m_active)
                startRound(nextRound);
        });
    } else {
        finishPhase();
    }
}

void SpeedTester::finishPhase()
{
    if (!m_active)
        return;
    Result r;
    r.roundsTotal = m_rounds;
    r.roundsOk = m_roundSpeeds.size();
    r.bytes = m_phaseBytes;
    r.elapsedMs = qMax(1, (int)m_phaseClock.elapsed());
    r.ok = !m_roundSpeeds.isEmpty();
    if (r.ok) {
        QVector<double> speeds = m_roundSpeeds;
        std::sort(speeds.begin(), speeds.end());
        const int n = speeds.size();
        r.bytesPerSec = (n % 2 == 1) ? speeds.at(n / 2)
                                     : (speeds.at(n / 2 - 1) + speeds.at(n / 2)) / 2.0;
        r.minBytesPerSec = speeds.first();
        r.maxBytesPerSec = speeds.last();
        if (!m_roundTtfbs.isEmpty()) {
            QVector<int> t = m_roundTtfbs;
            std::sort(t.begin(), t.end());
            r.firstByteMs = (t.size() % 2 == 1) ? t.at(t.size() / 2)
                                                : (t.at(t.size() / 2 - 1) + t.at(t.size() / 2)) / 2;
        }
        if (r.roundsOk < m_rounds)
            r.error = QString("仅 %1/%2 轮成功").arg(r.roundsOk).arg(r.roundsTotal);
    } else {
        r.error = m_roundErrors.isEmpty() ? QStringLiteral("未收到数据")
                                          : m_roundErrors.join("; ");
    }

    const QString site = m_siteKey;
    const QString phase = m_phase;
    if (phase == "direct")
        m_directResult = r;
    else
        m_proxyResult = r;
    emit phaseFinished(site, phase, r);

    if (!m_active)
        return;
    if (m_phaseIndex == 0) {
        m_phaseIndex = 1;
        QTimer::singleShot(220, this, [this]() {
            if (m_active)
                startPhase();
        });
    } else {
        emit siteFinished(site, m_directResult, m_proxyResult);
        if (!m_active)
            return;
        ++m_siteIndex;
        QTimer::singleShot(220, this, [this]() {
            if (m_active)
                startSite();
        });
    }
}

/* ============================ NodeLatencyTester ============================ */

NodeLatencyTester::NodeLatencyTester(QObject *parent) : QObject(parent)
{
    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, [this]() { done(false); });
}

void NodeLatencyTester::start(const QList<QPair<QString, quint16> > &targets)
{
    if (m_sock) {
        m_sock->disconnect(this);
        m_sock->abort();
        m_sock->deleteLater();
        m_sock = nullptr;
    }
    m_timer->stop();
    m_targets = targets;
    m_index = 0;
    startNext();
}

void NodeLatencyTester::startNext()
{
    if (m_index >= m_targets.size()) {
        emit finished();
        return;
    }
    QString host = m_targets.at(m_index).first.trimmed();
    quint16 port = m_targets.at(m_index).second;
    if (host.isEmpty() || port == 0) {
        emit latencyResult(m_index, 0, false);
        ++m_index;
        QTimer::singleShot(0, this, &NodeLatencyTester::startNext);
        return;
    }

    m_done = false;
    m_sock = new QTcpSocket(this);
    connect(m_sock, &QTcpSocket::connected, this, [this]() { done(true); });
    connect(m_sock, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, [this](QAbstractSocket::SocketError) { done(false); });
    m_clock.restart();
    m_timer->start(3000);
    m_sock->connectToHost(host, port);
}

void NodeLatencyTester::done(bool ok)
{
    if (m_done)
        return;
    m_done = true;
    m_timer->stop();

    int ms = (int)m_clock.elapsed();
    int idx = m_index;
    if (m_sock) {
        m_sock->disconnect(this);
        m_sock->abort();
        m_sock->deleteLater();
        m_sock = nullptr;
    }
    emit latencyResult(idx, ok ? ms : 0, ok);
    ++m_index;
    QTimer::singleShot(0, this, &NodeLatencyTester::startNext);
}