#ifndef DIALOG_H
#define DIALOG_H

#include <QDialog>
#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QTabWidget>
#include <QTableWidget>
#include <QPlainTextEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QTimer>
#include <QVector>
#include <QFile>
#include <QFrame>

#include "appconfig.h"
#include "proxyserver.h"
#include "pacserver.h"
#include "speedtest.h"
#include "systemproxy.h"

QT_CHARTS_USE_NAMESPACE

class Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Dialog(QWidget *parent = nullptr);
    ~Dialog();

    /* 自测模式：自动启动加速，seconds 秒后自动停止并关闭窗口 */
    void autoStartForTest(int seconds);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onStartClicked();
    void onUiTick();
    void onNodeComboChanged(int idx);
    void onSiteComboChanged(int idx);

    void onProxyLog(const QString &msg);
    void onConnOpened(int id, const QString &host, quint16 port,
                      const QString &nodeName, const QString &type);
    void onConnClosed(int id, quint8 status, quint64 up, quint64 down,
                      bool ok, const QString &err);
    void onProxyFailover(int newIndex, const QString &newName, const QString &reason);

    void onAddNode();
    void onUpdateNode();
    void onDeleteNode();
    void onTestLatency();
    void onLatencyResult(int index, int ms, bool ok);
    void onLatencyFinished();
    void onImportConfig();
    void onSetActiveNode();
    void onNodeTableItemChanged(QTableWidgetItem *item);

    void onApplyDomains();
    void onRestoreDefaultDomains();

    void onStartSpeedTest();
    void onTestPhaseStarted(const QString &phase, const QString &desc);
    void onTestPhaseFinished(const QString &phase, const SpeedTester::Result &r);
    void onTestProgress(qint64 bytes, int elapsedMs, bool firstByte);
    void onTestAllFinished();

    void onSaveLog();

private:
    void setupUi();
    void buildConnTab();
    void buildNodeTab();
    void buildDomainTab();
    void buildSpeedTab();
    void buildLogTab();
    QFrame *makeCard(const QString &title, QLabel **valueOut, const QString &initText);

    void loadConfigToUi();
    void saveConfigFromUi();
    void applySite(const QString &siteId, bool save);
    void setSiteComboSilently(const QString &siteId);
    void rebuildNodeTable();
    void rebuildNodeCombo();
    void fillNodeForm(int row);
    int nodeIndexFromRow(int row) const;
    int rowOfNodeIndex(int idx) const;
    QList<ProxyServer::Node> proxyNodes() const;

    void appendLog(const QString &msg);
    void setUiState(bool running);
    void updateBadge(const QString &text, const QString &color);
    bool startAccel();
    void stopAccel();
    bool openCsv();
    void closeCsv();
    void appendChartSample(double downKBps, double upKBps);
    QString activeNodeName() const;
    void updateModeHint();
    void testLog(const QString &msg);
    void setResultBanner(const QString &state, const QString &title, const QString &detail);
    void cleanupSpeedTestArtifacts();

    /* 配置与状态 */
    AppConfig m_cfg;
    QString m_cfgPath;
    bool m_nodeTableLoading = false;
    enum State { StStopped = 0, StRunning = 1 };
    State m_state = StStopped;
    SystemProxy::Snapshot m_sysSnap;
    bool m_gitApplied = false;

    /* 顶部控制 */
    QPushButton *m_startBtn = nullptr;
    QComboBox *m_siteCombo = nullptr;
    QComboBox *m_modeCombo = nullptr;
    QComboBox *m_nodeCombo = nullptr;
    QCheckBox *m_gitCheck = nullptr;
    QCheckBox *m_csvCheck = nullptr;
    QLabel *m_badge = nullptr;
    QLabel *m_portHint = nullptr;
    QLabel *m_modeHint = nullptr;
    QString m_testPhase;

    /* KPI 卡片 */
    QLabel *m_kpiNode = nullptr;
    QLabel *m_kpiDown = nullptr;
    QLabel *m_kpiUp = nullptr;
    QLabel *m_kpiActive = nullptr;
    QLabel *m_kpiTotal = nullptr;
    QLabel *m_kpiReq = nullptr;

    /* 速率曲线 */
    QChart *m_chart = nullptr;
    QChartView *m_chartView = nullptr;
    QLineSeries *m_downSeries = nullptr;
    QLineSeries *m_upSeries = nullptr;
    QValueAxis *m_axisX = nullptr;
    QValueAxis *m_axisY = nullptr;
    QVector<double> m_downHist;
    QVector<double> m_upHist;
    static const int kChartPoints = 120;

    /* 各页 */
    QTabWidget *m_tabs = nullptr;

    QTableWidget *m_connTable = nullptr;

    QTableWidget *m_nodeTable = nullptr;
    QLineEdit *m_nodeNameEdit = nullptr;
    QLineEdit *m_nodeHostEdit = nullptr;
    QLineEdit *m_nodePortEdit = nullptr;
    QLineEdit *m_nodeUserEdit = nullptr;
    QLineEdit *m_nodePassEdit = nullptr;
    QPushButton *m_testLatencyBtn = nullptr;
    QPushButton *m_importBtn = nullptr;
    QVector<int> m_latencyCfgIdx;

    QPlainTextEdit *m_domainEdit = nullptr;

    QLineEdit *m_speedUrlEdit = nullptr;
    QPushButton *m_speedBtn = nullptr;
    QProgressBar *m_speedProgress = nullptr;
    QLabel *m_speedStatus = nullptr;
    QLabel *m_directSpeedLabel = nullptr;
    QLabel *m_directTtfbLabel = nullptr;
    QLabel *m_proxySpeedLabel = nullptr;
    QLabel *m_proxyTtfbLabel = nullptr;
    QLabel *m_ratioLabel = nullptr;
    QFrame *m_resultFrame = nullptr;
    QLabel *m_resultTitle = nullptr;
    QLabel *m_resultDetail = nullptr;
    QPlainTextEdit *m_speedLog = nullptr;
    double m_directKBps = -1.0;
    double m_proxyKBps = -1.0;

    QPlainTextEdit *m_logEdit = nullptr;

    /* 引擎 */
    ProxyServer *m_proxy = nullptr;
    PacServer *m_pac = nullptr;
    SpeedTester *m_tester = nullptr;
    NodeLatencyTester *m_latency = nullptr;

    /* 定时与统计 */
    QTimer *m_uiTimer = nullptr;
    quint64 m_prevUp = 0;
    quint64 m_prevDown = 0;

    /* CSV 记录 */
    QFile *m_csvFile = nullptr;
    QString m_csvDir;
    int m_csvTick = 0;
};

#endif // DIALOG_H