#ifndef HERMES_PAGE_H
#define HERMES_PAGE_H

#include <QMainWindow>
#include <QMap>
#include <QString>
#include <QStringList>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;
class QTableWidget;

namespace hermes_page {


/*
 * Hermes Agent 配置上位机
 * 数据目录（HERMES_HOME，默认 ~/.hermes）：
 *   config.yaml   —— model.default / model.provider / model.base_url ...
 *   .env          —— 各供应商的 API Key 与 Base URL、渠道令牌（KEY=VALUE）
 *
 * 页面：0 总览 / 1 模型配置 / 2 环境变量(.env) / 3 运行与诊断 / 4 关于
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void enableDemoMode();
    void setHermesHome(const QString &dir);
    void setRuntimeDir(const QString &dir);
    void showPage(int index);
    void takeSnapshot(const QString &file);

private slots:
    void onNavChanged(int row);

    // 模型配置页
    void onPresetChanged(int index);
    void onLoadFromConfig();
    void onSaveModelConfig();
    void onShowModelKeyToggled(bool on);
    void onTestModelConnection();

    // .env 页
    void onEnvPresetChanged(int index);
    void onEnvWriteProvider();
    void onEnvTestConnection();
    void onEnvRowChanged();
    void onEnvAddOrUpdate();
    void onEnvDelete();
    void onEnvShowValuesToggled(bool on);

    // 运行与诊断页
    void onBrowseHome();
    void onLoadHome();
    void onAutoDetect();
    void onBrowseRuntime();
    void onLoadRuntime();
    void onRunHermes();
    void onRunDoctor();
    void onRunSetup();
    void onOpenDocs();
    void onOpenHomeFolder();
    void onRunDiagnose();

private:
    QWidget *buildHeader();
    QWidget *buildOverviewPage();
    QWidget *buildModelPage();
    QWidget *buildEnvPage();
    QWidget *buildRunPage();
    QWidget *buildAboutPage();

    // 路径 / 设置
    QString studioDataDir() const;
    QString configYamlPath() const;
    QString envFilePath() const;
    QString runtimeExecutable() const;
    QString loadSetting(const QString &key) const;
    void saveSetting(const QString &key, const QString &value);
    bool isLoaded() const;

    // 读写
    void loadAll();
    bool readTextFile(const QString &path, QString *text, QString *err) const;
    bool writeTextFile(const QString &path, const QString &text, QString *err);
    bool loadConfigModel(QString *modelDefault, QString *provider, QString *baseUrl, QString *apiKey) const;
    bool updateConfigModelBlock(const QString &modelDefault, const QString &provider,
                                const QString &baseUrl, const QString &apiKey, QString *err);
    QString extractModelBlock() const;
    void loadEnv();
    bool writeEnvFile(QString *err);
    QString envValue(const QString &key) const;

    // 刷新
    void refreshAll();
    void refreshHeaderPill();
    void refreshOverview();
    void refreshModelPage();
    void refreshEnvPage();
    void refreshRunPage();
    void runDiagnose(bool withLog);
    void appendLog(const QString &line);

    void seedDemo();

    // ---------- 成员 ----------
    bool m_demo;
    QString m_home;         // HERMES_HOME
    QString m_runtimeDir;
    bool m_loaded;
    QString m_cfgModel;     // config.yaml 的 model.default
    QString m_cfgProvider;
    QString m_cfgBaseUrl;
    QString m_cfgApiKey;
    QMap<QString, QString> m_env;     // .env 解析结果
    QStringList m_envOrder;           // .env 变量顺序
    bool m_envShowValues;

    QListWidget *m_nav;
    QStackedWidget *m_stack;
    QLabel *m_headerPill;

    // 总览
    QLabel *m_ovModelVal; QLabel *m_ovModelSub;
    QLabel *m_ovProviderVal; QLabel *m_ovProviderSub;
    QLabel *m_ovKeysVal; QLabel *m_ovKeysSub;
    QLabel *m_ovStatusVal; QLabel *m_ovStatusSub;
    QTableWidget *m_ovKeyTable;
    QPushButton *m_btnOvRun;
    QPushButton *m_btnOvDiag;
    QPushButton *m_btnOvDocs;
    QPushButton *m_btnOvFolder;

    // 模型配置页
    QComboBox *m_cbModelPreset;
    QLabel *m_lblModelPresetNote;
    QLineEdit *m_edDefaultModel;
    QComboBox *m_cbProvider;
    QLineEdit *m_edBaseUrl;
    QLineEdit *m_edApiKey;
    QCheckBox *m_chkShowKey;
    QPushButton *m_btnTestModel;
    QPushButton *m_btnSaveModel;
    QPushButton *m_btnReloadModel;
    QLabel *m_lblModelMsg;
    QLabel *m_lblModelTest;
    QPlainTextEdit *m_previewModelBlock;

    // .env 页
    QComboBox *m_cbEnvPreset;
    QLineEdit *m_edEnvKeyName;
    QLineEdit *m_edEnvKeyValue;
    QLineEdit *m_edEnvBaseName;
    QLineEdit *m_edEnvBaseValue;
    QCheckBox *m_chkEnvShowKey;
    QPushButton *m_btnEnvWrite;
    QPushButton *m_btnEnvTest;
    QLabel *m_lblEnvFormMsg;
    QTableWidget *m_tblEnv;
    QCheckBox *m_chkEnvShowAll;
    QLineEdit *m_edEnvVarName;
    QLineEdit *m_edEnvVarValue;
    QPushButton *m_btnEnvSet;
    QPushButton *m_btnEnvDel;
    QLabel *m_lblEnvTableMsg;

    // 运行与诊断页
    QLineEdit *m_edHome;
    QPushButton *m_btnBrowseHome;
    QPushButton *m_btnLoadHome;
    QPushButton *m_btnAutoDetect;
    QLineEdit *m_edRuntime;
    QPushButton *m_btnBrowseRuntime;
    QPushButton *m_btnLoadRuntime;
    QLabel *m_lblRunHint;
    QPushButton *m_btnRunHermes;
    QPushButton *m_btnDoctor;
    QPushButton *m_btnSetup;
    QPushButton *m_btnDocs;
    QPushButton *m_btnHomeFolder;
    QPushButton *m_btnDiag;
    QTableWidget *m_tblDiag;
    QPlainTextEdit *m_log;
};

} // namespace hermes_page

#endif // HERMES_PAGE_H