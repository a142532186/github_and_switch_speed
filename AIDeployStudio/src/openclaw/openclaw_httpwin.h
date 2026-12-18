#ifndef OPENCLAW_HTTPWIN_H
#define OPENCLAW_HTTPWIN_H

#include <QByteArray>
#include <QList>
#include <QPair>
#include <QString>

namespace openclaw_page {

/*
 * 轻量 HTTP(S) 客户端：直接调用 Windows 自带的 WinHTTP（winhttp.dll），
 * 不依赖 OpenSSL / libcurl / Python 等任何第三方库。
 * 所以整个工程只要装了 Qt 5.14.2 就能编译运行。
 */

struct HttpReply
{
    bool    ok;       // 是否收到 HTTP 响应（网络层成功）
    int     status;   // HTTP 状态码
    QString body;     // 响应体（最多保留前 64 KB）
    QString error;    // 网络层错误说明（ok=false 时有效）

    HttpReply() : ok(false), status(0) {}
};

/*
 * 发送一个 HTTP(S) 请求。
 *   method  : "GET" / "POST" / "HEAD" ...
 *   url     : 完整地址，如 https://api.deepseek.com/anthropic/v1/messages
 *   headers : 请求头（名称, 值）列表
 *   body    : 请求体，可为空
 *   timeoutMs: 总超时（毫秒）
 */
HttpReply httpRequest(const QByteArray &method,
                      const QString &url,
                      const QList<QPair<QByteArray, QByteArray> > &headers,
                      const QByteArray &body = QByteArray(),
                      int timeoutMs = 15000);

} // namespace openclaw_page

#endif // OPENCLAW_HTTPWIN_H