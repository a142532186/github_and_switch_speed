#ifndef CODEX_PAGE_H
#define CODEX_PAGE_H

#include <QList>
#include <QMainWindow>
#include <QString>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;
class QTableWidget;

namespace codex_page {


/* 一条 Codex 供应商配置（cc-switch 里 app_type='codex' 的一行 + 原生 auth.json/config.toml） */
struct CodexProvider
{
    QString id;
    QString name;
    QString baseUrl;
    QString apiKey;
    QString model;
    QString effort;      // model_reasoning_effort：minimal / low / medium / high（可空）
    bool    active;

    CodexProvider() : active(false) {}
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    /* 供命令行参数调用 */
    void setRootDir(const QString &dir);
    void enableDemoMode();
    void showPage(int index);
    void takeSnapshot(const QString &file);

private slots:
    void onNavChanged(int row);

    /* API 配置页 */
    void onPresetChanged(int index);
    void onShowKeyToggled(bool on);
    void onTestClicked();
    void onSaveClicked();
    void onClearClicked();
    void onActivateClicked();
    void onDeleteClicked();

    /* 运行与诊断页 */
    void onBrowseRoot();
    void onLoadRoot();
    void onAutoDetectRoot();
    void onLaunchCodex();
    void onLaunchCcs();
    void onCheckVersion();
    void onOpenDataDir();

    /* 总览页快捷按钮 */
    void onQuickTest();
    void onQuickLaunch();
    void onQuickCcs();
    void onQuickOpenDir();

    /* 设备绑定页 */
    void onCheckBinding();
    void onUnbind();
    void onRefreshBinding();

private:
    /* ---------- 界面构建 ---------- */
    void     setupUi();
    QWidget *buildHeader();
    QWidget *buildOverviewPage();
    QWidget *buildConfigPage();
    QWidget *buildRunPage();
    QWidget *buildBindPage();
    QWidget *buildAboutPage();

    /* ---------- 路径与状态 ---------- */
    QString studioDataDir() const;
    QString portableDbPath() const;
    QString codexExePath() const;
    QString ccsExePath() const;
    QString batPath() const;
    QString bindingScriptPath() const;
    QString codexHome() const;              // <root>/data/.codex
    QString authJsonPath() const;
    QString configTomlPath() const;
    bool    isPortableLoaded() const;
    QString loadRootSetting() const;
    void    saveRootSetting(const QString &dir);

    /* ---------- 供应商数据读写 ---------- */
    QList<CodexProvider> readProvidersFromDb(const QString &dbPath) const;
    QList<CodexProvider> readProvidersFromJson() const;
    bool writeProvidersToJson(const QList<CodexProvider> &list, QString *err);
    bool saveProviderToDb(const CodexProvider &p, QString *err);
    bool saveProviderToJson(const CodexProvider &p, QString *err);
    bool setActiveInDb(const QString &id, QString *err);
    bool setActiveInJson(const QString &id, QString *err);
    bool deleteInDb(const QString &id, QString *err);
    bool deleteInJson(const QString &id, QString *err);
    bool writeCodexNativeFiles(const CodexProvider &p, QString *err);
    void reloadProviders();
    const CodexProvider *currentProvider() const;
    void seedDemoProviders();

    /* ---------- 界面刷新 ---------- */
    void refreshAll();
    void refreshOverview();
    void refreshProviderTable();
    void refreshRunPage();
    void refreshBindPage();
    void updateHeaderPill();
    void fillFormFromPreset(int index);
    void loadProviderIntoForm(const CodexProvider &p);
    void appendLog(const QString &line);
    void setTestResult(bool ok, const QString &text);
    void clearTestResult();
    bool testConnection(const QString &baseUrl, const QString &apiKey, QString *message);

    /* ---------- 诊断 / 启动 / 绑定 ---------- */
    QString detectCodexVersion();
    void    runDiagnose(bool withLog);
    void    launchConsoleBat(const QString &batFile);

    /* ---------- 成员变量 ---------- */
    bool    m_demo;
    QString m_root;
    QString m_codexVersion;
    QList<CodexProvider> m_providers;

    bool    m_hasTest;
    bool    m_lastTestOk;
    QString m_lastTestMsg;

    QListWidget    *m_nav;
    QStackedWidget *m_stack;
    QLabel         *m_headerPill;

    /* 总览页 */
    QLabel       *m_ovProviderVal;
    QLabel       *m_ovProviderSub;
    QLabel       *m_ovModelVal;
    QLabel       *m_ovModelSub;
    QLabel       *m_ovTestVal;
    QLabel       *m_ovTestSub;
    QLabel       *m_ovPkgVal;
    QLabel       *m_ovPkgSub;
    QPushButton  *m_btnOvTest;
    QPushButton  *m_btnOvLaunch;
    QPushButton  *m_btnOvCcs;
    QPushButton  *m_btnOvOpenDir;
    QTableWidget *m_ovTable;

    /* API 配置页 */
    QComboBox    *m_cbPreset;
    QLabel       *m_lblPresetNote;
    QLineEdit    *m_edName;
    QLineEdit    *m_edBase;
    QLineEdit    *m_edKey;
    QCheckBox    *m_chkShowKey;
    QComboBox    *m_cbModel;
    QComboBox    *m_cbEffort;
    QLabel       *m_lblTestResult;
    QLabel       *m_lblSaveMsg;
    QPushButton  *m_btnTest;
    QPushButton  *m_btnSave;
    QPushButton  *m_btnClear;
    QTableWidget *m_tblProviders;
    QPushButton  *m_btnActivate;
    QPushButton  *m_btnDelete;

    /* 运行与诊断页 */
    QLineEdit      *m_edRoot;
    QPushButton    *m_btnBrowse;
    QPushButton    *m_btnLoadRoot;
    QPushButton    *m_btnAutoDetect;
    QLabel         *m_lblRootHint;
    QPushButton    *m_btnLaunch;
    QPushButton    *m_btnCcs;
    QPushButton    *m_btnVersion;
    QPushButton    *m_btnOpenData;
    QPushButton    *m_btnDiag;
    QTableWidget   *m_tblDiag;
    QPlainTextEdit *m_log;

    /* 设备绑定页 */
    QLabel      *m_lblLock1;
    QLabel      *m_lblLock2;
    QLabel      *m_lblBindResult;
    QPushButton *m_btnBindCheck;
    QPushButton *m_btnUnbind;
    QPushButton *m_btnBindRefresh;
};

} // namespace codex_page

#endif // CODEX_PAGE_H