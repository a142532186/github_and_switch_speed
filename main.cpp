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
    const QString url = urlArg.trimmed().isEmpty() ? cfg.speedTestUrl : urlArg.trimmed();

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

    emitLine("URL=" + url);
    emitLine(QString("PROXY=127.0.0.1:%1").arg(cfg.localProxyPort));

    QString err;
    if (!proxy.start((quint16)cfg.localProxyPort, &err)) {
        emitLine("PROXY_START_FAILED=" + err);
        report.close();
        report.remove();
        QFile::remove(base + "/speedtest_result.txt");
        return 1;
    }

    SpeedTester::Result directRes, proxyRes;
    bool haveDirect = false, haveProxy = false;
    SpeedTester tester;
    QObject::connect(&tester, &SpeedTester::phaseStarted, &a,
                     [&emitLine](const QString &phase, const QString &desc) {
        emitLine("START " + phase + " " + desc);
    });
    QObject::connect(&tester, &SpeedTester::phaseFinished, &a,
                     [&emitLine, &directRes, &proxyRes, &haveDirect, &haveProxy](const QString &phase, const SpeedTester::Result &r) {
        if (phase == "direct") { directRes = r; haveDirect = true; }
        else { proxyRes = r; haveProxy = true; }
        emitLine(QString("RESULT %1 ok=%2 kBps=%3 bytes=%4 ms=%5 ttfb=%6 err=%7")
                 .arg(phase)
                 .arg(r.ok ? 1 : 0)
                 .arg(r.bytesPerSec / 1024.0, 0, 'f', 1)
                 .arg(r.bytes)
                 .arg(r.elapsedMs)
                 .arg(r.firstByteMs)
                 .arg(r.error));
    });
    QObject::connect(&tester, &SpeedTester::allFinished, &a, [&a, &proxy, &emitLine, &directRes, &proxyRes, &haveDirect, &haveProxy]() {
        if (haveDirect && haveProxy && directRes.ok && proxyRes.ok && directRes.bytesPerSec > 0) {
            double ratio = proxyRes.bytesPerSec / directRes.bytesPerSec;
            double shownRatio = qRound(ratio * 100.0) / 100.0;
            emitLine(QString("SUMMARY verdict=%1 ratio=%2 direct_kBps=%3 proxy_kBps=%4")
                     .arg(shownRatio >= 1.0 ? "GREEN_UP" : "RED_DOWN")
                     .arg(shownRatio, 0, 'f', 2)
                     .arg(directRes.bytesPerSec / 1024.0, 0, 'f', 1)
                     .arg(proxyRes.bytesPerSec / 1024.0, 0, 'f', 1));
        } else {
            emitLine("SUMMARY verdict=RED_FAIL ratio=0.00 direct_kBps=0 proxy_kBps=0");
        }
        emitLine("ALL_DONE");
        proxy.stop();
        a.quit();
    });
    QTimer::singleShot(40000, &a, [&a, &proxy, &emitLine]() {
        emitLine("TIMEOUT_GLOBAL");
        proxy.stop();
        a.exit(2);
    });

    tester.start(url, (quint16)cfg.localProxyPort);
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