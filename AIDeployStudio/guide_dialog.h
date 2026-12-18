#ifndef GUIDE_DIALOG_H
#define GUIDE_DIALOG_H

#include <QDialog>
#include <QString>
#include <QStringList>
#include <QVector>

class QLabel;
class QPushButton;
class QStackedWidget;

/*
 * AIDeploy 新手向导
 *
 * 给第一次使用的人准备的「三步走」：
 *   第 1 步：点选想用的 AI（Claude Code / Codex / OpenClaw / Hermes）
 *   第 2 步：在对话框里选供应商、粘贴 API Key（可点按钮测试连接）
 *   第 3 步：确认后自动写入配置文件，并在新窗口启动对应的 AI
 *
 * 运行程序（Runtime）随部署包一起放在 Runtime\ 下，不需要用户另外准备任何东西。
 */

struct GuideProviderPreset
{
    QString id;             // 内部 id（写到 OpenClaw / Hermes 配置里）
    QString name;           // 显示名称
    QString note;           // 一句话说明
    QString keyUrl;         // 申请 API Key 的网页
    QString claudeBase;     // Anthropic 协议 Base URL（Claude Code 用）
    QStringList claudeModels;
    QString openaiBase;     // OpenAI 兼容协议 Base URL（Codex / OpenClaw / Hermes 用）
    QStringList openaiModels;
};

struct GuideConfig
{
    int appIndex;           // 0 Claude Code, 1 Codex, 2 OpenClaw, 3 Hermes
    QString providerId;
    QString providerName;
    QString baseUrl;
    QString model;
    QString apiKey;
    QString keyUrl;

    GuideConfig() : appIndex(0) {}
};

QVector<GuideProviderPreset> guidePresets();
QString guideAppName(int appIndex);
QString guideAppExeName(int appIndex);

/* 寻找 Runtime 目录（部署包里是 <产品目录>\Runtime） */
QString locateRuntimeRoot();
QString locateRuntimeRootFrom(const QString &appDir);

/* 某个 AI 的运行时目录 / 是否就绪 */
QString guideRuntimePath(const QString &runtimeRoot, int appIndex);
bool guideRuntimeReady(const QString &runtimeRoot, int appIndex);

/* 把配置写进对应运行时目录（返回错误说明） */
bool guideApplyConfig(const GuideConfig &cfg, const QString &runtimeRoot, QString *err);
QString guideApplyTargetDesc(const GuideConfig &cfg, const QString &runtimeRoot);

/* 在新窗口启动对应的 AI */
bool guideLaunchApp(const GuideConfig &cfg, const QString &runtimeRoot, QString *err);

/* 连接测试（同步，显示用的结果文本），ok 返回测试是否通过 */
QString guideTestConnection(const GuideConfig &cfg, bool *ok);

class GuideDialog : public QDialog
{
    Q_OBJECT
public:
    explicit GuideDialog(const QString &runtimeRoot, QWidget *parent = nullptr);

private slots:
    void onNext();
    void onBack();
    void onStart();
    void onSaveOnly();

private:
    bool showProviderDialog();
    void updateSummary();
    void doApply(bool launch);
    void refreshCards();

    QString m_runtimeRoot;
    int m_app;
    int m_step;
    GuideConfig m_cfg;

    QLabel *m_stepLbl;
    QStackedWidget *m_stack;
    QPushButton *m_cards[4];
    QLabel *m_cardStatus[4];
    QLabel *m_summary;
    QPushButton *m_btnNext;
    QPushButton *m_btnStart;
    QPushButton *m_btnSaveOnly;
    QPushButton *m_btnBack;
};

#endif // GUIDE_DIALOG_H