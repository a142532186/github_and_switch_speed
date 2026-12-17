#include "pacserver.h"
#include <QHostAddress>

PacServer::PacServer(QObject *parent) : QObject(parent)
{
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &PacServer::onNewConnection);
}

bool PacServer::start(quint16 port, QString *error)
{
    stop();
    if (!m_server->listen(QHostAddress::LocalHost, port)) {
        if (error)
            *error = m_server->errorString();
        return false;
    }
    return true;
}

void PacServer::stop()
{
    if (m_server->isListening())
        m_server->close();
}

QString PacServer::pacText() const
{
    QStringList conds;
    for (const QString &raw : m_domains) {
        QString d = raw.trimmed().toLower();
        if (d.startsWith("*."))
            d = d.mid(2);
        if (d.isEmpty())
            continue;
        d.remove('"');
        d.remove('\'');
        conds << QString("(host === \"%1\" || shExpMatch(host, \"*.%1\"))").arg(d);
    }
    /* 域名列表为空时表示全部走代理 */
    QString cond = conds.isEmpty() ? QString("true") : conds.join(" || ");

    QString pac;
    pac += "function FindProxyForURL(url, host) {\n";
    pac += "  if (host === \"localhost\" || host === \"127.0.0.1\" || host === \"::1\") return \"DIRECT\";\n";
    pac += "  if (url.indexOf(\"http://127.0.0.1\") === 0 || url.indexOf(\"https://127.0.0.1\") === 0) return \"DIRECT\";\n";
    pac += "  host = host.toLowerCase();\n";
    pac += QString("  if (%1) return \"PROXY 127.0.0.1:%2\";\n").arg(cond).arg(m_proxyPort);
    pac += "  return \"DIRECT\";\n";
    pac += "}\n";
    return pac;
}

void PacServer::onNewConnection()
{
    while (m_server->hasPendingConnections()) {
        QTcpSocket *s = m_server->nextPendingConnection();
        connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
        connect(s, &QTcpSocket::readyRead, this, [this, s]() {
            QByteArray req = s->readAll();
            if (!req.contains("\r\n\r\n"))
                return;
            QByteArray body = pacText().toUtf8();
            QByteArray resp = "HTTP/1.1 200 OK\r\n"
                              "Content-Type: application/x-ns-proxy-autoconfig; charset=utf-8\r\n"
                              "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                              "Cache-Control: no-cache, no-store, must-revalidate\r\n"
                              "Connection: close\r\n\r\n";
            s->write(resp + body);
            s->disconnectFromHost();
        });
    }
}