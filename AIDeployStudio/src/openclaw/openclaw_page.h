#ifndef OPENCLAW_PAGE_H
#define OPENCLAW_PAGE_H

#include <QMainWindow>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QTableWidget;
class QTimer;

namespace openclaw_page {


/*
 * 数据模型：一个模型供应商（对应 openclaw.json 的 models.providers.<key>）
 */
struct OcProvider {
    QString id;          // 供应商键名，例如 deepseek / ollama
    QString api;         // 接口类型，例如 openai-completions
    QString baseUrl;
    QString apiKey;
    QStringList models;  // 模型 id 列表
    QString rawModelsJson; // 保留原始 models 数组（避免丢掉 name/contextWindow 等字段）
};

/* 插件信息（从 data/extensions/<目录>/package.json 读取） */
struct OcPlugin {
    QString folder;
    QString name;
    QString version;
    QString description;
};

/*
 * OpenClaw 控制台主窗口
 * 页面：0 总览 / 1 模型与供应商 / 2 渠道插件 / 3 网关与安全 / 4 运行诊断 / 5 关于
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void enableDemoMode();
    void setDataDir(const QString &dir);      // 用户选择的 data 目录（含 .openclaw 与 extensions）
    void setRuntimeDir(const QString &dir);   // OpenClaw 运行时目录（含 openclaw.cmd）
    void showPage(int index);
    void takeSnapshot(const QString &file);

private slots:
    void onNavChanged(int row);

    // 模型与供应商
    void onProviderRowChanged();
    void onProviderNew();
    void onProviderDelete();
    void onProviderSave();
    void onAgentModelSave();
    void onGenerateFallbackList();
    void onShowKeyToggled(bool on);

    // 网关与安全
    void onGatewaySave();
    void onGenToken();

    // 运行诊断
    void onBrowseDataDir();
    void onLoadDataDir();
    void onAutoDetect();
    void onBrowseRuntime();
    void onLoadRuntime();
    void onOpenWebConsole();
    void onLaunchGateway();
    void onLaunchDoctor();
    void onOpenLogsDir();
    void onRefreshLog();
    void onOpenDataFolder();
    void onRunDiagnose();

private:
    QWidget *buildHeader();
    QWidget *buildOverviewPage();
    QWidget *buildModelsPage();
    QWidget *buildChannelsPage();
    QWidget *buildGatewayPage();
    QWidget *buildRunPage();
    QWidget *buildAboutPage();

    // ---------- 路径 ----------
    QString studioDataDir() const;          // 本程序自己的数据（设置、演示）
    QString openclawDir() const;            // <dataDir>/.openclaw
    QString openclawJsonPath() const;       // <dataDir>/.openclaw/openclaw.json
    QString extensionsDir() const;          // <dataDir>/extensions
    QString logsDir() const;                // <dataDir>/logs
    QString openclawCmdPath() const;        // 运行时 openclaw.cmd
    QString nodeExePath() const;            // 运行时 node.exe（可能在同目录或上级）

    bool isLoaded() const;                  // 是否已找到 openclaw.json
    QString loadSetting(const QString &key) const;
    void saveSetting(const QString &key, const QString &value);
    void saveRootSetting();

    // ---------- 配置读写 ----------
    bool readConfig(QJsonObject *root, QString *err) const;
    bool writeConfig(const QJsonObject &root, QString *err);
    void reloadAll();
    void loadProvidersFromConfig(const QJsonObject &root);
    QJsonObject buildProvidersJson() const;
    void loadPlugins();
    void applyGatewayToUi(const QJsonObject &root);

    // ---------- 刷新 ----------
    void refreshAll();
    void refreshHeaderPill();
    void refreshOverview();
    void refreshProviderTable();
    void refreshProviderForm();
    void refreshAgentModelUi();
    void refreshChannelsPage();
    void refreshGatewayUi();
    void refreshRunPage();
    void appendLog(const QString &line);
    void appendRuntimeLog(const QString &text);
    void runDiagnose(bool withLog);

    // ---------- 演示数据 ----------
    void seedDemo();

    // ---------- 成员 ----------
    bool m_demo;
    QString m_dataDir;      // 例如 H:\data
    QString m_runtimeDir;   // 例如 D:\openclaw-runtime

    QJsonObject m_config;       // 内存里的 openclaw.json
    bool m_configLoaded;
    QList<OcProvider> m_providers;
    QList<OcPlugin> m_plugins;
    int m_curProvider;          // 表单当前编辑的供应商下标（-1 表示新建）

    // 顶部
    QListWidget *m_nav;
    QStackedWidget *m_stack;
    QLabel *m_headerPill;

    // 总览
    QLabel *m_ovModelVal; QLabel *m_ovModelSub;
    QLabel *m_ovProvidersVal; QLabel *m_ovProvidersSub;
    QLabel *m_ovPluginsVal; QLabel *m_ovPluginsSub;
    QLabel *m_ovGatewayVal; QLabel *m_ovGatewaySub;
    QTableWidget *m_ovProviderTable;
    QPushButton *m_btnOvWeb;
    QPushButton *m_btnOvGateway;
    QPushButton *m_btnOvDiag;
    QPushButton *m_btnOvFolder;

    // 模型与供应商页
    QComboBox *m_cbPrimary;
    QLineEdit *m_edFallbacks;
    QPushButton *m_btnAgentSave;
    QPushButton *m_btnGenFallback;
    QTableWidget *m_tblProviders;
    QLabel *m_lblProvId;
    QComboBox *m_cbApiType;
    QLineEdit *m_edProvBase;
    QLineEdit *m_edProvKey;
    QCheckBox *m_chkProvShowKey;
    QLineEdit *m_edProvModels;
    QPushButton *m_btnProvNew;
    QPushButton *m_btnProvDelete;
    QPushButton *m_btnProvSave;
    QLabel *m_lblProvMsg;

    // 渠道插件页
    QTableWidget *m_tblPlugins;
    QLabel *m_lblPluginCount;
    QLabel *m_lblPluginDetail;

    // 网关与安全页
    QSpinBox *m_spPort;
    QComboBox *m_cbBind;
    QComboBox *m_cbAuthMode;
    QLineEdit *m_edToken;
    QPushButton *m_btnGenToken;
    QCheckBox *m_chkShowToken;
    QCheckBox *m_chkInsecure;
    QPlainTextEdit *m_edOrigins;
    QLabel *m_lblSecTitle;
    QLabel *m_lblSecDetail;
    QPushButton *m_btnGwSave;
    QLabel *m_lblGwMsg;

    // 运行诊断页
    QLineEdit *m_edDataDir;
    QPushButton *m_btnBrowseData;
    QPushButton *m_btnLoadData;
    QPushButton *m_btnAutoDetect;
    QLineEdit *m_edRuntime;
    QPushButton *m_btnBrowseRuntime;
    QPushButton *m_btnLoadRuntime;
    QLabel *m_lblRunHint;
    QPushButton *m_btnOpenWeb;
    QPushButton *m_btnGateway;
    QPushButton *m_btnDoctor;
    QPushButton *m_btnLogsDir;
    QPushButton *m_btnRefreshLog;
    QPushButton *m_btnDiag;
    QTableWidget *m_tblDiag;
    QPlainTextEdit *m_log;
};

} // namespace openclaw_page

#endif // OPENCLAW_PAGE_H