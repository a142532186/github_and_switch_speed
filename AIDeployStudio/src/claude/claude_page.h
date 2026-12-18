#ifndef CLAUDE_PAGE_H
#define CLAUDE_PAGE_H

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

namespace claude_page {


/* 一条 Claude Code 供应商配置（对应 cc-switch 里 app_type='claude' 的一行） */
struct ClaudeProvider
{
    QString id;
    QString name;
    QString baseUrl;
    QString apiKey;
    QString model;
    bool    active;

    ClaudeProvider() : active(false) {}
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    /* 供命令行参数调用 */
    void setRootDir(const QString &dir);       // 指定 ClaudeCodePortable 便携包目录
    void enableDemoMode();                     // 演示数据（不读写真实配置）
    void showPage(int index);
    void takeSnapshot(const QString &file);    // 抓取窗口截图后由外部退出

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
    void onLaunchClaude();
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
    QString studioDataDir() const;             // 本程序自己的数据目录
    QString portableDbPath() const;            // <root>/data/.cc-switch/cc-switch.db
    QString claudeExePath() const;             // <root>/bin/windows-x64/claude.exe
    QString ccsExePath() const;                // <root>/bin/windows-x64/cc-switch.exe
    QString batPath() const;                   // <root>/ClaudePortable.bat
    QString bindingScriptPath() const;         // <root>/lib/binding.ps1
    bool    isPortableLoaded() const;
    QString loadRootSetting() const;
    void    saveRootSetting(const QString &dir);

    /* ---------- 供应商数据读写 ---------- */
    QList<ClaudeProvider> readProvidersFromDb(const QString &dbPath) const;
    QList<ClaudeProvider> readProvidersFromJson() const;
    bool writeProvidersToJson(const QList<ClaudeProvider> &list, QString *err);
    bool saveProviderToDb(const ClaudeProvider &p, QString *err);
    bool saveProviderToJson(const ClaudeProvider &p, QString *err);
    bool setActiveInDb(const QString &id, QString *err);
    bool setActiveInJson(const QString &id, QString *err);
    bool deleteInDb(const QString &id, QString *err);
    bool deleteInJson(const QString &id, QString *err);
    void reloadProviders();
    const ClaudeProvider *currentProvider() const;
    void seedDemoProviders();

    /* ---------- 界面刷新 ---------- */
    void refreshAll();
    void refreshOverview();
    void refreshProviderTable();
    void refreshRunPage();
    void refreshBindPage();
    void updateHeaderPill();
    void fillFormFromPreset(int index);
    void loadProviderIntoForm(const ClaudeProvider &p);
    void appendLog(const QString &line);
    void setTestResult(bool ok, const QString &text);
    void clearTestResult();
    bool testConnection(const QString &baseUrl, const QString &apiKey,
                        const QString &model, QString *message);

    /* ---------- 诊断 / 启动 / 绑定 ---------- */
    QString pickModelForTest(const QString &baseUrl, const QString &model) const;
    QString detectClaudeVersion();
    void    runDiagnose(bool withLog);
    void    launchConsoleBat(const QString &batFile);
    bool    startDetachedExe(const QString &exePath, const QString &workDir);

    /* ---------- 成员变量 ---------- */
    bool    m_demo;
    QString m_root;
    QString m_claudeVersion;
    QList<ClaudeProvider> m_providers;

    bool    m_hasTest;
    bool    m_lastTestOk;
    QString m_lastTestMsg;

    /* 顶部导航 */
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

} // namespace claude_page

#endif // CLAUDE_PAGE_H