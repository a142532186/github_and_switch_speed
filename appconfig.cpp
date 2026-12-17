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
    /* 默认聚焦香港任天堂官网加速；GitHub 预设仍可在“加速站点”下拉框一键切换 */
    c.site = "nintendo";
    c.gitProxy = false;
    c.csvRecord = false;
    c.activeNode = 0;
    c.importUrl = "https://shanyouoss.oss-cn-beijing.aliyuncs.com/302/github.json";
    c.speedTestUrl = "https://www.nintendo.com.hk/hk/assets/css/main.css";

    /* 默认节点：取自 GitHubPP 的远程配置 */
    ProxyNode n;
    n.name = "闪游-广州";
    n.host = "119.91.62.94";
    n.port = 52150;
    n.user = "SwkrSdnWxRzumCXH";
    n.pass = "f63C5ja9ZDQDJMBW";
    n.enabled = true;
    c.nodes.append(n);

    /* 公共备用节点：联网筛选出的可用 SOCKS5（无认证）。
     * 优点是完全免费、无需登录；缺点是公共代理带宽有限且可能随时失效，
     * 仅作为备用线路，日常优先使用原付费节点/直连竞速。 */
    ProxyNode pub1;
    pub1.name = "公共-越南01";
    pub1.host = "180.93.202.202";
    pub1.port = 1080;
    pub1.enabled = true;
    c.nodes.append(pub1);

    ProxyNode pub2;
    pub2.name = "公共-韩国01";
    pub2.host = "121.169.46.116";
    pub2.port = 1090;
    pub2.enabled = true;
    c.nodes.append(pub2);

    ProxyNode pub3;
    pub3.name = "公共-香港01";
    pub3.host = "103.106.191.252";
    pub3.port = 1080;
    pub3.enabled = true;
    c.nodes.append(pub3);

    c.domains << "nintendo.com"
              << "nintendo.com.hk"
              << "nintendo.net"
              << "nintendo.co.jp"
              << "i3.ytimg.com";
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
    c.speedTestUrl = o.value("speedTestUrl").toString(def.speedTestUrl);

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
    o.insert("speedTestUrl", speedTestUrl);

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