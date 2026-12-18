#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#ifndef WINVER
#define WINVER 0x0600
#endif

#include "runtime_control.h"

#include <QDir>
#include <QFileInfo>
#include <QList>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <QSet>

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>

/* ============================================================
 *  PID 记录（保存在用户 AppData，不污染程序文件夹）
 * ============================================================ */

struct TrackedPid
{
    DWORD pid;
    quint64 createTime;
};

static QString pidsFilePath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty())
        dir = QDir::tempPath() + "/AIDeployStudio";
    QDir().mkpath(dir);
    return dir + "/runtime_pids.ini";
}

static QList<TrackedPid> loadTrackedPids(const QString &appKey)
{
    QList<TrackedPid> out;
    QSettings s(pidsFilePath(), QSettings::IniFormat);
    const QStringList list = s.value("pids/" + appKey).toStringList();
    for (int i = 0; i < list.size(); ++i) {
        const QStringList parts = list.at(i).split(':');
        if (parts.size() != 2)
            continue;
        bool ok1 = false, ok2 = false;
        const DWORD pid = static_cast<DWORD>(parts.at(0).toULongLong(&ok1));
        const quint64 ct = parts.at(1).toULongLong(&ok2);
        if (ok1 && ok2 && pid > 4) {
            TrackedPid t;
            t.pid = pid;
            t.createTime = ct;
            out.append(t);
        }
    }
    return out;
}

static void saveTrackedPids(const QString &appKey, const QList<TrackedPid> &list)
{
    QSettings s(pidsFilePath(), QSettings::IniFormat);
    QStringList out;
    for (int i = 0; i < list.size(); ++i)
        out << QString("%1:%2").arg(static_cast<qulonglong>(list.at(i).pid))
                                  .arg(static_cast<qulonglong>(list.at(i).createTime));
    if (out.isEmpty())
        s.remove("pids/" + appKey);
    else
        s.setValue("pids/" + appKey, out);
    s.sync();
}

static bool pidAliveWithCreation(DWORD pid, quint64 expectedCreate);

static void recordPid(const QString &appKey, DWORD pid, quint64 createTime)
{
    if (pid <= 4)
        return;
    QList<TrackedPid> list = loadTrackedPids(appKey);
    /* 清理已经退出的旧 PID，并限制数量 */
    QList<TrackedPid> keep;
    for (int i = 0; i < list.size(); ++i) {
        if (pidAliveWithCreation(list.at(i).pid, list.at(i).createTime))
            keep.append(list.at(i));
    }
    TrackedPid t;
    t.pid = pid;
    t.createTime = createTime;
    keep.append(t);
    while (keep.size() > 32)
        keep.removeFirst();
    saveTrackedPids(appKey, keep);
}

static bool creationTimeOf(DWORD pid, quint64 *out)
{
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h)
        return false;
    FILETIME c, e, k, u;
    bool ok = GetProcessTimes(h, &c, &e, &k, &u) != 0;
    CloseHandle(h);
    if (!ok)
        return false;
    if (out)
        *out = (static_cast<quint64>(c.dwHighDateTime) << 32) | static_cast<quint64>(c.dwLowDateTime);
    return true;
}

static bool pidAliveWithCreation(DWORD pid, quint64 expectedCreate)
{
    quint64 ct = 0;
    if (!creationTimeOf(pid, &ct))
        return false; /* 进程已退出或无法访问 */
    return expectedCreate == 0 || ct == expectedCreate;
}

/* ============================================================
 *  进程枚举 / 结束
 * ============================================================ */

struct ProcEntry
{
    DWORD pid;
    DWORD ppid;
    QString exe;
};

static QList<ProcEntry> listProcesses()
{
    QList<ProcEntry> out;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return out;
    PROCESSENTRY32W pe;
    ZeroMemory(&pe, sizeof(pe));
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            ProcEntry e;
            e.pid = pe.th32ProcessID;
            e.ppid = pe.th32ParentProcessID;
            HANDLE hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, e.pid);
            if (hp) {
                wchar_t buf[2048];
                DWORD sz = 2048;
                if (QueryFullProcessImageNameW(hp, 0, buf, &sz))
                    e.exe = QDir::fromNativeSeparators(QString::fromWCharArray(buf, sz));
                CloseHandle(hp);
            }
            out.append(e);
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return out;
}

static QString normalizedAppDir(const QString &runtimeRoot, int appIndex)
{
    QString root = QDir::fromNativeSeparators(runtimeRoot.trimmed());
    while (root.size() > 3 && root.endsWith('/'))
        root.chop(1);
    QString dir = QDir::cleanPath(root + "/" + runtimeAppSubdir(appIndex));
    if (!dir.endsWith('/'))
        dir += "/";
    return dir.toLower();
}

/* 找出某类 AI 正在运行的进程 PID（含按路径匹配 + 已记录的 PID 及它们的子进程） */
static QSet<DWORD> collectAppPids(const QString &runtimeRoot, const QString &appKey, int appIndex,
                                  const QList<ProcEntry> &procs, bool includeTracked)
{
    QSet<DWORD> kill;
    const DWORD self = GetCurrentProcessId();
    const QString appDir = normalizedAppDir(runtimeRoot, appIndex);

    if (includeTracked) {
        const QList<TrackedPid> tracked = loadTrackedPids(appKey);
        for (int i = 0; i < tracked.size(); ++i) {
            if (pidAliveWithCreation(tracked.at(i).pid, tracked.at(i).createTime))
                kill.insert(tracked.at(i).pid);
        }
    }

    for (int i = 0; i < procs.size(); ++i) {
        const ProcEntry &e = procs.at(i);
        if (e.pid <= 4 || e.pid == self || e.exe.isEmpty())
            continue;
        if (e.exe.toLower().startsWith(appDir))
            kill.insert(e.pid);
    }

    /* 把被结束进程的子进程一并加入（例如 cmd.exe -> claude.exe / node.exe / python.exe） */
    bool changed = true;
    int guard = 0;
    while (changed && guard++ < 12) {
        changed = false;
        for (int i = 0; i < procs.size(); ++i) {
            const ProcEntry &e = procs.at(i);
            if (e.pid <= 4 || e.pid == self)
                continue;
            if (kill.contains(e.ppid) && !kill.contains(e.pid)) {
                kill.insert(e.pid);
                changed = true;
            }
        }
    }
    kill.remove(self);
    return kill;
}

static int terminatePids(const QSet<DWORD> &pids)
{
    int count = 0;
    QSet<DWORD>::const_iterator it = pids.constBegin();
    for (; it != pids.constEnd(); ++it) {
        const DWORD pid = *it;
        HANDLE h = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, pid);
        if (!h)
            continue;
        if (TerminateProcess(h, 1)) {
            WaitForSingleObject(h, 500);
            ++count;
        }
        CloseHandle(h);
    }
    return count;
}

/* ============================================================
 *  对外接口
 * ============================================================ */

QString runtimeAppKey(int appIndex)
{
    switch (appIndex) {
    case 0: return "claude";
    case 1: return "codex";
    case 2: return "openclaw";
    case 3: return "hermes";
    default: return "unknown";
    }
}

QString runtimeAppName(int appIndex)
{
    switch (appIndex) {
    case 0: return QString::fromUtf8("Claude Code");
    case 1: return QString::fromUtf8("Codex CLI");
    case 2: return QString::fromUtf8("OpenClaw");
    case 3: return QString::fromUtf8("Hermes Agent");
    default: return QString::fromUtf8("AI");
    }
}

QString runtimeAppSubdir(int appIndex)
{
    switch (appIndex) {
    case 0: return "ClaudeCodePortable";
    case 1: return "CodexPortable-windows-x64";
    case 2: return "OpenClaw";
    case 3: return "Hermes";
    default: return QString();
    }
}

qint64 runtimeShellOpen(const QString &appKey, const QString &file, const QString &workDir)
{
    const QString natFile = QDir::toNativeSeparators(file);
    const QString natDir = workDir.isEmpty() ? QString() : QDir::toNativeSeparators(workDir);

    SHELLEXECUTEINFOW sei;
    ZeroMemory(&sei, sizeof(sei));
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    sei.lpVerb = L"open";
    sei.lpFile = reinterpret_cast<LPCWSTR>(natFile.utf16());
    sei.lpDirectory = workDir.isEmpty() ? nullptr : reinterpret_cast<LPCWSTR>(natDir.utf16());
    sei.nShow = SW_SHOWNORMAL;

    if (ShellExecuteExW(&sei)) {
        if (sei.hProcess) {
            const DWORD pid = GetProcessId(sei.hProcess);
            quint64 ct = 0;
            FILETIME c, e, k, u;
            if (GetProcessTimes(sei.hProcess, &c, &e, &k, &u))
                ct = (static_cast<quint64>(c.dwHighDateTime) << 32) | static_cast<quint64>(c.dwLowDateTime);
            CloseHandle(sei.hProcess);
            if (pid > 4)
                recordPid(appKey, pid, ct);
            return pid > 4 ? static_cast<qint64>(pid) : 1;
        }
        return 1;
    }

    /* 极少数情况下 ShellExecuteEx 拿不到进程句柄，退回普通 ShellExecuteW */
    HINSTANCE r = ShellExecuteW(nullptr, L"open",
                                reinterpret_cast<LPCWSTR>(natFile.utf16()),
                                nullptr,
                                workDir.isEmpty() ? nullptr : reinterpret_cast<LPCWSTR>(natDir.utf16()),
                                SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(r) > 32 ? 1 : 0;
}

bool runtimeIsAppRunning(const QString &runtimeRoot, const QString &appKey, int appIndex)
{
    if (runtimeRoot.isEmpty())
        return false;
    const QList<ProcEntry> procs = listProcesses();
    const QSet<DWORD> pids = collectAppPids(runtimeRoot, appKey, appIndex, procs, true);
    return !pids.isEmpty();
}

int runtimeStopApp(const QString &runtimeRoot, const QString &appKey, int appIndex)
{
    const QList<ProcEntry> procs = listProcesses();
    const QSet<DWORD> pids = collectAppPids(runtimeRoot, appKey, appIndex, procs, true);
    const int count = terminatePids(pids);
    saveTrackedPids(appKey, QList<TrackedPid>());
    return count;
}

int runtimeStopAll(const QString &runtimeRoot)
{
    int total = 0;
    for (int i = 0; i < 4; ++i)
        total += runtimeStopApp(runtimeRoot, runtimeAppKey(i), i);
    return total;
}

bool runtimeAnyRunning(const QString &runtimeRoot)
{
    if (runtimeRoot.isEmpty())
        return false;
    for (int i = 0; i < 4; ++i) {
        const QList<ProcEntry> procs = listProcesses();
        if (!collectAppPids(runtimeRoot, runtimeAppKey(i), i, procs, true).isEmpty())
            return true;
    }
    return false;
}