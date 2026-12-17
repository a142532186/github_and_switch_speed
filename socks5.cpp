#include "socks5.h"
#include <QDebug>

Socks5Connector::Socks5Connector(const QString &destHost, quint16 destPort,
                                 const QString &user, const QString &pass, QObject *parent)
    : QObject(parent),
      m_destHost(destHost),
      m_destPort(destPort),
      m_user(user),
      m_pass(pass)
{
}

Socks5Connector *Socks5Connector::connectTo(const QString &proxyHost, quint16 proxyPort,
                                            const QString &user, const QString &pass,
                                            const QString &destHost, quint16 destPort,
                                            QObject *parent)
{
    Socks5Connector *c = new Socks5Connector(destHost, destPort, user, pass, parent);

    c->m_sock = new QTcpSocket(c);
    c->m_timer = new QTimer(c);
    c->m_timer->setSingleShot(true);

    QObject::connect(c->m_sock, &QTcpSocket::connected, c, &Socks5Connector::onConnected);
    QObject::connect(c->m_sock, &QTcpSocket::readyRead, c, &Socks5Connector::onReadyRead);
    QObject::connect(c->m_sock, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
                     c, &Socks5Connector::onError);
    QObject::connect(c->m_timer, &QTimer::timeout, c, &Socks5Connector::onTimeout);

    c->m_timer->start(2500);
    c->m_sock->connectToHost(proxyHost, proxyPort);
    return c;
}

void Socks5Connector::abort()
{
    if (m_finished)
        return;
    m_finished = true;
    if (m_timer)
        m_timer->stop();
    if (m_sock) {
        m_sock->disconnect(this);
        m_sock->abort();
    }
    deleteLater();
}

void Socks5Connector::onConnected()
{
    if (m_finished)
        return;
    QByteArray hello;
    hello.append((char)0x05);
    if (m_user.isEmpty()) {
        hello.append((char)0x01);
        hello.append((char)0x00);          // 无认证
    } else {
        hello.append((char)0x02);
        hello.append((char)0x00);          // 无认证
        hello.append((char)0x02);          // 用户名/密码
    }
    m_state = StGreeting;
    m_sock->write(hello);
}

void Socks5Connector::sendConnectRequest()
{
    m_state = StConnect;
    QByteArray req;
    req.append((char)0x05);                // VER
    req.append((char)0x01);                // CMD = CONNECT
    req.append((char)0x00);                // RSV
    QByteArray h = m_destHost.toLatin1();
    req.append((char)0x03);                // ATYP = 域名
    req.append((char)h.size());
    req.append(h);
    req.append((char)((m_destPort >> 8) & 0xFF));
    req.append((char)(m_destPort & 0xFF));
    m_sock->write(req);
}

void Socks5Connector::onReadyRead()
{
    if (m_finished)
        return;
    m_buf += m_sock->readAll();

    if (m_state == StGreeting) {
        if (m_buf.size() < 2)
            return;
        if ((quint8)m_buf.at(0) != 0x05) {
            finishFail("不是有效的 SOCKS5 服务器");
            return;
        }
        quint8 method = (quint8)m_buf.at(1);
        m_buf.remove(0, 2);
        if (method == 0x00) {
            sendConnectRequest();
        } else if (method == 0x02) {
            QByteArray auth;
            QByteArray u = m_user.toLatin1();
            QByteArray p = m_pass.toLatin1();
            auth.append((char)0x01);
            auth.append((char)u.size());
            auth.append(u);
            auth.append((char)p.size());
            auth.append(p);
            m_state = StAuth;
            m_sock->write(auth);
        } else if (method == 0xFF) {
            finishFail("SOCKS5 节点拒绝所有认证方式");
        } else {
            finishFail(QString("SOCKS5 节点要求不支持的认证方式 (0x%1)")
                       .arg(method, 2, 16, QChar('0')));
        }
    } else if (m_state == StAuth) {
        if (m_buf.size() < 2)
            return;
        quint8 st = (quint8)m_buf.at(1);
        m_buf.remove(0, 2);
        if (st != 0x00) {
            finishFail("SOCKS5 用户名或密码错误");
            return;
        }
        sendConnectRequest();
    } else if (m_state == StConnect) {
        if (m_buf.size() < 4)
            return;
        quint8 rep = (quint8)m_buf.at(1);
        quint8 atyp = (quint8)m_buf.at(3);
        int addrLen = 0;
        if (atyp == 0x01) {
            addrLen = 4;
        } else if (atyp == 0x04) {
            addrLen = 16;
        } else if (atyp == 0x03) {
            if (m_buf.size() < 5)
                return;
            addrLen = (quint8)m_buf.at(4);
        } else {
            finishFail("SOCKS5 应答地址类型异常");
            return;
        }
        int total = 4 + addrLen + 2;
        if (m_buf.size() < total)
            return;
        if (rep != 0x00) {
            finishFail(QString("SOCKS5 连接目标被拒绝 (rep=%1)").arg(rep));
            return;
        }
        m_buf.remove(0, total);
        finishOk();
    }
}

void Socks5Connector::onError(QAbstractSocket::SocketError e)
{
    Q_UNUSED(e);
    if (m_finished)
        return;
    finishFail("无法连接 SOCKS5 节点: " + m_sock->errorString());
}

void Socks5Connector::onTimeout()
{
    if (m_finished)
        return;
    finishFail("SOCKS5 握手超时(2.5s)");
}

void Socks5Connector::finishFail(const QString &reason)
{
    if (m_finished)
        return;
    m_finished = true;
    if (m_timer)
        m_timer->stop();
    if (m_sock) {
        m_sock->disconnect(this);
        m_sock->abort();
        m_sock->deleteLater();
        m_sock = nullptr;
    }
    emit failed(reason);
    deleteLater();
}

void Socks5Connector::finishOk()
{
    if (m_finished)
        return;
    m_finished = true;
    if (m_timer)
        m_timer->stop();
    QTcpSocket *s = m_sock;
    m_sock = nullptr;
    if (s) {
        s->disconnect(this);
        s->setParent(nullptr);
    }
    QByteArray early = m_buf;
    m_buf.clear();
    emit ready(s, early);
    deleteLater();
}