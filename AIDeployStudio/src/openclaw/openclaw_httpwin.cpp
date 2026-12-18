#include "openclaw_httpwin.h"

#include <QStringList>
#include <QUrl>

#include <windows.h>
#include <winhttp.h>

namespace openclaw_page {

namespace {

QString winErrorText(DWORD code)
{
    wchar_t *buf = nullptr;
    DWORD n = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM
                                 | FORMAT_MESSAGE_IGNORE_INSERTS,
                             nullptr, code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                             reinterpret_cast<LPWSTR>(&buf), 0, nullptr);
    QString text;
    if (n && buf)
        text = QString::fromWCharArray(buf).trimmed();
    else
        text = QStringLiteral("错误码 %1").arg(code);
    if (buf)
        LocalFree(buf);
    return text;
}

struct HandleGuard
{
    HINTERNET h;
    explicit HandleGuard(HINTERNET x = nullptr) : h(x) {}
    ~HandleGuard() { if (h) WinHttpCloseHandle(h); }
    operator HINTERNET() const { return h; }
    bool valid() const { return h != nullptr; }
};

} // namespace

HttpReply httpRequest(const QByteArray &method,
                      const QString &url,
                      const QList<QPair<QByteArray, QByteArray> > &headers,
                      const QByteArray &body,
                      int timeoutMs)
{
    HttpReply reply;

    const QUrl u(url.trimmed());
    if (!u.isValid() || (u.scheme() != QLatin1String("http")
                         && u.scheme() != QLatin1String("https"))
        || u.host().isEmpty()) {
        reply.error = QString::fromUtf8("无效的 URL");
        return reply;
    }

    const bool https = (u.scheme() == QLatin1String("https"));
    const int  port  = u.port(https ? 443 : 80);
    const QString host = u.host();

    /* 只取路径 + 查询串（百分号编码后的 ASCII） */
    QByteArray pathBytes = u.toEncoded(QUrl::RemoveScheme | QUrl::RemoveAuthority);
    if (pathBytes.isEmpty())
        pathBytes = "/";
    const QString path = QString::fromLatin1(pathBytes);

    HandleGuard hSession(WinHttpOpen(L"AIDeploy-Qt/1.0",
                                     WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME,
                                     WINHTTP_NO_PROXY_BYPASS, 0));
    if (!hSession.valid()) {
        DWORD e = GetLastError();
        reply.error = QString::fromUtf8("WinHTTP 初始化失败：%1").arg(winErrorText(e));
        return reply;
    }
    WinHttpSetTimeouts(hSession, timeoutMs, timeoutMs, timeoutMs, timeoutMs);

    HandleGuard hConnect(WinHttpConnect(hSession,
                                        reinterpret_cast<LPCWSTR>(host.utf16()),
                                        static_cast<INTERNET_PORT>(port), 0));
    if (!hConnect.valid()) {
        DWORD e = GetLastError();
        reply.error = QString::fromUtf8("无法连接 %1:%2：%3")
                          .arg(host).arg(port).arg(winErrorText(e));
        return reply;
    }

    const QString methodStr = QString::fromLatin1(method.toUpper());
    DWORD flags = https ? WINHTTP_FLAG_SECURE : 0;
    HandleGuard hRequest(WinHttpOpenRequest(hConnect,
                                            reinterpret_cast<LPCWSTR>(methodStr.utf16()),
                                            reinterpret_cast<LPCWSTR>(path.utf16()),
                                            nullptr, WINHTTP_NO_REFERER,
                                            WINHTTP_DEFAULT_ACCEPT_TYPES, flags));
    if (!hRequest.valid()) {
        DWORD e = GetLastError();
        reply.error = QString::fromUtf8("创建请求失败：%1").arg(winErrorText(e));
        return reply;
    }

    /* 请求头拼成 "Name: value\r\n" 形式一次性加入 */
    if (!headers.isEmpty()) {
        QString head;
        for (int i = 0; i < headers.size(); ++i) {
            const QByteArray name = headers.at(i).first;
            const QByteArray val  = headers.at(i).second;
            if (name.isEmpty())
                continue;
            head += QString::fromLatin1(name) + QLatin1String(": ")
                    + QString::fromUtf8(val) + QLatin1String("\r\n");
        }
        if (!head.isEmpty()) {
            WinHttpAddRequestHeaders(hRequest,
                                     reinterpret_cast<LPCWSTR>(head.utf16()),
                                     static_cast<DWORD>(-1L),
                                     WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
        }
    }

    LPVOID bodyPtr = body.isEmpty() ? WINHTTP_NO_REQUEST_DATA
                                    : const_cast<char *>(body.constData());
    BOOL ok = WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                 bodyPtr, static_cast<DWORD>(body.size()),
                                 static_cast<DWORD>(body.size()), 0);
    if (ok)
        ok = WinHttpReceiveResponse(hRequest, nullptr);
    if (!ok) {
        DWORD e = GetLastError();
        reply.error = QString::fromUtf8("请求失败（%1）：%2")
                          .arg(e).arg(winErrorText(e));
        return reply;
    }

    DWORD status = 0;
    DWORD statusSize = sizeof(status);
    if (!WinHttpQueryHeaders(hRequest,
                             WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize,
                             WINHTTP_NO_HEADER_INDEX)) {
        DWORD e = GetLastError();
        reply.error = QString::fromUtf8("读取状态码失败：%1").arg(winErrorText(e));
        return reply;
    }
    reply.status = static_cast<int>(status);

    QByteArray data;
    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(hRequest, &avail) || avail == 0)
            break;
        if (avail > 16384)
            avail = 16384;
        QByteArray chunk;
        chunk.resize(static_cast<int>(avail));
        DWORD read = 0;
        if (!WinHttpReadData(hRequest, chunk.data(), avail, &read) || read == 0)
            break;
        data.append(chunk.constData(), static_cast<int>(read));
        if (data.size() >= 65536)
            break;                       /* 足够判断，不需要整包读完 */
    }
    reply.body = QString::fromUtf8(data);
    reply.ok = true;
    return reply;
}

} // namespace openclaw_page
