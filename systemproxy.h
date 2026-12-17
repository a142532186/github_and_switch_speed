#ifndef SYSTEMPROXY_H
#define SYSTEMPROXY_H

#include <QString>

/* Windows 系统代理（WinINET 注册表）与 git 全局代理的读写封装 */
namespace SystemProxy
{
    struct Snapshot
    {
        bool valid = false;
        QString autoConfigUrl;
        bool proxyEnable = false;
        QString proxyServer;
        QString proxyOverride;
    };

    Snapshot snapshot();
    void restore(const Snapshot &s);

    void setAutoConfigUrl(const QString &url);
    void setManualProxy(bool enable, const QString &server, const QString &proxyOverride = QString());
    void notifySettingsChanged();

    bool gitAvailable();
    bool setGitProxy(const QString &proxyUrl);
    void clearGitProxy();
}

#endif // SYSTEMPROXY_H