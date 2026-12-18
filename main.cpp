#include "dialog.h"
#include "appconfig.h"
#include "proxyserver.h"
#include "speedtest.h"
#include <QApplication>
#include <QNetworkProxy>
#include <QNetworkProxyFactory>
#include <QStringList>
#include <QFile>
#include <QTextStream>
#include <QTimer>
#include <QCoreApplication>

static int runSpeedTestCli(QApplication &a, const QString &urlArg)
{
    const QString base = QCoreApplication::applicationDirPath();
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

    QFile out(base + "/speedtest_result.txt");
    out.open(QIODevice::WriteOnly | QIODevice::Text);
    QTextStream ts(&out);
    ts << "URL=" << url << "\n";
    ts << "PROXY=127.0.0.1:" << cfg.localProxyPort << "\n";
    ts.flush();

    QString err;
    if (!proxy.start((quint16)cfg.localProxyPort, &err)) {
        ts << "PROXY_START_FAILED=" << err << "\n";
        ts.flush();
        return 1;
    }

    SpeedTester tester;
    QObject::connect(&tester, &SpeedTester::phaseStarted, &a,
                     [&ts](const QString &phase, const QString &desc) {
        ts << "START " << phase << " " << desc << "\n";
        ts.flush();
    });
    QObject::connect(&tester, &SpeedTester::phaseFinished, &a,
                     [&ts](const QString &phase, const SpeedTester::Result &r) {
        ts << "RESULT " << phase
           << " ok=" << (r.ok ? 1 : 0)
           << " kBps=" << QString::number(r.bytesPerSec / 1024.0, 'f', 1)
           << " bytes=" << r.bytes
           << " ms=" << r.elapsedMs
           << " ttfb=" << r.firstByteMs
           << " err=" << r.error << "\n";
        ts.flush();
    });
    QObject::connect(&tester, &SpeedTester::allFinished, &a, [&a, &proxy, &ts]() {
        ts << "ALL_DONE\n";
        ts.flush();
        proxy.stop();
        a.quit();
    });
    QTimer::singleShot(40000, &a, [&a, &proxy, &ts]() {
        ts << "TIMEOUT_GLOBAL\n";
        ts.flush();
        proxy.stop();
        a.exit(2);
    });

    tester.start(url, (quint16)cfg.localProxyPort);
    return a.exec();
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