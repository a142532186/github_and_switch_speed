#include "mainwindow.h"
#include "guide_dialog.h"
#include "runtime_control.h"

#include <QApplication>
#include <QFile>
#include <QTimer>

/*
 * AIDeploy Studio —— 四合一 AI 桌面工作台入口
 * 正常双击不需要任何参数，直接进入主界面（默认首页：新手一键开始）。
 *
 * 命令行参数（自动化测试 / 启动脚本用）：
 *   --runtime <dir>       指定 Runtime 目录（默认自动查找 exe 同级 / 上一级 的 Runtime）
 *   --page <0..4>         启动后直接切到某一页：0 首页 / 1 Claude / 2 Codex / 3 OpenClaw / 4 Hermes
 *   --wizard              启动后直接弹出「新手向导」对话框
 *   --snapshot <png>      抓主窗口截图后退出
 *   --quit-after <ms>     显示若干毫秒后退出
 *   --guide-shot <png>    打开新手向导首页并截图后退出
 *   --apply-test <app> <runtimeRoot> <providerId> <providerName> <baseUrl> <model> <apiKey>
 *                         无人值守测试：只写入配置，把结果写到 <runtimeRoot>\_apply_test_result.txt
 */
int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);

    QApplication a(argc, argv);
    a.setApplicationName("AIDeployStudio");
    a.setOrganizationName("AIDeploy");

    QString runtimeDir;
    int startPage = 0;
    bool wizard = false;
    QString snapshot;
    QString guideShot;
    int quitAfter = -1;
    int stopTestApp = -1;
    QString stopTestOut;
    QStringList applyArgs;

    const QStringList args = a.arguments();
    for (int i = 1; i < args.size(); ++i) {
        const QString &arg = args.at(i);
        if (arg == "--runtime" && i + 1 < args.size())
            runtimeDir = args.at(++i);
        else if (arg == "--page" && i + 1 < args.size())
            startPage = args.at(++i).toInt();
        else if (arg == "--wizard")
            wizard = true;
        else if (arg == "--snapshot" && i + 1 < args.size())
            snapshot = args.at(++i);
        else if (arg == "--quit-after" && i + 1 < args.size())
            quitAfter = args.at(++i).toInt();
        else if (arg == "--guide-shot" && i + 1 < args.size())
            guideShot = args.at(++i);
        else if (arg == "--stop-test" && i + 2 < args.size()) {
            stopTestApp = args.at(++i).toInt();
            stopTestOut = args.at(++i);
        }
        else if (arg == "--apply-test") {
            for (int k = 0; k < 7 && i + 1 < args.size(); ++k)
                applyArgs << args.at(++i);
        }
    }

    /* 只做配置写入测试（不显示窗口） */
    if (applyArgs.size() == 7) {
        GuideConfig c;
        c.appIndex = applyArgs.at(0).toInt();
        const QString rt = applyArgs.at(1);
        c.providerId = applyArgs.at(2);
        c.providerName = applyArgs.at(3);
        c.baseUrl = applyArgs.at(4);
        c.model = applyArgs.at(5);
        c.apiKey = applyArgs.at(6);
        QString err;
        const bool ok = guideApplyConfig(c, rt, &err);
        QFile f(rt + "/_apply_test_result.txt");
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            f.write(ok ? QByteArray("OK\n") : QByteArray("FAIL\n") + err.toUtf8());
            f.close();
        }
        return ok ? 0 : 1;
    }

    /* 停止功能测试（不显示窗口）：--stop-test <appIndex> <outFile> */
    if (stopTestApp >= 0 && !stopTestOut.isEmpty()) {
        const QString rt = runtimeDir.isEmpty() ? locateRuntimeRoot() : runtimeDir;
        const int n = runtimeStopApp(rt, runtimeAppKey(stopTestApp), stopTestApp);
        QFile f(stopTestOut);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            f.write(QByteArray::number(n));
            f.close();
        }
        return 0;
    }

    /* 新手向导截图测试 */
    if (!guideShot.isEmpty()) {
        const QString rt = runtimeDir.isEmpty() ? locateRuntimeRoot() : runtimeDir;
        GuideDialog dlg(rt);
        dlg.show();
        QTimer::singleShot(900, [&dlg, guideShot]() {
            dlg.grab().save(guideShot);
            QApplication::quit();
        });
        return a.exec();
    }

    MainWindow w;
    if (!runtimeDir.isEmpty())
        w.setRuntimeRoot(runtimeDir);
    w.show();
    if (startPage > 0)
        w.showPage(startPage);
    if (wizard)
        QTimer::singleShot(0, &w, [&w]() { w.openGuide(); });

    if (!snapshot.isEmpty()) {
        QTimer::singleShot(900, [&w, snapshot]() {
            w.takeSnapshot(snapshot);
            QApplication::quit();
        });
    } else if (quitAfter > 0) {
        QTimer::singleShot(quitAfter, &a, &QApplication::quit);
    }

    return a.exec();
}