#ifndef APPCONFIG_H
#define APPCONFIG_H

#include <QString>
#include <QStringList>
#include <QList>

/* 一个 SOCKS5 节点 */
struct ProxyNode
{
    QString name;
    QString host;
    quint16 port = 0;
    QString user;
    QString pass;
    bool enabled = true;
};

/* 本机持久化配置（speed_config.json，位于 exe 同目录） */
struct AppConfig
{
    int localProxyPort = 30912;      // 本地 HTTP 代理端口
    int pacPort = 30913;             // 本地 PAC 服务端口
    QString mode = "pac";            // pac | global
    QString site = "both";           // both | github | nintendo | custom
    bool gitProxy = false;           // 启动时是否同步写入 git 全局代理
    bool csvRecord = false;          // 是否记录 CSV 流量日志
    int activeNode = 0;              // 当前节点在 nodes 中的下标
    QString importUrl;               // 远程配置导入地址
    QString speedTestUrl;            // 兼容旧版：任天堂测速地址
    QString speedTestUrlNintendo;    // V7：任天堂测速文件
    QString speedTestUrlGithub;      // V7：GitHub 测速文件
    QString nintendoRoute = "auto";  // auto | node | direct（测速后自动更新）
    QString githubRoute = "auto";    // auto | node | direct（测速后自动更新）
    QList<ProxyNode> nodes;
    QStringList domains;

    static AppConfig defaults();
    static AppConfig load(const QString &path);
    bool save(const QString &path) const;
};

#endif // APPCONFIG_H