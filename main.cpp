#include "dialog.h"
#include "appconfig.h"
#include "proxyserver.h"
#include "speedtest.h"
#include <QApplication>
#include <QNetworkProxy>
#include <QNetworkProxyFactory>
#include <QStringList>
#include <QFile>
#include <QDir>
#include <QTemporaryFile>
#include <QTextStream>
#include <QTimer>
#include <QCoreApplication>
#include <QTextCodec>
#include <cstdio>

static int runSpeedTestCli(QApplication &a, const QString &urlArg)
{
    const QString base = QCoreApplication::applicationDirPath();
    QDir appDir(base);
    /* 清理旧版本可能遗留的结果文件或上次异常退出的临时文件 */
    for (const QString &name : appDir.entryList(QStringList() << "speedtest_result.txt" << "speedtest_tmp_*.txt", QDir::Files))
        QFile::remove(appDir.filePath(name));

    AppConfig cfg = AppConfig::load(base + "/speed_config.json");
    QList<SpeedTester::SiteTarget> sites;
    SpeedTester::SiteTarget nt;
    nt.key = "nintendo"; nt.name = "任天堂香港";
    nt.url = cfg.speedTestUrlNintendo.isEmpty() ? cfg.speedTestUrl : cfg.speedTestUrlNintendo;
    SpeedTester::SiteTarget gh;
    gh.key = "github"; gh.name = "GitHub"; gh.url = cfg.speedTestUrlGithub;
    if (!urlArg.trimmed().isEmpty()) {
        const QString u = urlArg.trimmed().toLower();
        if (u.contains("github"))
            nt.key = "github";
        else if (u.contains("nintendo") || u.contains("ytimg"))
            nt.key = "nintendo";
        else
            nt.key = "default";
        nt.name = "自定义"; nt.url = urlArg.trimmed();
        sites.append(nt);
    } else {
        sites.append(nt);
        sites.append(gh);
    }

    QList<ProxyServer::Node> nodes;
    for (const ProxyNode &n : cfg.nodes) {
        if (!n.enabled)
            continue;
        ProxyServer::Node pn;
        pn.name = n.name;
        pn.host = n.host;
        pn.port = n.port;
        pn.user = n.user;
        pn.pass = n.pass;
        nodes.append(pn);
    }

    ProxyServer proxy;
    proxy.setNodes(nodes, cfg.activeNode);
    proxy.setDomains(cfg.domains);
    proxy.setSiteRoute("nintendo", "auto");
    proxy.setSiteRoute("github", "auto");

    /* 测速过程中只写临时报告，进程结束前删除，不在程序目录留下垃圾文件 */
    QTemporaryFile report(appDir.filePath("speedtest_tmp_XXXXXX.txt"));
    report.setAutoRemove(true);
    if (!report.open()) {
        QTextStream err(stdout);
        err << "TEMP_REPORT_OPEN_FAILED\n";
        err.flush();
        return 1;
    }
    QTextStream ts(&report);
    QTextStream console(stdout);
    auto emitLine = [&ts, &console](const QString &line) {
        ts << line << "\n";
        ts.flush();
        console << line << "\n";
        console.flush();
    };

    for (const auto &s : sites)
        emitLine(QString("SITE %1 %2 %3").arg(s.key, s.name, s.url));
    emitLine(QString("PROXY=127.0.0.1:%1").arg(cfg.localProxyPort));

    QString err;
    if (!proxy.start((quint16)cfg.localProxyPort, &err)) {
        emitLine("PROXY_START_FAILED=" + err);
        report.close();
        report.remove();
        QFile::remove(base + "/speedtest_result.txt");
        return 1;
    }

    QObject::connect(&proxy, &ProxyServer::logMessage, &a,
                     [&emitLine](const QString &m) { emitLine("LOG " + m); });

    SpeedTester tester;
    QObject::connect(&tester, &SpeedTester::phaseStarted, &a,
                     [&emitLine, &proxy](const QString &site, const QString &phase, int round, int rounds, const QString &desc) {
        if (phase == "proxy")
            proxy.setSiteOverride(site, "node");
        emitLine(QString("START %1 %2 %3/%4 %5").arg(site, phase).arg(round).arg(rounds).arg(desc));
    });
    QObject::connect(&tester, &SpeedTester::phaseFinished, &a,
                     [&emitLine](const QString &site, const QString &phase, const SpeedTester::Result &r) {
        emitLine(QString("RESULT %1 %2 ok=%3 stable_kBps=%4 min_kBps=%5 max_kBps=%6 rounds=%7/%8 bytes=%9 ms=%10 ttfb=%11 err=%12")
                 .arg(site, phase)
                 .arg(r.ok ? 1 : 0)
                 .arg(r.bytesPerSec / 1024.0, 0, 'f', 1)
                 .arg(r.minBytesPerSec / 1024.0, 0, 'f', 1)
                 .arg(r.maxBytesPerSec / 1024.0, 0, 'f', 1)
                 .arg(r.roundsOk).arg(r.roundsTotal)
                 .arg(r.bytes).arg(r.elapsedMs).arg(r.firstByteMs)
                 .arg(r.error));
    });
    QObject::connect(&tester, &SpeedTester::siteFinished, &a,
                     [&emitLine, &proxy](const QString &site, const SpeedTester::Result &d, const SpeedTester::Result &p) {
        proxy.setSiteOverride(site, QString());
        if (d.ok && p.ok && d.bytesPerSec > 0) {
            double ratio = p.bytesPerSec / d.bytesPerSec;
            double shown = qRound(ratio * 100.0) / 100.0;
            emitLine(QString("SUMMARY site=%1 verdict=%2 ratio=%3 direct_kBps=%4 proxy_kBps=%5")
                     .arg(site)
                     .arg(shown > 1.0 ? "GREEN_UP" : "RED_DOWN")
                     .arg(shown, 0, 'f', 2)
                     .arg(d.bytesPerSec / 1024.0, 0, 'f', 1)
                     .arg(p.bytesPerSec / 1024.0, 0, 'f', 1));
        } else if (!d.ok && p.ok) {
            emitLine(QString("SUMMARY site=%1 verdict=GREEN_UP_ONLY ratio=0.00 direct_kBps=0 proxy_kBps=%2")
                     .arg(site).arg(p.bytesPerSec / 1024.0, 0, 'f', 1));
        } else {
            emitLine(QString("SUMMARY site=%1 verdict=RED_FAIL ratio=0.00 direct_kBps=0 proxy_kBps=0").arg(site));
        }
    });
    QObject::connect(&tester, &SpeedTester::allFinished, &a, [&a, &proxy, &emitLine]() {
        emitLine("ALL_DONE");
        proxy.stop();
        a.quit();
    });
    QTimer::singleShot(150000, &a, [&a, &proxy, &emitLine]() {
        emitLine("TIMEOUT_GLOBAL");
        proxy.stop();
        a.exit(2);
    });

    tester.start(sites, (quint16)cfg.localProxyPort, 3, 5000);
    int rc = a.exec();
    proxy.stop();
    report.close();
    report.remove();
    QFile::remove(base + "/speedtest_result.txt");
    return rc;
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("SpeedQt");
    a.setOrganizationName("GitHubSpeedQt");
    /* 关键：禁止 Qt 自己读取 Windows 系统代理。否则本程序开启“全局代理”把系统代理指向 127.0.0.1 后，
     * 程序内部向上游建立的 QTcpSocket 也会被 Qt 套上同一个系统代理，形成“自己连自己”的死循环。
     * 这里关掉后，本程序自己的上游连接只走代码里明确指定的 SOCKS5 节点或直连。 */
    QNetworkProxyFactory::setUseSystemConfiguration(false);
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::NoProxy));

    const QStringList args = a.arguments();
    int sidx = args.indexOf("--speedtest");
    if (sidx >= 0) {
        QString url;
        if (sidx + 1 < args.size())
            url = args.at(sidx + 1);
        return runSpeedTestCli(a, url);
    }

    Dialog w;
    w.show();

    int idx = args.indexOf("--selftest");
    if (idx >= 0) {
        int secs = 20;
        if (idx + 1 < args.size()) {
            bool ok = false;
            int v = args.at(idx + 1).toInt(&ok);
            if (ok && v > 0)
                secs = v;
        }
        w.autoStartForTest(secs);
    }

    return a.exec();
}