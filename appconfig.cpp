#include "appconfig.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSaveFile>

AppConfig AppConfig::defaults()
{
    AppConfig c;
    c.localProxyPort = 30912;
    c.pacPort = 30913;
    c.mode = "pac";
    /* V7：默认同时加速任天堂香港官网与 GitHub */
    c.site = "both";
    c.gitProxy = false;
    c.csvRecord = false;
    c.activeNode = 0;
    c.importUrl = "https://shanyouoss.oss-cn-beijing.aliyuncs.com/302/github.json";
    c.speedTestUrlNintendo = "https://www.nintendo.com/hk/assets/css/main.css";
    c.speedTestUrlGithub = "https://raw.githubusercontent.com/torvalds/linux/master/MAINTAINERS";
    c.speedTestUrl = c.speedTestUrlNintendo;
    c.nintendoRoute = "auto";
    c.githubRoute = "auto";

    /* 默认节点：取自 GitHubPP 的远程配置（启用状态，作为主加速节点） */
    ProxyNode n;
    n.name = "闪游-广州";
    n.host = "119.91.62.94";
    n.port = 52150;
    n.user = "SwkrSdnWxRzumCXH";
    n.pass = "f63C5ja9ZDQDJMBW";
    n.enabled = true;
    c.nodes.append(n);

    /* 公共备用节点：默认不启用，避免测速/浏览时自动切到慢速公共代理；
     * 可在“加速器节点”页按需勾选启用。 */
    ProxyNode old1;
    old1.name = "公共-越南01";
    old1.host = "180.93.202.202";
    old1.port = 1080;
    old1.enabled = false;
    c.nodes.append(old1);

    ProxyNode old2;
    old2.name = "公共-韩国01";
    old2.host = "121.169.46.116";
    old2.port = 1090;
    old2.enabled = false;
    c.nodes.append(old2);

    ProxyNode old3;
    old3.name = "公共-香港01";
    old3.host = "103.106.191.252";
    old3.port = 1080;
    old3.enabled = false;
    c.nodes.append(old3);

    /* 2026-12-18 新筛选出的公共 SOCKS5 备用节点（见 README V7 记录） */
    ProxyNode hk2;
    hk2.name = "公共-香港02";
    hk2.host = "101.42.108.34";
    hk2.port = 1080;
    hk2.enabled = false;
    c.nodes.append(hk2);

    ProxyNode hk3;
    hk3.name = "公共-香港03";
    hk3.host = "223.254.131.51";
    hk3.port = 10802;
    hk3.enabled = false;
    c.nodes.append(hk3);

    c.domains << "nintendo.com"
              << "nintendo.com.hk"
              << "nintendo.net"
              << "nintendo.co.jp"
              << "nintendo.hk"
              << "i3.ytimg.com"
              << "github.com"
              << "githubusercontent.com"
              << "github.githubassets.com"
              << "codeload.github.com"
              << "raw.githubusercontent.com"
              << "release-assets.githubusercontent.com";
    return c;
}

AppConfig AppConfig::load(const QString &path)
{
    AppConfig def = AppConfig::defaults();
    QFile f(path);
    if (!f.exists() || !f.open(QIODevice::ReadOnly))
        return def;

    QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    if (!doc.isObject())
        return def;

    AppConfig c = def;
    QJsonObject o = doc.object();
    c.localProxyPort = o.value("localProxyPort").toInt(def.localProxyPort);
    c.pacPort = o.value("pacPort").toInt(def.pacPort);
    c.mode = o.value("mode").toString(def.mode);
    c.site = o.value("site").toString(def.site);
    c.gitProxy = o.value("gitProxy").toBool(def.gitProxy);
    c.csvRecord = o.value("csvRecord").toBool(def.csvRecord);
    c.activeNode = o.value("activeNode").toInt(def.activeNode);
    c.importUrl = o.value("importUrl").toString(def.importUrl);
    c.speedTestUrl = o.value("speedTestUrl").toString(def.speedTestUrlNintendo);
    c.speedTestUrlNintendo = o.value("speedTestUrlNintendo").toString();
    c.speedTestUrlGithub = o.value("speedTestUrlGithub").toString();
    if (c.speedTestUrlNintendo.trimmed().isEmpty()) {
        if (!c.speedTestUrl.trimmed().isEmpty() && !c.speedTestUrl.contains("codeload.github.com"))
            c.speedTestUrlNintendo = c.speedTestUrl;
        else
            c.speedTestUrlNintendo = def.speedTestUrlNintendo;
    }
    if (c.speedTestUrlGithub.trimmed().isEmpty())
        c.speedTestUrlGithub = def.speedTestUrlGithub;
    c.nintendoRoute = o.value("nintendoRoute").toString(def.nintendoRoute);
    c.githubRoute = o.value("githubRoute").toString(def.githubRoute);
    if (c.nintendoRoute != "node" && c.nintendoRoute != "direct")
        c.nintendoRoute = "auto";
    if (c.githubRoute != "node" && c.githubRoute != "direct")
        c.githubRoute = "auto";

    if (o.contains("nodes") && o.value("nodes").isArray()) {
        c.nodes.clear();
        QJsonArray arr = o.value("nodes").toArray();
        for (const QJsonValue &v : arr) {
            QJsonObject no = v.toObject();
            ProxyNode n;
            n.name = no.value("name").toString();
            n.host = no.value("host").toString();
            n.port = (quint16)no.value("port").toInt();
            n.user = no.value("user").toString();
            n.pass = no.value("pass").toString();
            n.enabled = no.value("enabled").toBool(true);
            if (!n.host.isEmpty() && n.port > 0)
                c.nodes.append(n);
        }
    }

    if (o.contains("domains") && o.value("domains").isArray()) {
        c.domains.clear();
        QJsonArray arr = o.value("domains").toArray();
        for (const QJsonValue &v : arr) {
            QString d = v.toString().trimmed().toLower();
            if (!d.isEmpty())
                c.domains.append(d);
        }
    }

    if (c.activeNode < 0 || c.activeNode >= c.nodes.size())
        c.activeNode = 0;
    return c;
}

bool AppConfig::save(const QString &path) const
{
    QJsonObject o;
    o.insert("localProxyPort", localProxyPort);
    o.insert("pacPort", pacPort);
    o.insert("mode", mode);
    o.insert("site", site);
    o.insert("gitProxy", gitProxy);
    o.insert("csvRecord", csvRecord);
    o.insert("activeNode", activeNode);
    o.insert("importUrl", importUrl);
    o.insert("speedTestUrl", speedTestUrlNintendo.isEmpty() ? speedTestUrl : speedTestUrlNintendo);
    o.insert("speedTestUrlNintendo", speedTestUrlNintendo);
    o.insert("speedTestUrlGithub", speedTestUrlGithub);
    o.insert("nintendoRoute", nintendoRoute);
    o.insert("githubRoute", githubRoute);

    QJsonArray narr;
    for (const ProxyNode &n : nodes) {
        QJsonObject no;
        no.insert("name", n.name);
        no.insert("host", n.host);
        no.insert("port", (int)n.port);
        no.insert("user", n.user);
        no.insert("pass", n.pass);
        no.insert("enabled", n.enabled);
        narr.append(no);
    }
    o.insert("nodes", narr);

    QJsonArray darr;
    for (const QString &d : domains)
        darr.append(d);
    o.insert("domains", darr);

    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
    return f.commit();
}