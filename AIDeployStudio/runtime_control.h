#ifndef RUNTIME_CONTROL_H
#define RUNTIME_CONTROL_H

#include <QString>
#include <QtGlobal>

/*
 * AI 运行程序控制：启动时记录进程 PID，停止时结束对应 AI 的进程树。
 * 仅用于 AIDeploy Studio 内部启动的四个 AI 运行时，不影响其他程序。
 */

/* 用系统外壳启动文件并记录 PID（成功返回 >0，失败返回 0） */
qint64 runtimeShellOpen(const QString &appKey, const QString &file, const QString &workDir = QString());

/* 某个 AI 是否还有进程在运行 */
bool runtimeIsAppRunning(const QString &runtimeRoot, const QString &appKey, int appIndex);

/* 停止某个 AI（appIndex: 0 Claude / 1 Codex / 2 OpenClaw / 3 Hermes），返回结束的进程数 */
int runtimeStopApp(const QString &runtimeRoot, const QString &appKey, int appIndex);

/* 停止全部四个 AI，返回结束的进程数 */
int runtimeStopAll(const QString &runtimeRoot);

/* 是否有任意一个 AI 在运行 */
bool runtimeAnyRunning(const QString &runtimeRoot);

/* appIndex -> 内部 key / 中文名 / Runtime 子目录名 */
QString runtimeAppKey(int appIndex);
QString runtimeAppName(int appIndex);
QString runtimeAppSubdir(int appIndex);

#endif // RUNTIME_CONTROL_H