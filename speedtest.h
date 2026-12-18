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
#include <QVector>
#include <QStringList>

/* 长期稳定下载测速：
 * 对每个站点依次测试“直连”和“经本地代理”两条路径；
 * 每条路径重复 rounds 轮（每轮 roundMs 毫秒持续下载，文件提前完成则自动续下），
 * 取各轮吞吐量的中位数作为稳定值，减少网络瞬时抖动对结论的影响。
 */
class SpeedTester : public QObject
{
    Q_OBJECT
public:
    struct Result
    {
        bool ok = false;
        double bytesPerSec = 0;       // 稳定值（各轮中位数）
        double minBytesPerSec = 0;
        double maxBytesPerSec = 0;
        qint64 bytes = 0;
        int elapsedMs = 0;
        int firstByteMs = -1;         // 各轮首字节中位数
        int roundsOk = 0;
        int roundsTotal = 0;
        QString error;
    };
    struct SiteTarget
    {
        QString key;                  // nintendo / github
        QString name;                 // 显示名称
        QString url;
    };

    explicit SpeedTester(QObject *parent = nullptr);
    void start(const QList<SiteTarget> &sites, quint16 localProxyPort,
               int rounds = 3, int roundMs = 5000);
    void abort();

signals:
    void siteStarted(const QString &site, const QString &name, const QString &url);
    void phaseStarted(const QString &site, const QString &phase, int round, int rounds, const QString &desc);
    void progress(const QString &site, const QString &phase, int round, int rounds,
                  qint64 roundBytes, qint64 phaseBytes, int elapsedMs, bool firstByte);
    void phaseFinished(const QString &site, const QString &phase, const SpeedTester::Result &r);
    void siteFinished(const QString &site, const SpeedTester::Result &direct, const SpeedTester::Result &proxy);
    void allFinished();

private:
    void startSite();
    void startPhase();
    void startRound(int round);
    void sendRequest(int gen);
    void endRound();
    void finishPhase();
    void noteFirstByte();
    void releaseRoundObjects();

    QList<SiteTarget> m_sites;
    int m_siteIndex = 0;
    int m_phaseIndex = 0;             // 0=direct, 1=proxy
    int m_roundIndex = 0;
    int m_rounds = 3;
    int m_roundMs = 5000;             // 每轮稳态下载窗口（首字节省略，单列统计）
    quint16 m_proxyPort = 30912;
    QString m_phase;
    QString m_siteKey;

    QNetworkAccessManager *m_nam = nullptr;
    QNetworkReply *m_reply = nullptr;
    QTimer *m_roundTimer = nullptr;
    QTimer *m_setupTimer = nullptr;
    QElapsedTimer m_roundClock;
    QElapsedTimer m_transferClock;
    QElapsedTimer m_phaseClock;
    bool m_transferStarted = false;

    qint64 m_roundBytes = 0;
    qint64 m_phaseBytes = 0;
    int m_roundFirstByteMs = -1;
    QVector<double> m_roundSpeeds;
    QVector<int> m_roundTtfbs;
    QStringList m_roundErrors;

    Result m_directResult;
    Result m_proxyResult;

    int m_gen = 0;
    bool m_active = false;
    bool m_roundFinishing = false;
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