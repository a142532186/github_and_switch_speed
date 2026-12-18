#include "codex_page.h"
#include "runtime_control.h"
#include "codex_httpwin.h"
#include "codex_catalog.h"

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
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QUuid>

#include <windows.h>
#include <shellapi.h>

namespace codex_page {

/* ============================================================
 *  全局样式（与 ClaudeStudio 保持同一套视觉语言）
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
    "QLineEdit:disabled, QComboBox:disabled { background: #f1f5f8; color: #94a3b3; }"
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
 *  小工具函数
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

/* TOML 基本字符串转义（只处理最常见的情况） */
static QString tomlEscape(const QString &s)
{
    QString out = s;
    out.replace('\\', "\\\\");
    out.replace('"', "\\\"");
    out.replace('\n', "\\n");
    out.replace('\r', "");
    return out;
}

static bool shellOpen(const QString &file, const QString &workDir = QString())
{
    return ::runtimeShellOpen("codex", file, workDir) > 0;
}


/* ============================================================
 *  构造
 * ============================================================ */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_demo(false),
      m_hasTest(false),
      m_lastTestOk(false),
      m_nav(nullptr), m_stack(nullptr), m_headerPill(nullptr),
      m_ovProviderVal(nullptr), m_ovProviderSub(nullptr),
      m_ovModelVal(nullptr), m_ovModelSub(nullptr),
      m_ovTestVal(nullptr), m_ovTestSub(nullptr),
      m_ovPkgVal(nullptr), m_ovPkgSub(nullptr),
      m_btnOvTest(nullptr), m_btnOvLaunch(nullptr),
      m_btnOvCcs(nullptr), m_btnOvOpenDir(nullptr), m_ovTable(nullptr),
      m_cbPreset(nullptr), m_lblPresetNote(nullptr),
      m_edName(nullptr), m_edBase(nullptr), m_edKey(nullptr),
      m_chkShowKey(nullptr), m_cbModel(nullptr), m_cbEffort(nullptr),
      m_lblTestResult(nullptr), m_lblSaveMsg(nullptr),
      m_btnTest(nullptr), m_btnSave(nullptr), m_btnClear(nullptr),
      m_tblProviders(nullptr), m_btnActivate(nullptr), m_btnDelete(nullptr),
      m_edRoot(nullptr), m_btnBrowse(nullptr), m_btnLoadRoot(nullptr),
      m_btnAutoDetect(nullptr), m_lblRootHint(nullptr),
      m_btnLaunch(nullptr), m_btnCcs(nullptr), m_btnVersion(nullptr),
      m_btnOpenData(nullptr), m_btnDiag(nullptr), m_tblDiag(nullptr), m_log(nullptr),
      m_lblLock1(nullptr), m_lblLock2(nullptr), m_lblBindResult(nullptr),
      m_btnBindCheck(nullptr), m_btnUnbind(nullptr), m_btnBindRefresh(nullptr)
{
    setWindowTitle(QString::fromUtf8("Codex CLI 配置上位机 —— CodexStudio"));
    resize(1180, 760);
    setMinimumSize(1040, 680);

    QDir().mkpath(studioDataDir());
    m_root = loadRootSetting();

    setupUi();

    if (!m_root.isEmpty() && QDir(m_root).exists())
        m_codexVersion = isPortableLoaded() ? detectCodexVersion() : QString();

    reloadProviders();
    refreshAll();
}

MainWindow::~MainWindow()
{
}

/* ============================================================
 *  界面搭建
 * ============================================================ */
void MainWindow::setupUi()
{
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
    m_nav->addItem(QString::fromUtf8("API 配置"));
    m_nav->addItem(QString::fromUtf8("运行与诊断"));
    m_nav->addItem(QString::fromUtf8("设备绑定"));
    m_nav->addItem(QString::fromUtf8("关于"));
    m_nav->setFixedWidth(148);
    m_nav->setFocusPolicy(Qt::NoFocus);

    m_stack = new QStackedWidget(body);
    m_stack->addWidget(buildOverviewPage());
    m_stack->addWidget(buildConfigPage());
    m_stack->addWidget(buildRunPage());
    m_stack->addWidget(buildBindPage());
    m_stack->addWidget(buildAboutPage());

    bodyLay->addWidget(m_nav);
    bodyLay->addWidget(m_stack, 1);
    rootLay->addWidget(body, 1);

    connect(m_nav, &QListWidget::currentRowChanged, this, &MainWindow::onNavChanged);
    m_nav->setCurrentRow(0);
    statusBar()->showMessage(QString::fromUtf8("就绪"));
}

QWidget *MainWindow::buildHeader()
{
    QFrame *h = new QFrame(this);
    h->setObjectName("header");
    h->setFixedHeight(64);
    QHBoxLayout *lay = new QHBoxLayout(h);
    lay->setContentsMargins(18, 8, 18, 8);

    QVBoxLayout *texts = new QVBoxLayout;
    texts->setSpacing(1);
    QLabel *title = new QLabel(QString::fromUtf8("Codex CLI 配置上位机"), h);
    title->setObjectName("headerTitle");
    QLabel *sub = new QLabel(
        QString::fromUtf8("OpenAI 兼容供应商管理 · 连通测试 · auth.json / config.toml 写入 · 便携包启动"), h);
    sub->setObjectName("headerSub");
    texts->addWidget(title);
    texts->addWidget(sub);
    lay->addLayout(texts);
    lay->addStretch();

    m_headerPill = new QLabel(QString::fromUtf8("便携包：未载入"), h);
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
    row->addWidget(makeCard(page, QString::fromUtf8("当前供应商"),
                            &m_ovProviderVal, &m_ovProviderSub), 1);
    row->addWidget(makeCard(page, QString::fromUtf8("当前模型"),
                            &m_ovModelVal, &m_ovModelSub), 1);
    row->addWidget(makeCard(page, QString::fromUtf8("连通测试"),
                            &m_ovTestVal, &m_ovTestSub), 1);
    row->addWidget(makeCard(page, QString::fromUtf8("便携包"),
                            &m_ovPkgVal, &m_ovPkgSub), 1);
    lay->addLayout(row);

    QFrame *act = new QFrame(page);
    act->setObjectName("card");
    QHBoxLayout *al = new QHBoxLayout(act);
    al->setContentsMargins(12, 8, 12, 8);
    al->setSpacing(8);
    QLabel *alTitle = new QLabel(QString::fromUtf8("快捷操作"), act);
    alTitle->setObjectName("cardTitle");
    m_btnOvTest = makeButton(QString::fromUtf8("测试当前连接"), act);
    m_btnOvLaunch = makeButton(QString::fromUtf8("启动 Codex CLI"), act, true);
    m_btnOvCcs = makeButton(QString::fromUtf8("启动 CC Switch"), act);
    m_btnOvOpenDir = makeButton(QString::fromUtf8("打开数据目录"), act);
    al->addWidget(alTitle);
    al->addSpacing(8);
    al->addWidget(m_btnOvTest);
    al->addWidget(m_btnOvLaunch);
    al->addWidget(m_btnOvCcs);
    al->addWidget(m_btnOvOpenDir);
    al->addStretch();
    lay->addWidget(act);

    QGroupBox *grp = new QGroupBox(QString::fromUtf8("已保存的供应商"), page);
    QVBoxLayout *gl = new QVBoxLayout(grp);
    gl->setContentsMargins(10, 16, 10, 10);
    gl->setSpacing(4);
    m_ovTable = makeTable(QStringList()
                              << QString::fromUtf8("状态")
                              << QString::fromUtf8("名称")
                              << QString::fromUtf8("Base URL")
                              << QString::fromUtf8("模型"), grp);
    m_ovTable->horizontalHeader()->setStretchLastSection(false);
    m_ovTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_ovTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_ovTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_ovTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    gl->addWidget(m_ovTable);
    QLabel *hint = new QLabel(
        QString::fromUtf8("提示：供应商的新增、切换与删除都在左侧「API 配置」页完成；这里只是只读总览。"), grp);
    hint->setObjectName("muted");
    QFont hf = hint->font();
    hf.setPointSizeF(8.5);
    hint->setFont(hf);
    gl->addWidget(hint);
    lay->addWidget(grp, 1);

    connect(m_btnOvTest, &QPushButton::clicked, this, &MainWindow::onQuickTest);
    connect(m_btnOvLaunch, &QPushButton::clicked, this, &MainWindow::onQuickLaunch);
    connect(m_btnOvCcs, &QPushButton::clicked, this, &MainWindow::onQuickCcs);
    connect(m_btnOvOpenDir, &QPushButton::clicked, this, &MainWindow::onQuickOpenDir);
    return page;
}

QWidget *MainWindow::buildConfigPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(8);

    /* ① 预设 */
    QGroupBox *g1 = new QGroupBox(QString::fromUtf8("① 选择供应商预设"), page);
    QHBoxLayout *l1 = new QHBoxLayout(g1);
    l1->setContentsMargins(10, 16, 10, 8);
    l1->setSpacing(8);
    l1->addWidget(new QLabel(QString::fromUtf8("预设:"), g1));
    m_cbPreset = new QComboBox(g1);
    m_cbPreset->setMinimumWidth(230);
    const QVector<ProviderPreset> &presets = codexPresets();
    for (int i = 0; i < presets.size(); ++i)
        m_cbPreset->addItem(presets.at(i).name, presets.at(i).id);
    l1->addWidget(m_cbPreset);
    m_lblPresetNote = new QLabel(g1);
    m_lblPresetNote->setObjectName("muted");
    m_lblPresetNote->setWordWrap(true);
    l1->addWidget(m_lblPresetNote, 1);
    lay->addWidget(g1);

    /* ② 表单 */
    QGroupBox *g2 = new QGroupBox(QString::fromUtf8("② 填写连接参数并测试"), page);
    QGridLayout *gl = new QGridLayout(g2);
    gl->setContentsMargins(10, 16, 10, 10);
    gl->setHorizontalSpacing(10);
    gl->setVerticalSpacing(8);

    gl->addWidget(new QLabel(QString::fromUtf8("显示名称:"), g2), 0, 0);
    m_edName = new QLineEdit(g2);
    m_edName->setPlaceholderText(QString::fromUtf8("例如：DeepSeek / 公司中转站"));
    gl->addWidget(m_edName, 0, 1);

    gl->addWidget(new QLabel(QString::fromUtf8("模型（可编辑）:"), g2), 0, 2);
    m_cbModel = new QComboBox(g2);
    m_cbModel->setEditable(true);
    m_cbModel->setInsertPolicy(QComboBox::NoInsert);
    m_cbModel->setMinimumWidth(220);
    gl->addWidget(m_cbModel, 0, 3);

    gl->addWidget(new QLabel(QString::fromUtf8("Base URL:"), g2), 1, 0);
    m_edBase = new QLineEdit(g2);
    m_edBase->setPlaceholderText(QString::fromUtf8("OpenAI 兼容端点，例如 https://api.deepseek.com/v1"));
    gl->addWidget(m_edBase, 1, 1, 1, 3);

    gl->addWidget(new QLabel(QString::fromUtf8("API Key:"), g2), 2, 0);
    QHBoxLayout *keyRow = new QHBoxLayout;
    keyRow->setSpacing(8);
    m_edKey = new QLineEdit(g2);
    m_edKey->setEchoMode(QLineEdit::Password);
    m_edKey->setPlaceholderText(QString::fromUtf8("粘贴供应商的 API Key"));
    keyRow->addWidget(m_edKey, 1);
    m_chkShowKey = new QCheckBox(QString::fromUtf8("显示密钥"), g2);
    keyRow->addWidget(m_chkShowKey);
    gl->addLayout(keyRow, 2, 1, 1, 3);

    gl->addWidget(new QLabel(QString::fromUtf8("推理强度:"), g2), 3, 0);
    QHBoxLayout *effRow = new QHBoxLayout;
    effRow->setSpacing(8);
    m_cbEffort = new QComboBox(g2);
    m_cbEffort->addItem(QString::fromUtf8("（不写入）"), "");
    m_cbEffort->addItem("minimal", "minimal");
    m_cbEffort->addItem("low", "low");
    m_cbEffort->addItem("medium", "medium");
    m_cbEffort->addItem("high", "high");
    m_cbEffort->setMaximumWidth(140);
    QLabel *effHint = new QLabel(QString::fromUtf8("对应 config.toml 的 model_reasoning_effort，留空则用 Codex 默认值"), g2);
    effHint->setObjectName("muted");
    effRow->addWidget(m_cbEffort);
    effRow->addWidget(effHint, 1);
    gl->addLayout(effRow, 3, 1, 1, 3);

    gl->setColumnStretch(1, 1);
    gl->setColumnStretch(3, 1);

    QHBoxLayout *btnRow = new QHBoxLayout;
    btnRow->setSpacing(8);
    m_btnTest = makeButton(QString::fromUtf8("测试连接"), g2);
    m_btnSave = makeButton(QString::fromUtf8("保存并设为当前"), g2, true);
    m_btnClear = makeButton(QString::fromUtf8("清空表单"), g2);
    m_lblTestResult = new QLabel(QString::fromUtf8("尚未测试"), g2);
    m_lblTestResult->setWordWrap(true);
    btnRow->addWidget(m_btnTest);
    btnRow->addWidget(m_btnSave);
    btnRow->addWidget(m_btnClear);
    btnRow->addSpacing(12);
    btnRow->addWidget(m_lblTestResult, 1);
    gl->addLayout(btnRow, 4, 0, 1, 4);

    lay->addWidget(g2);

    /* ③ 已保存的供应商 */
    QGroupBox *g3 = new QGroupBox(QString::fromUtf8("③ 已保存的供应商"), page);
    QVBoxLayout *l3 = new QVBoxLayout(g3);
    l3->setContentsMargins(10, 16, 10, 10);
    l3->setSpacing(6);
    m_tblProviders = makeTable(QStringList()
                                   << QString::fromUtf8("当前")
                                   << QString::fromUtf8("名称")
                                   << QString::fromUtf8("Base URL")
                                   << QString::fromUtf8("模型"), g3);
    m_tblProviders->horizontalHeader()->setStretchLastSection(false);
    m_tblProviders->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_tblProviders->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_tblProviders->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_tblProviders->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    l3->addWidget(m_tblProviders, 1);

    QHBoxLayout *row3 = new QHBoxLayout;
    row3->setSpacing(8);
    m_btnActivate = makeButton(QString::fromUtf8("设为当前"), g3);
    m_btnDelete = makeButton(QString::fromUtf8("删除所选"), g3);
    m_lblSaveMsg = new QLabel(g3);
    m_lblSaveMsg->setWordWrap(true);
    m_lblSaveMsg->setObjectName("muted");
    row3->addWidget(m_btnActivate);
    row3->addWidget(m_btnDelete);
    row3->addSpacing(10);
    row3->addWidget(m_lblSaveMsg, 1);
    l3->addLayout(row3);

    lay->addWidget(g3, 1);

    connect(m_cbPreset, SIGNAL(currentIndexChanged(int)), this, SLOT(onPresetChanged(int)));
    connect(m_chkShowKey, &QCheckBox::toggled, this, &MainWindow::onShowKeyToggled);
    connect(m_btnTest, &QPushButton::clicked, this, &MainWindow::onTestClicked);
    connect(m_btnSave, &QPushButton::clicked, this, &MainWindow::onSaveClicked);
    connect(m_btnClear, &QPushButton::clicked, this, &MainWindow::onClearClicked);
    connect(m_btnActivate, &QPushButton::clicked, this, &MainWindow::onActivateClicked);
    connect(m_btnDelete, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);
    connect(m_tblProviders, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        if (row >= 0 && row < m_providers.size())
            loadProviderIntoForm(m_providers.at(row));
    });

    fillFormFromPreset(0);
    return page;
}

QWidget *MainWindow::buildRunPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(8);

    QGroupBox *g1 = new QGroupBox(QString::fromUtf8("便携包目录"), page);
    QVBoxLayout *v1 = new QVBoxLayout(g1);
    v1->setContentsMargins(10, 16, 10, 10);
    v1->setSpacing(5);
    QHBoxLayout *h1 = new QHBoxLayout;
    h1->setSpacing(8);
    m_edRoot = new QLineEdit(g1);
    m_edRoot->setPlaceholderText(QString::fromUtf8("选择 CodexPortable-windows-x64 文件夹（里面有 CodexPortable.bat 和 bin\\windows-x64\\codex.exe）"));
    m_btnBrowse = makeButton(QString::fromUtf8("浏览…"), g1);
    m_btnLoadRoot = makeButton(QString::fromUtf8("载入"), g1, true);
    m_btnAutoDetect = makeButton(QString::fromUtf8("自动检测"), g1);
    h1->addWidget(m_edRoot, 1);
    h1->addWidget(m_btnBrowse);
    h1->addWidget(m_btnLoadRoot);
    h1->addWidget(m_btnAutoDetect);
    v1->addLayout(h1);
    m_lblRootHint = new QLabel(g1);
    m_lblRootHint->setObjectName("muted");
    m_lblRootHint->setWordWrap(true);
    v1->addWidget(m_lblRootHint);
    lay->addWidget(g1);

    QGroupBox *g2 = new QGroupBox(QString::fromUtf8("启动与维护"), page);
    QHBoxLayout *h2 = new QHBoxLayout(g2);
    h2->setContentsMargins(10, 16, 10, 8);
    h2->setSpacing(8);
    m_btnLaunch = makeButton(QString::fromUtf8("启动 Codex CLI（新窗口）"), g2, true);
    m_btnCcs = makeButton(QString::fromUtf8("启动 CC Switch"), g2);
    m_btnVersion = makeButton(QString::fromUtf8("查看 codex 版本"), g2);
    m_btnOpenData = makeButton(QString::fromUtf8("打开数据目录"), g2);
    m_btnDiag = makeButton(QString::fromUtf8("重新诊断"), g2);
    h2->addWidget(m_btnLaunch);
    h2->addWidget(m_btnCcs);
    h2->addWidget(m_btnVersion);
    h2->addWidget(m_btnOpenData);
    h2->addWidget(m_btnDiag);
    h2->addStretch();
    lay->addWidget(g2);

    QGroupBox *g3 = new QGroupBox(QString::fromUtf8("诊断结果"), page);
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

    QGroupBox *g4 = new QGroupBox(QString::fromUtf8("操作记录"), page);
    QVBoxLayout *v4 = new QVBoxLayout(g4);
    v4->setContentsMargins(10, 16, 10, 10);
    m_log = new QPlainTextEdit(g4);
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(500);
    v4->addWidget(m_log);
    lay->addWidget(g4, 2);

    connect(m_btnBrowse, &QPushButton::clicked, this, &MainWindow::onBrowseRoot);
    connect(m_btnLoadRoot, &QPushButton::clicked, this, &MainWindow::onLoadRoot);
    connect(m_btnAutoDetect, &QPushButton::clicked, this, &MainWindow::onAutoDetectRoot);
    connect(m_btnLaunch, &QPushButton::clicked, this, &MainWindow::onLaunchCodex);
    connect(m_btnCcs, &QPushButton::clicked, this, &MainWindow::onLaunchCcs);
    connect(m_btnVersion, &QPushButton::clicked, this, &MainWindow::onCheckVersion);
    connect(m_btnOpenData, &QPushButton::clicked, this, &MainWindow::onOpenDataDir);
    connect(m_btnDiag, &QPushButton::clicked, this, [this]() { runDiagnose(true); });
    connect(m_edRoot, &QLineEdit::returnPressed, this, &MainWindow::onLoadRoot);
    return page;
}

QWidget *MainWindow::buildBindPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(8);

    QGroupBox *g1 = new QGroupBox(QString::fromUtf8("什么是设备绑定"), page);
    QVBoxLayout *v1 = new QVBoxLayout(g1);
    v1->setContentsMargins(12, 16, 12, 10);
    QLabel *txt = new QLabel(
        QString::fromUtf8(
            "CodexPortable 首次启动时，会读取「便携包所在盘符的卷 UniqueId」，"
            "加盐后做 SHA-256，把哈希写进 data\\.lock 与 data\\.cc-switch\\.bind 两个锁文件。\n"
            "以后每次启动都会重新计算并对比：如果换了一张 U 盘、或者把文件夹复制到别的盘，"
            "哈希对不上，启动脚本就会拒绝运行。\n"
            "本页把 binding.ps1 的校验/解绑功能做成了按钮，不用再记 PowerShell 命令。"), g1);
    txt->setWordWrap(true);
    v1->addWidget(txt);
    lay->addWidget(g1);

    QGroupBox *g2 = new QGroupBox(QString::fromUtf8("当前绑定状态"), page);
    QGridLayout *gl = new QGridLayout(g2);
    gl->setContentsMargins(12, 16, 12, 10);
    gl->setHorizontalSpacing(14);
    gl->setVerticalSpacing(8);
    QLabel *k1 = new QLabel(QString::fromUtf8("data\\.lock"), g2);
    k1->setObjectName("muted");
    QLabel *k2 = new QLabel(QString::fromUtf8("data\\.cc-switch\\.bind"), g2);
    k2->setObjectName("muted");
    QLabel *k3 = new QLabel(QString::fromUtf8("当前盘校验结果"), g2);
    k3->setObjectName("muted");
    m_lblLock1 = new QLabel(QString::fromUtf8("—"), g2);
    m_lblLock2 = new QLabel(QString::fromUtf8("—"), g2);
    m_lblBindResult = new QLabel(QString::fromUtf8("—"), g2);
    m_lblLock1->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_lblLock2->setTextInteractionFlags(Qt::TextSelectableByMouse);
    gl->addWidget(k1, 0, 0);
    gl->addWidget(m_lblLock1, 0, 1);
    gl->addWidget(k2, 1, 0);
    gl->addWidget(m_lblLock2, 1, 1);
    gl->addWidget(k3, 2, 0);
    gl->addWidget(m_lblBindResult, 2, 1);
    gl->setColumnStretch(1, 1);
    lay->addWidget(g2);

    QHBoxLayout *btn = new QHBoxLayout;
    btn->setSpacing(8);
    m_btnBindCheck = makeButton(QString::fromUtf8("校验当前盘是否匹配"), page, true);
    m_btnUnbind = makeButton(QString::fromUtf8("解除绑定（删除锁文件）"), page);
    m_btnBindRefresh = makeButton(QString::fromUtf8("刷新"), page);
    btn->addWidget(m_btnBindCheck);
    btn->addWidget(m_btnUnbind);
    btn->addWidget(m_btnBindRefresh);
    btn->addStretch();
    lay->addLayout(btn);

    QLabel *note = new QLabel(
        QString::fromUtf8("说明：解除绑定只会删除上面两个哈希锁文件，不会动 API 配置和会话数据；"
                          "之后在目标电脑/U 盘上再次运行 CodexPortable.bat 即会重新绑定到当前盘。"), page);
    note->setObjectName("muted");
    note->setWordWrap(true);
    lay->addWidget(note);
    lay->addStretch();

    connect(m_btnBindCheck, &QPushButton::clicked, this, &MainWindow::onCheckBinding);
    connect(m_btnUnbind, &QPushButton::clicked, this, &MainWindow::onUnbind);
    connect(m_btnBindRefresh, &QPushButton::clicked, this, &MainWindow::onRefreshBinding);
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
        "<h2 style='color:#0b4d77'>Codex CLI 配置上位机 · CodexStudio 1.0.0</h2>"
        "<p>本程序把 <b>CodexPortable（codex-portable）</b> 便携包里的「配置中心」重写成了 "
        "Qt 5.14.2 Widgets 原生上位机，功能一一对应，并且完全在本地运行。</p>"
        "<h3>功能对照</h3>"
        "<ul>"
        "<li><b>API 配置</b>：内置 11 个 OpenAI 兼容供应商预设（含 DeepSeek、智谱、Kimi、火山、通义、硅基流动等），"
        "可改显示名称 / Base URL / API Key / 模型 / 推理强度。</li>"
        "<li><b>写入两个位置</b>：载入便携包后，保存会同时写入 cc-switch 数据库（app_type=codex）"
        "以及 Codex 原生的 data/.codex/auth.json + config.toml（与原配置中心逻辑一致，并自动留 .bak 备份）。</li>"
        "<li><b>连通测试</b>：向 <code>{base_url}/models</code> 发 GET 请求，根据 HTTP 401/403/400/404 "
        "判断 Key 与端点是否可用；底层用 Windows 自带 WinHTTP，不依赖 OpenSSL。</li>"
        "<li><b>运行与诊断</b>：检查 codex.exe / cc-switch.exe / 数据目录 / auth.json，一键启动控制台与 CC Switch。</li>"
        "<li><b>设备绑定</b>：展示 .lock / .bind 两个哈希锁文件，调用 binding.ps1 校验当前盘，或一键解绑。</li>"
        "<li><b>无便携包也能用</b>：未载入 CodexPortable 时，供应商保存在本程序目录的 "
        "<code>codex_studio_data/providers.json</code>，界面与测试照常可用。</li>"
        "</ul>"
        "<h3>环境</h3>"
        "<p>Qt 5.14.2 · MinGW 7.3 32 位 · C++11 · 仅依赖 Qt Core / Widgets / Sql 与系统库 winhttp、shell32。<br>"
        "原便携包项目：github.com/yuluyangguang1/codex-portable（MIT）。</p>"));
    lay->addWidget(tb);
    return page;
}

/* ============================================================
 *  路径 / 设置
 * ============================================================ */
QString MainWindow::studioDataDir() const
{
    QString d = QCoreApplication::applicationDirPath() + "/codex_studio_data";
    QDir().mkpath(d);
    return d;
}

QString MainWindow::portableDbPath() const
{
    return m_root + "/data/.cc-switch/cc-switch.db";
}

QString MainWindow::codexExePath() const
{
    return m_root + "/bin/windows-x64/codex.exe";
}

QString MainWindow::ccsExePath() const
{
    return m_root + "/bin/windows-x64/cc-switch.exe";
}

QString MainWindow::batPath() const
{
    return m_root + "/CodexPortable.bat";
}

QString MainWindow::bindingScriptPath() const
{
    return m_root + "/lib/binding.ps1";
}

QString MainWindow::codexHome() const
{
    return m_root + "/data/.codex";
}

QString MainWindow::authJsonPath() const
{
    return codexHome() + "/auth.json";
}

QString MainWindow::configTomlPath() const
{
    return codexHome() + "/config.toml";
}

bool MainWindow::isPortableLoaded() const
{
    if (m_root.isEmpty() || !QDir(m_root).exists())
        return false;
    return QFileInfo::exists(codexExePath()) || QFileInfo::exists(batPath());
}

QString MainWindow::loadRootSetting() const
{
    QSettings s(studioDataDir() + "/settings.ini", QSettings::IniFormat);
    return normalizeDir(s.value("portable_root").toString());
}

void MainWindow::saveRootSetting(const QString &dir)
{
    QSettings s(studioDataDir() + "/settings.ini", QSettings::IniFormat);
    s.setValue("portable_root", dir);
    s.sync();
}

/* ============================================================
 *  供应商数据：cc-switch SQLite 数据库
 * ============================================================ */
QList<CodexProvider> MainWindow::readProvidersFromDb(const QString &dbPath) const
{
    QList<CodexProvider> out;
    if (!QFileInfo::exists(dbPath))
        return out;

    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "codex_read");
        db.setDatabaseName(dbPath);
        if (db.open()) {
            QSqlQuery q(db);
            if (q.exec("SELECT id, name, settings_config, is_current FROM providers "
                       "WHERE app_type='codex' ORDER BY is_current DESC, name")) {
                while (q.next()) {
                    CodexProvider p;
                    p.id = q.value(0).toString();
                    p.name = q.value(1).toString();
                    p.active = (q.value(3).toInt() != 0);
                    QJsonDocument doc = QJsonDocument::fromJson(q.value(2).toString().toUtf8());
                    QJsonObject env = doc.object().value("env").toObject();
                    p.baseUrl = env.value("OPENAI_BASE_URL").toString().trimmed();
                    p.apiKey = env.value("OPENAI_API_KEY").toString();
                    p.model = env.value("CODEX_MODEL").toString().trimmed();
                    out.append(p);
                }
            }
            db.close();
        } else {
            db = QSqlDatabase();
        }
    }
    QSqlDatabase::removeDatabase("codex_read");
    return out;
}

bool MainWindow::saveProviderToDb(const CodexProvider &p, QString *err)
{
    bool ok = false;
    const QString dbPath = portableDbPath();
    QDir().mkpath(QFileInfo(dbPath).absolutePath());

    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "codex_write");
        db.setDatabaseName(dbPath);
        if (!db.open()) {
            if (err) *err = db.lastError().text();
            db = QSqlDatabase();
            QSqlDatabase::removeDatabase("codex_write");
            return false;
        }

        QSqlQuery q(db);
        ok = q.exec("CREATE TABLE IF NOT EXISTS providers ("
                    " id TEXT NOT NULL, app_type TEXT NOT NULL, name TEXT NOT NULL,"
                    " settings_config TEXT NOT NULL, website_url TEXT, category TEXT,"
                    " created_at INTEGER, sort_index INTEGER, notes TEXT, icon TEXT,"
                    " icon_color TEXT, meta TEXT NOT NULL DEFAULT '{}',"
                    " is_current BOOLEAN NOT NULL DEFAULT 0,"
                    " in_failover_queue BOOLEAN NOT NULL DEFAULT 0,"
                    " PRIMARY KEY (id, app_type))");
        if (!ok && err)
            *err = q.lastError().text();

        if (ok) {
            QJsonObject env;
            env.insert("OPENAI_BASE_URL", p.baseUrl);
            env.insert("OPENAI_API_KEY", p.apiKey);
            if (!p.model.isEmpty())
                env.insert("CODEX_MODEL", p.model);
            QJsonObject settings;
            settings.insert("env", env);
            QJsonObject meta;
            meta.insert("apiFormat", "openai");
            const QString settingsStr =
                QString::fromUtf8(QJsonDocument(settings).toJson(QJsonDocument::Compact));
            const QString metaStr =
                QString::fromUtf8(QJsonDocument(meta).toJson(QJsonDocument::Compact));

            db.transaction();

            QSqlQuery u(db);
            u.exec("UPDATE providers SET is_current=0 WHERE app_type='codex'");

            QString id;
            QSqlQuery find(db);
            find.prepare("SELECT id FROM providers WHERE app_type='codex' AND name=?");
            find.addBindValue(p.name);
            if (find.exec() && find.next())
                id = find.value(0).toString();
            find.finish();

            if (id.isEmpty()) {
                id = QUuid::createUuid().toString(QUuid::WithoutBraces);
                QSqlQuery ins(db);
                ins.prepare("INSERT INTO providers (id, app_type, name, settings_config,"
                            " created_at, sort_index, meta, is_current)"
                            " VALUES (?, 'codex', ?, ?, ?, 0, ?, 1)");
                ins.addBindValue(id);
                ins.addBindValue(p.name);
                ins.addBindValue(settingsStr);
                ins.addBindValue(QDateTime::currentMSecsSinceEpoch());
                ins.addBindValue(metaStr);
                ok = ins.exec();
                if (!ok && err)
                    *err = ins.lastError().text();
            } else {
                QSqlQuery upd(db);
                upd.prepare("UPDATE providers SET name=?, settings_config=?, meta=?, is_current=1"
                            " WHERE id=? AND app_type='codex'");
                upd.addBindValue(p.name);
                upd.addBindValue(settingsStr);
                upd.addBindValue(metaStr);
                upd.addBindValue(id);
                ok = upd.exec();
                if (!ok && err)
                    *err = upd.lastError().text();
            }

            if (ok) {
                ok = db.commit();
                if (!ok && err)
                    *err = db.lastError().text();
            } else {
                db.rollback();
            }
        }
        db.close();
    }
    QSqlDatabase::removeDatabase("codex_write");
    return ok;
}

bool MainWindow::setActiveInDb(const QString &id, QString *err)
{
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "codex_act");
        db.setDatabaseName(portableDbPath());
        if (db.open()) {
            db.transaction();
            QSqlQuery q(db);
            ok = q.exec("UPDATE providers SET is_current=0 WHERE app_type='codex'");
            if (ok) {
                QSqlQuery q2(db);
                q2.prepare("UPDATE providers SET is_current=1 WHERE id=? AND app_type='codex'");
                q2.addBindValue(id);
                ok = q2.exec() && q2.numRowsAffected() > 0;
                if (!ok && err)
                    *err = QString::fromUtf8("未找到该供应商记录");
            } else if (err) {
                *err = q.lastError().text();
            }
            if (ok)
                ok = db.commit();
            else
                db.rollback();
            db.close();
        } else if (err) {
            *err = db.lastError().text();
            db = QSqlDatabase();
        }
    }
    QSqlDatabase::removeDatabase("codex_act");
    return ok;
}

bool MainWindow::deleteInDb(const QString &id, QString *err)
{
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "codex_del");
        db.setDatabaseName(portableDbPath());
        if (db.open()) {
            QSqlQuery q(db);
            q.prepare("DELETE FROM providers WHERE id=? AND app_type='codex'");
            q.addBindValue(id);
            ok = q.exec();
            if (!ok && err)
                *err = q.lastError().text();
            db.close();
        } else {
            if (err) *err = db.lastError().text();
            db = QSqlDatabase();
        }
    }
    QSqlDatabase::removeDatabase("codex_del");
    return ok;
}

/* ============================================================
 *  供应商数据：本程序自己的 JSON 存储（未载入便携包时使用）
 * ============================================================ */
QList<CodexProvider> MainWindow::readProvidersFromJson() const
{
    QList<CodexProvider> out;
    QFile f(studioDataDir() + "/providers.json");
    if (!f.open(QIODevice::ReadOnly))
        return out;
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();

    QJsonArray arr = doc.object().value("providers").toArray();
    for (int i = 0; i < arr.size(); ++i) {
        QJsonObject o = arr.at(i).toObject();
        CodexProvider p;
        p.id = o.value("id").toString();
        p.name = o.value("name").toString();
        p.baseUrl = o.value("base_url").toString();
        p.apiKey = o.value("api_key").toString();
        p.model = o.value("model").toString();
        p.effort = o.value("effort").toString();
        p.active = o.value("active").toBool();
        if (p.id.isEmpty())
            p.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        out.append(p);
    }
    return out;
}

bool MainWindow::writeProvidersToJson(const QList<CodexProvider> &list, QString *err)
{
    QJsonArray arr;
    for (int i = 0; i < list.size(); ++i) {
        const CodexProvider &p = list.at(i);
        QJsonObject o;
        o.insert("id", p.id);
        o.insert("name", p.name);
        o.insert("base_url", p.baseUrl);
        o.insert("api_key", p.apiKey);
        o.insert("model", p.model);
        o.insert("effort", p.effort);
        o.insert("active", p.active);
        arr.append(o);
    }
    QJsonObject root;
    root.insert("providers", arr);
    root.insert("updated_at", QDateTime::currentDateTime().toString(Qt::ISODate));

    QFile f(studioDataDir() + "/providers.json");
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (err) *err = f.errorString();
        return false;
    }
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    f.close();
    return true;
}

bool MainWindow::saveProviderToJson(const CodexProvider &p, QString *err)
{
    QList<CodexProvider> list = readProvidersFromJson();
    for (int i = 0; i < list.size(); ++i)
        list[i].active = false;

    bool found = false;
    for (int i = 0; i < list.size(); ++i) {
        if (list.at(i).name == p.name) {
            list[i] = p;
            list[i].active = true;
            found = true;
            break;
        }
    }
    if (!found) {
        CodexProvider np = p;
        if (np.id.isEmpty())
            np.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        np.active = true;
        list.append(np);
    }
    return writeProvidersToJson(list, err);
}

bool MainWindow::setActiveInJson(const QString &id, QString *err)
{
    QList<CodexProvider> list = readProvidersFromJson();
    bool found = false;
    for (int i = 0; i < list.size(); ++i) {
        list[i].active = (list.at(i).id == id);
        if (list.at(i).active)
            found = true;
    }
    if (!found) {
        if (err) *err = QString::fromUtf8("未找到该供应商记录");
        return false;
    }
    return writeProvidersToJson(list, err);
}

bool MainWindow::deleteInJson(const QString &id, QString *err)
{
    QList<CodexProvider> list = readProvidersFromJson();
    QList<CodexProvider> keep;
    for (int i = 0; i < list.size(); ++i) {
        if (list.at(i).id != id)
            keep.append(list.at(i));
    }
    return writeProvidersToJson(keep, err);
}

/* ============================================================
 *  写入 Codex 原生配置：auth.json + config.toml
 * ============================================================ */
bool MainWindow::writeCodexNativeFiles(const CodexProvider &p, QString *err)
{
    QDir().mkpath(codexHome());

    /* 原子写入（QSaveFile），写之前把原文件备份为 .bak */
    auto atomicWrite = [](const QString &path, const QByteArray &data, QString *e) -> bool {
        if (QFileInfo::exists(path)) {
            const QString bak = path + ".bak";
            if (QFileInfo::exists(bak))
                QFile::remove(bak);
            QFile::copy(path, bak);
        }
        QSaveFile f(path);
        if (!f.open(QIODevice::WriteOnly)) {
            if (e) *e = f.errorString();
            return false;
        }
        f.write(data);
        if (!f.commit()) {
            if (e) *e = f.errorString();
            return false;
        }
        return true;
    };

    /* 1) auth.json */
    QJsonObject auth;
    auth.insert("OPENAI_API_KEY", p.apiKey);
    const QByteArray authData = QJsonDocument(auth).toJson(QJsonDocument::Indented);
    if (!atomicWrite(authJsonPath(), authData, err))
        return false;

    /* 2) config.toml：默认走 responses 协议，自定义供应商写到 [model_providers.custom] */
    const bool officialOpenai = (p.baseUrl == QLatin1String("https://api.openai.com/v1"));
    QString toml;
    if (!p.model.isEmpty() || !officialOpenai) {
        if (!officialOpenai) {
            toml += "model_provider = \"custom\"\n";
            toml += QString("model = \"%1\"\n")
                        .arg(tomlEscape(p.model.isEmpty() ? QString::fromLatin1("gpt-4.1") : p.model));
            if (!p.effort.isEmpty())
                toml += QString("model_reasoning_effort = \"%1\"\n").arg(tomlEscape(p.effort));
            toml += "\n[model_providers.custom]\n";
            toml += QString("name = \"%1\"\n")
                        .arg(tomlEscape(p.name.isEmpty() ? QString::fromLatin1("Custom") : p.name));
            toml += QString("base_url = \"%1\"\n").arg(tomlEscape(p.baseUrl));
            toml += "wire_api = \"responses\"\n";
            toml += "env_key = \"OPENAI_API_KEY\"\n";
        } else {
            toml += QString("model = \"%1\"\n").arg(tomlEscape(p.model));
            if (!p.effort.isEmpty())
                toml += QString("model_reasoning_effort = \"%1\"\n").arg(tomlEscape(p.effort));
        }
    }
    if (!toml.isEmpty()) {
        if (!atomicWrite(configTomlPath(), toml.toUtf8(), err))
            return false;
    }
    return true;
}

/* ============================================================
 *  供应商数据：载入 / 查询
 * ============================================================ */
void MainWindow::seedDemoProviders()
{
    m_providers.clear();

    CodexProvider a;
    a.id = "demo-1";
    a.name = "DeepSeek";
    a.baseUrl = "https://api.deepseek.com/v1";
    a.apiKey = "sk-demo-000000000000000000000000";
    a.model = "deepseek-v4-flash";
    a.effort = "high";
    a.active = true;
    m_providers.append(a);

    CodexProvider b;
    b.id = "demo-2";
    b.name = QString::fromUtf8("智谱 GLM");
    b.baseUrl = "https://open.bigmodel.cn/api/paas/v4";
    b.apiKey = "demo-key-000000000000000000";
    b.model = "glm-5.1";
    m_providers.append(b);

    CodexProvider c;
    c.id = "demo-3";
    c.name = QString::fromUtf8("OpenAI 官方");
    c.baseUrl = "https://api.openai.com/v1";
    c.apiKey = "";
    c.model = "gpt-5.5";
    m_providers.append(c);
}

void MainWindow::reloadProviders()
{
    if (m_demo) {
        if (m_providers.isEmpty())
            seedDemoProviders();
        return;
    }

    m_providers.clear();
    if (isPortableLoaded() && QFileInfo::exists(portableDbPath()))
        m_providers = readProvidersFromDb(portableDbPath());
    else
        m_providers = readProvidersFromJson();

    /* 便携包没有 cc-switch.db 时，兜底从 auth.json / config.toml 读一个当前供应商出来 */
    if (isPortableLoaded() && m_providers.isEmpty() && QFileInfo::exists(authJsonPath())) {
        QFile fa(authJsonPath());
        QString key;
        if (fa.open(QIODevice::ReadOnly)) {
            QJsonDocument d = QJsonDocument::fromJson(fa.readAll());
            key = d.object().value("OPENAI_API_KEY").toString();
            fa.close();
        }
        CodexProvider p;
        p.id = "native";
        p.name = QString::fromUtf8("当前 Codex 配置");
        p.apiKey = key;
        p.baseUrl = "https://api.openai.com/v1";
        p.active = true;
        if (QFileInfo::exists(configTomlPath())) {
            QFile ft(configTomlPath());
            if (ft.open(QIODevice::ReadOnly)) {
                const QString all = QString::fromUtf8(ft.readAll());
                ft.close();
                const QStringList lines = all.split('\n');
                for (int i = 0; i < lines.size(); ++i) {
                    const QString l = lines.at(i).trimmed();
                    if (l.startsWith("model ="))
                        p.model = l.section('=', 1, 1).trimmed().remove('"');
                    else if (l.startsWith("base_url ="))
                        p.baseUrl = l.section('=', 1, 1).trimmed().remove('"');
                    else if (l.startsWith("model_reasoning_effort ="))
                        p.effort = l.section('=', 1, 1).trimmed().remove('"');
                }
            }
        }
        m_providers.append(p);
    }
}

const CodexProvider *MainWindow::currentProvider() const
{
    for (int i = 0; i < m_providers.size(); ++i) {
        if (m_providers.at(i).active)
            return &m_providers.at(i);
    }
    return nullptr;
}

/* ============================================================
 *  导航 / 模式 / 外部接口
 * ============================================================ */
void MainWindow::onNavChanged(int row)
{
    if (row >= 0 && row < m_stack->count())
        m_stack->setCurrentIndex(row);
    if (row == 2)
        m_edRoot->setText(m_root);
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

void MainWindow::enableDemoMode()
{
    m_demo = true;
    seedDemoProviders();
    m_codexVersion = "0.140.0";
    m_hasTest = true;
    m_lastTestOk = true;
    m_lastTestMsg = QString::fromUtf8("连接成功（42 个模型）");
    refreshAll();
    appendLog(QString::fromUtf8("演示模式已启用：界面显示的是内置示例数据，不会读写真实文件"));
}

void MainWindow::setRootDir(const QString &dir)
{
    m_root = normalizeDir(dir);
    saveRootSetting(m_root);
    reloadProviders();
    m_codexVersion = isPortableLoaded() ? detectCodexVersion() : QString();
    m_hasTest = false;
    appendLog(QString::fromUtf8("载入便携包目录：%1").arg(m_root));
    refreshAll();
    if (isPortableLoaded())
        statusBar()->showMessage(QString::fromUtf8("已载入便携包：%1").arg(m_root));
    else
        statusBar()->showMessage(QString::fromUtf8("该目录不像 CodexPortable 便携包（缺少 codex.exe / CodexPortable.bat）"));
}

/* ============================================================
 *  界面刷新
 * ============================================================ */
void MainWindow::updateHeaderPill()
{
    if (m_demo)
        m_headerPill->setText(QString::fromUtf8("演示模式"));
    else if (isPortableLoaded())
        m_headerPill->setText(QString::fromUtf8("便携包：已载入"));
    else
        m_headerPill->setText(QString::fromUtf8("便携包：未载入"));
}

void MainWindow::refreshAll()
{
    updateHeaderPill();
    refreshOverview();
    refreshProviderTable();
    refreshRunPage();
    refreshBindPage();
    runDiagnose(false);
}

void MainWindow::refreshOverview()
{
    const CodexProvider *cur = currentProvider();

    if (cur) {
        m_ovProviderVal->setText(cur->name.isEmpty() ? QString::fromUtf8("未命名") : cur->name);
        m_ovProviderSub->setText(cur->baseUrl.isEmpty() ? QString::fromUtf8("（未填写 Base URL）") : cur->baseUrl);
        m_ovModelVal->setText(cur->model.isEmpty() ? QString::fromUtf8("（未指定）") : cur->model);
        m_ovModelSub->setText(cur->effort.isEmpty()
                                  ? QString::fromUtf8("model_reasoning_effort 未设置")
                                  : QString::fromUtf8("推理强度：%1").arg(cur->effort));
    } else {
        m_ovProviderVal->setText(QString::fromUtf8("未配置"));
        m_ovProviderSub->setText(QString::fromUtf8("在「API 配置」页添加供应商"));
        m_ovModelVal->setText(QString::fromUtf8("—"));
        m_ovModelSub->setText(QString());
    }

    if (m_hasTest) {
        m_ovTestVal->setText(m_lastTestOk ? QString::fromUtf8("通过") : QString::fromUtf8("失败"));
        m_ovTestVal->setStyleSheet(m_lastTestOk ? "color:#1b7f4b;" : "color:#b3261e;");
        m_ovTestSub->setText(m_lastTestMsg);
    } else {
        m_ovTestVal->setText(QString::fromUtf8("未测试"));
        m_ovTestVal->setStyleSheet("color:#0f2f44;");
        m_ovTestSub->setText(QString::fromUtf8("点上方「测试当前连接」"));
    }

    if (m_demo) {
        m_ovPkgVal->setText(QString::fromUtf8("演示模式"));
        m_ovPkgSub->setText(QString::fromUtf8("示例数据，未读写真实便携包"));
    } else if (isPortableLoaded()) {
        m_ovPkgVal->setText(QString::fromUtf8("已载入"));
        m_ovPkgSub->setText(m_codexVersion.isEmpty()
                                ? QString::fromUtf8("codex.exe 存在")
                                : QString::fromUtf8("codex.exe %1").arg(m_codexVersion));
    } else {
        m_ovPkgVal->setText(QString::fromUtf8("未选择"));
        m_ovPkgSub->setText(QString::fromUtf8("到「运行与诊断」选择 CodexPortable 文件夹"));
    }

    const bool canRun = m_demo || isPortableLoaded();
    m_btnOvTest->setEnabled(cur != nullptr);
    m_btnOvLaunch->setEnabled(canRun);
    m_btnOvCcs->setEnabled(canRun);
    m_btnOvOpenDir->setEnabled(true);
}

void MainWindow::refreshProviderTable()
{
    QTableWidget *tables[2] = { m_ovTable, m_tblProviders };
    for (int k = 0; k < 2; ++k) {
        QTableWidget *t = tables[k];
        if (!t)
            continue;
        t->clearSpans();
        t->setRowCount(m_providers.size());
        int activeRow = -1;
        for (int i = 0; i < m_providers.size(); ++i) {
            const CodexProvider &p = m_providers.at(i);
            const bool act = p.active;
            if (act)
                activeRow = i;
            QTableWidgetItem *c0 = makeItem(act ? QString::fromUtf8("● 当前") : QString(), Qt::AlignCenter);
            if (act) {
                c0->setForeground(QBrush(QColor("#1b7f4b")));
                QFont f = c0->font();
                f.setBold(true);
                c0->setFont(f);
            }
            t->setItem(i, 0, c0);
            t->setItem(i, 1, makeItem(p.name));
            t->setItem(i, 2, makeItem(p.baseUrl));
            t->setItem(i, 3, makeItem(p.model.isEmpty() ? QString::fromUtf8("（默认）") : p.model));
        }
        if (activeRow >= 0)
            t->selectRow(activeRow);
    }
}

void MainWindow::refreshRunPage()
{
    if (m_edRoot)
        m_edRoot->setText(m_demo ? QString() : m_root);

    if (m_demo) {
        m_lblRootHint->setText(QString::fromUtf8("演示模式：按钮只写操作记录，不会真的启动进程。"));
    } else if (m_root.isEmpty()) {
        m_lblRootHint->setText(QString::fromUtf8("尚未选择便携包目录。可以选择 CodexPortable-windows-x64 文件夹，或点「自动检测」查找。"));
    } else {
        QStringList parts;
        parts << QString::fromUtf8("目录存在：%1").arg(QDir(m_root).exists() ? QString::fromUtf8("是") : QString::fromUtf8("否"));
        parts << QString::fromUtf8("codex.exe：%1").arg(QFileInfo::exists(codexExePath()) ? QString::fromUtf8("找到") : QString::fromUtf8("未找到"));
        parts << QString::fromUtf8("cc-switch.exe：%1").arg(QFileInfo::exists(ccsExePath()) ? QString::fromUtf8("找到") : QString::fromUtf8("未找到"));
        parts << QString::fromUtf8("CodexPortable.bat：%1").arg(QFileInfo::exists(batPath()) ? QString::fromUtf8("找到") : QString::fromUtf8("未找到"));
        m_lblRootHint->setText(parts.join(QString::fromUtf8("    ")));
    }

    const bool canRun = m_demo || isPortableLoaded();
    m_btnLaunch->setEnabled(canRun);
    m_btnCcs->setEnabled(canRun);
    m_btnVersion->setEnabled(canRun);
    m_btnOpenData->setEnabled(true);
    m_btnDiag->setEnabled(true);
}

void MainWindow::refreshBindPage()
{
    if (m_demo) {
        m_lblLock1->setText(QString::fromUtf8("演示：不存在"));
        m_lblLock2->setText(QString::fromUtf8("演示：不存在"));
        m_lblBindResult->setText(QString::fromUtf8("演示模式不校验"));
        m_btnBindCheck->setEnabled(false);
        m_btnUnbind->setEnabled(false);
        return;
    }

    const bool loaded = isPortableLoaded();
    m_btnBindCheck->setEnabled(loaded && QFileInfo::exists(bindingScriptPath()));
    m_btnUnbind->setEnabled(loaded);

    if (!loaded) {
        m_lblLock1->setText(QString::fromUtf8("—（未载入便携包）"));
        m_lblLock2->setText(QString::fromUtf8("—（未载入便携包）"));
        m_lblBindResult->setText(QString::fromUtf8("—"));
        return;
    }

    const QString lock1 = m_root + "/data/.lock";
    const QString lock2 = m_root + "/data/.cc-switch/.bind";
    auto describe = [](const QString &path) -> QString {
        QFileInfo fi(path);
        if (!fi.exists())
            return QString::fromUtf8("不存在");
        QFile f(path);
        QString content;
        if (f.open(QIODevice::ReadOnly)) {
            content = QString::fromUtf8(f.read(64)).trimmed();
            f.close();
        }
        QString brief = content.left(16) + (content.size() > 16 ? QString::fromUtf8("…") : QString());
        return QString::fromUtf8("存在（%1 字节，哈希 %2）").arg(fi.size()).arg(brief);
    };
    m_lblLock1->setText(describe(lock1));
    m_lblLock2->setText(describe(lock2));
    m_lblBindResult->setText(QString::fromUtf8("未校验（点击下方「校验当前盘是否匹配」）"));
    m_lblBindResult->setStyleSheet(QString());
}

/* ============================================================
 *  API 配置页交互
 * ============================================================ */
void MainWindow::onShowKeyToggled(bool on)
{
    m_edKey->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
}

void MainWindow::fillFormFromPreset(int index)
{
    const QVector<ProviderPreset> &presets = codexPresets();
    if (index < 0 || index >= presets.size())
        return;
    const ProviderPreset &p = presets.at(index);

    m_edName->setText(p.name);
    m_edBase->setText(p.baseUrl);

    m_cbModel->blockSignals(true);
    m_cbModel->clear();
    m_cbModel->addItems(p.models);
    m_cbModel->setEditText(p.models.isEmpty() ? QString() : p.models.first());
    m_cbModel->blockSignals(false);

    m_cbEffort->setCurrentIndex(0);
    m_edKey->clear();
    m_edKey->setPlaceholderText(p.keyHint.isEmpty() ? QString::fromUtf8("粘贴 API Key") : p.keyHint);
    m_lblPresetNote->setText(p.note);

    clearTestResult();
}

void MainWindow::loadProviderIntoForm(const CodexProvider &p)
{
    m_edName->setText(p.name);
    m_edBase->setText(p.baseUrl);
    m_edKey->setText(p.apiKey);
    m_cbModel->setEditText(p.model);
    int ei = m_cbEffort->findData(p.effort);
    m_cbEffort->setCurrentIndex(ei >= 0 ? ei : 0);
    m_lblSaveMsg->setText(QString::fromUtf8("已从列表中载入「%1」到表单，可修改后再次保存").arg(p.name));
    m_lblSaveMsg->setStyleSheet("color:#51677a;");
}

void MainWindow::onPresetChanged(int index)
{
    fillFormFromPreset(index);
}

void MainWindow::clearTestResult()
{
    m_hasTest = false;
    m_lblTestResult->setText(QString::fromUtf8("尚未测试"));
    m_lblTestResult->setStyleSheet("color:#64748b;");
    refreshOverview();
}

void MainWindow::setTestResult(bool ok, const QString &text)
{
    m_hasTest = true;
    m_lastTestOk = ok;
    m_lastTestMsg = text;
    m_lblTestResult->setText((ok ? QString::fromUtf8("✓ ") : QString::fromUtf8("✗ ")) + text);
    m_lblTestResult->setStyleSheet(ok ? "color:#1b7f4b; font-weight:bold;"
                                      : "color:#b3261e; font-weight:bold;");
    refreshOverview();
}

bool MainWindow::testConnection(const QString &baseUrl, const QString &apiKey, QString *message)
{
    QString base = baseUrl.trimmed();
    while (base.endsWith('/'))
        base.chop(1);
    const QString key = apiKey.trimmed();
    if (base.isEmpty() || key.isEmpty()) {
        *message = QString::fromUtf8("缺少 Base URL 或 API Key");
        return false;
    }

    QList<QPair<QByteArray, QByteArray> > headers;
    headers << qMakePair(QByteArray("authorization"), QByteArray("Bearer ") + key.toUtf8())
            << qMakePair(QByteArray("content-type"), QByteArray("application/json"))
            << qMakePair(QByteArray("user-agent"), QByteArray("CodexStudio/1.0"));

    const HttpReply rep = httpRequest("GET", base + "/models", headers, QByteArray(), 15000);
    if (!rep.ok) {
        *message = QString::fromUtf8("无法连接：%1").arg(rep.error);
        return false;
    }
    if (rep.status >= 200 && rep.status < 300) {
        QString count;
        const QJsonDocument doc = QJsonDocument::fromJson(rep.body.toUtf8());
        if (doc.isObject() && doc.object().value("data").isArray())
            count = QString::fromUtf8("（%1 个模型）").arg(doc.object().value("data").toArray().size());
        *message = QString::fromUtf8("连接成功%1（HTTP %2）").arg(count).arg(rep.status);
        return true;
    }
    if (rep.status == 401 || rep.status == 403) {
        *message = QString::fromUtf8("API Key 无效或无权限（HTTP %1）").arg(rep.status);
        return false;
    }
    if (rep.status == 400 || rep.status == 404) {
        *message = QString::fromUtf8("端点可达（HTTP %1）").arg(rep.status);
        return true;
    }
    *message = QString::fromUtf8("HTTP %1：%2").arg(rep.status).arg(rep.body.simplified().left(140));
    return false;
}

void MainWindow::onTestClicked()
{
    const QString base = m_edBase->text().trimmed();
    const QString key = m_edKey->text().trimmed();
    if (base.isEmpty() || key.isEmpty()) {
        setTestResult(false, QString::fromUtf8("请先填写 Base URL 和 API Key"));
        return;
    }

    m_lblTestResult->setText(QString::fromUtf8("正在测试，请稍候…"));
    m_lblTestResult->setStyleSheet("color:#51677a;");
    QApplication::setOverrideCursor(Qt::BusyCursor);
    QCoreApplication::processEvents();

    QString msg;
    const bool ok = testConnection(base, key, &msg);

    QApplication::restoreOverrideCursor();
    setTestResult(ok, msg);
    appendLog(QString::fromUtf8("测试连接 [%1]：%2").arg(m_edName->text(), msg));
    statusBar()->showMessage(msg);
}

void MainWindow::onSaveClicked()
{
    const QString name = m_edName->text().trimmed();
    const QString base = m_edBase->text().trimmed();
    const QString key  = m_edKey->text().trimmed();
    const QString model = m_cbModel->currentText().trimmed();
    const QString effort = m_cbEffort->currentData().toString();

    if (name.isEmpty()) {
        m_lblSaveMsg->setText(QString::fromUtf8("✗ 显示名称不能为空"));
        m_lblSaveMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    if (base.isEmpty() || key.isEmpty()) {
        m_lblSaveMsg->setText(QString::fromUtf8("✗ Base URL 和 API Key 不能为空"));
        m_lblSaveMsg->setStyleSheet("color:#b3261e;");
        return;
    }

    CodexProvider p;
    p.name = name;
    p.baseUrl = base;
    while (p.baseUrl.endsWith('/'))
        p.baseUrl.chop(1);
    p.apiKey = key;
    p.model = model;
    p.effort = effort;
    p.active = true;

    if (m_demo) {
        for (int i = 0; i < m_providers.size(); ++i)
            m_providers[i].active = false;
        p.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        m_providers.append(p);
        refreshAll();
        m_lblSaveMsg->setText(QString::fromUtf8("（演示模式）已加入列表，未写磁盘"));
        m_lblSaveMsg->setStyleSheet("color:#51677a;");
        return;
    }

    QString err;
    bool ok = false;
    QString target;
    for (int i = 0; i < m_providers.size(); ++i) {
        if (m_providers.at(i).name == name)
            p.id = m_providers.at(i).id;
    }

    if (isPortableLoaded()) {
        ok = saveProviderToDb(p, &err);
        target = QString::fromUtf8("便携包 cc-switch.db");
        if (ok) {
            QString nerr;
            if (writeCodexNativeFiles(p, &nerr)) {
                target += QString::fromUtf8(" + data/.codex/auth.json + config.toml");
            } else {
                target += QString::fromUtf8("（原生配置写入失败：%1）").arg(nerr);
            }
        }
    } else {
        ok = saveProviderToJson(p, &err);
        target = QString::fromUtf8("本机 codex_studio_data/providers.json");
    }

    if (!ok) {
        m_lblSaveMsg->setText(QString::fromUtf8("✗ 保存失败：%1").arg(err));
        m_lblSaveMsg->setStyleSheet("color:#b3261e;");
        return;
    }

    reloadProviders();
    refreshAll();
    m_lblSaveMsg->setText(QString::fromUtf8("✓ 已保存并设为当前：%1（写入 %2）").arg(name, target));
    m_lblSaveMsg->setStyleSheet("color:#1b7f4b;");
    appendLog(QString::fromUtf8("保存供应商「%1」→ %2").arg(name, target));
    statusBar()->showMessage(QString::fromUtf8("已保存供应商：%1").arg(name));
}

void MainWindow::onClearClicked()
{
    if (m_cbPreset->currentIndex() == 0)
        fillFormFromPreset(0);
    else
        m_cbPreset->setCurrentIndex(0);
    m_edKey->clear();
    m_lblSaveMsg->clear();
    clearTestResult();
}

void MainWindow::onActivateClicked()
{
    const int row = m_tblProviders->currentRow();
    if (row < 0 || row >= m_providers.size()) {
        m_lblSaveMsg->setText(QString::fromUtf8("请先在列表中选择一个供应商"));
        m_lblSaveMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    const CodexProvider &p = m_providers.at(row);
    if (p.active)
        return;
    if (m_demo) {
        for (int i = 0; i < m_providers.size(); ++i)
            m_providers[i].active = (i == row);
        refreshAll();
        return;
    }

    QString err;
    bool ok = false;
    if (isPortableLoaded() && QFileInfo::exists(portableDbPath()))
        ok = setActiveInDb(p.id, &err);
    else
        ok = setActiveInJson(p.id, &err);

    if (!ok) {
        m_lblSaveMsg->setText(QString::fromUtf8("✗ 切换失败：%1").arg(err));
        m_lblSaveMsg->setStyleSheet("color:#b3261e;");
        return;
    }

    /* 便携包模式下顺便同步 auth.json + config.toml，保证 Codex 直接读到新配置 */
    if (isPortableLoaded() && p.id != QLatin1String("native")) {
        QString nerr;
        if (!writeCodexNativeFiles(p, &nerr)) {
            m_lblSaveMsg->setText(QString::fromUtf8("✓ 已切换，但原生配置同步失败：%1").arg(nerr));
            m_lblSaveMsg->setStyleSheet("color:#b26a00;");
            reloadProviders();
            refreshAll();
            return;
        }
    }

    reloadProviders();
    refreshAll();
    m_lblSaveMsg->setText(QString::fromUtf8("✓ 已切换到「%1」").arg(p.name));
    m_lblSaveMsg->setStyleSheet("color:#1b7f4b;");
    appendLog(QString::fromUtf8("切换当前供应商：%1").arg(p.name));
}

void MainWindow::onDeleteClicked()
{
    const int row = m_tblProviders->currentRow();
    if (row < 0 || row >= m_providers.size()) {
        m_lblSaveMsg->setText(QString::fromUtf8("请先在列表中选择一个供应商"));
        m_lblSaveMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    const CodexProvider p = m_providers.at(row);
    if (!m_demo) {
        const auto ans = QMessageBox::question(this, QString::fromUtf8("删除供应商"),
                                               QString::fromUtf8("确定删除供应商「%1」吗？").arg(p.name));
        if (ans != QMessageBox::Yes)
            return;
    }
    if (m_demo) {
        m_providers.removeAt(row);
        if (!m_providers.isEmpty() && currentProvider() == nullptr)
            m_providers[0].active = true;
        refreshAll();
        return;
    }

    QString err;
    const bool useDb = isPortableLoaded() && QFileInfo::exists(portableDbPath());
    const bool ok = useDb ? deleteInDb(p.id, &err) : deleteInJson(p.id, &err);
    if (!ok) {
        m_lblSaveMsg->setText(QString::fromUtf8("✗ 删除失败：%1").arg(err));
        m_lblSaveMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    reloadProviders();
    refreshAll();
    m_lblSaveMsg->setText(QString::fromUtf8("✓ 已删除「%1」").arg(p.name));
    m_lblSaveMsg->setStyleSheet("color:#51677a;");
    appendLog(QString::fromUtf8("删除供应商：%1").arg(p.name));
}

void MainWindow::onQuickTest()
{
    const CodexProvider *cur = currentProvider();
    if (!cur) {
        statusBar()->showMessage(QString::fromUtf8("还没有当前供应商，请先到「API 配置」页添加"));
        return;
    }
    QApplication::setOverrideCursor(Qt::BusyCursor);
    QCoreApplication::processEvents();
    QString msg;
    const bool ok = testConnection(cur->baseUrl, cur->apiKey, &msg);
    QApplication::restoreOverrideCursor();
    setTestResult(ok, msg);
    appendLog(QString::fromUtf8("测试当前连接 [%1]：%2").arg(cur->name, msg));
    statusBar()->showMessage(msg);
}

/* ============================================================
 *  运行与诊断页交互
 * ============================================================ */
void MainWindow::launchConsoleBat(const QString &batFile)
{
    const QString dir = QFileInfo(batFile).absolutePath();
    if (!shellOpen(batFile, dir))
        appendLog(QString::fromUtf8("启动失败：%1").arg(batFile));
    else
        appendLog(QString::fromUtf8("已在新窗口启动：%1").arg(batFile));
}

void MainWindow::onBrowseRoot()
{
    QString start = m_root.isEmpty() ? QCoreApplication::applicationDirPath() : m_root;
    const QString dir = QFileDialog::getExistingDirectory(
        this, QString::fromUtf8("选择 CodexPortable-windows-x64 文件夹"), start);
    if (dir.isEmpty())
        return;
    m_edRoot->setText(QDir::toNativeSeparators(dir));
    onLoadRoot();
}

void MainWindow::onLoadRoot()
{
    const QString d = normalizeDir(m_edRoot->text());
    if (d.isEmpty()) {
        statusBar()->showMessage(QString::fromUtf8("请先输入或选择目录"));
        return;
    }
    if (!QDir(d).exists()) {
        QMessageBox::warning(this, QString::fromUtf8("目录不存在"),
                             QString::fromUtf8("找不到目录：\n%1").arg(d));
        return;
    }
    setRootDir(d);
}

void MainWindow::onAutoDetectRoot()
{
    QStringList cands;
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList names = QStringList() << "CodexPortable-windows-x64" << "CodexPortable";
    for (int n = 0; n < names.size(); ++n) {
        cands << appDir + "/" + names.at(n)
              << appDir + "/../" + names.at(n)
              << appDir + "/../../" + names.at(n)
              << appDir + "/../../../" + names.at(n)
              << appDir + "/../../../../" + names.at(n);
    }

    const QFileInfoList drives = QDir::drives();
    for (int i = 0; i < drives.size(); ++i) {
        const QString base = drives.at(i).absoluteFilePath();
        for (int n = 0; n < names.size(); ++n) {
            cands << base + names.at(n)
                  << base + QString::fromUtf8("四个智能体/") + names.at(n)
                  << base + QString::fromUtf8("aideploy/") + names.at(n);
        }
    }

    for (int i = 0; i < cands.size(); ++i) {
        const QString c = QDir::cleanPath(cands.at(i));
        if (QFileInfo::exists(c + "/bin/windows-x64/codex.exe")
            || QFileInfo::exists(c + "/CodexPortable.bat")) {
            setRootDir(c);
            return;
        }
    }
    appendLog(QString::fromUtf8("自动检测：常见位置没有找到 CodexPortable，请手动选择目录"));
    statusBar()->showMessage(QString::fromUtf8("没有自动找到便携包，请手动选择"));
}

QString MainWindow::detectCodexVersion()
{
    if (!QFileInfo::exists(codexExePath()))
        return QString();
    QProcess proc;
    proc.start(codexExePath(), QStringList() << "--version");
    if (!proc.waitForFinished(5000)) {
        proc.kill();
        return QString();
    }
    const QString out = QString::fromLocal8Bit(proc.readAllStandardOutput()).trimmed();
    const QString err = QString::fromLocal8Bit(proc.readAllStandardError()).trimmed();
    QString text = out.isEmpty() ? err : out;
    return text.section('\n', 0, 0).trimmed();
}

void MainWindow::onLaunchCodex()
{
    if (m_demo) {
        appendLog(QString::fromUtf8("（演示）启动 Codex CLI：会调用 CodexPortable.bat"));
        return;
    }
    if (!isPortableLoaded()) {
        appendLog(QString::fromUtf8("启动失败：还没有载入 CodexPortable 便携包"));
        return;
    }
    const QString target = QFileInfo::exists(batPath()) ? batPath() : codexExePath();
    launchConsoleBat(target);
}

void MainWindow::onLaunchCcs()
{
    if (m_demo) {
        appendLog(QString::fromUtf8("（演示）启动 CC Switch"));
        return;
    }
    if (!isPortableLoaded() || !QFileInfo::exists(ccsExePath())) {
        appendLog(QString::fromUtf8("未找到 bin/windows-x64/cc-switch.exe"));
        return;
    }
    if (shellOpen(ccsExePath(), QFileInfo(ccsExePath()).absolutePath()))
        appendLog(QString::fromUtf8("已启动 CC Switch"));
    else
        appendLog(QString::fromUtf8("启动 CC Switch 失败"));
}

void MainWindow::onCheckVersion()
{
    if (m_demo) {
        appendLog(QString::fromUtf8("（演示）codex.exe --version → codex-cli 0.140.0"));
        return;
    }
    const QString v = detectCodexVersion();
    if (v.isEmpty()) {
        appendLog(QString::fromUtf8("读取版本失败（codex.exe 不存在或无法运行）"));
        return;
    }
    m_codexVersion = v;
    appendLog(QString::fromUtf8("codex.exe --version → %1").arg(v));
    refreshOverview();
}

void MainWindow::onOpenDataDir()
{
    QString dir;
    if (isPortableLoaded())
        dir = m_root + "/data";
    else
        dir = studioDataDir();
    QDir().mkpath(dir);
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void MainWindow::onQuickOpenDir()
{
    onOpenDataDir();
}

void MainWindow::onQuickLaunch()
{
    onLaunchCodex();
}

void MainWindow::onQuickCcs()
{
    onLaunchCcs();
}

void MainWindow::appendLog(const QString &line)
{
    if (!m_log)
        return;
    const QString stamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    m_log->appendPlainText(QString::fromUtf8("[%1] %2").arg(stamp, line));
}

void MainWindow::runDiagnose(bool withLog)
{
    if (!m_tblDiag)
        return;

    struct Row { QString item; QString state; QString detail; QColor color; };
    QList<Row> rows;

    const QString green = "#1b7f4b", red = "#b3261e", gray = "#51677a";

    if (m_demo) {
        rows << Row{ QString::fromUtf8("便携包目录"), QString::fromUtf8("通过"),
                     QString::fromUtf8("D:\\CodexPortable-windows-x64（演示）"), QColor(green) };
        rows << Row{ QString::fromUtf8("codex.exe"), QString::fromUtf8("通过"),
                     QString::fromUtf8("bin\\windows-x64\\codex.exe"), QColor(green) };
        rows << Row{ QString::fromUtf8("codex 版本"), QString::fromUtf8("通过"),
                     QString::fromUtf8("codex-cli 0.140.0"), QColor(green) };
        rows << Row{ QString::fromUtf8("配置已就绪"), QString::fromUtf8("通过"),
                     QString::fromUtf8("当前供应商：DeepSeek"), QColor(green) };
        rows << Row{ QString::fromUtf8("auth.json / config.toml"), QString::fromUtf8("通过"),
                     QString::fromUtf8("data\\.codex\\auth.json（演示）"), QColor(green) };
        rows << Row{ QString::fromUtf8("绑定状态"), QString::fromUtf8("提示"),
                     QString::fromUtf8("未绑定（演示数据）"), QColor(gray) };
    } else {
        const bool loaded = isPortableLoaded();
        rows << Row{ QString::fromUtf8("便携包目录"), loaded ? QString::fromUtf8("通过") : QString::fromUtf8("未通过"),
                     loaded ? m_root : QString::fromUtf8("未选择有效的 CodexPortable 目录"),
                     QColor(loaded ? green : red) };
        {
            const bool ex = QFileInfo::exists(codexExePath());
            rows << Row{ QString::fromUtf8("codex.exe"), ex ? QString::fromUtf8("通过") : QString::fromUtf8("未通过"),
                         ex ? codexExePath() : QString::fromUtf8("缺少 bin/windows-x64/codex.exe"),
                         QColor(ex ? green : red) };
        }
        {
            const bool ex = QFileInfo::exists(ccsExePath());
            rows << Row{ QString::fromUtf8("cc-switch.exe"), ex ? QString::fromUtf8("通过") : QString::fromUtf8("提示"),
                         ex ? ccsExePath() : QString::fromUtf8("未找到（仅影响「启动 CC Switch」按钮）"),
                         QColor(ex ? green : gray) };
        }
        {
            const bool has = !m_codexVersion.isEmpty();
            rows << Row{ QString::fromUtf8("codex 版本"), has ? QString::fromUtf8("通过") : QString::fromUtf8("提示"),
                         has ? m_codexVersion : QString::fromUtf8("未检测到（点击「查看 codex 版本」）"),
                         QColor(has ? green : gray) };
        }
        {
            bool writable = false;
            QString detail;
            if (loaded) {
                const QString testFile = m_root + "/data/.studio_write_test";
                QDir().mkpath(m_root + "/data");
                QFile f(testFile);
                if (f.open(QIODevice::WriteOnly)) { f.write("x"); f.close(); f.remove(); writable = true; detail = m_root + "/data"; }
                else detail = f.errorString();
            } else {
                detail = QString::fromUtf8("未载入便携包，跳过");
            }
            rows << Row{ QString::fromUtf8("数据目录可写"),
                         loaded ? (writable ? QString::fromUtf8("通过") : QString::fromUtf8("未通过")) : QString::fromUtf8("提示"),
                         detail, QColor(loaded ? (writable ? green : red) : gray) };
        }
        {
            const CodexProvider *cur = currentProvider();
            rows << Row{ QString::fromUtf8("配置已就绪"), cur ? QString::fromUtf8("通过") : QString::fromUtf8("未通过"),
                         cur ? QString::fromUtf8("当前供应商：%1").arg(cur->name) : QString::fromUtf8("还没有设为当前的供应商"),
                         QColor(cur ? green : red) };
            const bool okKey = cur && cur->apiKey.trimmed().length() > 5;
            rows << Row{ QString::fromUtf8("API Key 已填"), okKey ? QString::fromUtf8("通过") : QString::fromUtf8("未通过"),
                         cur ? QString::fromUtf8("%1 字符").arg(cur->apiKey.trimmed().length()) : QString::fromUtf8("—"),
                         QColor(okKey ? green : red) };
        }
        {
            bool hasAuth = false;
            QString detail = QString::fromUtf8("未载入便携包或尚未写入");
            if (loaded) {
                hasAuth = QFileInfo::exists(authJsonPath());
                detail = hasAuth ? authJsonPath() : QString::fromUtf8("尚未生成 data\\.codex\\auth.json");
            }
            rows << Row{ QString::fromUtf8("auth.json / config.toml"),
                         hasAuth ? QString::fromUtf8("通过") : QString::fromUtf8("提示"),
                         detail, QColor(hasAuth ? green : gray) };
        }
        {
            const bool bound = loaded && QFileInfo::exists(m_root + "/data/.lock");
            rows << Row{ QString::fromUtf8("设备绑定"), QString::fromUtf8("提示"),
                         bound ? QString::fromUtf8("已绑定（存在 data\\.lock）")
                               : QString::fromUtf8("未绑定：首次运行 CodexPortable.bat 时自动创建"),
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

/* ============================================================
 *  设备绑定页交互
 * ============================================================ */
void MainWindow::onRefreshBinding()
{
    refreshBindPage();
}

void MainWindow::onCheckBinding()
{
    if (m_demo) {
        appendLog(QString::fromUtf8("（演示）校验当前盘绑定：跳过"));
        return;
    }
    if (!isPortableLoaded() || !QFileInfo::exists(bindingScriptPath())) {
        appendLog(QString::fromUtf8("无法校验：便携包或 lib/binding.ps1 不存在"));
        return;
    }
    const QString lock1 = m_root + "/data/.lock";
    QProcess p;
    QStringList args;
    args << "-NoProfile" << "-ExecutionPolicy" << "Bypass"
         << "-File" << QDir::toNativeSeparators(bindingScriptPath())
         << "-Mode" << "check"
         << "-PortableDir" << QDir::toNativeSeparators(m_root)
         << "-LockFile" << QDir::toNativeSeparators(lock1);
    p.start("powershell.exe", args);
    if (!p.waitForFinished(20000)) {
        p.kill();
        m_lblBindResult->setText(QString::fromUtf8("校验超时"));
        return;
    }
    const int code = p.exitCode();
    QString text;
    QString color;
    switch (code) {
    case 0: text = QString::fromUtf8("✓ 当前盘与绑定的 U 盘一致（哈希匹配）"); color = "#1b7f4b"; break;
    case 1: text = QString::fromUtf8("✗ 不匹配：当前盘不是当初绑定的那张盘，启动脚本会拒绝运行"); color = "#b3261e"; break;
    case 2: text = QString::fromUtf8("尚未绑定：data\\.lock 不存在，首次运行 CodexPortable.bat 时自动创建"); color = "#51677a"; break;
    case 3: text = QString::fromUtf8("无法读取当前卷指纹（binding.ps1 返回 3）"); color = "#b3261e"; break;
    default: text = QString::fromUtf8("校验失败（返回码 %1）").arg(code); color = "#b3261e"; break;
    }
    m_lblBindResult->setText(text);
    m_lblBindResult->setStyleSheet(QString("color:%1; font-weight:bold;").arg(color));
    appendLog(QString::fromUtf8("绑定校验：%1").arg(text));
}

void MainWindow::onUnbind()
{
    if (m_demo) {
        appendLog(QString::fromUtf8("（演示）解除绑定：跳过"));
        return;
    }
    if (!isPortableLoaded()) {
        appendLog(QString::fromUtf8("未载入便携包，无法解绑"));
        return;
    }
    const QString lock1 = m_root + "/data/.lock";
    const QString lock2 = m_root + "/data/.cc-switch/.bind";
    const auto ans = QMessageBox::question(
        this, QString::fromUtf8("解除设备绑定"),
        QString::fromUtf8("将删除以下两个锁文件（不会动 API 配置和会话数据）：\n%1\n%2\n\n继续吗？")
            .arg(QDir::toNativeSeparators(lock1), QDir::toNativeSeparators(lock2)));
    if (ans != QMessageBox::Yes)
        return;

    int removed = 0;
    if (QFileInfo::exists(lock1) && QFile::remove(lock1)) ++removed;
    if (QFileInfo::exists(lock2) && QFile::remove(lock2)) ++removed;

    refreshBindPage();
    appendLog(QString::fromUtf8("解除绑定：已删除 %1 个锁文件").arg(removed));
    statusBar()->showMessage(QString::fromUtf8("已解除绑定，删除了 %1 个锁文件").arg(removed));
}

} // namespace codex_page
