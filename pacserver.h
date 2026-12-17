#ifndef PACSERVER_H
#define PACSERVER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QStringList>

/* 本地 PAC 文件服务：http://127.0.0.1:<port>/pac */
class PacServer : public QObject
{
    Q_OBJECT
public:
    explicit PacServer(QObject *parent = nullptr);
    void setDomains(const QStringList &domains) { m_domains = domains; }
    void setProxyPort(quint16 port) { m_proxyPort = port; }
    bool start(quint16 port, QString *error = nullptr);
    void stop();
    QString pacText() const;

private slots:
    void onNewConnection();

private:
    QTcpServer *m_server = nullptr;
    QStringList m_domains;
    quint16 m_proxyPort = 30912;
};

#endif // PACSERVER_H