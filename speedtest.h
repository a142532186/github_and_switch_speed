#ifndef SPEEDTEST_H
#define SPEEDTEST_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QElapsedTimer>
#include <QTcpSocket>
#include <QList>
#include <QPair>

/* 下载测速：先直连下载测试文件，再经本地代理下载同一文件，给出对比结果 */
class SpeedTester : public QObject
{
    Q_OBJECT
public:
    struct Result
    {
        bool ok = false;
        double bytesPerSec = 0;
        qint64 bytes = 0;
        int elapsedMs = 0;
        int firstByteMs = -1;
        QString error;
    };

    explicit SpeedTester(QObject *parent = nullptr);
    void start(const QString &url, quint16 localProxyPort);
    void abort();

signals:
    void phaseStarted(const QString &phase, const QString &desc);
    void phaseFinished(const QString &phase, const SpeedTester::Result &r);
    void progress(qint64 bytes, int elapsedMs, bool firstByte);
    void allFinished();

private:
    void startPhase(const QString &phase);
    void finishPhase(bool forceError, const QString &errText);

    QString m_url;
    quint16 m_proxyPort = 30912;
    QString m_phase;
    QNetworkAccessManager *m_nam = nullptr;
    QNetworkReply *m_reply = nullptr;
    QTimer *m_timer = nullptr;
    QElapsedTimer m_clock;
    qint64 m_bytes = 0;
    int m_firstByteMs = -1;
    bool m_active = false;
    bool m_timedOut = false;
};

/* 节点 TCP 握手延迟测试（逐个串行） */
class NodeLatencyTester : public QObject
{
    Q_OBJECT
public:
    explicit NodeLatencyTester(QObject *parent = nullptr);
    void start(const QList<QPair<QString, quint16> > &targets);

signals:
    void latencyResult(int index, int ms, bool ok);
    void finished();

private:
    void startNext();
    void done(bool ok);

    QList<QPair<QString, quint16> > m_targets;
    int m_index = 0;
    QTcpSocket *m_sock = nullptr;
    QTimer *m_timer = nullptr;
    QElapsedTimer m_clock;
    bool m_done = false;
};

#endif // SPEEDTEST_H