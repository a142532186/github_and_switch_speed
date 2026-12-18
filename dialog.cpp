#include "dialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QStyle>
#include <QCloseEvent>
#include <QMessageBox>
#include <QFileDialog>
#include <QIntValidator>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QTextStream>
#include <QDir>
#include <QCoreApplication>
#include <QDateTime>
#include <QTime>
#include <QSignalBlocker>
#include <QDebug>
#include <cmath>

/* ============================ 工具函数 ============================ */

static QString formatSpeed(double bytesPerSec)
{
    if (bytesPerSec < 1024.0)
        return QString::number(bytesPerSec, 'f', 0) + " B/s";
    if (bytesPerSec < 1024.0 * 1024.0)
        return QString::number(bytesPerSec / 1024.0, 'f', 1) + " KB/s";
    return QString::number(bytesPerSec / 1024.0 / 1024.0, 'f', 2) + " MB/s";
}

static QString formatBytes(quint64 b)
{
    if (b < 1024ULL)
        return QString::number(b) + " B";
    if (b < 1024ULL * 1024ULL)
        return QString::number(b / 1024.0, 'f', 1) + " KB";
    if (b < 1024ULL * 1024ULL * 1024ULL)
        return QString::number(b / 1024.0 / 1024.0, 'f', 2) + " MB";
    return QString::number(b / 1024.0 / 1024.0 / 1024.0, 'f', 2) + " GB";
}

/* ============================ 构造 / 析构 ============================ */

Dialog::Dialog(QWidget *parent) : QDialog(parent)
{
    m_cfgPath = QCoreApplication::applicationDirPath() + "/speed_config.json";
    m_cfg = AppConfig::load(m_cfgPath);

    m_proxy = new ProxyServer(this);
    m_pac = new PacServer(this);
    m_tester = new SpeedTester(this);
    m_latency = new NodeLatencyTester(this);

    m_uiTimer = new QTimer(this);
    m_uiTimer->setInterval(500);
    connect(m_uiTimer, &QTimer::timeout, this, &Dialog::onUiTick);

    connect(m_proxy, &ProxyServer::logMessage, this, &Dialog::onProxyLog);
    connect(m_proxy, &ProxyServer::connectionOpened, this, &Dialog::onConnOpened);
    connect(m_proxy, &ProxyServer::connectionClosed, this, &Dialog::onConnClosed);
    connect(m_proxy, &ProxyServer::failover, this, &Dialog::onProxyFailover);
    connect(m_latency, &NodeLatencyTester::latencyResult, this, &Dialog::onLatencyResult);
    connect(m_latency, &NodeLatencyTester::finished, this, &Dialog::onLatencyFinished);
    connect(m_tester, &SpeedTester::siteStarted, this, &Dialog::onTestSiteStarted);
    connect(m_tester, &SpeedTester::phaseStarted, this, &Dialog::onTestPhaseStarted);
    connect(m_tester, &SpeedTester::phaseFinished, this, &Dialog::onTestPhaseFinished);
    connect(m_tester, &SpeedTester::progress, this, &Dialog::onTestProgress);
    connect(m_tester, &SpeedTester::siteFinished, this, &Dialog::onTestSiteFinished);
    connect(m_tester, &SpeedTester::allFinished, this, &Dialog::onTestAllFinished);

    setupUi();
    loadConfigToUi();
    setUiState(false);
    appendLog("程序就绪，配置文件: " + m_cfgPath);
}

Dialog::~Dialog()
{
    if (m_state == StRunning)
        stopAccel();
    closeCsv();
}

void Dialog::closeEvent(QCloseEvent *event)
{
    if (m_state == StRunning)
        stopAccel();
    saveConfigFromUi();
    m_cfg.save(m_cfgPath);
    event->accept();
}

/* ============================ 界面搭建 ============================ */

QFrame *Dialog::makeCard(const QString &title, QLabel **valueOut, const QString &initText)
{
    QFrame *f = new QFrame;
    f->setObjectName("kpiCard");
    f->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    QVBoxLayout *l = new QVBoxLayout(f);
    l->setContentsMargins(12, 8, 12, 8);
    l->setSpacing(2);

    QLabel *t = new QLabel(title);
    t->setObjectName("kpiTitle");
    QLabel *v = new QLabel(initText);
    v->setObjectName("kpiValue");
    v->setTextInteractionFlags(Qt::TextSelectableByMouse);

    l->addWidget(t);
    l->addWidget(v);
    if (valueOut)
        *valueOut = v;
    return f;
}

void Dialog::setupUi()
{
    setWindowTitle("网络加速上位机 · Speed Qt V7");
    resize(1280, 880);
    setMinimumSize(1060, 720);

    setStyleSheet(R"(
        QDialog { background: #f3f5f9; }
        QLabel { color: #1f2937; }
        QFrame#card { background: #ffffff; border: 1px solid #e3e8ef; border-radius: 10px; }
        QFrame#kpiCard { background: #ffffff; border: 1px solid #e3e8ef; border-radius: 10px; }
        QLabel#kpiTitle { color: #7b8794; font-size: 12px; }
        QLabel#kpiValue { color: #111827; font-size: 17px; font-weight: 600; }
        QLabel#badge { color: #ffffff; background: #94a3b8; border-radius: 11px; padding: 3px 14px; font-size: 12px; font-weight: 600; }
        QPushButton { background: #ffffff; border: 1px solid #cfd8e3; border-radius: 6px; padding: 6px 14px; color: #1f2937; }
        QPushButton:hover { background: #eef3fb; border-color: #9db7e8; }
        QPushButton:pressed { background: #e0e9f8; }
        QPushButton:disabled { color: #9aa4b2; background: #f1f3f6; }
        QPushButton#startBtn { color: white; font-size: 16px; font-weight: 700; border: none; border-radius: 8px; padding: 10px 26px; background: #16a34a; }
        QPushButton#startBtn:hover { background: #15803d; }
        QPushButton#startBtn[running="true"] { background: #dc2626; }
        QPushButton#startBtn[running="true"]:hover { background: #b91c1c; }
        QPushButton#primaryBtn { background: #2f6fed; color: white; border: none; }
        QPushButton#primaryBtn:hover { background: #2459c9; }
        QComboBox, QLineEdit { background: #ffffff; border: 1px solid #cfd8e3; border-radius: 6px; padding: 4px 8px; min-height: 22px; color: #1f2937; }
        QPlainTextEdit { background: #ffffff; border: 1px solid #e3e8ef; border-radius: 8px; color: #1f2937; }
        QTableWidget { background: #ffffff; border: 1px solid #e3e8ef; border-radius: 8px; gridline-color: #eef1f5; alternate-background-color: #f8fafc; }
        QHeaderView::section { background: #f8fafc; color: #475569; border: none; border-bottom: 1px solid #e3e8ef; padding: 5px 6px; font-weight: 600; }
        QTabWidget::pane { border: 1px solid #e3e8ef; border-radius: 8px; background: #ffffff; top: -1px; }
        QTabBar::tab { background: #e9edf4; color: #475569; padding: 7px 18px; border-top-left-radius: 6px; border-top-right-radius: 6px; margin-right: 3px; }
        QTabBar::tab:selected { background: #ffffff; color: #2f6fed; font-weight: 600; }
        QCheckBox { color: #334155; spacing: 6px; }
        QProgressBar { border: 1px solid #e3e8ef; border-radius: 6px; background: #eef1f5; text-align: center; }
        QProgressBar::chunk { background: #2f6fed; border-radius: 5px; }
    )");

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 10);
    root->setSpacing(10);

    /* ---------- 标题栏 ---------- */
    QHBoxLayout *head = new QHBoxLayout;
    QLabel *title = new QLabel("网络加速上位机");
    title->setStyleSheet("font-size: 21px; font-weight: 700; color: #0f172a;");
    QLabel *subtitle = new QLabel("SOCKS5 节点中转 · 本地 HTTP 代理 · PAC 智能分流 / 全局 HTTP(S) · GitHub / 任天堂香港加速");
    subtitle->setStyleSheet("color: #7b8794; font-size: 12px;");
    QVBoxLayout *titleLay = new QVBoxLayout;
    titleLay->setSpacing(1);
    titleLay->addWidget(title);
    titleLay->addWidget(subtitle);
    m_badge = new QLabel("未启动");
    m_badge->setObjectName("badge");
    m_badge->setAlignment(Qt::AlignCenter);
    head->addLayout(titleLay);
    head->addStretch();
    head->addWidget(m_badge);
    root->addLayout(head);

    /* ---------- 控制条 ---------- */
    QFrame *ctrl = new QFrame;
    ctrl->setObjectName("card");
    QHBoxLayout *ctrlLay = new QHBoxLayout(ctrl);
    ctrlLay->setContentsMargins(14, 10, 14, 10);
    ctrlLay->setSpacing(10);

    m_startBtn = new QPushButton("▶  启动加速");
    m_startBtn->setObjectName("startBtn");
    m_startBtn->setMinimumWidth(170);
    m_startBtn->setCursor(Qt::PointingHandCursor);
    connect(m_startBtn, &QPushButton::clicked, this, &Dialog::onStartClicked);

    m_siteCombo = new QComboBox;
    m_siteCombo->addItem("任天堂 + GitHub（推荐）", "both");
    m_siteCombo->addItem("GitHub 源码加速", "github");
    m_siteCombo->addItem("任天堂香港官网", "nintendo");
    m_siteCombo->addItem("自定义域名规则", "custom");
    m_siteCombo->setMinimumWidth(150);
    connect(m_siteCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &Dialog::onSiteComboChanged);

    m_modeCombo = new QComboBox;
    m_modeCombo->addItem("PAC 智能模式（仅代理列表域名，推荐）", "pac");
    m_modeCombo->addItem("全局 HTTP/HTTPS 代理（所有网站经本机）", "global");
    m_modeCombo->setToolTip(
        "PAC 智能模式：只有域名列表内的站点走本机代理，其他网站直接连接。\n"
        "全局 HTTP/HTTPS 代理：设置 Windows 系统 HTTP/HTTPS 代理，所有网站的浏览器 HTTP/HTTPS 流量先经本机；\n"
        "列表内域名走节点/双路竞速，列表外域名由本机直连放行。仅支持 HTTP/HTTPS，不接管 UDP、游戏机或自带网络栈的程序，不是 VPN。");
    m_nodeCombo = new QComboBox;
    m_nodeCombo->setMinimumWidth(220);
    connect(m_nodeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &Dialog::onNodeComboChanged);
    connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { updateModeHint(); });

    m_gitCheck = new QCheckBox("同时设置 Git 命令行代理");
    m_csvCheck = new QCheckBox("记录 CSV 流量日志");

    ctrlLay->addWidget(m_startBtn);
    ctrlLay->addWidget(new QLabel("加速站点"));
    ctrlLay->addWidget(m_siteCombo);
    ctrlLay->addWidget(new QLabel("模式"));
    ctrlLay->addWidget(m_modeCombo);
    ctrlLay->addWidget(new QLabel("节点"));
    ctrlLay->addWidget(m_nodeCombo);
    ctrlLay->addStretch();
    ctrlLay->addWidget(m_gitCheck);
    ctrlLay->addWidget(m_csvCheck);
    root->addWidget(ctrl);

    m_portHint = new QLabel;
    m_portHint->setStyleSheet("color: #7b8794; font-size: 12px;");
    root->addWidget(m_portHint);

    m_modeHint = new QLabel;
    m_modeHint->setWordWrap(true);
    m_modeHint->setStyleSheet("color: #475569; background: #f1f5fb; border: 1px solid #dbe4f0; border-radius: 6px; padding: 6px 10px; font-size: 12px;");
    root->addWidget(m_modeHint);

    /* ---------- KPI 卡片 ---------- */
    QHBoxLayout *kpiLay = new QHBoxLayout;
    kpiLay->setSpacing(10);
    kpiLay->addWidget(makeCard("当前节点", &m_kpiNode, "—"));
    kpiLay->addWidget(makeCard("下行速率", &m_kpiDown, "0.0 KB/s"));
    kpiLay->addWidget(makeCard("上行速率", &m_kpiUp, "0.0 KB/s"));
    kpiLay->addWidget(makeCard("活跃连接", &m_kpiActive, "0"));
    kpiLay->addWidget(makeCard("累计流量", &m_kpiTotal, "0 B"));
    kpiLay->addWidget(makeCard("请求 / 失败", &m_kpiReq, "0 / 0"));
    root->addLayout(kpiLay);

    /* ---------- 实时曲线 ---------- */
    QFrame *chartCard = new QFrame;
    chartCard->setObjectName("card");
    QVBoxLayout *chartLay = new QVBoxLayout(chartCard);
    chartLay->setContentsMargins(10, 8, 10, 8);
    chartLay->setSpacing(4);

    m_chart = new QChart;
    m_chart->setBackgroundVisible(false);
    m_chart->setAnimationOptions(QChart::NoAnimation);
    m_chart->setMargins(QMargins(4, 4, 4, 4));
    m_chart->setTitle("实时速率（KB/s）");
    QFont chartTitleFont("Microsoft YaHei", 9, QFont::Bold);
    m_chart->setTitleFont(chartTitleFont);
    m_chart->setTitleBrush(QColor("#475569"));

    m_downSeries = new QLineSeries;
    m_downSeries->setName("下行");
    m_downSeries->setPen(QPen(QColor("#16a34a"), 2));
    m_upSeries = new QLineSeries;
    m_upSeries->setName("上行");
    m_upSeries->setPen(QPen(QColor("#f59e0b"), 2));
    m_chart->addSeries(m_downSeries);
    m_chart->addSeries(m_upSeries);

    m_axisX = new QValueAxis;
    m_axisX->setRange(0, kChartPoints - 1);
    m_axisX->setLabelsVisible(false);
    m_axisX->setGridLineVisible(false);
    m_axisX->setLineVisible(false);
    m_axisX->setTickCount(2);

    m_axisY = new QValueAxis;
    m_axisY->setRange(0, 64);
    m_axisY->setLabelFormat("%.0f");
    m_axisY->setTitleText("KB/s");
    m_axisY->setGridLineColor(QColor("#e5e7eb"));
    m_axisY->setLineVisible(false);
    m_axisY->setLabelsColor(QColor("#7b8794"));
    m_axisY->setTitleBrush(QColor("#7b8794"));

    m_chart->addAxis(m_axisX, Qt::AlignBottom);
    m_chart->addAxis(m_axisY, Qt::AlignLeft);
    m_downSeries->attachAxis(m_axisX);
    m_downSeries->attachAxis(m_axisY);
    m_upSeries->attachAxis(m_axisX);
    m_upSeries->attachAxis(m_axisY);
    m_chart->legend()->setAlignment(Qt::AlignRight);
    m_chart->legend()->setLabelColor(QColor("#475569"));

    m_chartView = new QChartView(m_chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumHeight(185);
    m_chartView->setMaximumHeight(225);
    chartLay->addWidget(m_chartView);
    root->addWidget(chartCard);

    /* ---------- 标签页 ---------- */
    m_tabs = new QTabWidget;
    buildConnTab();
    buildNodeTab();
    buildDomainTab();
    buildSpeedTab();
    buildLogTab();
    root->addWidget(m_tabs, 1);
}

void Dialog::buildConnTab()
{
    QWidget *w = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(w);
    lay->setContentsMargins(8, 8, 8, 8);
    lay->setSpacing(6);

    QHBoxLayout *bar = new QHBoxLayout;
    QLabel *tip = new QLabel("经本机代理的请求明细；未命中域名规则的连接自动直连并标注“直连”");
    tip->setStyleSheet("color: #7b8794; font-size: 12px;");
    QPushButton *clearBtn = new QPushButton("清空记录");
    connect(clearBtn, &QPushButton::clicked, this, [this]() { m_connTable->setRowCount(0); });
    bar->addWidget(tip);
    bar->addStretch();
    bar->addWidget(clearBtn);
    lay->addLayout(bar);

    m_connTable = new QTableWidget(0, 8);
    m_connTable->setHorizontalHeaderLabels({"时间", "类型", "主机", "端口", "节点", "状态", "上行", "下行"});
    m_connTable->verticalHeader()->setVisible(false);
    m_connTable->verticalHeader()->setDefaultSectionSize(24);
    m_connTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_connTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_connTable->setAlternatingRowColors(true);
    m_connTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_connTable->setColumnWidth(0, 80);
    m_connTable->setColumnWidth(1, 72);
    m_connTable->setColumnWidth(3, 56);
    m_connTable->setColumnWidth(4, 130);
    m_connTable->setColumnWidth(5, 76);
    m_connTable->setColumnWidth(6, 80);
    m_connTable->setColumnWidth(7, 80);
    lay->addWidget(m_connTable, 1);

    m_tabs->addTab(w, "连接明细");
}

void Dialog::buildNodeTab()
{
    QWidget *w = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(w);
    lay->setContentsMargins(8, 8, 8, 8);
    lay->setSpacing(8);

    QHBoxLayout *bar = new QHBoxLayout;
    QLabel *tip = new QLabel("可启用多个节点：当前节点失败时自动切换到下一个；双击行可回填下方表单");
    tip->setStyleSheet("color: #7b8794; font-size: 12px;");
    m_testLatencyBtn = new QPushButton("测试全部节点延迟");
    connect(m_testLatencyBtn, &QPushButton::clicked, this, &Dialog::onTestLatency);
    m_importBtn = new QPushButton("从远程配置导入");
    connect(m_importBtn, &QPushButton::clicked, this, &Dialog::onImportConfig);
    QPushButton *setActiveBtn = new QPushButton("设为当前节点");
    connect(setActiveBtn, &QPushButton::clicked, this, &Dialog::onSetActiveNode);
    bar->addWidget(tip);
    bar->addStretch();
    bar->addWidget(m_testLatencyBtn);
    bar->addWidget(m_importBtn);
    bar->addWidget(setActiveBtn);
    lay->addLayout(bar);

    m_nodeTable = new QTableWidget(0, 7);
    m_nodeTable->setHorizontalHeaderLabels({"启用", "名称", "地址", "端口", "用户名", "密码", "延迟"});
    m_nodeTable->verticalHeader()->setVisible(false);
    m_nodeTable->verticalHeader()->setDefaultSectionSize(24);
    m_nodeTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_nodeTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_nodeTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_nodeTable->setAlternatingRowColors(true);
    m_nodeTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_nodeTable->setColumnWidth(0, 52);
    m_nodeTable->setColumnWidth(3, 70);
    m_nodeTable->setColumnWidth(4, 140);
    m_nodeTable->setColumnWidth(5, 140);
    m_nodeTable->setColumnWidth(6, 80);
    connect(m_nodeTable, &QTableWidget::itemChanged, this, &Dialog::onNodeTableItemChanged);
    connect(m_nodeTable, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        fillNodeForm(row);
    });
    lay->addWidget(m_nodeTable, 1);

    QFrame *form = new QFrame;
    form->setObjectName("card");
    QGridLayout *g = new QGridLayout(form);
    g->setContentsMargins(10, 8, 10, 8);
    g->setHorizontalSpacing(8);
    g->setVerticalSpacing(6);

    m_nodeNameEdit = new QLineEdit;
    m_nodeNameEdit->setPlaceholderText("节点名称");
    m_nodeHostEdit = new QLineEdit;
    m_nodeHostEdit->setPlaceholderText("IP 或域名");
    m_nodePortEdit = new QLineEdit;
    m_nodePortEdit->setPlaceholderText("1-65535");
    m_nodePortEdit->setValidator(new QIntValidator(1, 65535, this));
    m_nodeUserEdit = new QLineEdit;
    m_nodeUserEdit->setPlaceholderText("可留空");
    m_nodePassEdit = new QLineEdit;
    m_nodePassEdit->setPlaceholderText("可留空");
    m_nodePassEdit->setEchoMode(QLineEdit::Password);

    g->addWidget(new QLabel("名称"), 0, 0);
    g->addWidget(m_nodeNameEdit, 0, 1);
    g->addWidget(new QLabel("地址"), 0, 2);
    g->addWidget(m_nodeHostEdit, 0, 3);
    g->addWidget(new QLabel("端口"), 0, 4);
    g->addWidget(m_nodePortEdit, 0, 5);
    g->addWidget(new QLabel("用户名"), 1, 0);
    g->addWidget(m_nodeUserEdit, 1, 1);
    g->addWidget(new QLabel("密码"), 1, 2);
    g->addWidget(m_nodePassEdit, 1, 3);

    QHBoxLayout *btnLay = new QHBoxLayout;
    QPushButton *addBtn = new QPushButton("添加节点");
    addBtn->setObjectName("primaryBtn");
    QPushButton *updBtn = new QPushButton("修改选中");
    QPushButton *delBtn = new QPushButton("删除选中");
    connect(addBtn, &QPushButton::clicked, this, &Dialog::onAddNode);
    connect(updBtn, &QPushButton::clicked, this, &Dialog::onUpdateNode);
    connect(delBtn, &QPushButton::clicked, this, &Dialog::onDeleteNode);
    btnLay->addWidget(addBtn);
    btnLay->addWidget(updBtn);
    btnLay->addWidget(delBtn);
    g->addLayout(btnLay, 1, 4, 1, 2);
    g->setColumnStretch(1, 2);
    g->setColumnStretch(3, 2);

    lay->addWidget(form);
    m_tabs->addTab(w, "节点管理");
}

void Dialog::buildDomainTab()
{
    QWidget *w = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(w);
    lay->setContentsMargins(8, 8, 8, 8);
    lay->setSpacing(6);

    QLabel *tip = new QLabel("每行一个域名，子域名自动匹配（例如 github.com 同时匹配 raw.github.com）。留空表示全部流量都走代理。");
    tip->setStyleSheet("color: #7b8794; font-size: 12px;");
    tip->setWordWrap(true);

    m_domainEdit = new QPlainTextEdit;
    m_domainEdit->setPlaceholderText("github.com\nraw.githubusercontent.com\n...");

    QHBoxLayout *bar = new QHBoxLayout;
    QPushButton *nsBtn = new QPushButton("任天堂香港规则");
    QPushButton *ghBtn = new QPushButton("GitHub 规则");
    QPushButton *defBtn = new QPushButton("恢复默认规则");
    QPushButton *applyBtn = new QPushButton("保存并应用");
    applyBtn->setObjectName("primaryBtn");
    connect(nsBtn, &QPushButton::clicked, this, [this]() {
        if (m_siteCombo->currentData().toString() != "nintendo")
            m_siteCombo->setCurrentIndex(m_siteCombo->findData("nintendo"));
        else
            applySite("nintendo", true);
    });
    connect(ghBtn, &QPushButton::clicked, this, [this]() {
        if (m_siteCombo->currentData().toString() != "github")
            m_siteCombo->setCurrentIndex(m_siteCombo->findData("github"));
        else
            applySite("github", true);
    });
    connect(defBtn, &QPushButton::clicked, this, &Dialog::onRestoreDefaultDomains);
    connect(applyBtn, &QPushButton::clicked, this, &Dialog::onApplyDomains);
    bar->addWidget(nsBtn);
    bar->addWidget(ghBtn);
    bar->addStretch();
    bar->addWidget(defBtn);
    bar->addWidget(applyBtn);

    lay->addWidget(tip);
    lay->addWidget(m_domainEdit, 1);
    lay->addLayout(bar);

    m_tabs->addTab(w, "域名规则");
}

void Dialog::buildSpeedTab()
{
    QWidget *w = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(w);
    lay->setContentsMargins(8, 8, 8, 8);
    lay->setSpacing(8);

    QLabel *tip = new QLabel("V7 长期稳定测速：任天堂香港与 GitHub 两个测速文件，各自测试直连和经本地代理两条路径；"
                             "每阶段 3 轮 × 5 秒稳态下载（首字节前最多 10 秒连接宽限），取中位数作为稳定值（消除瞬时抖动），完成后自动把更快的线路应用到加速器。");
    tip->setWordWrap(true);
    tip->setStyleSheet("color: #7b8794; font-size: 12px;");
    lay->addWidget(tip);

    QHBoxLayout *ntRow = new QHBoxLayout;
    ntRow->addWidget(new QLabel("任天堂测速文件"));
    m_nintendoUrlEdit = new QLineEdit;
    ntRow->addWidget(m_nintendoUrlEdit, 1);
    lay->addLayout(ntRow);

    QHBoxLayout *ghRow = new QHBoxLayout;
    ghRow->addWidget(new QLabel("GitHub 测速文件"));
    m_githubUrlEdit = new QLineEdit;
    ghRow->addWidget(m_githubUrlEdit, 1);
    m_speedBtn = new QPushButton("开始长期测速并应用选路");
    m_speedBtn->setObjectName("primaryBtn");
    connect(m_speedBtn, &QPushButton::clicked, this, &Dialog::onStartSpeedTest);
    ghRow->addWidget(m_speedBtn);
    lay->addLayout(ghRow);

    m_speedProgress = new QProgressBar;
    m_speedProgress->setRange(0, 100);
    m_speedProgress->setValue(0);
    m_speedProgress->setFixedHeight(16);
    lay->addWidget(m_speedProgress);

    m_speedStatus = new QLabel("尚未开始测速。点击“开始长期测速”会自动启动加速（如未启动），依次测试任天堂与 GitHub 的直连/加速稳定速度。");
    m_speedStatus->setWordWrap(true);
    m_speedStatus->setStyleSheet("color: #475569; font-size: 12px;");
    lay->addWidget(m_speedStatus);

    auto buildPanel = [&](const QString &title, QLabel **verdictOut, QLabel **directOut,
                          QLabel **proxyOut, QLabel **metaOut) -> QFrame* {
        QFrame *panel = new QFrame;
        panel->setMinimumHeight(178);
        panel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        QVBoxLayout *v = new QVBoxLayout(panel);
        v->setContentsMargins(16, 12, 16, 12);
        v->setSpacing(4);
        QLabel *titleLabel = new QLabel(title);
        titleLabel->setAlignment(Qt::AlignCenter);
        titleLabel->setStyleSheet("font-size: 15px; font-weight: 700; color: #334155; background: transparent; border: none;");
        QLabel *verdict = new QLabel("等待测速");
        verdict->setAlignment(Qt::AlignCenter);
        QLabel *direct = new QLabel("直连稳定值：—");
        direct->setAlignment(Qt::AlignCenter);
        QLabel *proxy = new QLabel("加速稳定值：—");
        proxy->setAlignment(Qt::AlignCenter);
        QLabel *meta = new QLabel("3 轮 × 5 秒中位数 · 首字节 —");
        meta->setAlignment(Qt::AlignCenter);
        meta->setWordWrap(true);
        v->addWidget(titleLabel);
        v->addWidget(verdict);
        v->addWidget(direct);
        v->addWidget(proxy);
        v->addWidget(meta);
        *verdictOut = verdict;
        *directOut = direct;
        *proxyOut = proxy;
        *metaOut = meta;
        return panel;
    };

    QHBoxLayout *panels = new QHBoxLayout;
    panels->setSpacing(12);
    m_ntPanel = buildPanel("任天堂香港官网", &m_ntVerdict, &m_ntDirect, &m_ntProxy, &m_ntMeta);
    m_ghPanel = buildPanel("GitHub", &m_ghVerdict, &m_ghDirect, &m_ghProxy, &m_ghMeta);
    panels->addWidget(m_ntPanel, 1);
    panels->addWidget(m_ghPanel, 1);
    lay->addLayout(panels);
    updateSitePanel("nintendo", "idle", "等待测速", "直连稳定值：—", "加速稳定值：—",
                    "3 轮 × 5 秒中位数 · 首字节 —");
    updateSitePanel("github", "idle", "等待测速", "直连稳定值：—", "加速稳定值：—",
                    "3 轮 × 5 秒中位数 · 首字节 —");

    m_speedLog = new QPlainTextEdit;
    m_speedLog->setReadOnly(true);
    m_speedLog->setMaximumHeight(150);
    lay->addWidget(m_speedLog, 1);

    m_tabs->addTab(w, "测速对比");
}

void Dialog::buildLogTab()
{
    QWidget *w = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(w);
    lay->setContentsMargins(8, 8, 8, 8);
    lay->setSpacing(6);

    m_logEdit = new QPlainTextEdit;
    m_logEdit->setReadOnly(true);
    m_logEdit->document()->setMaximumBlockCount(3000);
    lay->addWidget(m_logEdit, 1);

    QHBoxLayout *bar = new QHBoxLayout;
    QPushButton *clearBtn = new QPushButton("清空");
    QPushButton *saveBtn = new QPushButton("保存日志");
    connect(clearBtn, &QPushButton::clicked, this, [this]() { m_logEdit->clear(); });
    connect(saveBtn, &QPushButton::clicked, this, &Dialog::onSaveLog);
    bar->addStretch();
    bar->addWidget(clearBtn);
    bar->addWidget(saveBtn);
    lay->addLayout(bar);

    m_tabs->addTab(w, "运行日志");
}

/* ============================ 配置与节点列表 ============================ */

void Dialog::loadConfigToUi()
{
    m_modeCombo->setCurrentIndex(m_cfg.mode == "global" ? 1 : 0);
    updateModeHint();
    m_gitCheck->setChecked(m_cfg.gitProxy);
    m_csvCheck->setChecked(m_cfg.csvRecord);
    m_nintendoUrlEdit->setText(m_cfg.speedTestUrlNintendo);
    m_githubUrlEdit->setText(m_cfg.speedTestUrlGithub);
    m_domainEdit->setPlainText(m_cfg.domains.join("\n"));
    setSiteComboSilently(m_cfg.site);
    rebuildNodeTable();
    rebuildNodeCombo();
    m_portHint->setText(QString("本地代理 127.0.0.1:%1  ·  PAC 服务 127.0.0.1:%2  ·  配置文件 %3")
                        .arg(m_cfg.localProxyPort).arg(m_cfg.pacPort).arg(m_cfgPath));
}

void Dialog::updateModeHint()
{
    if (!m_modeHint)
        return;
    const bool global = (m_modeCombo->currentIndex() == 1);
    if (global) {
        m_modeHint->setText("当前为全局 HTTP/HTTPS 代理：所有网站的浏览器 HTTP/HTTPS 请求都会先经过本机 127.0.0.1 代理。"
                            "只有域名列表内的站点会走加速节点/双路竞速，列表外的网站由本机直连放行；"
                            "不接管 UDP、游戏机、Switch 或自带网络栈的程序，也不是 VPN，不能单独解锁被屏蔽的网站。");
    } else {
        m_modeHint->setText("当前为 PAC 智能模式：Windows 根据 PAC 规则自动分流，只有下方域名列表内的站点走本机代理，"
                            "其它网站和局域网连接保持直连，推荐日常使用。");
    }
}

void Dialog::saveConfigFromUi()
{
    m_cfg.mode = (m_modeCombo->currentIndex() == 1) ? "global" : "pac";
    m_cfg.gitProxy = m_gitCheck->isChecked();
    m_cfg.csvRecord = m_csvCheck->isChecked();
    if (!m_nintendoUrlEdit->text().trimmed().isEmpty()) {
        m_cfg.speedTestUrlNintendo = m_nintendoUrlEdit->text().trimmed();
        m_cfg.speedTestUrl = m_cfg.speedTestUrlNintendo;
    }
    if (!m_githubUrlEdit->text().trimmed().isEmpty())
        m_cfg.speedTestUrlGithub = m_githubUrlEdit->text().trimmed();
}

void Dialog::rebuildNodeTable()
{
    m_nodeTableLoading = true;
    m_nodeTable->setRowCount(0);

    for (int i = 0; i < m_cfg.nodes.size(); ++i) {
        const ProxyNode &n = m_cfg.nodes.at(i);
        int r = m_nodeTable->rowCount();
        m_nodeTable->insertRow(r);

        QTableWidgetItem *it0 = new QTableWidgetItem;
        it0->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        it0->setCheckState(n.enabled ? Qt::Checked : Qt::Unchecked);
        it0->setData(Qt::UserRole, i);
        m_nodeTable->setItem(r, 0, it0);

        m_nodeTable->setItem(r, 1, new QTableWidgetItem(n.name));
        m_nodeTable->setItem(r, 2, new QTableWidgetItem(n.host));
        m_nodeTable->setItem(r, 3, new QTableWidgetItem(QString::number(n.port)));
        m_nodeTable->setItem(r, 4, new QTableWidgetItem(n.user));
        m_nodeTable->setItem(r, 5, new QTableWidgetItem(n.pass));
        m_nodeTable->setItem(r, 6, new QTableWidgetItem("—"));
    }
    m_nodeTableLoading = false;
}

void Dialog::rebuildNodeCombo()
{
    int keepIdx = m_nodeCombo->currentData().isValid() ? m_nodeCombo->currentData().toInt()
                                                       : m_cfg.activeNode;

    QSignalBlocker blocker(m_nodeCombo);
    m_nodeCombo->clear();
    for (int i = 0; i < m_cfg.nodes.size(); ++i) {
        const ProxyNode &n = m_cfg.nodes.at(i);
        if (!n.enabled)
            continue;
        QString label = QString("%1  (%2:%3)")
                .arg(n.name.isEmpty() ? n.host : n.name)
                .arg(n.host)
                .arg(n.port);
        m_nodeCombo->addItem(label, i);
    }
    if (m_nodeCombo->count() == 0) {
        m_nodeCombo->addItem("（无可用节点，请到节点管理添加）", -1);
    } else {
        int sel = m_nodeCombo->findData(keepIdx);
        if (sel < 0)
            sel = m_nodeCombo->findData(m_cfg.activeNode);
        if (sel < 0)
            sel = 0;
        m_nodeCombo->setCurrentIndex(sel);
    }
    if (m_state != StRunning)
        m_kpiNode->setText(activeNodeName());
}

int Dialog::nodeIndexFromRow(int row) const
{
    if (row < 0 || row >= m_nodeTable->rowCount())
        return -1;
    QTableWidgetItem *it = m_nodeTable->item(row, 0);
    return it ? it->data(Qt::UserRole).toInt() : -1;
}

int Dialog::rowOfNodeIndex(int idx) const
{
    for (int r = 0; r < m_nodeTable->rowCount(); ++r) {
        QTableWidgetItem *it = m_nodeTable->item(r, 0);
        if (it && it->data(Qt::UserRole).toInt() == idx)
            return r;
    }
    return -1;
}

void Dialog::fillNodeForm(int row)
{
    int idx = nodeIndexFromRow(row);
    if (idx < 0 || idx >= m_cfg.nodes.size())
        return;
    const ProxyNode &n = m_cfg.nodes.at(idx);
    m_nodeNameEdit->setText(n.name);
    m_nodeHostEdit->setText(n.host);
    m_nodePortEdit->setText(QString::number(n.port));
    m_nodeUserEdit->setText(n.user);
    m_nodePassEdit->setText(n.pass);
}

QList<ProxyServer::Node> Dialog::proxyNodes() const
{
    QList<ProxyServer::Node> list;
    for (const ProxyNode &n : m_cfg.nodes) {
        ProxyServer::Node pn;
        pn.name = n.name;
        pn.host = n.enabled ? n.host : QString();
        pn.port = n.port;
        pn.user = n.user;
        pn.pass = n.pass;
        list.append(pn);
    }
    return list;
}

QString Dialog::activeNodeName() const
{
    int ci = m_nodeCombo->currentData().toInt();
    if (ci >= 0 && ci < m_cfg.nodes.size()) {
        const ProxyNode &n = m_cfg.nodes.at(ci);
        return n.name.isEmpty() ? n.host : n.name;
    }
    return "—";
}

/* ============================ 启停加速 ============================ */

void Dialog::onStartClicked()
{
    if (m_state == StRunning)
        stopAccel();
    else
        startAccel();
}

bool Dialog::startAccel()
{
    if (m_state == StRunning)
        return true;

    int active = m_nodeCombo->currentData().toInt();
    if (active < 0 || active >= m_cfg.nodes.size()) {
        QMessageBox::warning(this, "无法启动", "没有可用节点，请先在“节点管理”中启用或添加节点。");
        return false;
    }

    saveConfigFromUi();
    m_cfg.activeNode = active;

    /* 记录启动前的系统代理状态，停止时还原 */
    m_sysSnap = SystemProxy::snapshot();

    m_proxy->setNodes(proxyNodes(), active);
    m_proxy->setDomains(m_cfg.domains);
    applyRoutesToProxy();
    m_proxy->resetStats();

    QString err;
    if (!m_proxy->start((quint16)m_cfg.localProxyPort, &err)) {
        QMessageBox::critical(this, "启动失败", "本地代理端口启动失败：\n" + err);
        return false;
    }

    bool pacMode = (m_modeCombo->currentIndex() == 0);
    if (pacMode) {
        m_pac->setDomains(m_cfg.domains);
        m_pac->setProxyPort((quint16)m_cfg.localProxyPort);
        if (!m_pac->start((quint16)m_cfg.pacPort, &err)) {
            m_proxy->stop();
            QMessageBox::critical(this, "启动失败", "PAC 服务端口启动失败：\n" + err);
            return false;
        }
        SystemProxy::setManualProxy(false, QString());
        SystemProxy::setAutoConfigUrl(QString("http://127.0.0.1:%1/pac?t=%2")
                                      .arg(m_cfg.pacPort)
                                      .arg(QDateTime::currentMSecsSinceEpoch()));
    } else {
        /* 只接管 HTTP/HTTPS 协议：若用单个 "127.0.0.1:port" 会连 FTP/SOCKS 等协议也被指向本地 HTTP 代理，
         * 容易导致其它程序异常；同时清掉历史 ProxyOverride 旁路规则，确保列表域名不会被绕过。 */
        SystemProxy::setAutoConfigUrl(QString());
        SystemProxy::setManualProxy(true,
            QString("http=127.0.0.1:%1;https=127.0.0.1:%1").arg(m_cfg.localProxyPort),
            QStringLiteral("localhost;127.*;<local>"));
    }
    SystemProxy::notifySettingsChanged();

    if (m_gitCheck->isChecked()) {
        if (SystemProxy::gitAvailable()) {
            m_gitApplied = SystemProxy::setGitProxy(QString("http://127.0.0.1:%1").arg(m_cfg.localProxyPort));
            appendLog(m_gitApplied ? "已写入 git 全局代理 http.proxy / https.proxy"
                                   : "写入 git 全局代理失败");
        } else {
            appendLog("提示：未找到 git 命令，跳过 Git 代理设置");
        }
    }

    if (m_csvCheck->isChecked())
        openCsv();

    m_prevUp = 0;
    m_prevDown = 0;
    m_downHist.clear();
    m_upHist.clear();
    m_downSeries->clear();
    m_upSeries->clear();
    m_csvTick = 0;
    m_uiTimer->start();

    setUiState(true);
    appendLog(QString("已启动加速 | 节点: %1 | 模式: %2 | 本地代理 127.0.0.1:%3 | 域名规则 %4 条")
              .arg(activeNodeName())
              .arg(pacMode ? "PAC 智能模式" : "全局 HTTP/HTTPS 代理")
              .arg(m_cfg.localProxyPort)
              .arg(m_cfg.domains.size()));

    if (m_gitCheck->isChecked() && m_gitApplied)
        appendLog(QString("Git 命令行代理已指向 127.0.0.1:%1（git 已无需手动配置）").arg(m_cfg.localProxyPort));

    return true;
}

void Dialog::stopAccel()
{
    if (m_state != StRunning)
        return;

    m_uiTimer->stop();
    const bool testWasActive = m_speedBtn && !m_speedBtn->isEnabled();
    if (m_tester)
        m_tester->abort();
    cleanupSpeedTestArtifacts();
    if (m_proxy)
        m_proxy->clearSiteOverrides();
    if (m_speedBtn) {
        m_speedBtn->setEnabled(true);
        m_speedProgress->setRange(0, 100);
        m_speedProgress->setValue(testWasActive ? 0 : m_speedProgress->value());
        if (testWasActive) {
            m_speedStatus->setText("已停止加速，测速已取消，临时文件已清理。");
            updateSitePanel("nintendo", "idle", "测速已取消", "直连稳定值：—", "加速稳定值：—", "停止加速时已取消测速");
            updateSitePanel("github", "idle", "测速已取消", "直连稳定值：—", "加速稳定值：—", "停止加速时已取消测速");
        } else {
            m_speedStatus->setText("已停止加速，系统代理已还原；测速结果保留在页面上。");
        }
    }
    m_proxy->stop();
    m_pac->stop();

    SystemProxy::restore(m_sysSnap);

    if (m_gitApplied) {
        SystemProxy::clearGitProxy();
        m_gitApplied = false;
        appendLog("已清除 git 全局代理");
    }
    closeCsv();

    setUiState(false);
    m_kpiDown->setText("0.0 KB/s");
    m_kpiUp->setText("0.0 KB/s");
    m_kpiActive->setText("0");
    appendLog("已停止加速，系统代理已还原");
}

void Dialog::setUiState(bool running)
{
    m_state = running ? StRunning : StStopped;
    m_startBtn->setText(running ? "■  停止加速" : "▶  启动加速");
    m_startBtn->setProperty("running", running);
    m_startBtn->style()->unpolish(m_startBtn);
    m_startBtn->style()->polish(m_startBtn);
    m_modeCombo->setEnabled(!running);
    updateBadge(running ? "运行中" : "未启动", running ? "#16a34a" : "#94a3b8");
    m_kpiNode->setText(activeNodeName());
}

void Dialog::updateBadge(const QString &text, const QString &color)
{
    m_badge->setText(text);
    m_badge->setStyleSheet(QString(
        "color:#ffffff; background-color:%1; border-radius:11px; padding:3px 14px; "
        "font-size:12px; font-weight:600;").arg(color));
}

/* ============================ 实时统计与曲线 ============================ */

void Dialog::onUiTick()
{
    ProxyServer::Stats s = m_proxy->stats();
    const double dt = 0.5;

    double downBps = (s.bytesDown >= m_prevDown) ? (double)(s.bytesDown - m_prevDown) / dt : 0.0;
    double upBps = (s.bytesUp >= m_prevUp) ? (double)(s.bytesUp - m_prevUp) / dt : 0.0;
    m_prevDown = s.bytesDown;
    m_prevUp = s.bytesUp;

    m_kpiDown->setText(formatSpeed(downBps));
    m_kpiUp->setText(formatSpeed(upBps));
    m_kpiActive->setText(QString::number(s.active));
    m_kpiTotal->setText(formatBytes(s.bytesDown + s.bytesUp));
    m_kpiReq->setText(QString("%1 / %2").arg(s.requests).arg(s.failed));

    appendChartSample(downBps / 1024.0, upBps / 1024.0);

    ++m_csvTick;
    if (m_csvFile && (m_csvTick % 2 == 0)) {
        QTextStream ts(m_csvFile);
        ts << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz") << ','
           << QString::number(downBps / 1024.0, 'f', 2) << ','
           << QString::number(upBps / 1024.0, 'f', 2) << ','
           << s.bytesDown << ',' << s.bytesUp << ','
           << s.active << ',' << s.requests << ',' << s.failed << '\n';
        ts.flush();
    }
}

void Dialog::appendChartSample(double downKBps, double upKBps)
{
    m_downHist.append(downKBps);
    m_upHist.append(upKBps);
    while (m_downHist.size() > kChartPoints)
        m_downHist.removeFirst();
    while (m_upHist.size() > kChartPoints)
        m_upHist.removeFirst();

    QVector<QPointF> pd, pu;
    pd.reserve(m_downHist.size());
    pu.reserve(m_upHist.size());
    for (int i = 0; i < m_downHist.size(); ++i) {
        pd.append(QPointF(i, m_downHist.at(i)));
        pu.append(QPointF(i, m_upHist.at(i)));
    }
    m_downSeries->replace(pd);
    m_upSeries->replace(pu);

    double mx = 4.0;
    for (double v : m_downHist)
        mx = qMax(mx, v);
    for (double v : m_upHist)
        mx = qMax(mx, v);

    double top = mx * 1.15;
    double mag = std::pow(10.0, std::floor(std::log10(top)));
    double norm = top / mag;
    double nice = (norm <= 1.0) ? 1.0 : (norm <= 2.0) ? 2.0 : (norm <= 5.0) ? 5.0 : 10.0;
    m_axisY->setRange(0, nice * mag);
}

/* ============================ 连接明细 ============================ */

void Dialog::onConnOpened(int id, const QString &host, quint16 port,
                          const QString &nodeName, const QString &type)
{
    int r = 0;
    m_connTable->insertRow(0);

    QTableWidgetItem *timeItem = new QTableWidgetItem(QTime::currentTime().toString("HH:mm:ss"));
    QTableWidgetItem *typeItem = new QTableWidgetItem(type == "CONNECT" ? "HTTPS" : "HTTP");
    typeItem->setData(Qt::UserRole, id);

    m_connTable->setItem(r, 0, timeItem);
    m_connTable->setItem(r, 1, typeItem);
    m_connTable->setItem(r, 2, new QTableWidgetItem(host));
    m_connTable->setItem(r, 3, new QTableWidgetItem(QString::number(port)));
    m_connTable->setItem(r, 4, new QTableWidgetItem(nodeName));
    m_connTable->setItem(r, 5, new QTableWidgetItem("转发中"));
    m_connTable->setItem(r, 6, new QTableWidgetItem("0 B"));
    m_connTable->setItem(r, 7, new QTableWidgetItem("0 B"));

    if (m_connTable->rowCount() > 300)
        m_connTable->removeRow(m_connTable->rowCount() - 1);
}

void Dialog::onConnClosed(int id, quint8 status, quint64 up, quint64 down,
                          bool ok, const QString &err)
{
    Q_UNUSED(status);
    for (int r = 0; r < m_connTable->rowCount(); ++r) {
        QTableWidgetItem *typeItem = m_connTable->item(r, 1);
        if (!typeItem || typeItem->data(Qt::UserRole).toInt() != id)
            continue;

        QTableWidgetItem *st = m_connTable->item(r, 5);
        if (st) {
            st->setText(ok ? "已关闭" : "失败");
            st->setForeground(ok ? QBrush(QColor("#64748b")) : QBrush(QColor("#dc2626")));
            if (!ok)
                st->setToolTip(err);
        }
        if (QTableWidgetItem *it = m_connTable->item(r, 6))
            it->setText(formatBytes(up));
        if (QTableWidgetItem *it = m_connTable->item(r, 7))
            it->setText(formatBytes(down));
        break;
    }
}

void Dialog::onProxyLog(const QString &msg)
{
    appendLog(msg);
}

void Dialog::onProxyFailover(int newIndex, const QString &newName, const QString &reason)
{
    appendLog(QString("节点故障自动切换 -> %1（%2）").arg(newName, reason));

    int sel = m_nodeCombo->findData(newIndex);
    if (sel >= 0) {
        QSignalBlocker blocker(m_nodeCombo);
        m_nodeCombo->setCurrentIndex(sel);
    }
    m_cfg.activeNode = newIndex;
    m_cfg.save(m_cfgPath);
    m_kpiNode->setText(activeNodeName());
    if (m_state == StRunning)
        m_proxy->setActiveIndex(newIndex);
}

void Dialog::onNodeComboChanged(int idx)
{
    if (idx < 0)
        return;
    int ci = m_nodeCombo->itemData(idx).toInt();
    if (ci < 0 || ci >= m_cfg.nodes.size()) {
        m_kpiNode->setText("—");
        return;
    }
    m_cfg.activeNode = ci;
    m_cfg.save(m_cfgPath);
    if (m_state == StRunning) {
        m_proxy->setActiveIndex(ci);
        QString name = activeNodeName();
        m_kpiNode->setText(name);
        appendLog("切换当前节点: " + name);
    } else {
        m_kpiNode->setText(activeNodeName());
    }
}

/* ============================ 节点管理 ============================ */

void Dialog::onNodeTableItemChanged(QTableWidgetItem *item)
{
    if (m_nodeTableLoading || !item || item->column() != 0)
        return;
    int idx = item->data(Qt::UserRole).toInt();
    if (idx < 0 || idx >= m_cfg.nodes.size())
        return;
    m_cfg.nodes[idx].enabled = (item->checkState() == Qt::Checked);
    m_cfg.save(m_cfgPath);
    rebuildNodeCombo();
}

void Dialog::onAddNode()
{
    QString name = m_nodeNameEdit->text().trimmed();
    QString host = m_nodeHostEdit->text().trimmed();
    bool ok = false;
    int port = m_nodePortEdit->text().trimmed().toInt(&ok);
    if (name.isEmpty() || host.isEmpty() || !ok || port <= 0 || port > 65535) {
        QMessageBox::warning(this, "参数不完整", "请填写节点名称、地址和有效端口（1-65535）。");
        return;
    }
    ProxyNode n;
    n.name = name;
    n.host = host;
    n.port = (quint16)port;
    n.user = m_nodeUserEdit->text().trimmed();
    n.pass = m_nodePassEdit->text();
    n.enabled = true;
    m_cfg.nodes.append(n);
    m_cfg.save(m_cfgPath);
    rebuildNodeTable();
    rebuildNodeCombo();
    appendLog(QString("已添加节点: %1 (%2:%3)").arg(n.name, n.host).arg(n.port));
}

void Dialog::onUpdateNode()
{
    int row = m_nodeTable->currentRow();
    int idx = nodeIndexFromRow(row);
    if (idx < 0) {
        QMessageBox::information(this, "未选择", "请先在表格中选中要修改的节点（双击行可回填表单）。");
        return;
    }
    QString name = m_nodeNameEdit->text().trimmed();
    QString host = m_nodeHostEdit->text().trimmed();
    bool ok = false;
    int port = m_nodePortEdit->text().trimmed().toInt(&ok);
    if (name.isEmpty() || host.isEmpty() || !ok || port <= 0 || port > 65535) {
        QMessageBox::warning(this, "参数不完整", "请填写节点名称、地址和有效端口（1-65535）。");
        return;
    }
    m_cfg.nodes[idx].name = name;
    m_cfg.nodes[idx].host = host;
    m_cfg.nodes[idx].port = (quint16)port;
    m_cfg.nodes[idx].user = m_nodeUserEdit->text().trimmed();
    m_cfg.nodes[idx].pass = m_nodePassEdit->text();
    m_cfg.save(m_cfgPath);
    rebuildNodeTable();
    rebuildNodeCombo();
    if (m_state == StRunning)
        m_proxy->setNodes(proxyNodes(), m_cfg.activeNode);
    appendLog("已修改节点: " + name);
}

void Dialog::onDeleteNode()
{
    int row = m_nodeTable->currentRow();
    int idx = nodeIndexFromRow(row);
    if (idx < 0) {
        QMessageBox::information(this, "未选择", "请先在表格中选中要删除的节点。");
        return;
    }
    if (QMessageBox::question(this, "确认删除",
                              QString("删除节点“%1”？").arg(m_cfg.nodes.at(idx).name)) != QMessageBox::Yes)
        return;
    m_cfg.nodes.removeAt(idx);
    if (m_cfg.activeNode >= m_cfg.nodes.size())
        m_cfg.activeNode = qMax(0, m_cfg.nodes.size() - 1);
    m_cfg.save(m_cfgPath);
    rebuildNodeTable();
    rebuildNodeCombo();
    if (m_state == StRunning)
        m_proxy->setNodes(proxyNodes(), m_cfg.activeNode);
    appendLog("已删除节点");
}

void Dialog::onSetActiveNode()
{
    int row = m_nodeTable->currentRow();
    int idx = nodeIndexFromRow(row);
    if (idx < 0) {
        QMessageBox::information(this, "未选择", "请先在表格中选中节点。");
        return;
    }
    if (!m_cfg.nodes.at(idx).enabled) {
        QMessageBox::information(this, "节点未启用", "该节点未勾选“启用”，请先勾选后再设为当前节点。");
        return;
    }
    int sel = m_nodeCombo->findData(idx);
    if (sel >= 0) {
        QSignalBlocker blocker(m_nodeCombo);
        m_nodeCombo->setCurrentIndex(sel);
        m_cfg.activeNode = idx;
        m_cfg.save(m_cfgPath);
        m_kpiNode->setText(activeNodeName());
        if (m_state == StRunning) {
            m_proxy->setActiveIndex(idx);
            appendLog("切换当前节点: " + activeNodeName());
        }
    }
}

void Dialog::onTestLatency()
{
    m_latencyCfgIdx.clear();
    QList<QPair<QString, quint16> > targets;
    for (int i = 0; i < m_cfg.nodes.size(); ++i) {
        if (!m_cfg.nodes.at(i).enabled)
            continue;
        targets.append(qMakePair(m_cfg.nodes.at(i).host, m_cfg.nodes.at(i).port));
        m_latencyCfgIdx.append(i);
    }
    if (targets.isEmpty()) {
        QMessageBox::information(this, "没有节点", "没有已启用的节点可测试。");
        return;
    }
    for (int i = 0; i < m_cfg.nodes.size(); ++i) {
        int r = rowOfNodeIndex(i);
        if (r >= 0 && m_cfg.nodes.at(i).enabled && m_nodeTable->item(r, 6))
            m_nodeTable->item(r, 6)->setText("测试中…");
    }
    m_testLatencyBtn->setEnabled(false);
    appendLog(QString("开始测试 %1 个节点的 TCP 延迟…").arg(targets.size()));
    m_latency->start(targets);
}

void Dialog::onLatencyResult(int index, int ms, bool ok)
{
    if (index < 0 || index >= m_latencyCfgIdx.size())
        return;
    int cfgIdx = m_latencyCfgIdx.at(index);
    int r = rowOfNodeIndex(cfgIdx);
    if (r < 0 || !m_nodeTable->item(r, 6))
        return;
    QTableWidgetItem *it = m_nodeTable->item(r, 6);
    if (ok) {
        it->setText(QString("%1 ms").arg(ms));
        it->setForeground(ms < 100 ? QBrush(QColor("#16a34a"))
                          : ms < 250 ? QBrush(QColor("#d97706"))
                                     : QBrush(QColor("#dc2626")));
    } else {
        it->setText("超时/失败");
        it->setForeground(QBrush(QColor("#dc2626")));
    }
}

void Dialog::onLatencyFinished()
{
    m_testLatencyBtn->setEnabled(true);
    appendLog("节点延迟测试完成");
}

void Dialog::onImportConfig()
{
    QString url = m_cfg.importUrl.trimmed();
    if (url.isEmpty()) {
        QMessageBox::information(this, "无导入地址", "配置中没有导入地址。");
        return;
    }
    m_importBtn->setEnabled(false);
    appendLog("正在导入远程配置: " + url);

    QNetworkAccessManager *nam = new QNetworkAccessManager(this);
    QNetworkRequest req((QUrl(url)));
    QNetworkReply *rep = nam->get(req);

    connect(rep, &QNetworkReply::finished, this, [this, rep, nam]() {
        QByteArray raw = rep->readAll();
        QNetworkReply::NetworkError err = rep->error();
        QString errStr = rep->errorString();
        rep->deleteLater();
        nam->deleteLater();
        m_importBtn->setEnabled(true);

        if (err != QNetworkReply::NoError) {
            appendLog("导入失败: " + errStr);
            QMessageBox::warning(this, "导入失败", errStr);
            return;
        }

        QJsonDocument doc = QJsonDocument::fromJson(raw);
        if (!doc.isObject()) {
            appendLog("导入失败: 返回内容不是 JSON");
            QMessageBox::warning(this, "导入失败", "返回内容不是有效的 JSON。");
            return;
        }

        QJsonObject o = doc.object();
        int addedNodes = 0;
        int addedDomains = 0;

        /* 解析 socks5: "host:port:user:pass" */
        QString socks = o.value("socks5").toString();
        QStringList parts = socks.split(':');
        if (parts.size() >= 4) {
            QString host = parts.at(0).trimmed();
            quint16 port = (quint16)parts.at(1).toUShort();
            QString user = parts.at(2);
            QString pass = parts.mid(3).join(':');
            if (!host.isEmpty() && port > 0) {
                bool exists = false;
                for (const ProxyNode &n : m_cfg.nodes) {
                    if (n.host == host && n.port == port && n.user == user) {
                        exists = true;
                        break;
                    }
                }
                if (!exists) {
                    ProxyNode n;
                    n.name = "远程节点 " + host;
                    n.host = host;
                    n.port = port;
                    n.user = user;
                    n.pass = pass;
                    n.enabled = true;
                    m_cfg.nodes.append(n);
                    ++addedNodes;
                }
            }
        }

        /* 解析 domainList: 元素可能是字符串，也可能是 {host, ip} */
        QJsonArray arr = o.value("domainList").toArray();
        for (const QJsonValue &v : arr) {
            QString d;
            if (v.isString())
                d = v.toString();
            else if (v.isObject())
                d = v.toObject().value("host").toString();
            d = d.trimmed().toLower();
            if (!d.isEmpty() && !m_cfg.domains.contains(d)) {
                m_cfg.domains.append(d);
                ++addedDomains;
            }
        }

        m_cfg.save(m_cfgPath);
        rebuildNodeTable();
        rebuildNodeCombo();
        m_cfg.site = "custom";
        setSiteComboSilently("custom");
        m_domainEdit->setPlainText(m_cfg.domains.join("\n"));
        m_pac->setDomains(m_cfg.domains);
        m_proxy->setDomains(m_cfg.domains);

        appendLog(QString("导入完成: 新增 %1 个节点, %2 条域名规则").arg(addedNodes).arg(addedDomains));
        QMessageBox::information(this, "导入完成",
                                 QString("新增节点 %1 个，新增域名规则 %2 条。").arg(addedNodes).arg(addedDomains));
    });
}

/* ============================ 加速站点预设 ============================ */

void Dialog::setSiteComboSilently(const QString &siteId)
{
    int idx = m_siteCombo->findData(siteId);
    if (idx < 0)
        idx = m_siteCombo->findData("custom");
    if (idx < 0)
        idx = 0;
    QSignalBlocker blocker(m_siteCombo);
    m_siteCombo->setCurrentIndex(idx);
}

void Dialog::onSiteComboChanged(int idx)
{
    Q_UNUSED(idx);
    QString siteId = m_siteCombo->currentData().toString();
    if (siteId == "custom") {
        appendLog("已切换到自定义规则，可到“域名规则”页编辑或点“保存并应用”");
        return;
    }
    applySite(siteId, true);
}

void Dialog::applyRoutesToProxy()
{
    if (!m_proxy)
        return;
    m_proxy->setSiteRoute("nintendo", m_cfg.nintendoRoute);
    m_proxy->setSiteRoute("github", m_cfg.githubRoute);
}

void Dialog::applySite(const QString &siteId, bool save)
{
    QStringList domains;
    QString siteName;
    AppConfig def = AppConfig::defaults();
    if (siteId == "both") {
        siteName = "任天堂香港官网 + GitHub";
        domains = def.domains;
        domains.removeDuplicates();
    } else if (siteId == "nintendo") {
        siteName = "任天堂香港官网";
        domains << "nintendo.com" << "nintendo.com.hk" << "nintendo.net"
                << "nintendo.co.jp" << "nintendo.hk" << "i3.ytimg.com";
    } else if (siteId == "github") {
        siteName = "GitHub";
        domains << "github.com" << "githubusercontent.com" << "github.githubassets.com"
                << "codeload.github.com" << "raw.githubusercontent.com"
                << "release-assets.githubusercontent.com";
    } else {
        return;
    }

    m_cfg.site = siteId;
    m_cfg.domains = domains;
    m_domainEdit->setPlainText(domains.join("\n"));
    m_proxy->setDomains(domains);
    m_pac->setDomains(domains);
    if (save)
        m_cfg.save(m_cfgPath);
    appendLog(QString("加速站点已切换为 %1，域名规则 %2 条").arg(siteName).arg(domains.size()));
}

/* ============================ 域名规则 ============================ */

void Dialog::onApplyDomains()
{
    QStringList list;
    const QStringList lines = m_domainEdit->toPlainText().split('\n');
    for (QString line : lines) {
        line = line.trimmed().toLower();
        if (line.isEmpty())
            continue;
        if (!list.contains(line))
            list.append(line);
    }
    m_cfg.domains = list;
    m_cfg.site = "custom";
    setSiteComboSilently("custom");
    m_cfg.save(m_cfgPath);
    m_proxy->setDomains(list);
    m_pac->setDomains(list);
    appendLog(QString("域名规则已更新为自定义，共 %1 条").arg(list.size()));
}

void Dialog::onRestoreDefaultDomains()
{
    if (m_siteCombo->currentData().toString() != "both")
        m_siteCombo->setCurrentIndex(m_siteCombo->findData("both"));
    else
        applySite("both", true);
}

/* ============================ 测速对比（V7 长期稳定测速 + 智能选路） ============================ */

static QString siteDisplayName(const QString &site)
{
    return site == "nintendo" ? QStringLiteral("任天堂香港") : QStringLiteral("GitHub");
}

void Dialog::updateSitePanel(const QString &site, const QString &state, const QString &verdict,
                             const QString &directText, const QString &proxyText, const QString &meta)
{
    QFrame *frame = nullptr;
    QLabel *verdictLabel = nullptr;
    QLabel *directLabel = nullptr;
    QLabel *proxyLabel = nullptr;
    QLabel *metaLabel = nullptr;
    if (site == "nintendo") {
        frame = m_ntPanel; verdictLabel = m_ntVerdict; directLabel = m_ntDirect;
        proxyLabel = m_ntProxy; metaLabel = m_ntMeta;
    } else if (site == "github") {
        frame = m_ghPanel; verdictLabel = m_ghVerdict; directLabel = m_ghDirect;
        proxyLabel = m_ghProxy; metaLabel = m_ghMeta;
    } else {
        return;
    }
    if (!frame || !verdictLabel || !directLabel || !proxyLabel || !metaLabel)
        return;

    QString bg = "#f8fafc", border = "#cbd5e1", verdictColor = "#475569", proxyColor = "#475569";
    if (state == "good") {
        bg = "#ecfdf5"; border = "#10b981"; verdictColor = "#047857"; proxyColor = "#059669";
    } else if (state == "bad") {
        bg = "#fef2f2"; border = "#ef4444"; verdictColor = "#b91c1c"; proxyColor = "#dc2626";
    } else if (state == "running") {
        bg = "#eff6ff"; border = "#60a5fa"; verdictColor = "#1d4ed8"; proxyColor = "#1d4ed8";
    }
    frame->setStyleSheet(QString("QFrame#sitePanel { background: %1; border: 2px solid %2; border-radius: 12px; }").arg(bg, border));
    verdictLabel->setStyleSheet(QString("color: %1; font-size: 25px; font-weight: 800; background: transparent; border: none;").arg(verdictColor));
    directLabel->setStyleSheet("color: #334155; font-size: 14px; font-weight: 600; background: transparent; border: none;");
    proxyLabel->setStyleSheet(QString("color: %1; font-size: 14px; font-weight: 700; background: transparent; border: none;").arg(proxyColor));
    metaLabel->setStyleSheet("color: #64748b; font-size: 12px; background: transparent; border: none;");
    verdictLabel->setText(verdict);
    directLabel->setText(directText);
    proxyLabel->setText(proxyText);
    metaLabel->setText(meta);
}

void Dialog::cleanupSpeedTestArtifacts()
{
    QDir dir(QCoreApplication::applicationDirPath());
    const QStringList names = dir.entryList(QStringList() << "speedtest_result.txt" << "speedtest_tmp_*.txt", QDir::Files);
    for (const QString &name : names)
        QFile::remove(dir.filePath(name));
}

void Dialog::onStartSpeedTest()
{
    const QString ntUrl = m_nintendoUrlEdit->text().trimmed();
    const QString ghUrl = m_githubUrlEdit->text().trimmed();
    if (ntUrl.isEmpty() || ghUrl.isEmpty()) {
        QMessageBox::warning(this, "缺少测试地址", "请同时填写任天堂和 GitHub 两个测速文件 URL。");
        return;
    }
    cleanupSpeedTestArtifacts();
    m_cfg.speedTestUrlNintendo = ntUrl;
    m_cfg.speedTestUrlGithub = ghUrl;
    m_cfg.speedTestUrl = ntUrl;
    m_cfg.save(m_cfgPath);

    if (m_state != StRunning) {
        appendLog("测速前检测到加速未启动，自动启动加速…");
        if (!startAccel()) {
            m_speedStatus->setText("自动启动加速失败，无法进行测速。");
            updateSitePanel("nintendo", "bad", "✕ 测速失败", "直连稳定值：—", "加速稳定值：—", "自动启动加速失败");
            updateSitePanel("github", "bad", "✕ 测速失败", "直连稳定值：—", "加速稳定值：—", "自动启动加速失败");
            return;
        }
    }

    m_speedBtn->setEnabled(false);
    m_speedProgress->setRange(0, 12);
    m_speedProgress->setValue(0);
    m_speedLog->clear();
    m_testSite.clear();
    m_testPhase.clear();
    updateSitePanel("nintendo", "running", "排队中…", "直连稳定值：等待", "加速稳定值：等待",
                    "3 轮 × 5 秒中位数 · 等待测速");
    updateSitePanel("github", "running", "排队中…", "直连稳定值：等待", "加速稳定值：等待",
                    "3 轮 × 5 秒中位数 · 等待测速");
    m_speedStatus->setText("长期稳定测速准备中：任天堂 + GitHub，各测 3 轮 × 5 秒稳态下载（直连 vs 加速）…");

    QList<SpeedTester::SiteTarget> sites;
    SpeedTester::SiteTarget nt;
    nt.key = "nintendo"; nt.name = "任天堂香港"; nt.url = ntUrl;
    SpeedTester::SiteTarget gh;
    gh.key = "github"; gh.name = "GitHub"; gh.url = ghUrl;
    sites.append(nt);
    sites.append(gh);

    appendLog("开始 V7 长期稳定测速：任天堂 + GitHub，每阶段 3 轮 × 5 秒稳态下载（首字节省略在 10 秒宽限内），取中位数");
    appendLog("任天堂测速文件: " + ntUrl);
    appendLog("GitHub 测速文件: " + ghUrl);
    m_tester->start(sites, (quint16)m_cfg.localProxyPort, 3, 5000);
}

void Dialog::testLog(const QString &msg)
{
    m_speedLog->appendPlainText(msg);
}

void Dialog::onTestSiteStarted(const QString &site, const QString &name, const QString &url)
{
    m_testSite = site;
    testLog(QString("=== %1 开始测速: %2 ===").arg(name, url));
    updateSitePanel(site, "running", "测速中…", "直连稳定值：测试中…", "加速稳定值：等待…",
                    "3 轮 × 5 秒中位数 · 正在测试直连");
}

void Dialog::onTestPhaseStarted(const QString &site, const QString &phase, int round, int rounds, const QString &desc)
{
    m_testSite = site;
    m_testPhase = phase;
    if (phase == "proxy") {
        /* 测速阶段强制走节点路径，准确评估“开启加速”后的稳定速度；
         * 整个站点测完后会按实测结果自动决定保留节点还是切回直连。 */
        m_proxy->setSiteOverride(site, "node");
    }
    const QString phaseName = (phase == "direct") ? "直连" : "加速";
    m_speedStatus->setText(QString("%1 · %2 第 %3/%4 轮：%5…")
                           .arg(siteDisplayName(site), phaseName).arg(round).arg(rounds).arg(desc));
    testLog(QString("▶ %1 · %2 第 %3/%4 轮 (%5)").arg(siteDisplayName(site), phaseName).arg(round).arg(rounds).arg(desc));

    const int siteIdx = (site == "nintendo") ? 0 : 1;
    const int phaseIdx = (phase == "direct") ? 0 : 1;
    const int step = (siteIdx * 2 + phaseIdx) * rounds + (round - 1);
    m_speedProgress->setRange(0, 12);
    m_speedProgress->setValue(qBound(0, step, 11));

    if (phase == "proxy") {
        const QString directNow = (site == "nintendo")
                ? (m_ntDirect ? m_ntDirect->text() : QString("直连稳定值：—"))
                : (m_ghDirect ? m_ghDirect->text() : QString("直连稳定值：—"));
        updateSitePanel(site, "running", "测速中…", directNow,
                        "加速稳定值：测试中…",
                        QString("第 %1/%2 轮 · 本地代理 127.0.0.1:%3").arg(round).arg(rounds).arg(m_cfg.localProxyPort));
    }
}

void Dialog::onTestProgress(const QString &site, const QString &phase, int round, int rounds,
                            qint64 roundBytes, qint64 phaseBytes, int elapsedMs, bool firstByte)
{
    Q_UNUSED(phaseBytes);
    const QString phaseName = (phase == "direct") ? "直连" : "加速";
    m_speedStatus->setText(QString("%1 · %2 第 %3/%4 轮：本轮已下载 %5，用时 %6 s%7")
                           .arg(siteDisplayName(site), phaseName).arg(round).arg(rounds)
                           .arg(formatBytes((quint64)roundBytes),
                                QString::number(elapsedMs / 1000.0, 'f', 1),
                                firstByte ? "" : "（等待首字节）"));
}

void Dialog::onTestPhaseFinished(const QString &site, const QString &phase, const SpeedTester::Result &r)
{
    const QString phaseName = (phase == "direct") ? "直连" : "加速";
    QString line;
    if (r.ok) {
        line = QString("%1 · %2 稳定值: %3 | 成功 %4/%5 轮 | 首字节 %6 ms | 轮区间 %7 ~ %8")
                .arg(siteDisplayName(site), phaseName, formatSpeed(r.bytesPerSec))
                .arg(r.roundsOk).arg(r.roundsTotal)
                .arg(r.firstByteMs >= 0 ? QString::number(r.firstByteMs) : QString("—"))
                .arg(formatSpeed(r.minBytesPerSec), formatSpeed(r.maxBytesPerSec));
        if (!r.error.isEmpty())
            line += " | " + r.error;
    } else {
        line = QString("%1 · %2 测速失败: %3").arg(siteDisplayName(site), phaseName, r.error);
    }
    testLog(line);

    const int siteIdx = (site == "nintendo") ? 0 : 1;
    const int phaseIdx = (phase == "direct") ? 0 : 1;
    const int step = (siteIdx * 2 + phaseIdx + 1) * 3;
    m_speedProgress->setRange(0, 12);
    m_speedProgress->setValue(qBound(0, step, 12));

    if (phase == "direct") {
        const QString directTxt = r.ok ? ("直连稳定值：" + formatSpeed(r.bytesPerSec))
                                       : ("直连失败：" + (r.error.isEmpty() ? "未知错误" : r.error.left(40)));
        const QString meta = r.ok
                ? QString("直连 %1/%2 轮成功 · 首字节 %3 ms · 即将测试加速路径")
                  .arg(r.roundsOk).arg(r.roundsTotal).arg(r.firstByteMs >= 0 ? QString::number(r.firstByteMs) : "—")
                : "直连未成功，继续测试加速路径";
        updateSitePanel(site, "running", "直连完成，测试加速…", directTxt, "加速稳定值：测试中…", meta);
    } else {
        m_speedStatus->setText(QString("%1 测速阶段完成，正在应用智能选路…").arg(siteDisplayName(site)));
    }
}

void Dialog::onTestSiteFinished(const QString &site, const SpeedTester::Result &direct, const SpeedTester::Result &proxy)
{
    m_proxy->setSiteOverride(site, QString());
    const QString directTxt = direct.ok ? ("直连稳定值：" + formatSpeed(direct.bytesPerSec))
                                        : ("直连失败：" + (direct.error.isEmpty() ? "未知错误" : direct.error.left(36)));
    const QString proxyTxt = proxy.ok ? ("加速稳定值：" + formatSpeed(proxy.bytesPerSec))
                                      : ("加速失败：" + (proxy.error.isEmpty() ? "未知错误" : proxy.error.left(36)));
    QString route = "direct";
    QString verdict;
    QString meta;
    bool good = false;

    if (direct.ok && proxy.ok) {
        const double ratio = proxy.bytesPerSec / direct.bytesPerSec;
        const double shownRatio = qRound(ratio * 100.0) / 100.0;
        /* 长期稳定判定：不仅中位数要更快，3 轮里至少 2 轮得真实下载成功，避免靠偶发一轮虚高 */
        const bool proxyStable = proxy.roundsOk >= 2;
        good = shownRatio > 1.0 && proxyStable;
        route = good ? "node" : "direct";
        if (good) {
            const double gain = qMax(0.0, (ratio - 1.0) * 100.0);
            verdict = QString("▲ 加速有效  提升 %1 ×").arg(shownRatio, 0, 'f', 2);
            meta = QString("3 轮 × 5 秒中位数 · 提升 %1% · 加速成功 %2/%3 轮 · 首字节 %4/%5 ms · 已应用：节点加速")
                    .arg(gain, 0, 'f', 1)
                    .arg(proxy.roundsOk).arg(proxy.roundsTotal)
                    .arg(direct.firstByteMs >= 0 ? QString::number(direct.firstByteMs) : "—",
                         proxy.firstByteMs >= 0 ? QString::number(proxy.firstByteMs) : "—");
        } else if (shownRatio > 1.0 && !proxyStable) {
            verdict = QString("▼ 加速不稳定（仅 %1/%2 轮成功）").arg(proxy.roundsOk).arg(proxy.roundsTotal);
            meta = "加速中位数虽高，但节点握手/下载成功轮次不足，长期不稳定；已应用：直连（保证不比不开慢）";
        } else {
            const double loss = qMax(0.0, (1.0 - ratio) * 100.0);
            verdict = QString("▼ 加速未提升  %1 ×").arg(shownRatio, 0, 'f', 2);
            meta = QString("3 轮 × 5 秒中位数 · 慢 %1% · 加速成功 %2/%3 轮 · 已应用：直连（保证不比不开慢）")
                    .arg(loss, 0, 'f', 1).arg(proxy.roundsOk).arg(proxy.roundsTotal);
        }
        testLog(QString("%1 最终结果: %2 | 直连 %3(%4/%5 轮) | 加速 %6(%7/%8 轮) | 提升倍数 %9 × -> 应用路线: %10")
                .arg(siteDisplayName(site), good ? "绿色/加速有效(稳定)" : "红色/未提升或不稳定",
                     formatSpeed(direct.bytesPerSec)).arg(direct.roundsOk).arg(direct.roundsTotal)
                .arg(formatSpeed(proxy.bytesPerSec)).arg(proxy.roundsOk).arg(proxy.roundsTotal)
                .arg(shownRatio, 0, 'f', 2).arg(route == "node" ? "节点" : "直连"));
    } else if (!direct.ok && proxy.ok) {
        good = proxy.roundsOk >= 2;
        route = good ? "node" : "direct";
        verdict = good ? "▲ 加速可用（直连失败）" : "▼ 加速不稳定（直连失败）";
        meta = QString("3 轮 × 5 秒中位数 · 加速成功 %1/%2 轮 · 首字节 %3 ms · 已应用：%4")
                .arg(proxy.roundsOk).arg(proxy.roundsTotal)
                .arg(proxy.firstByteMs >= 0 ? QString::number(proxy.firstByteMs) : "—",
                     good ? "节点加速" : "直连（节点不稳定）");
        testLog(QString("%1 最终结果: %2 | 加速 %3(%4/%5 轮) -> 应用路线: %6")
                .arg(siteDisplayName(site), good ? "绿色/加速可用（直连失败）" : "红色/加速不稳定（直连失败）",
                     formatSpeed(proxy.bytesPerSec)).arg(proxy.roundsOk).arg(proxy.roundsTotal)
                .arg(route == "node" ? "节点" : "直连"));
    } else {
        good = false;
        route = "direct";
        verdict = "✕ 测速失败";
        meta = "直连与加速均未稳定下载成功；已应用：直连，请检查测速文件与网络";
        testLog(QString("%1 最终结果: 红色/测速失败 | 直连: %2 | 加速: %3")
                .arg(siteDisplayName(site), direct.ok ? formatSpeed(direct.bytesPerSec) : direct.error,
                     proxy.ok ? formatSpeed(proxy.bytesPerSec) : proxy.error));
    }

    updateSitePanel(site, good ? "good" : "bad", verdict, directTxt, proxyTxt, meta);

    if (site == "nintendo") {
        m_cfg.nintendoRoute = route;
        appendLog(QString("任天堂智能选路: %1（直连 %2 / 加速 %3）")
                  .arg(route == "node" ? "节点加速" : "直连")
                  .arg(direct.ok ? formatSpeed(direct.bytesPerSec) : "失败",
                       proxy.ok ? formatSpeed(proxy.bytesPerSec) : "失败"));
    } else if (site == "github") {
        m_cfg.githubRoute = route;
        appendLog(QString("GitHub 智能选路: %1（直连 %2 / 加速 %3）")
                  .arg(route == "node" ? "节点加速" : "直连")
                  .arg(direct.ok ? formatSpeed(direct.bytesPerSec) : "失败",
                       proxy.ok ? formatSpeed(proxy.bytesPerSec) : "失败"));
    }
    applyRoutesToProxy();
    m_proxy->clearSiteOverrides();
    m_cfg.save(m_cfgPath);
}

void Dialog::onTestAllFinished()
{
    cleanupSpeedTestArtifacts();
    m_proxy->clearSiteOverrides();
    m_speedBtn->setEnabled(true);
    m_speedProgress->setRange(0, 100);
    m_speedProgress->setValue(100);
    m_speedStatus->setText("全部测速完成：绿色/红色为 3 轮稳定值中位数的真实对比；已自动应用更快的线路（节点或直连）。");
    testLog("=== 任天堂 + GitHub 长期稳定测速全部完成，已应用智能选路 ===");
    cleanupSpeedTestArtifacts();
    appendLog("V7 长期稳定测速完成，智能选路已保存");
}

/* ============================ 日志与 CSV ============================ */

void Dialog::appendLog(const QString &msg)
{
    QString line = QString("[%1] %2").arg(QTime::currentTime().toString("HH:mm:ss"), msg);
    if (m_logEdit)
        m_logEdit->appendPlainText(line);
    qDebug().noquote() << line;
}

void Dialog::onSaveLog()
{
    QString defName = QDir(QCoreApplication::applicationDirPath())
            .filePath("speed_log_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".txt");
    QString path = QFileDialog::getSaveFileName(this, "保存运行日志", defName, "文本文件 (*.txt)");
    if (path.isEmpty())
        return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "保存失败", "无法写入: " + path);
        return;
    }
    QTextStream ts(&f);
    ts << m_logEdit->toPlainText();
    f.close();
    appendLog("日志已保存: " + path);
}

bool Dialog::openCsv()
{
    closeCsv();
    m_csvDir = QCoreApplication::applicationDirPath() + "/data/"
            + QDateTime::currentDateTime().toString("yyyyMMdd_HH_mm_ss");
    if (!QDir().mkpath(m_csvDir)) {
        appendLog("无法创建 CSV 目录: " + m_csvDir);
        return false;
    }
    m_csvFile = new QFile(QDir(m_csvDir).filePath("traffic.csv"), this);
    if (!m_csvFile->open(QIODevice::WriteOnly | QIODevice::Text)) {
        appendLog("无法创建 CSV 文件: " + m_csvFile->fileName());
        delete m_csvFile;
        m_csvFile = nullptr;
        return false;
    }
    QTextStream ts(m_csvFile);
    ts << "Time,DownKBps,UpKBps,TotalDownBytes,TotalUpBytes,ActiveConnections,Requests,Failed\n";
    ts.flush();
    appendLog("CSV 记录已开启: " + m_csvDir + "/traffic.csv");
    return true;
}

void Dialog::closeCsv()
{
    if (m_csvFile) {
        m_csvFile->flush();
        m_csvFile->close();
        m_csvFile->deleteLater();
        m_csvFile = nullptr;
        appendLog("CSV 记录已关闭");
    }
}

/* ============================ 自测 ============================ */

void Dialog::autoStartForTest(int seconds)
{
    QTimer::singleShot(200, this, [this, seconds]() {
        bool ok = startAccel();
        QFile f(QCoreApplication::applicationDirPath() + "/selftest.log");
        if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream ts(&f);
            ts << "START=" << (ok ? 1 : 0) << "\n";
            if (ok) {
                ts << "PROXY=127.0.0.1:" << m_cfg.localProxyPort << "\n";
                ts << "NODE=" << activeNodeName() << "\n";
            }
            ts.flush();
        }
        QTimer::singleShot(seconds * 1000, this, [this]() {
            stopAccel();
            QFile f2(QCoreApplication::applicationDirPath() + "/selftest.log");
            if (f2.open(QIODevice::Append | QIODevice::Text)) {
                QTextStream ts(&f2);
                ProxyServer::Stats s = m_proxy->stats();
                ts << "STOPPED=1\n";
                ts << "BYTES_DOWN=" << s.bytesDown << "\n";
                ts << "BYTES_UP=" << s.bytesUp << "\n";
                ts << "REQUESTS=" << s.requests << "\n";
                ts << "FAILED=" << s.failed << "\n";
                ts.flush();
            }
            close();
        });
    });
}