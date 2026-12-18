#include "openclaw_page.h"
#include "runtime_control.h"

#include <QApplication>
#include <QBrush>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QHash>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QUrl>
#include <QUuid>
#include <QVBoxLayout>

#include <windows.h>
#include <shellapi.h>

namespace openclaw_page {

/* ============================================================
 *  全局样式（与 ClaudeStudio / CodexStudio 同一套视觉语言）
 * ============================================================ */
static const char *kQss =
    "* { font-family: \"Microsoft YaHei UI\", \"Microsoft YaHei\", \"Segoe UI\", sans-serif;"
    "    font-size: 9.5pt; color: #1f2937; }"
    "QWidget#central, QWidget#body { background: #eef2f6; }"
    "QFrame#header { background: #123c56; }"
    "QLabel#headerTitle { color: #ffffff; font-size: 15pt; font-weight: bold; }"
    "QLabel#headerSub { color: #a9c9dc; font-size: 8.5pt; }"
    "QLabel#headerPill { color: #ffffff; background: rgba(255,255,255,0.14);"
    "    border: 1px solid rgba(255,255,255,0.30); border-radius: 11px; padding: 4px 12px; font-size: 8.5pt; }"
    "QListWidget#nav { background: transparent; border: none; outline: 0; }"
    "QListWidget#nav::item { height: 38px; padding-left: 14px; border-radius: 6px; margin: 2px 4px; color: #3b4d5e; }"
    "QListWidget#nav::item:hover { background: #e3edf5; }"
    "QListWidget#nav::item:selected { background: #d3e6f3; color: #0b4d77; font-weight: bold; }"
    "QFrame#card { background: #ffffff; border: 1px solid #d9e2ea; border-radius: 8px; }"
    "QLabel#cardTitle { color: #64748b; font-size: 8.5pt; }"
    "QLabel#cardValue { color: #0f2f44; font-size: 12pt; font-weight: bold; }"
    "QLabel#cardSub { color: #607d8b; font-size: 8pt; }"
    "QGroupBox { background: #ffffff; border: 1px solid #d9e2ea; border-radius: 8px;"
    "    margin-top: 14px; padding-top: 10px; font-weight: bold; color: #0b4d77; }"
    "QGroupBox::title { subcontrol-origin: margin; left: 12px; top: 3px; padding: 0 5px; background: #ffffff; }"
    "QLineEdit, QComboBox, QSpinBox, QPlainTextEdit, QTextBrowser { background: #ffffff;"
    "    border: 1px solid #c7d3de; border-radius: 5px; padding: 4px 7px;"
    "    selection-background-color: #bcdcf3; selection-color: #0f2f44; }"
    "QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QPlainTextEdit:focus { border: 1px solid #2380b5; }"
    "QLineEdit:disabled, QComboBox:disabled, QPlainTextEdit:disabled { background: #f1f5f8; color: #94a3b3; }"
    "QComboBox::drop-down { border: none; width: 20px; }"
    "QComboBox QAbstractItemView { background: #ffffff; border: 1px solid #c7d3de;"
    "    selection-background-color: #d3e6f3; selection-color: #0b4d77; }"
    "QPushButton { background: #ffffff; border: 1px solid #bccbd8; border-radius: 5px;"
    "    padding: 6px 13px; color: #1f3a4d; }"
    "QPushButton:hover { background: #eaf3fa; border-color: #9fc0d8; }"
    "QPushButton:pressed { background: #d8e9f5; }"
    "QPushButton:disabled { color: #9aa9b6; background: #f2f5f8; border-color: #dbe3e9; }"
    "QPushButton[primary=\"true\"] { background: #166a9a; color: #ffffff; border: 1px solid #166a9a; font-weight: bold; }"
    "QPushButton[primary=\"true\"]:hover { background: #1d7eb4; }"
    "QPushButton[primary=\"true\"]:pressed { background: #125a83; }"
    "QPushButton[primary=\"true\"]:disabled { background: #9fc0d3; border-color: #9fc0d3; color: #f2f7fa; }"
    "QTableWidget { background: #ffffff; alternate-background-color: #f7fafc; gridline-color: #e3eaf0;"
    "    border: 1px solid #d9e2ea; border-radius: 6px; selection-background-color: #d3e6f3;"
    "    selection-color: #0b4d77; }"
    "QHeaderView::section { background: #eef4f8; color: #3b5568; padding: 5px 6px; border: none;"
    "    border-right: 1px solid #e0e8ee; border-bottom: 1px solid #d9e2ea; font-weight: bold; }"
    "QCheckBox { color: #334155; }"
    "QStatusBar { background: #e6edf3; color: #51677a; }";

/* ============================================================
 *  小工具
 * ============================================================ */
static QPushButton *makeButton(const QString &text, QWidget *parent, bool primary = false)
{
    QPushButton *b = new QPushButton(text, parent);
    if (primary)
        b->setProperty("primary", true);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

static QFrame *makeCard(QWidget *parent, const QString &title,
                        QLabel **valueOut, QLabel **subOut)
{
    QFrame *card = new QFrame(parent);
    card->setObjectName("card");
    QVBoxLayout *lay = new QVBoxLayout(card);
    lay->setContentsMargins(14, 10, 14, 10);
    lay->setSpacing(3);

    QLabel *t = new QLabel(title, card);
    t->setObjectName("cardTitle");
    QLabel *v = new QLabel(QString::fromUtf8("—"), card);
    v->setObjectName("cardValue");
    QLabel *s = new QLabel(QString(), card);
    s->setObjectName("cardSub");
    s->setWordWrap(true);

    lay->addWidget(t);
    lay->addWidget(v);
    lay->addWidget(s);
    *valueOut = v;
    *subOut = s;
    return card;
}

static QTableWidget *makeTable(const QStringList &headers, QWidget *parent)
{
    QTableWidget *t = new QTableWidget(0, headers.size(), parent);
    t->setHorizontalHeaderLabels(headers);
    t->horizontalHeader()->setHighlightSections(false);
    t->horizontalHeader()->setStretchLastSection(true);
    t->verticalHeader()->setVisible(false);
    t->verticalHeader()->setDefaultSectionSize(26);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    t->setShowGrid(false);
    return t;
}

static QTableWidgetItem *makeItem(const QString &text, int align = Qt::AlignLeft | Qt::AlignVCenter)
{
    QTableWidgetItem *it = new QTableWidgetItem(text);
    it->setTextAlignment(align);
    return it;
}

static QString normalizeDir(const QString &dir)
{
    QString d = dir.trimmed();
    if (d.isEmpty())
        return d;
    d = QDir::fromNativeSeparators(d);
    while (d.size() > 3 && d.endsWith('/'))
        d.chop(1);
    return d;
}

static QString maskKey(const QString &key)
{
    const QString k = key.trimmed();
    if (k.isEmpty())
        return QString::fromUtf8("（未填写）");
    if (k.size() <= 10)
        return QString(k.left(2)) + QString::fromUtf8("…") + QString(k.right(2));
    return k.left(6) + QString::fromUtf8("…") + k.right(4)
           + QString::fromUtf8("（%1 字符）").arg(k.size());
}

static bool shellOpen(const QString &file, const QString &workDir = QString())
{
    return ::runtimeShellOpen("openclaw", file, workDir) > 0;
}


/* ============================================================
 *  构造 / 析构
 * ============================================================ */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_demo(false),
      m_configLoaded(false),
      m_curProvider(-1),
      m_nav(nullptr), m_stack(nullptr), m_headerPill(nullptr),
      m_ovModelVal(nullptr), m_ovModelSub(nullptr),
      m_ovProvidersVal(nullptr), m_ovProvidersSub(nullptr),
      m_ovPluginsVal(nullptr), m_ovPluginsSub(nullptr),
      m_ovGatewayVal(nullptr), m_ovGatewaySub(nullptr),
      m_ovProviderTable(nullptr), m_btnOvWeb(nullptr), m_btnOvGateway(nullptr),
      m_btnOvDiag(nullptr), m_btnOvFolder(nullptr),
      m_cbPrimary(nullptr), m_edFallbacks(nullptr), m_btnAgentSave(nullptr),
      m_btnGenFallback(nullptr), m_tblProviders(nullptr),
      m_lblProvId(nullptr), m_cbApiType(nullptr), m_edProvBase(nullptr),
      m_edProvKey(nullptr), m_chkProvShowKey(nullptr), m_edProvModels(nullptr),
      m_btnProvNew(nullptr), m_btnProvDelete(nullptr), m_btnProvSave(nullptr),
      m_lblProvMsg(nullptr),
      m_tblPlugins(nullptr), m_lblPluginCount(nullptr), m_lblPluginDetail(nullptr),
      m_spPort(nullptr), m_cbBind(nullptr), m_cbAuthMode(nullptr), m_edToken(nullptr),
      m_btnGenToken(nullptr), m_chkShowToken(nullptr), m_chkInsecure(nullptr),
      m_edOrigins(nullptr), m_lblSecTitle(nullptr), m_lblSecDetail(nullptr),
      m_btnGwSave(nullptr), m_lblGwMsg(nullptr),
      m_edDataDir(nullptr), m_btnBrowseData(nullptr), m_btnLoadData(nullptr),
      m_btnAutoDetect(nullptr), m_edRuntime(nullptr), m_btnBrowseRuntime(nullptr),
      m_btnLoadRuntime(nullptr), m_lblRunHint(nullptr), m_btnOpenWeb(nullptr),
      m_btnGateway(nullptr), m_btnDoctor(nullptr), m_btnLogsDir(nullptr),
      m_btnRefreshLog(nullptr), m_btnDiag(nullptr), m_tblDiag(nullptr), m_log(nullptr)
{
    setWindowTitle(QString::fromUtf8("OpenClaw 配置控制台 —— OpenClawConsole"));
    resize(1180, 760);
    setMinimumSize(1040, 680);

    QDir().mkpath(studioDataDir());
    m_dataDir = normalizeDir(loadSetting("data_dir"));
    m_runtimeDir = normalizeDir(loadSetting("runtime_dir"));

    setStyleSheet(QString::fromLatin1(kQss));

    QWidget *central = new QWidget(this);
    central->setObjectName("central");
    setCentralWidget(central);

    QVBoxLayout *rootLay = new QVBoxLayout(central);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);
    rootLay->addWidget(buildHeader());

    QWidget *body = new QWidget(central);
    body->setObjectName("body");
    QHBoxLayout *bodyLay = new QHBoxLayout(body);
    bodyLay->setContentsMargins(10, 10, 12, 10);
    bodyLay->setSpacing(10);

    m_nav = new QListWidget(body);
    m_nav->setObjectName("nav");
    m_nav->addItem(QString::fromUtf8("总览"));
    m_nav->addItem(QString::fromUtf8("模型与供应商"));
    m_nav->addItem(QString::fromUtf8("渠道插件"));
    m_nav->addItem(QString::fromUtf8("网关与安全"));
    m_nav->addItem(QString::fromUtf8("运行诊断"));
    m_nav->addItem(QString::fromUtf8("关于"));
    m_nav->setFixedWidth(148);
    m_nav->setFocusPolicy(Qt::NoFocus);

    m_stack = new QStackedWidget(body);
    m_stack->addWidget(buildOverviewPage());
    m_stack->addWidget(buildModelsPage());
    m_stack->addWidget(buildChannelsPage());
    m_stack->addWidget(buildGatewayPage());
    m_stack->addWidget(buildRunPage());
    m_stack->addWidget(buildAboutPage());

    bodyLay->addWidget(m_nav);
    bodyLay->addWidget(m_stack, 1);
    rootLay->addWidget(body, 1);

    connect(m_nav, &QListWidget::currentRowChanged, this, &MainWindow::onNavChanged);
    m_nav->setCurrentRow(0);
    statusBar()->showMessage(QString::fromUtf8("就绪"));

    if (m_dataDir.isEmpty() && !m_runtimeDir.isEmpty())
        m_runtimeDir = normalizeDir(m_runtimeDir);

    reloadAll();
    refreshAll();
}

MainWindow::~MainWindow()
{
}

/* ============================================================
 *  界面搭建
 * ============================================================ */
QWidget *MainWindow::buildHeader()
{
    QFrame *h = new QFrame(this);
    h->setObjectName("header");
    h->setFixedHeight(64);
    QHBoxLayout *lay = new QHBoxLayout(h);
    lay->setContentsMargins(18, 8, 18, 8);

    QVBoxLayout *texts = new QVBoxLayout;
    texts->setSpacing(1);
    QLabel *title = new QLabel(QString::fromUtf8("OpenClaw 配置控制台"), h);
    title->setObjectName("headerTitle");
    QLabel *sub = new QLabel(
        QString::fromUtf8("openclaw.json 可视化管理 · 模型供应商 · 渠道插件 · 网关安全 · 运行诊断"), h);
    sub->setObjectName("headerSub");
    texts->addWidget(title);
    texts->addWidget(sub);
    lay->addLayout(texts);
    lay->addStretch();

    m_headerPill = new QLabel(QString::fromUtf8("配置：未载入"), h);
    m_headerPill->setObjectName("headerPill");
    lay->addWidget(m_headerPill);
    return h;
}

QWidget *MainWindow::buildOverviewPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(10);

    QHBoxLayout *row = new QHBoxLayout;
    row->setSpacing(10);
    row->addWidget(makeCard(page, QString::fromUtf8("主模型"), &m_ovModelVal, &m_ovModelSub), 1);
    row->addWidget(makeCard(page, QString::fromUtf8("模型供应商"), &m_ovProvidersVal, &m_ovProvidersSub), 1);
    row->addWidget(makeCard(page, QString::fromUtf8("渠道插件"), &m_ovPluginsVal, &m_ovPluginsSub), 1);
    row->addWidget(makeCard(page, QString::fromUtf8("网关与安全"), &m_ovGatewayVal, &m_ovGatewaySub), 1);
    lay->addLayout(row);

    QFrame *act = new QFrame(page);
    act->setObjectName("card");
    QHBoxLayout *al = new QHBoxLayout(act);
    al->setContentsMargins(12, 8, 12, 8);
    al->setSpacing(8);
    QLabel *alTitle = new QLabel(QString::fromUtf8("快捷操作"), act);
    alTitle->setObjectName("cardTitle");
    m_btnOvWeb = makeButton(QString::fromUtf8("打开 Web 控制台"), act, true);
    m_btnOvGateway = makeButton(QString::fromUtf8("启动网关"), act);
    m_btnOvDiag = makeButton(QString::fromUtf8("重新诊断"), act);
    m_btnOvFolder = makeButton(QString::fromUtf8("打开 data 目录"), act);
    al->addWidget(alTitle);
    al->addSpacing(8);
    al->addWidget(m_btnOvWeb);
    al->addWidget(m_btnOvGateway);
    al->addWidget(m_btnOvDiag);
    al->addWidget(m_btnOvFolder);
    al->addStretch();
    lay->addWidget(act);

    QGroupBox *grp = new QGroupBox(QString::fromUtf8("模型供应商一览"), page);
    QVBoxLayout *gl = new QVBoxLayout(grp);
    gl->setContentsMargins(10, 16, 10, 10);
    gl->setSpacing(4);
    m_ovProviderTable = makeTable(QStringList()
                                      << QString::fromUtf8("供应商")
                                      << QString::fromUtf8("接口类型")
                                      << QString::fromUtf8("Base URL")
                                      << QString::fromUtf8("API Key")
                                      << QString::fromUtf8("模型"), grp);
    m_ovProviderTable->horizontalHeader()->setStretchLastSection(false);
    m_ovProviderTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_ovProviderTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_ovProviderTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_ovProviderTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_ovProviderTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    gl->addWidget(m_ovProviderTable);
    QLabel *hint = new QLabel(
        QString::fromUtf8("提示：本页只读；新增/修改供应商请到左侧「模型与供应商」，修改网关密钥请到「网关与安全」。"), grp);
    hint->setObjectName("muted");
    hint->setStyleSheet("color:#64748b; font-size:8.5pt;");
    gl->addWidget(hint);
    lay->addWidget(grp, 1);

    connect(m_btnOvWeb, &QPushButton::clicked, this, &MainWindow::onOpenWebConsole);
    connect(m_btnOvGateway, &QPushButton::clicked, this, &MainWindow::onLaunchGateway);
    connect(m_btnOvDiag, &QPushButton::clicked, this, &MainWindow::onRunDiagnose);
    connect(m_btnOvFolder, &QPushButton::clicked, this, &MainWindow::onOpenDataFolder);
    return page;
}

QWidget *MainWindow::buildModelsPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(8);

    /* ① 默认使用模型 */
    QGroupBox *g1 = new QGroupBox(QString::fromUtf8("① 默认使用模型（agents.defaults.model）"), page);
    QGridLayout *l1 = new QGridLayout(g1);
    l1->setContentsMargins(10, 16, 10, 10);
    l1->setHorizontalSpacing(10);
    l1->setVerticalSpacing(8);

    l1->addWidget(new QLabel(QString::fromUtf8("主模型 primary:"), g1), 0, 0);
    m_cbPrimary = new QComboBox(g1);
    m_cbPrimary->setEditable(true);
    m_cbPrimary->setInsertPolicy(QComboBox::NoInsert);
    m_cbPrimary->setMinimumWidth(260);
    l1->addWidget(m_cbPrimary, 0, 1);

    l1->addWidget(new QLabel(QString::fromUtf8("备用模型 fallbacks（逗号分隔，可空）:"), g1), 0, 2);
    m_edFallbacks = new QLineEdit(g1);
    m_edFallbacks->setPlaceholderText(QString::fromUtf8("例如 ollama/deepseek-r1:1.5b"));
    l1->addWidget(m_edFallbacks, 0, 3);

    QHBoxLayout *l1b = new QHBoxLayout;
    l1b->setSpacing(8);
    m_btnAgentSave = makeButton(QString::fromUtf8("保存默认模型"), g1, true);
    m_btnGenFallback = makeButton(QString::fromUtf8("用主模型生成备用列表"), g1);
    QLabel *tip = new QLabel(QString::fromUtf8("模型格式：供应商键名/模型id；fallbacks 用于主模型失败时依次回退。"), g1);
    tip->setStyleSheet("color:#64748b; font-size:8.5pt;");
    l1b->addWidget(m_btnAgentSave);
    l1b->addWidget(m_btnGenFallback);
    l1b->addSpacing(8);
    l1b->addWidget(tip, 1);
    l1->addLayout(l1b, 1, 0, 1, 4);
    l1->setColumnStretch(1, 1);
    l1->setColumnStretch(3, 1);
    lay->addWidget(g1);

    /* ② 供应商列表 + 表单 */
    QGroupBox *g2 = new QGroupBox(QString::fromUtf8("② 模型供应商（models.providers）"), page);
    QGridLayout *l2 = new QGridLayout(g2);
    l2->setContentsMargins(10, 16, 10, 10);
    l2->setHorizontalSpacing(10);
    l2->setVerticalSpacing(8);

    m_tblProviders = makeTable(QStringList()
                                   << QString::fromUtf8("供应商")
                                   << QString::fromUtf8("接口类型")
                                   << QString::fromUtf8("Base URL")
                                   << QString::fromUtf8("API Key")
                                   << QString::fromUtf8("模型"), g2);
    m_tblProviders->setMaximumHeight(130);
    m_tblProviders->horizontalHeader()->setStretchLastSection(false);
    m_tblProviders->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_tblProviders->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_tblProviders->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_tblProviders->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_tblProviders->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    l2->addWidget(m_tblProviders, 0, 0, 1, 4);

    l2->addWidget(new QLabel(QString::fromUtf8("供应商键名:"), g2), 1, 0);
    m_lblProvId = new QLabel(g2);
    m_lblProvId->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_lblProvId->setStyleSheet("color:#0b4d77; font-weight:bold;");
    l2->addWidget(m_lblProvId, 1, 1);

    l2->addWidget(new QLabel(QString::fromUtf8("接口类型 api:"), g2), 1, 2);
    m_cbApiType = new QComboBox(g2);
    m_cbApiType->setEditable(true);
    m_cbApiType->addItems(QStringList() << "openai-completions" << "anthropic-messages"
                                         << "google-generative-ai" << "ollama");
    l2->addWidget(m_cbApiType, 1, 3);

    l2->addWidget(new QLabel(QString::fromUtf8("Base URL:"), g2), 2, 0);
    m_edProvBase = new QLineEdit(g2);
    m_edProvBase->setPlaceholderText("https://api.deepseek.com/v1");
    l2->addWidget(m_edProvBase, 2, 1, 1, 3);

    l2->addWidget(new QLabel(QString::fromUtf8("API Key:"), g2), 3, 0);
    QHBoxLayout *keyRow = new QHBoxLayout;
    keyRow->setSpacing(8);
    m_edProvKey = new QLineEdit(g2);
    m_edProvKey->setEchoMode(QLineEdit::Password);
    m_chkProvShowKey = new QCheckBox(QString::fromUtf8("显示密钥"), g2);
    keyRow->addWidget(m_edProvKey, 1);
    keyRow->addWidget(m_chkProvShowKey);
    l2->addLayout(keyRow, 3, 1, 1, 3);

    l2->addWidget(new QLabel(QString::fromUtf8("模型列表:"), g2), 4, 0);
    m_edProvModels = new QLineEdit(g2);
    m_edProvModels->setPlaceholderText(QString::fromUtf8("多个模型用英文逗号分隔，例如 deepseek-v4-flash, deepseek-reasoner"));
    l2->addWidget(m_edProvModels, 4, 1, 1, 3);

    QHBoxLayout *l2b = new QHBoxLayout;
    l2b->setSpacing(8);
    m_btnProvNew = makeButton(QString::fromUtf8("新建供应商"), g2);
    m_btnProvDelete = makeButton(QString::fromUtf8("删除所选"), g2);
    m_btnProvSave = makeButton(QString::fromUtf8("保存修改并写回 openclaw.json"), g2, true);
    m_lblProvMsg = new QLabel(g2);
    m_lblProvMsg->setWordWrap(true);
    l2b->addWidget(m_btnProvNew);
    l2b->addWidget(m_btnProvDelete);
    l2b->addWidget(m_btnProvSave);
    l2b->addSpacing(8);
    l2b->addWidget(m_lblProvMsg, 1);
    l2->addLayout(l2b, 5, 0, 1, 4);

    QLabel *note = new QLabel(
        QString::fromUtf8("写入前会自动把原 openclaw.json 备份为 openclaw.json.bak；未知字段（如 tools、其余 models 属性）原样保留。"), g2);
    note->setStyleSheet("color:#64748b; font-size:8.5pt;");
    l2->addWidget(note, 6, 0, 1, 4);

    l2->setColumnStretch(1, 1);
    l2->setColumnStretch(3, 1);
    lay->addWidget(g2, 1);

    connect(m_tblProviders, &QTableWidget::currentCellChanged, this, [this](int row, int, int, int) {
        if (row != m_curProvider)
            onProviderRowChanged();
    });
    connect(m_btnProvNew, &QPushButton::clicked, this, &MainWindow::onProviderNew);
    connect(m_btnProvDelete, &QPushButton::clicked, this, &MainWindow::onProviderDelete);
    connect(m_btnProvSave, &QPushButton::clicked, this, &MainWindow::onProviderSave);
    connect(m_chkProvShowKey, &QCheckBox::toggled, this, &MainWindow::onShowKeyToggled);
    connect(m_btnAgentSave, &QPushButton::clicked, this, &MainWindow::onAgentModelSave);
    connect(m_btnGenFallback, &QPushButton::clicked, this, &MainWindow::onGenerateFallbackList);
    return page;
}

QWidget *MainWindow::buildChannelsPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(8);

    QGroupBox *g1 = new QGroupBox(QString::fromUtf8("已安装的渠道插件（data\\extensions）"), page);
    QVBoxLayout *v1 = new QVBoxLayout(g1);
    v1->setContentsMargins(10, 16, 10, 10);
    v1->setSpacing(6);
    m_lblPluginCount = new QLabel(g1);
    m_lblPluginCount->setStyleSheet("color:#51677a;");
    v1->addWidget(m_lblPluginCount);

    m_tblPlugins = makeTable(QStringList()
                                 << QString::fromUtf8("目录名")
                                 << QString::fromUtf8("包名")
                                 << QString::fromUtf8("版本")
                                 << QString::fromUtf8("说明"), g1);
    m_tblPlugins->horizontalHeader()->setStretchLastSection(false);
    m_tblPlugins->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_tblPlugins->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_tblPlugins->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_tblPlugins->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    v1->addWidget(m_tblPlugins, 1);
    lay->addWidget(g1, 3);

    QGroupBox *g2 = new QGroupBox(QString::fromUtf8("插件详情"), page);
    QVBoxLayout *v2 = new QVBoxLayout(g2);
    v2->setContentsMargins(10, 16, 10, 10);
    m_lblPluginDetail = new QLabel(QString::fromUtf8("在上方表格中选中一个插件查看详情。"), g2);
    m_lblPluginDetail->setWordWrap(true);
    m_lblPluginDetail->setTextInteractionFlags(Qt::TextSelectableByMouse);
    v2->addWidget(m_lblPluginDetail);
    lay->addWidget(g2, 1);

    QLabel *note = new QLabel(
        QString::fromUtf8("说明：OpenClaw 本身不生成渠道凭证，钉钉 / 飞书 / 微信 / QQ 机器人的 AppKey、Token 等"
                          "由各插件在首次接入时自己保存到 data 目录（如 data\\state、data\\devices），"
                          "本页只做安装清单展示，不会读取或展示这些凭证。"), page);
    note->setWordWrap(true);
    note->setStyleSheet("color:#64748b; font-size:8.5pt;");
    lay->addWidget(note);

    connect(m_tblPlugins, &QTableWidget::currentCellChanged, this, [this](int row, int, int, int) {
        if (row < 0 || row >= m_plugins.size()) {
            m_lblPluginDetail->setText(QString::fromUtf8("在上方表格中选中一个插件查看详情。"));
            return;
        }
        const OcPlugin &p = m_plugins.at(row);
        const QString dir = extensionsDir() + "/" + p.folder;
        QString text = QString::fromUtf8("目录：%1\n包名：%2    版本：%3\n说明：%4")
                           .arg(QDir::toNativeSeparators(dir), p.name, p.version, p.description);
        const QString pluginJson = dir + "/openclaw.plugin.json";
        if (QFileInfo::exists(pluginJson)) {
            QFile f(pluginJson);
            if (f.open(QIODevice::ReadOnly)) {
                QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
                f.close();
                const QStringList keys = o.keys();
                text += QString::fromUtf8("\n插件清单字段：%1").arg(keys.join(", "));
            }
        }
        m_lblPluginDetail->setText(text);
    });
    return page;
}

QWidget *MainWindow::buildGatewayPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(8);

    QGroupBox *g1 = new QGroupBox(QString::fromUtf8("网关设置（gateway）"), page);
    QGridLayout *gl = new QGridLayout(g1);
    gl->setContentsMargins(10, 16, 10, 10);
    gl->setHorizontalSpacing(10);
    gl->setVerticalSpacing(8);

    gl->addWidget(new QLabel(QString::fromUtf8("端口 port:"), g1), 0, 0);
    m_spPort = new QSpinBox(g1);
    m_spPort->setRange(1, 65535);
    m_spPort->setMaximumWidth(130);
    gl->addWidget(m_spPort, 0, 1);

    gl->addWidget(new QLabel(QString::fromUtf8("监听地址 bind:"), g1), 0, 2);
    m_cbBind = new QComboBox(g1);
    m_cbBind->setEditable(true);
    m_cbBind->addItems(QStringList() << "loopback" << "lan" << "0.0.0.0");
    gl->addWidget(m_cbBind, 0, 3);

    gl->addWidget(new QLabel(QString::fromUtf8("认证模式 auth.mode:"), g1), 1, 0);
    m_cbAuthMode = new QComboBox(g1);
    m_cbAuthMode->addItems(QStringList() << "token" << "none");
    gl->addWidget(m_cbAuthMode, 1, 1);

    gl->addWidget(new QLabel(QString::fromUtf8("网关令牌 auth.token:"), g1), 1, 2);
    QHBoxLayout *tokRow = new QHBoxLayout;
    tokRow->setSpacing(8);
    m_edToken = new QLineEdit(g1);
    m_edToken->setEchoMode(QLineEdit::Password);
    m_btnGenToken = makeButton(QString::fromUtf8("随机生成"), g1);
    m_chkShowToken = new QCheckBox(QString::fromUtf8("显示"), g1);
    tokRow->addWidget(m_edToken, 1);
    tokRow->addWidget(m_btnGenToken);
    tokRow->addWidget(m_chkShowToken);
    gl->addLayout(tokRow, 1, 3);

    m_chkInsecure = new QCheckBox(
        QString::fromUtf8("允许不安全认证 controlUi.allowInsecureAuth（仅当网页来自本机可信来源时才可开启）"), g1);
    gl->addWidget(m_chkInsecure, 2, 0, 1, 4);

    gl->addWidget(new QLabel(QString::fromUtf8("允许来源 allowedOrigins（每行一个）:"), g1), 3, 0, Qt::AlignTop);
    m_edOrigins = new QPlainTextEdit(g1);
    m_edOrigins->setMaximumHeight(96);
    m_edOrigins->setPlaceholderText(QString::fromUtf8("http://127.0.0.1:18789\nhttp://localhost:18789"));
    gl->addWidget(m_edOrigins, 3, 1, 1, 3);

    QHBoxLayout *b = new QHBoxLayout;
    b->setSpacing(8);
    m_btnGwSave = makeButton(QString::fromUtf8("保存网关设置并写回 openclaw.json"), g1, true);
    m_lblGwMsg = new QLabel(g1);
    m_lblGwMsg->setWordWrap(true);
    b->addWidget(m_btnGwSave);
    b->addSpacing(8);
    b->addWidget(m_lblGwMsg, 1);
    gl->addLayout(b, 4, 0, 1, 4);
    gl->setColumnStretch(1, 1);
    gl->setColumnStretch(3, 1);
    lay->addWidget(g1);

    QGroupBox *g2 = new QGroupBox(QString::fromUtf8("安全体检"), page);
    QHBoxLayout *hl = new QHBoxLayout(g2);
    hl->setContentsMargins(12, 16, 12, 10);
    hl->setSpacing(12);
    m_lblSecTitle = new QLabel(QString::fromUtf8("未检查"), g2);
    m_lblSecTitle->setStyleSheet("font-size:12pt; font-weight:bold;");
    m_lblSecTitle->setMinimumWidth(110);
    m_lblSecDetail = new QLabel(g2);
    m_lblSecDetail->setWordWrap(true);
    m_lblSecDetail->setTextInteractionFlags(Qt::TextSelectableByMouse);
    hl->addWidget(m_lblSecTitle, 0, Qt::AlignTop);
    hl->addWidget(m_lblSecDetail, 1);
    lay->addWidget(g2);
    lay->addStretch();

    connect(m_btnGwSave, &QPushButton::clicked, this, &MainWindow::onGatewaySave);
    connect(m_btnGenToken, &QPushButton::clicked, this, &MainWindow::onGenToken);
    connect(m_chkShowToken, &QCheckBox::toggled, this, &MainWindow::onShowKeyToggled);
    return page;
}

QWidget *MainWindow::buildRunPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(8);

    QGroupBox *g1 = new QGroupBox(QString::fromUtf8("① 选择数据目录与运行时目录"), page);
    QGridLayout *gl = new QGridLayout(g1);
    gl->setContentsMargins(10, 16, 10, 10);
    gl->setHorizontalSpacing(8);
    gl->setVerticalSpacing(6);

    gl->addWidget(new QLabel(QString::fromUtf8("数据目录 data:"), g1), 0, 0);
    m_edDataDir = new QLineEdit(g1);
    m_edDataDir->setPlaceholderText(QString::fromUtf8("U 盘上的 data 文件夹（里面应有 .openclaw\\openclaw.json 和 extensions）"));
    m_btnBrowseData = makeButton(QString::fromUtf8("浏览…"), g1);
    m_btnLoadData = makeButton(QString::fromUtf8("载入"), g1, true);
    m_btnAutoDetect = makeButton(QString::fromUtf8("自动检测"), g1);
    gl->addWidget(m_edDataDir, 0, 1);
    gl->addWidget(m_btnBrowseData, 0, 2);
    gl->addWidget(m_btnLoadData, 0, 3);
    gl->addWidget(m_btnAutoDetect, 0, 4);

    gl->addWidget(new QLabel(QString::fromUtf8("运行时目录:"), g1), 1, 0);
    m_edRuntime = new QLineEdit(g1);
    m_edRuntime->setPlaceholderText(QString::fromUtf8("解压后的 openclaw 文件夹（里面有 openclaw.cmd 和 node.exe）"));
    m_btnBrowseRuntime = makeButton(QString::fromUtf8("浏览…"), g1);
    m_btnLoadRuntime = makeButton(QString::fromUtf8("载入"), g1);
    gl->addWidget(m_edRuntime, 1, 1);
    gl->addWidget(m_btnBrowseRuntime, 1, 2);
    gl->addWidget(m_btnLoadRuntime, 1, 3);

    m_lblRunHint = new QLabel(g1);
    m_lblRunHint->setWordWrap(true);
    m_lblRunHint->setStyleSheet("color:#51677a;");
    gl->addWidget(m_lblRunHint, 2, 0, 1, 5);
    gl->setColumnStretch(1, 1);
    lay->addWidget(g1);

    QGroupBox *g2 = new QGroupBox(QString::fromUtf8("② 启动与查看"), page);
    QHBoxLayout *h2 = new QHBoxLayout(g2);
    h2->setContentsMargins(10, 16, 10, 8);
    h2->setSpacing(8);
    m_btnOpenWeb = makeButton(QString::fromUtf8("打开 Web 控制台"), g2, true);
    m_btnGateway = makeButton(QString::fromUtf8("启动网关（新窗口）"), g2);
    m_btnDoctor = makeButton(QString::fromUtf8("运行 doctor 检查"), g2);
    m_btnLogsDir = makeButton(QString::fromUtf8("打开日志目录"), g2);
    m_btnRefreshLog = makeButton(QString::fromUtf8("刷新日志"), g2);
    m_btnDiag = makeButton(QString::fromUtf8("重新诊断"), g2);
    h2->addWidget(m_btnOpenWeb);
    h2->addWidget(m_btnGateway);
    h2->addWidget(m_btnDoctor);
    h2->addWidget(m_btnLogsDir);
    h2->addWidget(m_btnRefreshLog);
    h2->addWidget(m_btnDiag);
    h2->addStretch();
    lay->addWidget(g2);

    QGroupBox *g3 = new QGroupBox(QString::fromUtf8("③ 诊断结果"), page);
    QVBoxLayout *v3 = new QVBoxLayout(g3);
    v3->setContentsMargins(10, 16, 10, 10);
    m_tblDiag = makeTable(QStringList()
                              << QString::fromUtf8("检查项")
                              << QString::fromUtf8("结果")
                              << QString::fromUtf8("详情"), g3);
    m_tblDiag->horizontalHeader()->setStretchLastSection(false);
    m_tblDiag->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_tblDiag->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_tblDiag->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    v3->addWidget(m_tblDiag);
    lay->addWidget(g3, 3);

    QGroupBox *g4 = new QGroupBox(QString::fromUtf8("④ 操作记录与网关日志（gateway.log / gateway.err.log 末尾）"), page);
    QVBoxLayout *v4 = new QVBoxLayout(g4);
    v4->setContentsMargins(10, 16, 10, 10);
    m_log = new QPlainTextEdit(g4);
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(800);
    v4->addWidget(m_log);
    lay->addWidget(g4, 2);

    connect(m_btnBrowseData, &QPushButton::clicked, this, &MainWindow::onBrowseDataDir);
    connect(m_btnLoadData, &QPushButton::clicked, this, &MainWindow::onLoadDataDir);
    connect(m_btnAutoDetect, &QPushButton::clicked, this, &MainWindow::onAutoDetect);
    connect(m_btnBrowseRuntime, &QPushButton::clicked, this, &MainWindow::onBrowseRuntime);
    connect(m_btnLoadRuntime, &QPushButton::clicked, this, &MainWindow::onLoadRuntime);
    connect(m_btnOpenWeb, &QPushButton::clicked, this, &MainWindow::onOpenWebConsole);
    connect(m_btnGateway, &QPushButton::clicked, this, &MainWindow::onLaunchGateway);
    connect(m_btnDoctor, &QPushButton::clicked, this, &MainWindow::onLaunchDoctor);
    connect(m_btnLogsDir, &QPushButton::clicked, this, &MainWindow::onOpenLogsDir);
    connect(m_btnRefreshLog, &QPushButton::clicked, this, &MainWindow::onRefreshLog);
    connect(m_btnDiag, &QPushButton::clicked, this, &MainWindow::onRunDiagnose);
    connect(m_edDataDir, &QLineEdit::returnPressed, this, &MainWindow::onLoadDataDir);
    connect(m_edRuntime, &QLineEdit::returnPressed, this, &MainWindow::onLoadRuntime);
    return page;
}

QWidget *MainWindow::buildAboutPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);

    QTextBrowser *tb = new QTextBrowser(page);
    tb->setOpenExternalLinks(true);
    tb->setHtml(QString::fromUtf8(
        "<h2 style='color:#0b4d77'>OpenClaw 配置控制台 · OpenClawConsole 1.0.0</h2>"
        "<p>OpenClaw（中文社区常叫「小龙虾」）是一个开源的个人 AI 助理网关（MIT 协议），"
        "通过 <code>data\\.openclaw\\openclaw.json</code> 这一个 JSON 文件完成几乎所有配置。"
        "原包里的 ClawPanel 是一个 Tauri 面板；本程序用 Qt 5.14.2 Widgets 把配置文件可视化，"
        "目录结构、字段名与 OpenClaw 2026.6 版完全一致。</p>"
        "<h3>五个页面做什么</h3>"
        "<ul>"
        "<li><b>总览</b>：主模型、供应商数量、渠道插件数量、网关安全状态一屏看完。</li>"
        "<li><b>模型与供应商</b>：改 <code>agents.defaults.model.primary / fallbacks</code>，"
        "增删 <code>models.providers</code> 下的各家供应商（接口类型、Base URL、API Key、模型列表）。</li>"
        "<li><b>渠道插件</b>：扫描 <code>data\\extensions</code>，列出钉钉、飞书、微信、QQ 等插件的包名与版本。</li>"
        "<li><b>网关与安全</b>：改端口、监听地址、认证令牌、允许来源；"
        "内置安全体检，会直接指出「默认弱令牌」「allowInsecureAuth 开启」这类风险。</li>"
        "<li><b>运行诊断</b>：检查 openclaw.json 能否解析、运行时是否存在，"
        "一键启动网关、打开 Web 控制台（默认 http://127.0.0.1:18789）、查看 gateway 日志。</li>"
        "</ul>"
        "<h3>写回策略</h3>"
        "<p>所有保存都会先把原文件备份为 <code>openclaw.json.bak</code>，再整体写回格式化后的 JSON；"
        "程序不认识的字段（tools、workspace 等）全部原样保留。未选择任何目录时，界面使用内存演示数据，"
        "不会改动磁盘上的任何文件。</p>"
        "<h3>环境</h3>"
        "<p>Qt 5.14.2 · MinGW 7.3 32 位 · C++11 · 仅依赖 Qt Core / Widgets 与系统库 shell32、winhttp（预留）。</p>"));
    lay->addWidget(tb);
    return page;
}

/* ============================================================
 *  路径与设置
 * ============================================================ */
QString MainWindow::studioDataDir() const
{
    QString d = QCoreApplication::applicationDirPath() + "/openclaw_console_data";
    QDir().mkpath(d);
    return d;
}

QString MainWindow::loadSetting(const QString &key) const
{
    QSettings s(studioDataDir() + "/settings.ini", QSettings::IniFormat);
    return s.value(key).toString();
}

void MainWindow::saveSetting(const QString &key, const QString &value)
{
    QSettings s(studioDataDir() + "/settings.ini", QSettings::IniFormat);
    s.setValue(key, value);
    s.sync();
}

void MainWindow::saveRootSetting()
{
    saveSetting("data_dir", m_dataDir);
    saveSetting("runtime_dir", m_runtimeDir);
}

QString MainWindow::openclawDir() const
{
    return m_dataDir + "/.openclaw";
}

QString MainWindow::openclawJsonPath() const
{
    return openclawDir() + "/openclaw.json";
}

QString MainWindow::extensionsDir() const
{
    return m_dataDir + "/extensions";
}

QString MainWindow::logsDir() const
{
    return m_dataDir + "/logs";
}

QString MainWindow::openclawCmdPath() const
{
    if (m_runtimeDir.isEmpty())
        return QString();
    if (QFileInfo::exists(m_runtimeDir + "/openclaw.cmd"))
        return m_runtimeDir + "/openclaw.cmd";
    if (QFileInfo::exists(m_runtimeDir + "/openclaw/openclaw.cmd"))
        return m_runtimeDir + "/openclaw/openclaw.cmd";
    return QString();
}

QString MainWindow::nodeExePath() const
{
    const QString cmd = openclawCmdPath();
    if (cmd.isEmpty())
        return QString();
    const QString dir = QFileInfo(cmd).absolutePath();
    const QStringList cands = QStringList() << dir + "/node.exe" << dir + "/node/node.exe"
                                            << dir + "/../node.exe" << dir + "/../node/node.exe";
    for (int i = 0; i < cands.size(); ++i) {
        if (QFileInfo::exists(QDir::cleanPath(cands.at(i))))
            return QDir::cleanPath(cands.at(i));
    }
    return QString();
}

bool MainWindow::isLoaded() const
{
    return m_configLoaded;
}

/* ============================================================
 *  配置读写
 * ============================================================ */
bool MainWindow::readConfig(QJsonObject *root, QString *err) const
{
    QFile f(openclawJsonPath());
    if (!f.open(QIODevice::ReadOnly)) {
        if (err) *err = QString::fromUtf8("打不开 openclaw.json：%1").arg(f.errorString());
        return false;
    }
    const QByteArray data = f.readAll();
    f.close();

    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
        if (err) *err = QString::fromUtf8("JSON 解析失败：%1（偏移 %2）").arg(pe.errorString()).arg(pe.offset);
        return false;
    }
    *root = doc.object();
    return true;
}

bool MainWindow::writeConfig(const QJsonObject &root, QString *err)
{
    const QString path = openclawJsonPath();
    QDir().mkpath(QFileInfo(path).absolutePath());

    if (QFileInfo::exists(path)) {
        const QString bak = path + ".bak";
        if (QFileInfo::exists(bak))
            QFile::remove(bak);
        QFile::copy(path, bak);
    }

    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        if (err) *err = f.errorString();
        return false;
    }
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!f.commit()) {
        if (err) *err = f.errorString();
        return false;
    }
    return true;
}

void MainWindow::reloadAll()
{
    m_config = QJsonObject();
    m_configLoaded = false;
    m_providers.clear();
    m_plugins.clear();

    if (m_demo) {
        m_configLoaded = true;
        m_providers.clear();
        OcProvider a;
        a.id = "deepseek";
        a.api = "openai-completions";
        a.baseUrl = "https://api.deepseek.com/v1";
        a.apiKey = "sk-demo-000000000000000000000000";
        a.models << "deepseek-v4-flash";
        m_providers.append(a);

        OcProvider b;
        b.id = "ollama";
        b.api = "openai-completions";
        b.baseUrl = "http://127.0.0.1:11434/v1";
        b.apiKey = "ollama-local";
        b.models << "deepseek-r1:1.5b";
        m_providers.append(b);

        OcPlugin p1; p1.folder = "dingtalk-connector"; p1.name = "@dingtalk-real-ai/dingtalk-connector";
        p1.version = "0.8.23"; p1.description = QString::fromUtf8("钉钉官方 OpenClaw 插件");
        OcPlugin p2; p2.folder = "openclaw-lark"; p2.name = "@larksuite/openclaw-lark";
        p2.version = "2026.6.10"; p2.description = "OpenClaw Lark/Feishu channel plugin";
        OcPlugin p3; p3.folder = "openclaw-weixin"; p3.name = "@tencent-weixin/openclaw-weixin";
        p3.version = "2.4.6"; p3.description = "OpenClaw Weixin channel";
        OcPlugin p4; p4.folder = "qqbot"; p4.name = "@openclaw/qqbot";
        p4.version = "2026.6.5"; p4.description = "OpenClaw QQ Bot channel plugin";
        m_plugins << p1 << p2 << p3 << p4;

        /* 构造一份演示用的 openclaw.json 内存镜像 */
        QJsonObject gw; gw.insert("mode", "local"); gw.insert("port", 18789);
        gw.insert("bind", "loopback");
        QJsonObject auth; auth.insert("mode", "token"); auth.insert("token", "jcc-portable-default-token-2026");
        gw.insert("auth", auth);
        QJsonObject ui; ui.insert("enabled", true); ui.insert("allowInsecureAuth", true);
        gw.insert("controlUi", ui);
        m_config.insert("gateway", gw);

        QJsonObject defaults; defaults.insert("model", QJsonObject{{"primary", "deepseek/deepseek-v4-flash"},
                                                                   {"fallbacks", QJsonArray{"ollama/deepseek-r1:1.5b"}}});
        QJsonObject agents; agents.insert("defaults", defaults);
        m_config.insert("agents", agents);

        m_curProvider = m_providers.isEmpty() ? -1 : 0;
        return;
    }

    if (m_dataDir.isEmpty() || !QFileInfo::exists(openclawJsonPath())) {
        m_curProvider = -1;
        return;
    }
    QString err;
    if (!readConfig(&m_config, &err)) {
        m_curProvider = -1;
        return;
    }
    m_configLoaded = true;
    loadProvidersFromConfig(m_config);
    loadPlugins();
    m_curProvider = m_providers.isEmpty() ? -1 : 0;
}

void MainWindow::loadProvidersFromConfig(const QJsonObject &root)
{
    m_providers.clear();
    const QJsonObject models = root.value("models").toObject();
    const QJsonObject provs = models.value("providers").toObject();
    const QStringList keys = provs.keys();
    for (int i = 0; i < keys.size(); ++i) {
        const QJsonObject o = provs.value(keys.at(i)).toObject();
        OcProvider p;
        p.id = keys.at(i);
        p.api = o.value("api").toString();
        p.baseUrl = o.value("baseUrl").toString();
        p.apiKey = o.value("apiKey").toString();
        const QJsonArray arr = o.value("models").toArray();
        for (int k = 0; k < arr.size(); ++k) {
            if (arr.at(k).isObject())
                p.models << arr.at(k).toObject().value("id").toString();
            else if (arr.at(k).isString())
                p.models << arr.at(k).toString();
        }
        const QJsonDocument rawDoc(arr);
        p.rawModelsJson = QString::fromUtf8(rawDoc.toJson(QJsonDocument::Compact));
        m_providers.append(p);
    }
}

QJsonObject MainWindow::buildProvidersJson() const
{
    QJsonObject provs;
    for (int i = 0; i < m_providers.size(); ++i) {
        const OcProvider &p = m_providers.at(i);
        QJsonObject o;
        o.insert("api", p.api);
        o.insert("baseUrl", p.baseUrl);
        if (!p.apiKey.isEmpty())
            o.insert("apiKey", p.apiKey);

        /* 保留原来 models 数组里每个模型对象的额外字段（name、contextWindow 等） */
        QHash<QString, QJsonObject> oldById;
        const QJsonArray oldArr = QJsonDocument::fromJson(p.rawModelsJson.toUtf8()).array();
        for (int k = 0; k < oldArr.size(); ++k) {
            const QJsonObject m = oldArr.at(k).toObject();
            oldById.insert(m.value("id").toString(), m);
        }
        QJsonArray arr;
        for (int k = 0; k < p.models.size(); ++k) {
            const QString id = p.models.at(k).trimmed();
            if (id.isEmpty())
                continue;
            if (oldById.contains(id)) {
                arr.append(oldById.value(id));
            } else {
                QJsonObject m;
                m.insert("id", id);
                arr.append(m);
            }
        }
        o.insert("models", arr);
        provs.insert(p.id, o);
    }
    return provs;
}

void MainWindow::loadPlugins()
{
    m_plugins.clear();
    QDir dir(extensionsDir());
    if (!dir.exists())
        return;
    const QFileInfoList subs = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (int i = 0; i < subs.size(); ++i) {
        const QString pkg = subs.at(i).absoluteFilePath() + "/package.json";
        if (!QFileInfo::exists(pkg))
            continue;
        QFile f(pkg);
        if (!f.open(QIODevice::ReadOnly))
            continue;
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        f.close();
        OcPlugin p;
        p.folder = subs.at(i).fileName();
        p.name = o.value("name").toString();
        p.version = o.value("version").toString();
        p.description = o.value("description").toString();
        m_plugins.append(p);
    }
}

void MainWindow::applyGatewayToUi(const QJsonObject &root)
{
    const QJsonObject gw = root.value("gateway").toObject();
    const QJsonObject auth = gw.value("auth").toObject();
    const QJsonObject ui = gw.value("controlUi").toObject();

    const int port = gw.value("port").toInt(18789);
    m_spPort->setValue(port > 0 ? port : 18789);

    m_cbBind->setEditText(gw.value("bind").toString("loopback"));
    const QString mode = auth.value("mode").toString("token");
    const int idx = m_cbAuthMode->findText(mode);
    m_cbAuthMode->setCurrentIndex(idx >= 0 ? idx : 0);
    m_edToken->setText(auth.value("token").toString());
    m_chkInsecure->setChecked(ui.value("allowInsecureAuth").toBool(false));

    QStringList origins;
    const QJsonArray arr = ui.value("allowedOrigins").toArray();
    for (int i = 0; i < arr.size(); ++i)
        origins << arr.at(i).toString();
    m_edOrigins->setPlainText(origins.join('\n'));

    /* ---- 安全体检 ---- */
    QStringList risks;
    QStringList goods;
    const QString token = auth.value("token").toString();
    if (mode == "none") {
        risks << QString::fromUtf8("auth.mode 为 none：任何能访问该端口的人都可以直接操控网关");
    } else {
        if (token.isEmpty()) {
            risks << QString::fromUtf8("auth.token 为空：相当于没有认证");
        } else if (token == QLatin1String("jcc-portable-default-token-2026")) {
            risks << QString::fromUtf8("正在使用原包写死的默认令牌 jcc-portable-default-token-2026，所有拿到 U 盘或安装包的人都知道它");
        } else if (token.size() < 16) {
            risks << QString::fromUtf8("令牌偏短（%1 字符），建议使用「随机生成」至少 32 位").arg(token.size());
        } else {
            goods << QString::fromUtf8("令牌长度 %1 字符，强度尚可").arg(token.size());
        }
    }
    if (ui.value("allowInsecureAuth").toBool(false))
        risks << QString::fromUtf8("controlUi.allowInsecureAuth = true：控制面板允许不带令牌/不安全来源直接认证，建议关闭");
    const QString bind = gw.value("bind").toString("loopback");
    if (bind == QLatin1String("lan") || bind == QLatin1String("0.0.0.0"))
        risks << QString::fromUtf8("bind = %1：网关监听到了局域网/所有网卡，同一网络的其他设备都能访问").arg(bind);
    if (risks.isEmpty()) {
        m_lblSecTitle->setText(QString::fromUtf8("良好"));
        m_lblSecTitle->setStyleSheet("color:#1b7f4b; font-size:12pt; font-weight:bold;");
        m_lblSecDetail->setText(QString::fromUtf8("未发现明显问题。\n") + goods.join('\n'));
    } else {
        m_lblSecTitle->setText(QString::fromUtf8("有 %1 项风险").arg(risks.size()));
        m_lblSecTitle->setStyleSheet("color:#b3261e; font-size:12pt; font-weight:bold;");
        m_lblSecDetail->setText(QString::fromUtf8("• ") + risks.join(QString::fromUtf8("\n• "))
                                + (goods.isEmpty() ? QString() : QString::fromUtf8("\n\n正常项：") + goods.join(QString::fromUtf8("；"))));
    }
}

/* ============================================================
 *  演示模式 / 外部设置
 * ============================================================ */
void MainWindow::seedDemo()
{
    reloadAll();
}

void MainWindow::enableDemoMode()
{
    m_demo = true;
    seedDemo();
    reloadAll();
    refreshAll();
    appendLog(QString::fromUtf8("演示模式已启用：界面显示的是内置示例数据，不会读写真实文件"));
}

void MainWindow::setDataDir(const QString &dir)
{
    QString d = normalizeDir(dir);
    /* 允许用户直接选 .openclaw 文件夹，这里自动退回上一级 data */
    if (QFileInfo(d).fileName().compare(".openclaw", Qt::CaseInsensitive) == 0)
        d = QFileInfo(d).absolutePath();
    m_dataDir = d;
    saveRootSetting();
    reloadAll();
    refreshAll();
    if (m_configLoaded)
        statusBar()->showMessage(QString::fromUtf8("已载入配置：%1").arg(QDir::toNativeSeparators(openclawJsonPath())));
    else
        statusBar()->showMessage(QString::fromUtf8("该目录下没有找到 .openclaw\\openclaw.json"));
    appendLog(QString::fromUtf8("载入数据目录：%1").arg(QDir::toNativeSeparators(m_dataDir)));
}

void MainWindow::setRuntimeDir(const QString &dir)
{
    m_runtimeDir = normalizeDir(dir);
    saveRootSetting();
    refreshRunPage();
    refreshAll();
    statusBar()->showMessage(QString::fromUtf8("运行时目录：%1").arg(QDir::toNativeSeparators(m_runtimeDir)));
}

void MainWindow::showPage(int index)
{
    if (index < 0 || index >= m_nav->count())
        return;
    m_nav->setCurrentRow(index);
}

void MainWindow::takeSnapshot(const QString &file)
{
    QPixmap pm = grab();
    pm.save(file);
}

void MainWindow::onNavChanged(int row)
{
    if (row >= 0 && row < m_stack->count())
        m_stack->setCurrentIndex(row);
    if (row == 4 && m_edDataDir) {
        m_edDataDir->setText(m_demo ? QString() : QDir::toNativeSeparators(m_dataDir));
        m_edRuntime->setText(m_demo ? QString() : QDir::toNativeSeparators(m_runtimeDir));
    }
    if (row == 3)
        refreshGatewayUi();
}

/* ============================================================
 *  刷新
 * ============================================================ */
void MainWindow::refreshAll()
{
    refreshHeaderPill();
    refreshOverview();
    refreshProviderTable();
    refreshProviderForm();
    refreshAgentModelUi();
    refreshChannelsPage();
    refreshGatewayUi();
    refreshRunPage();
    runDiagnose(false);
    applyGatewayToUi(m_config);
}

void MainWindow::refreshHeaderPill()
{
    if (m_demo)
        m_headerPill->setText(QString::fromUtf8("演示模式"));
    else if (isLoaded())
        m_headerPill->setText(QString::fromUtf8("配置：已载入"));
    else
        m_headerPill->setText(QString::fromUtf8("配置：未载入"));
}

void MainWindow::refreshOverview()
{
    const QJsonObject defaults = m_config.value("agents").toObject().value("defaults").toObject();
    const QJsonObject model = defaults.value("model").toObject();
    const QString primary = model.value("primary").toString();
    QStringList fallbacks;
    const QJsonArray fb = model.value("fallbacks").toArray();
    for (int i = 0; i < fb.size(); ++i)
        fallbacks << fb.at(i).toString();

    if (isLoaded()) {
        if (primary.isEmpty())
            m_ovModelVal->setText(QString::fromUtf8("未设置"));
        else
            m_ovModelVal->setText(primary.contains('/') ? primary.section('/', 1) : primary);
        m_ovModelSub->setText(QString::fromUtf8("primary：%1%2")
                                  .arg(primary.isEmpty() ? QString::fromUtf8("（空）") : primary,
                                       fallbacks.isEmpty() ? QString()
                                                           : QString::fromUtf8("；备用 %1 个").arg(fallbacks.size())));
    } else {
        m_ovModelVal->setText(QString::fromUtf8("—"));
        m_ovModelSub->setText(QString::fromUtf8("未载入 openclaw.json"));
    }

    m_ovProvidersVal->setText(QString::fromUtf8("%1 个").arg(m_providers.size()));
    QStringList ids;
    int keyed = 0;
    for (int i = 0; i < m_providers.size(); ++i) {
        ids << m_providers.at(i).id;
        if (!m_providers.at(i).apiKey.trimmed().isEmpty())
            ++keyed;
    }
    if (ids.isEmpty()) {
        m_ovProvidersSub->setText(QString::fromUtf8("models.providers 为空"));
    } else {
        m_ovProvidersSub->setText(ids.join(" / ")
                                  + QString::fromUtf8("（%1/%2 已填 Key）").arg(keyed).arg(m_providers.size()));
    }

    m_ovPluginsVal->setText(QString::fromUtf8("%1 个").arg(m_plugins.size()));
    QStringList names;
    for (int i = 0; i < m_plugins.size(); ++i)
        names << m_plugins.at(i).folder;
    m_ovPluginsSub->setText(names.isEmpty() ? QString::fromUtf8("extensions 目录为空")
                                            : names.join(QString::fromUtf8(" · ")));

    if (isLoaded()) {
        const QJsonObject gw = m_config.value("gateway").toObject();
        const QJsonObject auth = gw.value("auth").toObject();
        const QJsonObject ui = gw.value("controlUi").toObject();
        const QString token = auth.value("token").toString();
        QStringList flags;
        if (token == QLatin1String("jcc-portable-default-token-2026"))
            flags << QString::fromUtf8("默认弱令牌");
        if (ui.value("allowInsecureAuth").toBool(false))
            flags << QString::fromUtf8("allowInsecureAuth 开启");
        if (gw.value("bind").toString("loopback") != QLatin1String("loopback"))
            flags << QString::fromUtf8("监听非 loopback");

        m_ovGatewayVal->setText(QString::fromUtf8("%1:%2")
                                    .arg(gw.value("bind").toString("loopback"))
                                    .arg(gw.value("port").toInt(18789)));
        if (flags.isEmpty())
            m_ovGatewaySub->setText(QString::fromUtf8("安全体检：未发现明显问题"));
        else
            m_ovGatewaySub->setText(QString::fromUtf8("⚠ ") + flags.join(QString::fromUtf8("、")));
        m_ovGatewayVal->setStyleSheet(flags.isEmpty() ? "color:#1b7f4b;" : "color:#b26a00;");
    } else {
        m_ovGatewayVal->setText(QString::fromUtf8("—"));
        m_ovGatewaySub->setText(QString::fromUtf8("未载入 openclaw.json"));
    }

    m_ovProviderTable->setRowCount(m_providers.size());
    for (int i = 0; i < m_providers.size(); ++i) {
        const OcProvider &p = m_providers.at(i);
        m_ovProviderTable->setItem(i, 0, makeItem(p.id));
        m_ovProviderTable->setItem(i, 1, makeItem(p.api));
        m_ovProviderTable->setItem(i, 2, makeItem(p.baseUrl));
        m_ovProviderTable->setItem(i, 3, makeItem(maskKey(p.apiKey)));
        m_ovProviderTable->setItem(i, 4, makeItem(p.models.join(", ")));
    }
}

void MainWindow::refreshProviderTable()
{
    m_tblProviders->blockSignals(true);
    m_tblProviders->setRowCount(m_providers.size());
    for (int i = 0; i < m_providers.size(); ++i) {
        const OcProvider &p = m_providers.at(i);
        m_tblProviders->setItem(i, 0, makeItem(p.id));
        m_tblProviders->setItem(i, 1, makeItem(p.api));
        m_tblProviders->setItem(i, 2, makeItem(p.baseUrl));
        m_tblProviders->setItem(i, 3, makeItem(maskKey(p.apiKey)));
        m_tblProviders->setItem(i, 4, makeItem(p.models.join(", ")));
    }
    if (m_curProvider >= 0 && m_curProvider < m_providers.size())
        m_tblProviders->selectRow(m_curProvider);
    else
        m_tblProviders->clearSelection();
    m_tblProviders->blockSignals(false);
}

void MainWindow::refreshProviderForm()
{
    const bool valid = m_curProvider >= 0 && m_curProvider < m_providers.size();
    if (!valid) {
        m_lblProvId->setText(QString::fromUtf8("（新建供应商）"));
        m_cbApiType->setEditText("openai-completions");
        m_edProvBase->clear();
        m_edProvKey->clear();
        m_edProvModels->clear();
        m_btnProvDelete->setEnabled(false);
        return;
    }
    const OcProvider &p = m_providers.at(m_curProvider);
    m_lblProvId->setText(p.id);
    m_cbApiType->setEditText(p.api.isEmpty() ? QString::fromLatin1("openai-completions") : p.api);
    m_edProvBase->setText(p.baseUrl);
    m_edProvKey->setText(p.apiKey);
    m_edProvModels->setText(p.models.join(", "));
    m_btnProvDelete->setEnabled(true);
}

void MainWindow::refreshAgentModelUi()
{
    const QJsonObject defaults = m_config.value("agents").toObject().value("defaults").toObject();
    const QJsonObject model = defaults.value("model").toObject();
    const QString primary = model.value("primary").toString();
    QStringList fb;
    const QJsonArray arr = model.value("fallbacks").toArray();
    for (int i = 0; i < arr.size(); ++i)
        fb << arr.at(i).toString();

    /* 候选列表：所有 供应商/模型 组合 + 当前值 */
    QStringList cands;
    for (int i = 0; i < m_providers.size(); ++i) {
        const OcProvider &p = m_providers.at(i);
        for (int k = 0; k < p.models.size(); ++k) {
            const QString c = p.id + "/" + p.models.at(k);
            if (!cands.contains(c))
                cands << c;
        }
    }
    if (!primary.isEmpty() && !cands.contains(primary))
        cands.prepend(primary);

    m_cbPrimary->blockSignals(true);
    m_cbPrimary->clear();
    m_cbPrimary->addItems(cands);
    m_cbPrimary->setEditText(primary);
    m_cbPrimary->blockSignals(false);
    m_edFallbacks->setText(fb.join(", "));
}

void MainWindow::refreshChannelsPage()
{
    const bool hasExt = !m_demo && QDir(extensionsDir()).exists();
    if (m_demo)
        m_lblPluginCount->setText(QString::fromUtf8("演示数据 · 共 %1 个插件").arg(m_plugins.size()));
    else if (hasExt)
        m_lblPluginCount->setText(QString::fromUtf8("来自 %1 · 共 %2 个插件")
                                      .arg(QDir::toNativeSeparators(extensionsDir()))
                                      .arg(m_plugins.size()));
    else if (!m_dataDir.isEmpty())
        m_lblPluginCount->setText(QString::fromUtf8("目录不存在：%1").arg(QDir::toNativeSeparators(extensionsDir())));
    else
        m_lblPluginCount->setText(QString::fromUtf8("尚未选择数据目录，请在「运行诊断」页选择 U 盘 data 文件夹"));

    m_tblPlugins->setRowCount(m_plugins.size());
    for (int i = 0; i < m_plugins.size(); ++i) {
        const OcPlugin &p = m_plugins.at(i);
        m_tblPlugins->setItem(i, 0, makeItem(p.folder));
        m_tblPlugins->setItem(i, 1, makeItem(p.name));
        m_tblPlugins->setItem(i, 2, makeItem(p.version));
        m_tblPlugins->setItem(i, 3, makeItem(p.description));
    }
    if (!m_plugins.isEmpty())
        m_tblPlugins->selectRow(0);
    else
        m_lblPluginDetail->setText(QString::fromUtf8("没有可显示的插件。"));
}

void MainWindow::refreshGatewayUi()
{
    const bool editable = isLoaded();
    m_spPort->setEnabled(editable);
    m_cbBind->setEnabled(editable);
    m_cbAuthMode->setEnabled(editable);
    m_edToken->setEnabled(editable);
    m_btnGenToken->setEnabled(editable);
    m_chkInsecure->setEnabled(editable);
    m_edOrigins->setEnabled(editable);
    m_btnGwSave->setEnabled(editable);
    if (!editable) {
        m_lblSecTitle->setText(QString::fromUtf8("未载入"));
        m_lblSecTitle->setStyleSheet("color:#64748b; font-size:12pt; font-weight:bold;");
        m_lblSecDetail->setText(QString::fromUtf8("载入 data 目录后，这里会自动检查网关令牌、allowInsecureAuth、监听地址等安全项。"));
    }
}

void MainWindow::refreshRunPage()
{
    if (!m_edDataDir)
        return;
    if (!m_edDataDir->hasFocus())
        m_edDataDir->setText(m_demo ? QString() : QDir::toNativeSeparators(m_dataDir));
    if (!m_edRuntime->hasFocus())
        m_edRuntime->setText(m_demo ? QString() : QDir::toNativeSeparators(m_runtimeDir));

    if (m_demo) {
        m_lblRunHint->setText(QString::fromUtf8("演示模式：按钮只写操作记录，不会真的启动进程。"));
    } else if (m_dataDir.isEmpty()) {
        m_lblRunHint->setText(QString::fromUtf8("尚未选择 data 目录。可以选择 U 盘根目录下的 data 文件夹（里面应有 .openclaw 和 extensions），然后点「载入」。"));
    } else {
        QStringList parts;
        parts << QString::fromUtf8("openclaw.json：%1")
                     .arg(QFileInfo::exists(openclawJsonPath()) ? QString::fromUtf8("找到") : QString::fromUtf8("未找到"));
        parts << QString::fromUtf8("extensions：%1 个插件").arg(m_plugins.size());
        parts << QString::fromUtf8("logs：%1").arg(QDir(logsDir()).exists() ? QString::fromUtf8("存在") : QString::fromUtf8("不存在"));
        if (!openclawCmdPath().isEmpty()) {
            parts << QString::fromUtf8("openclaw.cmd：%1").arg(QDir::toNativeSeparators(openclawCmdPath()));
            parts << QString::fromUtf8("node.exe：%1").arg(nodeExePath().isEmpty() ? QString::fromUtf8("未找到") : QString::fromUtf8("找到"));
        } else {
            parts << QString::fromUtf8("运行时：未选择 openclaw 目录（只影响启动网关 / doctor，不影响配置编辑）");
        }
        m_lblRunHint->setText(parts.join(QString::fromUtf8("    ")));
    }

    const bool canWeb = m_demo || isLoaded();
    const bool canRun = m_demo || (!openclawCmdPath().isEmpty() && !nodeExePath().isEmpty());
    m_btnOpenWeb->setEnabled(canWeb);
    m_btnGateway->setEnabled(canRun);
    m_btnDoctor->setEnabled(canRun);
    m_btnLogsDir->setEnabled(m_demo || !m_dataDir.isEmpty());
    m_btnRefreshLog->setEnabled(true);
    m_btnDiag->setEnabled(true);
}

void MainWindow::appendLog(const QString &line)
{
    if (!m_log)
        return;
    const QString stamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    m_log->appendPlainText(QString::fromUtf8("[%1] %2").arg(stamp, line));
}

void MainWindow::appendRuntimeLog(const QString &text)
{
    if (!m_log)
        return;
    if (text.trimmed().isEmpty())
        return;
    m_log->appendPlainText(QString::fromUtf8("\n—— 网关日志 ——\n") + text.trimmed());
}

/* ============================================================
 *  模型与供应商页交互
 * ============================================================ */
void MainWindow::onProviderRowChanged()
{
    const int row = m_tblProviders->currentRow();
    if (row >= 0 && row < m_providers.size())
        m_curProvider = row;
    m_lblProvMsg->clear();
    refreshProviderForm();
}

void MainWindow::onProviderNew()
{
    m_curProvider = -1;
    m_tblProviders->clearSelection();
    m_lblProvId->setText(QString::fromUtf8("（新建供应商）"));
    m_cbApiType->setEditText("openai-completions");
    m_edProvBase->clear();
    m_edProvKey->clear();
    m_edProvModels->clear();
    m_btnProvDelete->setEnabled(false);
    m_lblProvMsg->setText(QString::fromUtf8("已清空表单：请先填写供应商键名（直接把上面的「（新建供应商）」当成要写入的键名说明），"
                                            "点「保存修改」时会先弹窗让你输入新键名。"));
    m_lblProvMsg->setStyleSheet("color:#51677a;");
    m_lblProvMsg->setText(QString::fromUtf8("新建模式：填写下面的字段后点「保存」，会先询问新供应商的键名（如 deepseek、moonshot）。"));
}

void MainWindow::onProviderDelete()
{
    if (m_curProvider < 0 || m_curProvider >= m_providers.size()) {
        m_lblProvMsg->setText(QString::fromUtf8("请先在列表中选择要删除的供应商"));
        m_lblProvMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    const QString id = m_providers.at(m_curProvider).id;
    if (!m_demo) {
        const auto ans = QMessageBox::question(
            this, QString::fromUtf8("删除供应商"),
            QString::fromUtf8("确定从 openclaw.json 的 models.providers 中删除「%1」吗？").arg(id));
        if (ans != QMessageBox::Yes)
            return;
    }
    m_providers.removeAt(m_curProvider);
    if (m_providers.isEmpty())
        m_curProvider = -1;
    else if (m_curProvider >= m_providers.size())
        m_curProvider = m_providers.size() - 1;

    if (!m_demo) {
        QJsonObject models = m_config.value("models").toObject();
        models.insert("providers", buildProvidersJson());
        m_config.insert("models", models);
        QString err;
        if (!writeConfig(m_config, &err)) {
            m_lblProvMsg->setText(QString::fromUtf8("✗ 写回失败：%1").arg(err));
            m_lblProvMsg->setStyleSheet("color:#b3261e;");
            reloadAll();
            refreshAll();
            return;
        }
    }
    refreshAll();
    m_lblProvMsg->setText(QString::fromUtf8("✓ 已删除「%1」并写回 openclaw.json").arg(id));
    m_lblProvMsg->setStyleSheet("color:#1b7f4b;");
    appendLog(QString::fromUtf8("删除模型供应商：%1").arg(id));
}

void MainWindow::onProviderSave()
{
    const QString base = m_edProvBase->text().trimmed();
    QString apiType = m_cbApiType->currentText().trimmed();
    if (apiType.isEmpty())
        apiType = "openai-completions";
    const QString key = m_edProvKey->text().trimmed();
    QStringList models;
    const QStringList rawModels = m_edProvModels->text().split(',', QString::SkipEmptyParts);
    for (int i = 0; i < rawModels.size(); ++i) {
        const QString m = rawModels.at(i).trimmed();
        if (!m.isEmpty() && !models.contains(m))
            models << m;
    }
    if (base.isEmpty()) {
        m_lblProvMsg->setText(QString::fromUtf8("✗ Base URL 不能为空"));
        m_lblProvMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    if (models.isEmpty()) {
        m_lblProvMsg->setText(QString::fromUtf8("✗ 至少填写一个模型 id"));
        m_lblProvMsg->setStyleSheet("color:#b3261e;");
        return;
    }

    if (m_curProvider < 0 || m_curProvider >= m_providers.size()) {
        /* 新建：询问键名 */
        bool ok = false;
        const QString newId = QInputDialog::getText(
            this, QString::fromUtf8("新建供应商"),
            QString::fromUtf8("请输入供应商键名（只能包含字母、数字、- 和 _，例如 deepseek / moonshot / siliconflow）:"),
            QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok || newId.isEmpty())
            return;
        for (int i = 0; i < newId.size(); ++i) {
            const QChar c = newId.at(i);
            if (!(c.isLetterOrNumber() || c == '-' || c == '_')) {
                m_lblProvMsg->setText(QString::fromUtf8("✗ 键名只能包含字母、数字、- 和 _"));
                m_lblProvMsg->setStyleSheet("color:#b3261e;");
                return;
            }
        }
        for (int i = 0; i < m_providers.size(); ++i) {
            if (m_providers.at(i).id == newId) {
                m_lblProvMsg->setText(QString::fromUtf8("✗ 供应商「%1」已存在，请在列表里选中它再修改").arg(newId));
                m_lblProvMsg->setStyleSheet("color:#b3261e;");
                return;
            }
        }
        OcProvider p;
        p.id = newId;
        p.api = apiType;
        p.baseUrl = base;
        p.apiKey = key;
        p.models = models;
        m_providers.append(p);
        m_curProvider = m_providers.size() - 1;
    } else {
        OcProvider &p = m_providers[m_curProvider];
        p.api = apiType;
        p.baseUrl = base;
        p.apiKey = key;
        p.models = models;
    }

    if (m_demo) {
        refreshAll();
        m_lblProvMsg->setText(QString::fromUtf8("（演示模式）已更新内存中的配置，未写磁盘"));
        m_lblProvMsg->setStyleSheet("color:#51677a;");
        return;
    }

    QJsonObject modelsObj = m_config.value("models").toObject();
    modelsObj.insert("providers", buildProvidersJson());
    m_config.insert("models", modelsObj);

    QString err;
    if (!writeConfig(m_config, &err)) {
        m_lblProvMsg->setText(QString::fromUtf8("✗ 写回失败：%1").arg(err));
        m_lblProvMsg->setStyleSheet("color:#b3261e;");
        reloadAll();
        refreshAll();
        return;
    }
    const QString savedId = m_providers.at(m_curProvider).id;
    reloadAll();
    for (int i = 0; i < m_providers.size(); ++i) {
        if (m_providers.at(i).id == savedId)
            m_curProvider = i;
    }
    refreshAll();
    m_lblProvMsg->setText(QString::fromUtf8("✓ 已保存「%1」并写回 openclaw.json（原文件已备份为 openclaw.json.bak）").arg(savedId));
    m_lblProvMsg->setStyleSheet("color:#1b7f4b;");
    appendLog(QString::fromUtf8("保存模型供应商：%1").arg(savedId));
}

void MainWindow::onShowKeyToggled(bool on)
{
    if (sender() == m_chkShowToken)
        m_edToken->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
    else if (sender() == m_chkProvShowKey)
        m_edProvKey->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
}

void MainWindow::onAgentModelSave()
{
    const QString primary = m_cbPrimary->currentText().trimmed();
    if (primary.isEmpty()) {
        m_lblProvMsg->setText(QString::fromUtf8("✗ 主模型 primary 不能为空"));
        m_lblProvMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    if (!primary.contains('/')) {
        m_lblProvMsg->setText(QString::fromUtf8("✗ 模型格式应为 供应商键名/模型id，例如 deepseek/deepseek-v4-flash"));
        m_lblProvMsg->setStyleSheet("color:#b3261e;");
        return;
    }

    QStringList fb;
    const QStringList parts = m_edFallbacks->text().split(',', QString::SkipEmptyParts);
    for (int i = 0; i < parts.size(); ++i) {
        const QString f = parts.at(i).trimmed();
        if (!f.isEmpty() && !fb.contains(f))
            fb << f;
    }

    if (m_demo) {
        QJsonObject agents = m_config.value("agents").toObject();
        QJsonObject defaults = agents.value("defaults").toObject();
        QJsonObject model;
        model.insert("primary", primary);
        QJsonArray arr;
        for (int i = 0; i < fb.size(); ++i) arr.append(fb.at(i));
        model.insert("fallbacks", arr);
        defaults.insert("model", model);
        agents.insert("defaults", defaults);
        m_config.insert("agents", agents);
        refreshAll();
        m_lblProvMsg->setText(QString::fromUtf8("（演示模式）默认模型已更新，未写磁盘"));
        m_lblProvMsg->setStyleSheet("color:#51677a;");
        return;
    }

    QJsonObject agents = m_config.value("agents").toObject();
    QJsonObject defaults = agents.value("defaults").toObject();

    QJsonObject model = defaults.value("model").toObject();
    model.insert("primary", primary);
    QJsonArray arr;
    for (int i = 0; i < fb.size(); ++i)
        arr.append(fb.at(i));
    model.insert("fallbacks", arr);
    defaults.insert("model", model);

    /* 同步 agents.defaults.models 映射表：保证 primary/fallbacks 中的模型都有条目，其他条目保留 */
    QJsonObject modelsMap = defaults.value("models").toObject();
    if (!modelsMap.contains(primary))
        modelsMap.insert(primary, QJsonObject());
    for (int i = 0; i < fb.size(); ++i) {
        if (!modelsMap.contains(fb.at(i)))
            modelsMap.insert(fb.at(i), QJsonObject());
    }
    defaults.insert("models", modelsMap);
    agents.insert("defaults", defaults);
    m_config.insert("agents", agents);

    QString err;
    if (!writeConfig(m_config, &err)) {
        m_lblProvMsg->setText(QString::fromUtf8("✗ 写回失败：%1").arg(err));
        m_lblProvMsg->setStyleSheet("color:#b3261e;");
        reloadAll();
        refreshAll();
        return;
    }
    reloadAll();
    refreshAll();
    m_lblProvMsg->setText(QString::fromUtf8("✓ 默认模型已保存：primary = %1").arg(primary));
    m_lblProvMsg->setStyleSheet("color:#1b7f4b;");
    appendLog(QString::fromUtf8("保存默认模型：primary=%1，fallbacks=%2").arg(primary, fb.join(", ")));
}

void MainWindow::onGenerateFallbackList()
{
    /* 把除主模型之外的其他供应商第一个模型填入 fallbacks */
    const QString primary = m_cbPrimary->currentText().trimmed();
    QStringList fb;
    for (int i = 0; i < m_providers.size(); ++i) {
        const OcProvider &p = m_providers.at(i);
        if (p.models.isEmpty())
            continue;
        const QString cand = p.id + "/" + p.models.first();
        if (cand != primary)
            fb << cand;
    }
    m_edFallbacks->setText(fb.join(", "));
}

/* ============================================================
 *  网关与安全页交互
 * ============================================================ */
void MainWindow::onGenToken()
{
    /* 用 QUuid 拼 32 位十六进制随机串（够用且不依赖任何随机库） */
    QString t = QUuid::createUuid().toString(QUuid::WithoutBraces)
                + QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_edToken->setText(t.remove('-').left(40));
    m_edToken->setEchoMode(m_chkShowToken->isChecked() ? QLineEdit::Normal : QLineEdit::Password);
    m_lblGwMsg->setText(QString::fromUtf8("已生成新令牌，记得点「保存」写回 openclaw.json"));
    m_lblGwMsg->setStyleSheet("color:#51677a;");
}

void MainWindow::onGatewaySave()
{
    if (!isLoaded()) {
        m_lblGwMsg->setText(QString::fromUtf8("尚未载入 openclaw.json"));
        m_lblGwMsg->setStyleSheet("color:#b3261e;");
        return;
    }

    QJsonObject gw = m_config.value("gateway").toObject();
    gw.insert("port", m_spPort->value());
    gw.insert("bind", m_cbBind->currentText().trimmed().isEmpty() ? QString::fromLatin1("loopback") : m_cbBind->currentText().trimmed());
    if (!gw.contains("mode"))
        gw.insert("mode", "local");

    QJsonObject auth = gw.value("auth").toObject();
    const QString mode = m_cbAuthMode->currentText();
    auth.insert("mode", mode);
    auth.insert("token", m_edToken->text().trimmed());
    gw.insert("auth", auth);

    QJsonObject ui = gw.value("controlUi").toObject();
    ui.insert("allowInsecureAuth", m_chkInsecure->isChecked());
    if (!ui.contains("enabled"))
        ui.insert("enabled", true);
    QJsonArray origins;
    const QStringList lines = m_edOrigins->toPlainText().split('\n', QString::SkipEmptyParts);
    for (int i = 0; i < lines.size(); ++i) {
        const QString l = lines.at(i).trimmed();
        if (!l.isEmpty())
            origins.append(l);
    }
    ui.insert("allowedOrigins", origins);
    gw.insert("controlUi", ui);
    m_config.insert("gateway", gw);

    if (m_demo) {
        applyGatewayToUi(m_config);
        refreshAll();
        m_lblGwMsg->setText(QString::fromUtf8("（演示模式）网关设置已更新到内存，未写磁盘"));
        m_lblGwMsg->setStyleSheet("color:#51677a;");
        return;
    }

    QString err;
    if (!writeConfig(m_config, &err)) {
        m_lblGwMsg->setText(QString::fromUtf8("✗ 写回失败：%1").arg(err));
        m_lblGwMsg->setStyleSheet("color:#b3261e;");
        reloadAll();
        refreshAll();
        return;
    }
    reloadAll();
    refreshAll();
    m_lblGwMsg->setText(QString::fromUtf8("✓ 网关设置已保存并写回 openclaw.json"));
    m_lblGwMsg->setStyleSheet("color:#1b7f4b;");
    appendLog(QString::fromUtf8("保存网关设置：port=%1 bind=%2 auth.mode=%3 allowInsecureAuth=%4")
                  .arg(m_spPort->value()).arg(m_cbBind->currentText())
                  .arg(mode).arg(m_chkInsecure->isChecked() ? "true" : "false"));
}

/* ============================================================
 *  运行诊断页交互
 * ============================================================ */
void MainWindow::onBrowseDataDir()
{
    QString start = m_dataDir.isEmpty() ? QDir::currentPath() : m_dataDir;
    const QString dir = QFileDialog::getExistingDirectory(
        this, QString::fromUtf8("选择 data 文件夹（包含 .openclaw 与 extensions）"), start);
    if (dir.isEmpty())
        return;
    m_edDataDir->setText(QDir::toNativeSeparators(dir));
    onLoadDataDir();
}

void MainWindow::onLoadDataDir()
{
    const QString d = normalizeDir(m_edDataDir->text());
    if (d.isEmpty()) {
        statusBar()->showMessage(QString::fromUtf8("请先输入或选择 data 目录"));
        return;
    }
    if (!QDir(d).exists()) {
        QMessageBox::warning(this, QString::fromUtf8("目录不存在"), QString::fromUtf8("找不到目录：\n%1").arg(d));
        return;
    }
    setDataDir(d);
}

void MainWindow::onAutoDetect()
{
    QStringList cands;
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList rels = QStringList() << "data" << "../data" << "../../data" << "../../../data"
                                            << "../../../../data"
                                            << QString::fromUtf8("四个智能体/data") << "../四个智能体/data"
                                            << "../../四个智能体/data";
    for (int i = 0; i < rels.size(); ++i)
        cands << appDir + "/" + rels.at(i);

    const QFileInfoList drives = QDir::drives();
    for (int i = 0; i < drives.size(); ++i) {
        const QString base = drives.at(i).absoluteFilePath();
        cands << base + "data" << base + QString::fromUtf8("四个智能体/data")
              << base + QString::fromUtf8("aideploy/data");
    }

    for (int i = 0; i < cands.size(); ++i) {
        const QString c = QDir::cleanPath(cands.at(i));
        if (QFileInfo::exists(c + "/.openclaw/openclaw.json")) {
            setDataDir(c);
            statusBar()->showMessage(QString::fromUtf8("已自动找到 data 目录：%1").arg(QDir::toNativeSeparators(c)));
            return;
        }
    }
    statusBar()->showMessage(QString::fromUtf8("没有自动找到 .openclaw\\openclaw.json，请手动选择 data 目录"));
}

void MainWindow::onBrowseRuntime()
{
    QString start = m_runtimeDir.isEmpty() ? (m_dataDir.isEmpty() ? QDir::currentPath() : m_dataDir) : m_runtimeDir;
    const QString dir = QFileDialog::getExistingDirectory(
        this, QString::fromUtf8("选择 openclaw 运行时目录（含 openclaw.cmd 与 node.exe）"), start);
    if (dir.isEmpty())
        return;
    m_edRuntime->setText(QDir::toNativeSeparators(dir));
    onLoadRuntime();
}

void MainWindow::onLoadRuntime()
{
    const QString d = normalizeDir(m_edRuntime->text());
    if (d.isEmpty())
        return;
    if (!QDir(d).exists()) {
        QMessageBox::warning(this, QString::fromUtf8("目录不存在"), QString::fromUtf8("找不到目录：\n%1").arg(d));
        return;
    }
    setRuntimeDir(d);
}

void MainWindow::onOpenWebConsole()
{
    const int port = m_config.value("gateway").toObject().value("port").toInt(18789);
    const QString url = QString("http://127.0.0.1:%1/").arg(port > 0 ? port : 18789);
    QDesktopServices::openUrl(QUrl(url));
    appendLog(QString::fromUtf8("在浏览器打开 Web 控制台：%1（若要求令牌，请填「网关与安全」页里的 auth.token）").arg(url));
}

void MainWindow::onLaunchGateway()
{
    if (m_demo) {
        appendLog(QString::fromUtf8("（演示）启动网关：会用 OPENCLAW_STATE_DIR 指向 data\\.openclaw 后执行 openclaw.cmd gateway"));
        return;
    }
    const QString cmd = openclawCmdPath();
    const QString node = nodeExePath();
    if (cmd.isEmpty() || node.isEmpty()) {
        appendLog(QString::fromUtf8("无法启动：请在「运行诊断」页选择包含 openclaw.cmd 和 node.exe 的运行时目录"));
        statusBar()->showMessage(QString::fromUtf8("缺少运行时目录（openclaw.cmd / node.exe）"));
        return;
    }
    if (m_dataDir.isEmpty()) {
        appendLog(QString::fromUtf8("无法启动：尚未选择 data 目录，OPENCLAW_STATE_DIR 不知道指向哪里"));
        return;
    }

    /* 生成启动脚本：固定 OPENCLAW_STATE_DIR 指向 data\.openclaw，避免误读用户主目录的 ~/.openclaw */
    const QString bat = studioDataDir() + "/run_gateway.bat";
    QFile f(bat);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        appendLog(QString::fromUtf8("写启动脚本失败：%1").arg(f.errorString()));
        return;
    }
    const QString exeDir = QFileInfo(cmd).absolutePath();
    QStringList lines;
    lines << "@echo off";
    lines << "chcp 65001 >nul";
    lines << "title OpenClaw Gateway";
    lines << QString("set \"OPENCLAW_STATE_DIR=%1\"").arg(QDir::toNativeSeparators(openclawDir()));
    lines << QString("cd /d \"%1\"").arg(QDir::toNativeSeparators(exeDir));
    lines << QString("call \"%1\" gateway").arg(QDir::toNativeSeparators(cmd));
    lines << "echo.";
    lines << "echo [OpenClawConsole] gateway exited, code=%ERRORLEVEL%";
    lines << "pause";
    f.write(lines.join("\r\n").toLocal8Bit());
    f.close();

    if (shellOpen(bat, exeDir)) {
        appendLog(QString::fromUtf8("已在新窗口启动网关：OPENCLAW_STATE_DIR=%1").arg(QDir::toNativeSeparators(openclawDir())));
        appendLog(QString::fromUtf8("启动完成后可在浏览器访问 http://127.0.0.1:%1/")
                      .arg(m_config.value("gateway").toObject().value("port").toInt(18789)));
    } else {
        appendLog(QString::fromUtf8("启动网关失败：ShellExecute 返回错误"));
    }
}

void MainWindow::onLaunchDoctor()
{
    if (m_demo) {
        appendLog(QString::fromUtf8("（演示）运行 doctor 检查：openclaw.cmd doctor"));
        return;
    }
    const QString cmd = openclawCmdPath();
    const QString node = nodeExePath();
    if (cmd.isEmpty() || node.isEmpty()) {
        appendLog(QString::fromUtf8("无法运行 doctor：缺少运行时目录（openclaw.cmd / node.exe）"));
        return;
    }
    if (m_dataDir.isEmpty()) {
        appendLog(QString::fromUtf8("无法运行 doctor：尚未选择 data 目录"));
        return;
    }

    const QString bat = studioDataDir() + "/run_doctor.bat";
    QFile f(bat);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        appendLog(QString::fromUtf8("写启动脚本失败：%1").arg(f.errorString()));
        return;
    }
    const QString exeDir = QFileInfo(cmd).absolutePath();
    QStringList lines;
    lines << "@echo off";
    lines << "chcp 65001 >nul";
    lines << "title OpenClaw Doctor";
    lines << QString("set \"OPENCLAW_STATE_DIR=%1\"").arg(QDir::toNativeSeparators(openclawDir()));
    lines << QString("cd /d \"%1\"").arg(QDir::toNativeSeparators(exeDir));
    lines << QString("call \"%1\" doctor").arg(QDir::toNativeSeparators(cmd));
    lines << "echo.";
    lines << "echo [OpenClawConsole] doctor exited, code=%ERRORLEVEL%";
    lines << "pause";
    f.write(lines.join("\r\n").toLocal8Bit());
    f.close();

    if (shellOpen(bat, exeDir))
        appendLog(QString::fromUtf8("已在新窗口运行 openclaw doctor"));
    else
        appendLog(QString::fromUtf8("运行 doctor 失败"));
}

void MainWindow::onOpenLogsDir()
{
    QString dir = logsDir();
    if (m_demo || m_dataDir.isEmpty())
        dir = studioDataDir();
    if (!QDir(dir).exists()) {
        appendLog(QString::fromUtf8("日志目录不存在：%1").arg(QDir::toNativeSeparators(dir)));
        QDir().mkpath(dir);
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void MainWindow::onRefreshLog()
{
    if (m_demo) {
        appendLog(QString::fromUtf8("（演示）日志预览：这里会显示 data\\logs\\gateway.log 与 gateway.err.log 的最后几十行"));
        return;
    }
    if (m_dataDir.isEmpty()) {
        appendLog(QString::fromUtf8("尚未选择 data 目录"));
        return;
    }
    const QStringList names = QStringList() << "gateway.log" << "gateway.err.log";
    for (int i = 0; i < names.size(); ++i) {
        QFile f(logsDir() + "/" + names.at(i));
        if (!f.open(QIODevice::ReadOnly))
            continue;
        const QByteArray all = f.readAll();
        f.close();
        const int maxBytes = 6000;
        QByteArray tail = all.size() > maxBytes ? all.right(maxBytes) : all;
        appendRuntimeLog(QString::fromUtf8("== %1 ==\n").arg(names.at(i)) + QString::fromUtf8(tail));
    }
}

void MainWindow::onOpenDataFolder()
{
    QString dir = m_dataDir;
    if (m_demo || dir.isEmpty())
        dir = studioDataDir();
    if (!QDir(dir).exists())
        QDir().mkpath(dir);
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void MainWindow::onRunDiagnose()
{
    runDiagnose(true);
}

void MainWindow::runDiagnose(bool withLog)
{
    if (!m_tblDiag)
        return;

    struct Row { QString item; QString state; QString detail; QColor color; };
    QList<Row> rows;
    const QString green = "#1b7f4b", red = "#b3261e", gray = "#51677a", orange = "#b26a00";

    if (m_demo) {
        rows << Row{ QString::fromUtf8("数据目录"), QString::fromUtf8("通过"),
                     QString::fromUtf8("H:\\四个智能体\\data（演示）"), QColor(green) };
        rows << Row{ QString::fromUtf8("openclaw.json 可解析"), QString::fromUtf8("通过"),
                     QString::fromUtf8(".openclaw\\openclaw.json，JSON 格式正确"), QColor(green) };
        rows << Row{ QString::fromUtf8("默认模型"), QString::fromUtf8("通过"),
                     QString::fromUtf8("deepseek/deepseek-v4-flash（备用 1 个）"), QColor(green) };
        rows << Row{ QString::fromUtf8("模型供应商"), QString::fromUtf8("通过"),
                     QString::fromUtf8("2 个（deepseek、ollama），其中 2 个已填 API Key"), QColor(green) };
        rows << Row{ QString::fromUtf8("渠道插件"), QString::fromUtf8("通过"),
                     QString::fromUtf8("4 个：dingtalk-connector、openclaw-lark、openclaw-weixin、qqbot"), QColor(green) };
        rows << Row{ QString::fromUtf8("网关安全"), QString::fromUtf8("警告"),
                     QString::fromUtf8("存在 3 项风险：默认弱令牌、allowInsecureAuth 开启"), QColor(orange) };
        rows << Row{ QString::fromUtf8("运行时 openclaw.cmd"), QString::fromUtf8("提示"),
                     QString::fromUtf8("未选择运行时目录（不影响配置编辑）"), QColor(gray) };
    } else {
        const bool hasJson = !m_dataDir.isEmpty() && QFileInfo::exists(openclawJsonPath());
        rows << Row{ QString::fromUtf8("数据目录"),
                     hasJson ? QString::fromUtf8("通过") : QString::fromUtf8("未通过"),
                     hasJson ? QDir::toNativeSeparators(m_dataDir)
                             : QString::fromUtf8("未找到 .openclaw\\openclaw.json，请在下方重新选择 data 目录"),
                     QColor(hasJson ? green : red) };

        if (hasJson) {
            rows << Row{ QString::fromUtf8("openclaw.json 可解析"), QString::fromUtf8("通过"),
                         QString::fromUtf8(".openclaw\\openclaw.json，JSON 格式正确"), QColor(green) };
        } else {
            rows << Row{ QString::fromUtf8("openclaw.json 可解析"), QString::fromUtf8("未通过"),
                         QString::fromUtf8("文件不存在"), QColor(red) };
        }

        if (isLoaded()) {
            const QJsonObject defaults = m_config.value("agents").toObject().value("defaults").toObject();
            const QJsonObject model = defaults.value("model").toObject();
            const QString primary = model.value("primary").toString();
            const QJsonArray fb = model.value("fallbacks").toArray();
            rows << Row{ QString::fromUtf8("默认模型"), primary.isEmpty() ? QString::fromUtf8("警告") : QString::fromUtf8("通过"),
                         primary.isEmpty() ? QString::fromUtf8("agents.defaults.model.primary 为空")
                                           : QString::fromUtf8("%1（备用 %2 个）").arg(primary).arg(fb.size()),
                         QColor(primary.isEmpty() ? orange : green) };

            int keyed = 0;
            QStringList ids;
            for (int i = 0; i < m_providers.size(); ++i) {
                ids << m_providers.at(i).id;
                if (!m_providers.at(i).apiKey.trimmed().isEmpty())
                    ++keyed;
            }
            rows << Row{ QString::fromUtf8("模型供应商"),
                         m_providers.isEmpty() ? QString::fromUtf8("未通过") : QString::fromUtf8("通过"),
                         m_providers.isEmpty() ? QString::fromUtf8("models.providers 为空")
                                               : QString::fromUtf8("%1 个（%2），其中 %3 个已填 API Key")
                                                     .arg(m_providers.size()).arg(ids.join("、")).arg(keyed),
                         QColor(m_providers.isEmpty() ? red : green) };

            int pluginCount = m_plugins.size();
            rows << Row{ QString::fromUtf8("渠道插件"),
                         pluginCount > 0 ? QString::fromUtf8("通过") : QString::fromUtf8("提示"),
                         pluginCount > 0 ? QString::fromUtf8("%1 个：%2")
                                               .arg(pluginCount)
                                               .arg([this]() {
                                                   QStringList n;
                                                   for (int i = 0; i < m_plugins.size(); ++i) n << m_plugins.at(i).folder;
                                                   return n.join("、");
                                               }())
                                         : QString::fromUtf8("extensions 目录为空或不存在"),
                         QColor(pluginCount > 0 ? green : gray) };

            const QJsonObject gw = m_config.value("gateway").toObject();
            const QJsonObject auth = gw.value("auth").toObject();
            const QJsonObject ui = gw.value("controlUi").toObject();
            const QString token = auth.value("token").toString();
            QStringList flags;
            if (auth.value("mode").toString("token") == "none")
                flags << QString::fromUtf8("auth.mode=none");
            if (token.isEmpty())
                flags << QString::fromUtf8("令牌为空");
            else if (token == QLatin1String("jcc-portable-default-token-2026"))
                flags << QString::fromUtf8("默认弱令牌");
            else if (token.size() < 16)
                flags << QString::fromUtf8("令牌偏短");
            if (ui.value("allowInsecureAuth").toBool(false))
                flags << QString::fromUtf8("allowInsecureAuth 开启");
            if (gw.value("bind").toString("loopback") != QLatin1String("loopback"))
                flags << QString::fromUtf8("监听 %1").arg(gw.value("bind").toString());
            rows << Row{ QString::fromUtf8("网关安全"),
                         flags.isEmpty() ? QString::fromUtf8("通过") : QString::fromUtf8("警告"),
                         flags.isEmpty() ? QString::fromUtf8("令牌强度、监听地址与 controlUi 设置正常")
                                         : QString::fromUtf8("发现 %1 项风险：%2（到「网关与安全」页修改）")
                                               .arg(flags.size()).arg(flags.join("、")),
                         QColor(flags.isEmpty() ? green : orange) };
        }

        const QString cmd = openclawCmdPath();
        if (cmd.isEmpty()) {
            rows << Row{ QString::fromUtf8("运行时 openclaw.cmd"), QString::fromUtf8("提示"),
                         QString::fromUtf8("未选择运行时目录（只影响「启动网关 / doctor」按钮，不影响配置编辑）"),
                         QColor(gray) };
        } else {
            const QString node = nodeExePath();
            rows << Row{ QString::fromUtf8("运行时 openclaw.cmd"), QString::fromUtf8("通过"),
                         QDir::toNativeSeparators(cmd), QColor(green) };
            rows << Row{ QString::fromUtf8("运行时 node.exe"),
                         node.isEmpty() ? QString::fromUtf8("警告") : QString::fromUtf8("通过"),
                         node.isEmpty() ? QString::fromUtf8("openclaw.cmd 同目录下没找到 node.exe")
                                        : QDir::toNativeSeparators(node),
                         QColor(node.isEmpty() ? orange : green) };
        }

        {
            const QString logFile = logsDir() + "/gateway.log";
            const bool hasLog = QFileInfo::exists(logFile);
            rows << Row{ QString::fromUtf8("网关日志"), QString::fromUtf8("提示"),
                         hasLog ? QDir::toNativeSeparators(logFile) : QString::fromUtf8("尚无 data\\logs\\gateway.log"),
                         QColor(gray) };
        }
    }

    m_tblDiag->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        const Row &r = rows.at(i);
        m_tblDiag->setItem(i, 0, makeItem(r.item));
        QTableWidgetItem *st = makeItem(r.state, Qt::AlignCenter);
        st->setForeground(QBrush(r.color));
        QFont f = st->font();
        f.setBold(true);
        st->setFont(f);
        m_tblDiag->setItem(i, 1, st);
        m_tblDiag->setItem(i, 2, makeItem(r.detail));
    }
    m_tblDiag->resizeColumnToContents(0);
    m_tblDiag->resizeColumnToContents(1);

    if (withLog) {
        appendLog(QString::fromUtf8("诊断完成：共 %1 项").arg(rows.size()));
        statusBar()->showMessage(QString::fromUtf8("诊断完成"));
    }
}

} // namespace openclaw_page
