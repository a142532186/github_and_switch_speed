#include "systemproxy.h"
#include <QSettings>
#include <QProcess>
#include <QStandardPaths>
#include <windows.h>
#include <wininet.h>

static const char *kRegPath =
        "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings";

SystemProxy::Snapshot SystemProxy::snapshot()
{
    Snapshot s;
    QSettings reg(kRegPath, QSettings::NativeFormat);
    s.autoConfigUrl = reg.value("AutoConfigURL").toString();
    s.proxyEnable = reg.value("ProxyEnable").toInt() != 0;
    s.proxyServer = reg.value("ProxyServer").toString();
    s.proxyOverride = reg.value("ProxyOverride").toString();
    s.valid = true;
    return s;
}

void SystemProxy::restore(const Snapshot &s)
{
    if (!s.valid)
        return;
    QSettings reg(kRegPath, QSettings::NativeFormat);
    reg.setValue("AutoConfigURL", s.autoConfigUrl);
    reg.setValue("ProxyEnable", s.proxyEnable ? 1 : 0);
    reg.setValue("ProxyServer", s.proxyServer);
    reg.setValue("ProxyOverride", s.proxyOverride);
    reg.sync();
    notifySettingsChanged();
}

void SystemProxy::setAutoConfigUrl(const QString &url)
{
    QSettings reg(kRegPath, QSettings::NativeFormat);
    reg.setValue("AutoConfigURL", url);
    reg.sync();
}

void SystemProxy::setManualProxy(bool enable, const QString &server, const QString &proxyOverride)
{
    QSettings reg(kRegPath, QSettings::NativeFormat);
    reg.setValue("ProxyEnable", enable ? 1 : 0);
    if (!server.isEmpty())
        reg.setValue("ProxyServer", server);
    if (!proxyOverride.isEmpty())
        reg.setValue("ProxyOverride", proxyOverride);
    reg.sync();
}

void SystemProxy::notifySettingsChanged()
{
    InternetSetOptionW(nullptr, INTERNET_OPTION_SETTINGS_CHANGED, nullptr, 0);
    InternetSetOptionW(nullptr, INTERNET_OPTION_REFRESH, nullptr, 0);
}

bool SystemProxy::gitAvailable()
{
    return !QStandardPaths::findExecutable("git").isEmpty();
}

bool SystemProxy::setGitProxy(const QString &proxyUrl)
{
    QProcess p;
    p.start("git", QStringList() << "config" << "--global" << "http.proxy" << proxyUrl);
    if (!p.waitForFinished(3000)) { p.kill(); return false; }
    bool ok1 = (p.exitCode() == 0);
    p.start("git", QStringList() << "config" << "--global" << "https.proxy" << proxyUrl);
    if (!p.waitForFinished(3000)) { p.kill(); return false; }
    bool ok2 = (p.exitCode() == 0);
    return ok1 && ok2;
}

void SystemProxy::clearGitProxy()
{
    for (const QString &key : {QString("http.proxy"), QString("https.proxy")}) {
        QProcess p;
        p.start("git", QStringList() << "config" << "--global" << "--unset" << key);
        p.waitForFinished(3000);
    }
}