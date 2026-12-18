#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QLabel;
class QListWidget;
class QPushButton;
class QStackedWidget;
class QCloseEvent;

namespace claude_page   { class MainWindow; }
namespace codex_page    { class MainWindow; }
namespace openclaw_page { class MainWindow; }
namespace hermes_page   { class MainWindow; }

/*
 * AIDeploy Studio —— 四合一 AI 桌面工作台
 *
 * 把原来四个独立的 Qt 上位机（ClaudeStudio / CodexStudio /
 * OpenClawConsole / HermesStudio）整合进同一个程序，并在首页提供
 * 「新手一键开始」向导：选 AI → 填 API Key → 自动写配置并启动。
 * 四个 AI 的运行程序随程序放在 Runtime\ 目录，不需要用户另外安装。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void setRuntimeRoot(const QString &dir);
    QString runtimeRoot() const { return m_runtimeRoot; }

    void openGuide();
    void showPage(int index);
    void takeSnapshot(const QString &file);

private slots:
    void onNavChanged(int row);
    void onGuideClicked();
    void onOpenRuntimeDir();
    void onRedetectRuntime();
    void onStopAllClicked();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QWidget *buildHomePage();
    QWidget *buildSidebar();
    void applyRuntimeToPages();
    void refreshRuntimeStatus();
    int stopApp(int appIndex, bool showResult = true);
    int stopAllApps(bool showResult = true);

    QString m_runtimeRoot;
    QListWidget *m_nav;
    QStackedWidget *m_stack;
    QLabel *m_sideStatus;
    QLabel *m_homeRuntime;
    QLabel *m_cardStatus[4];
    QPushButton *m_homeGuideBtn;
    QPushButton *m_stopAllBtn;
    QPushButton *m_cardStop[4];

    claude_page::MainWindow   *m_claude;
    codex_page::MainWindow    *m_codex;
    openclaw_page::MainWindow *m_openclaw;
    hermes_page::MainWindow   *m_hermes;
};

#endif // MAINWINDOW_H