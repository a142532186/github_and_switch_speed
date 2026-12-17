#ifndef SOCKS5_H
#define SOCKS5_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QByteArray>
#include <QString>

/* 异步 SOCKS5 客户端：通过节点连接目标主机，握手成功后把已连接的 socket 交给调用方 */
class Socks5Connector : public QObject
{
    Q_OBJECT
public:
    static Socks5Connector *connectTo(const QString &proxyHost, quint16 proxyPort,
                                      const QString &user, const QString &pass,
                                      const QString &destHost, quint16 destPort,
                                      QObject *parent = nullptr);
    void abort();

signals:
    void ready(QTcpSocket *socket, const QByteArray &earlyData);
    void failed(const QString &reason);

private slots:
    void onConnected();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError e);
    void onTimeout();

private:
    enum State { StGreeting, StAuth, StConnect, StDone };

    Socks5Connector(const QString &destHost, quint16 destPort,
                    const QString &user, const QString &pass, QObject *parent);
    void sendConnectRequest();
    void finishFail(const QString &reason);
    void finishOk();

    QTcpSocket *m_sock = nullptr;
    QTimer *m_timer = nullptr;
    QByteArray m_buf;
    State m_state = StGreeting;
    QString m_destHost;
    quint16 m_destPort = 0;
    QString m_user;
    QString m_pass;
    bool m_finished = false;
};

#endif // SOCKS5_H