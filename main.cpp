#include "dialog.h"
#include <QApplication>
#include <QNetworkProxy>
#include <QNetworkProxyFactory>
#include <QStringList>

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

    Dialog w;
    w.show();

    const QStringList args = a.arguments();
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