#include "speedtest.h"
#include <QNetworkProxy>
#include <QNetworkRequest>
#include <QUrl>

SpeedTester::SpeedTester(QObject *parent) : QObject(parent)
{
    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        m_timedOut = true;
        finishPhase(false, QString());
    });
}

void SpeedTester::abort()
{
    m_active = false;
    m_timer->stop();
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

void SpeedTester::start(const QString &url, quint16 localProxyPort)
{
    abort();
    m_url = url;
    m_proxyPort = localProxyPort;
    m_phase = "direct";
    startPhase("direct");
}

void SpeedTester::startPhase(const QString &phase)
{
    m_phase = phase;
    m_bytes = 0;
    m_firstByteMs = -1;
    m_timedOut = false;
    m_active = true;

    m_nam = new QNetworkAccessManager(this);
    if (phase == "proxy") {
        m_nam->setProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", m_proxyPort));
        emit phaseStarted(phase, QString("经本地代理 127.0.0.1:%1 下载（限时 15 秒）").arg(m_proxyPort));
    } else {
        m_nam->setProxy(QNetworkProxy(QNetworkProxy::NoProxy));
        emit phaseStarted(phase, QString("直连下载（限时 15 秒）"));
    }

    QUrl qurl(m_url);
    if (!qurl.isValid() || qurl.scheme().isEmpty()) {
        finishPhase(true, "测速地址格式无效");
        return;
    }
    QNetworkRequest req(qurl);
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    req.setHeader(QNetworkRequest::UserAgentHeader, "SpeedQt/5.0");

    m_clock.restart();
    m_timer->start(15000);
    m_reply = m_nam->get(req);

    connect(m_reply, &QNetworkReply::readyRead, this, [this]() {
        if (!m_reply)
            return;
        QByteArray d = m_reply->readAll();
        if (!d.isEmpty() && m_firstByteMs < 0)
            m_firstByteMs = (int)m_clock.elapsed();
        m_bytes += d.size();
        if (!d.isEmpty())
            emit progress(m_bytes, (int)m_clock.elapsed(), m_firstByteMs >= 0);
    });

    connect(m_reply, &QNetworkReply::finished, this, [this]() {
        if (!m_active || !m_reply)
            return;
        QByteArray d = m_reply->readAll();
        if (!d.isEmpty() && m_firstByteMs < 0)
            m_firstByteMs = (int)m_clock.elapsed();
        m_bytes += d.size();
        QString err;
        if (m_reply->error() != QNetworkReply::NoError)
            err = m_reply->errorString();
        finishPhase(false, err);
    });

}

void SpeedTester::finishPhase(bool forceError, const QString &errText)
{
    if (!m_active)
        return;
    m_active = false;
    m_timer->stop();

    Result r;
    r.bytes = m_bytes;
    r.elapsedMs = qMax(1, (int)m_clock.elapsed());
    r.firstByteMs = m_firstByteMs;
    r.ok = (m_bytes > 0) && !forceError;
    r.bytesPerSec = (double)m_bytes * 1000.0 / (double)r.elapsedMs;
    if (!r.ok) {
        if (!errText.isEmpty())
            r.error = errText;
        else if (m_bytes <= 0)
            r.error = "15 秒内未收到数据";
        else
            r.error = "测速失败";
    } else if (!errText.isEmpty()) {
        r.error = errText;
    }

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

    QString phase = m_phase;
    emit phaseFinished(phase, r);

    if (phase == "direct") {
        m_phase = "proxy";
        QTimer::singleShot(300, this, [this]() { startPhase("proxy"); });
    } else {
        emit allFinished();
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