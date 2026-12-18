#include "hermes_page.h"
#include "runtime_control.h"
#include "hermes_httpwin.h"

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
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include <windows.h>
#include <shellapi.h>

namespace hermes_page {

/* ============================================================
 *  全局样式（与 ClaudeStudio / CodexStudio / OpenClawConsole 一致）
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
    "QLineEdit, QComboBox, QPlainTextEdit, QTextBrowser { background: #ffffff;"
    "    border: 1px solid #c7d3de; border-radius: 5px; padding: 4px 7px;"
    "    selection-background-color: #bcdcf3; selection-color: #0f2f44; }"
    "QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus { border: 1px solid #2380b5; }"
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
 *  供应商预设（来自 Hermes 自带 .env.example）
 * ============================================================ */
struct HermesPreset {
    QString id;          // config.yaml model.provider 的取值
    QString label;       // 界面上显示的名字
    QString baseUrl;     // 默认 Base URL
    QString keyEnv;      // 存放 API Key 的环境变量名
    QString baseEnv;     // 覆盖 Base URL 的环境变量名（可为空）
    QString docUrl;      // 申请 Key 的页面（仅提示）
};

static QList<HermesPreset> hermesPresets()
{
    QList<HermesPreset> l;
    l << HermesPreset{ "openrouter", "OpenRouter", "https://openrouter.ai/api/v1", "OPENROUTER_API_KEY", "", "https://openrouter.ai/keys" };
    l << HermesPreset{ "gemini", "Google Gemini", "https://generativelanguage.googleapis.com/v1beta/openai", "GEMINI_API_KEY", "GEMINI_BASE_URL", "https://aistudio.google.com/app/apikey" };
    l << HermesPreset{ "zai", "z.ai GLM（智谱）", "https://api.z.ai/api/paas/v4", "GLM_API_KEY", "GLM_BASE_URL", "https://open.bigmodel.cn" };
    l << HermesPreset{ "kimi-coding", "Kimi / Moonshot", "https://api.moonshot.cn/v1", "KIMI_API_KEY", "KIMI_BASE_URL", "https://platform.moonshot.cn" };
    l << HermesPreset{ "minimax", "MiniMax（国际）", "https://api.minimax.io/v1", "MINIMAX_API_KEY", "MINIMAX_BASE_URL", "https://www.minimax.io" };
    l << HermesPreset{ "minimax-cn", "MiniMax（中国）", "https://api.minimaxi.com/v1", "MINIMAX_CN_API_KEY", "MINIMAX_CN_BASE_URL", "https://platform.minimaxi.com" };
    l << HermesPreset{ "ollama-cloud", "Ollama Cloud", "https://ollama.com/v1", "OLLAMA_API_KEY", "OLLAMA_BASE_URL", "https://ollama.com/settings" };
    l << HermesPreset{ "xiaomi", "小米 MiMo", "https://api.xiaomimimo.com/v1", "XIAOMI_API_KEY", "XIAOMI_BASE_URL", "" };
    l << HermesPreset{ "custom", "自定义 / 本地（OpenAI 兼容）", "http://127.0.0.1:1234/v1", "OPENAI_API_KEY", "OPENAI_BASE_URL", "" };
    return l;
}

/* .env 页用的额外预设：只关心环境变量名与 Base URL */
struct EnvPreset {
    QString label;
    QString keyEnv;
    QString baseEnv;
    QString defaultBase;
};

static QList<EnvPreset> envPresets()
{
    QList<EnvPreset> l;
    l << EnvPreset{ "OpenRouter", "OPENROUTER_API_KEY", "", "https://openrouter.ai/api/v1" };
    l << EnvPreset{ "Google Gemini", "GEMINI_API_KEY", "GEMINI_BASE_URL", "https://generativelanguage.googleapis.com/v1beta/openai" };
    l << EnvPreset{ "Ollama Cloud", "OLLAMA_API_KEY", "OLLAMA_BASE_URL", "https://ollama.com/v1" };
    l << EnvPreset{ "z.ai GLM（智谱）", "GLM_API_KEY", "GLM_BASE_URL", "https://api.z.ai/api/paas/v4" };
    l << EnvPreset{ "Kimi / Moonshot", "KIMI_API_KEY", "KIMI_BASE_URL", "https://api.moonshot.cn/v1" };
    l << EnvPreset{ "MiniMax（国际）", "MINIMAX_API_KEY", "MINIMAX_BASE_URL", "https://api.minimax.io/v1" };
    l << EnvPreset{ "MiniMax（中国）", "MINIMAX_CN_API_KEY", "MINIMAX_CN_BASE_URL", "https://api.minimaxi.com/v1" };
    l << EnvPreset{ "Novita AI", "NOVITA_API_KEY", "NOVITA_BASE_URL", "https://api.novita.ai/openai/v1" };
    l << EnvPreset{ "Groq", "GROQ_API_KEY", "GROQ_BASE_URL", "https://api.groq.com/openai/v1" };
    l << EnvPreset{ "小米 MiMo", "XIAOMI_API_KEY", "XIAOMI_BASE_URL", "https://api.xiaomimimo.com/v1" };
    l << EnvPreset{ "自定义（手动填写变量名）", "", "", "" };
    return l;
}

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

static QString maskSecret(const QString &v)
{
    const QString k = v.trimmed();
    if (k.isEmpty())
        return QString::fromUtf8("（空）");
    if (k.size() <= 8)
        return QString(k.left(2)) + QString::fromUtf8("…") + QString(k.right(2));
    return k.left(4) + QString::fromUtf8("…") + k.right(4)
           + QString::fromUtf8("（%1 字符）").arg(k.size());
}

/* 是否属于敏感变量（界面上打码） */
static bool isSecretEnvKey(const QString &key)
{
    const QString k = key.toUpper();
    return k.contains("KEY") || k.contains("TOKEN") || k.contains("PASSWORD") || k.contains("SECRET");
}

/* YAML 双引号字符串转义 */
static QString yamlEscape(const QString &s)
{
    QString out = s;
    out.replace('\\', "\\\\");
    out.replace('"', "\\\"");
    out.replace('\n', "\\n");
    return out;
}

/* 去掉 YAML / .env 值两侧的引号 */
static QString stripQuotes(const QString &s)
{
    QString v = s.trimmed();
    if (v.size() >= 2 && ((v.startsWith('"') && v.endsWith('"')) || (v.startsWith('\'') && v.endsWith('\''))))
        return v.mid(1, v.size() - 2);
    return v;
}

static bool shellOpen(const QString &file, const QString &workDir = QString())
{
    return ::runtimeShellOpen("hermes", file, workDir) > 0;
}


/* ============================================================
 *  构造 / 析构
 * ============================================================ */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_demo(false), m_loaded(false), m_envShowValues(false),
      m_nav(nullptr), m_stack(nullptr), m_headerPill(nullptr),
      m_ovModelVal(nullptr), m_ovModelSub(nullptr),
      m_ovProviderVal(nullptr), m_ovProviderSub(nullptr),
      m_ovKeysVal(nullptr), m_ovKeysSub(nullptr),
      m_ovStatusVal(nullptr), m_ovStatusSub(nullptr),
      m_ovKeyTable(nullptr), m_btnOvRun(nullptr), m_btnOvDiag(nullptr),
      m_btnOvDocs(nullptr), m_btnOvFolder(nullptr),
      m_cbModelPreset(nullptr), m_lblModelPresetNote(nullptr),
      m_edDefaultModel(nullptr), m_cbProvider(nullptr), m_edBaseUrl(nullptr),
      m_edApiKey(nullptr), m_chkShowKey(nullptr), m_btnTestModel(nullptr),
      m_btnSaveModel(nullptr), m_btnReloadModel(nullptr),
      m_lblModelMsg(nullptr), m_lblModelTest(nullptr), m_previewModelBlock(nullptr),
      m_cbEnvPreset(nullptr), m_edEnvKeyName(nullptr), m_edEnvKeyValue(nullptr),
      m_edEnvBaseName(nullptr), m_edEnvBaseValue(nullptr), m_chkEnvShowKey(nullptr),
      m_btnEnvWrite(nullptr), m_btnEnvTest(nullptr), m_lblEnvFormMsg(nullptr),
      m_tblEnv(nullptr), m_chkEnvShowAll(nullptr), m_edEnvVarName(nullptr),
      m_edEnvVarValue(nullptr), m_btnEnvSet(nullptr), m_btnEnvDel(nullptr),
      m_lblEnvTableMsg(nullptr),
      m_edHome(nullptr), m_btnBrowseHome(nullptr), m_btnLoadHome(nullptr),
      m_btnAutoDetect(nullptr), m_edRuntime(nullptr), m_btnBrowseRuntime(nullptr),
      m_btnLoadRuntime(nullptr), m_lblRunHint(nullptr), m_btnRunHermes(nullptr),
      m_btnDoctor(nullptr), m_btnSetup(nullptr), m_btnDocs(nullptr),
      m_btnHomeFolder(nullptr), m_btnDiag(nullptr), m_tblDiag(nullptr), m_log(nullptr)
{
    setWindowTitle(QString::fromUtf8("Hermes Agent 配置上位机 —— HermesStudio"));
    resize(1180, 760);
    setMinimumSize(1040, 680);

    QDir().mkpath(studioDataDir());
    m_home = normalizeDir(loadSetting("hermes_home"));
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
    m_nav->addItem(QString::fromUtf8("模型配置"));
    m_nav->addItem(QString::fromUtf8("环境变量 (.env)"));
    m_nav->addItem(QString::fromUtf8("运行与诊断"));
    m_nav->addItem(QString::fromUtf8("关于"));
    m_nav->setFixedWidth(148);
    m_nav->setFocusPolicy(Qt::NoFocus);

    m_stack = new QStackedWidget(body);
    m_stack->addWidget(buildOverviewPage());
    m_stack->addWidget(buildModelPage());
    m_stack->addWidget(buildEnvPage());
    m_stack->addWidget(buildRunPage());
    m_stack->addWidget(buildAboutPage());

    bodyLay->addWidget(m_nav);
    bodyLay->addWidget(m_stack, 1);
    rootLay->addWidget(body, 1);

    connect(m_nav, &QListWidget::currentRowChanged, this, &MainWindow::onNavChanged);
    m_nav->setCurrentRow(0);
    statusBar()->showMessage(QString::fromUtf8("就绪"));

    loadAll();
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
    QLabel *title = new QLabel(QString::fromUtf8("Hermes Agent 配置上位机"), h);
    title->setObjectName("headerTitle");
    QLabel *sub = new QLabel(
        QString::fromUtf8("config.yaml 模型配置 · .env 密钥管理 · 连通测试 · 运行诊断"), h);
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
    row->addWidget(makeCard(page, QString::fromUtf8("默认模型"), &m_ovModelVal, &m_ovModelSub), 1);
    row->addWidget(makeCard(page, QString::fromUtf8("推理供应商"), &m_ovProviderVal, &m_ovProviderSub), 1);
    row->addWidget(makeCard(page, QString::fromUtf8(".env 里的密钥"), &m_ovKeysVal, &m_ovKeysSub), 1);
    row->addWidget(makeCard(page, QString::fromUtf8("配置状态"), &m_ovStatusVal, &m_ovStatusSub), 1);
    lay->addLayout(row);

    QFrame *act = new QFrame(page);
    act->setObjectName("card");
    QHBoxLayout *al = new QHBoxLayout(act);
    al->setContentsMargins(12, 8, 12, 8);
    al->setSpacing(8);
    QLabel *alTitle = new QLabel(QString::fromUtf8("快捷操作"), act);
    alTitle->setObjectName("cardTitle");
    m_btnOvRun = makeButton(QString::fromUtf8("启动 Hermes"), act, true);
    m_btnOvDiag = makeButton(QString::fromUtf8("重新诊断"), act);
    m_btnOvDocs = makeButton(QString::fromUtf8("打开官方文档"), act);
    m_btnOvFolder = makeButton(QString::fromUtf8("打开 HERMES_HOME"), act);
    al->addWidget(alTitle);
    al->addSpacing(8);
    al->addWidget(m_btnOvRun);
    al->addWidget(m_btnOvDiag);
    al->addWidget(m_btnOvDocs);
    al->addWidget(m_btnOvFolder);
    al->addStretch();
    lay->addWidget(act);

    QGroupBox *grp = new QGroupBox(QString::fromUtf8(".env 已配置的变量（密钥已打码）"), page);
    QVBoxLayout *gl = new QVBoxLayout(grp);
    gl->setContentsMargins(10, 16, 10, 10);
    gl->setSpacing(4);
    m_ovKeyTable = makeTable(QStringList()
                                 << QString::fromUtf8("变量名")
                                 << QString::fromUtf8("用途")
                                 << QString::fromUtf8("值"), grp);
    m_ovKeyTable->horizontalHeader()->setStretchLastSection(false);
    m_ovKeyTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_ovKeyTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_ovKeyTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    gl->addWidget(m_ovKeyTable);
    QLabel *hint = new QLabel(
        QString::fromUtf8("提示：本页只读；改模型到「模型配置」页，增删密钥到「环境变量 (.env)」页。"), grp);
    hint->setStyleSheet("color:#64748b; font-size:8.5pt;");
    gl->addWidget(hint);
    lay->addWidget(grp, 1);

    connect(m_btnOvRun, &QPushButton::clicked, this, &MainWindow::onRunHermes);
    connect(m_btnOvDiag, &QPushButton::clicked, this, [this]() { runDiagnose(true); });
    connect(m_btnOvDocs, &QPushButton::clicked, this, &MainWindow::onOpenDocs);
    connect(m_btnOvFolder, &QPushButton::clicked, this, &MainWindow::onOpenHomeFolder);
    return page;
}

QWidget *MainWindow::buildModelPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(8);

    QGroupBox *g1 = new QGroupBox(QString::fromUtf8("① 选择供应商模板（只填 provider 与 base_url，模型名请按需填写）"), page);
    QHBoxLayout *l1 = new QHBoxLayout(g1);
    l1->setContentsMargins(10, 16, 10, 8);
    l1->setSpacing(8);
    l1->addWidget(new QLabel(QString::fromUtf8("模板:"), g1));
    m_cbModelPreset = new QComboBox(g1);
    m_cbModelPreset->setMinimumWidth(240);
    const QList<HermesPreset> ps = hermesPresets();
    for (int i = 0; i < ps.size(); ++i)
        m_cbModelPreset->addItem(ps.at(i).label, ps.at(i).id);
    l1->addWidget(m_cbModelPreset);
    m_lblModelPresetNote = new QLabel(g1);
    m_lblModelPresetNote->setStyleSheet("color:#64748b; font-size:8.5pt;");
    m_lblModelPresetNote->setWordWrap(true);
    l1->addWidget(m_lblModelPresetNote, 1);
    lay->addWidget(g1);

    QGroupBox *g2 = new QGroupBox(QString::fromUtf8("② config.yaml 的 model 块"), page);
    QGridLayout *gl = new QGridLayout(g2);
    gl->setContentsMargins(10, 16, 10, 10);
    gl->setHorizontalSpacing(10);
    gl->setVerticalSpacing(8);

    gl->addWidget(new QLabel(QString::fromUtf8("默认模型 default:"), g2), 0, 0);
    m_edDefaultModel = new QLineEdit(g2);
    m_edDefaultModel->setPlaceholderText(QString::fromUtf8("例如 anthropic/claude-opus-4.6 或 deepseek-chat"));
    gl->addWidget(m_edDefaultModel, 0, 1, 1, 3);

    gl->addWidget(new QLabel(QString::fromUtf8("推理供应商 provider:"), g2), 1, 0);
    m_cbProvider = new QComboBox(g2);
    m_cbProvider->setEditable(true);
    m_cbProvider->addItems(QStringList()
                           << "auto" << "openrouter" << "gemini" << "zai" << "kimi-coding"
                           << "minimax" << "minimax-cn" << "ollama-cloud" << "xiaomi"
                           << "anthropic" << "nous" << "nous-api" << "openai-codex"
                           << "copilot" << "huggingface" << "nvidia" << "lmstudio" << "custom");
    gl->addWidget(m_cbProvider, 1, 1);

    gl->addWidget(new QLabel(QString::fromUtf8("Base URL:"), g2), 1, 2);
    m_edBaseUrl = new QLineEdit(g2);
    m_edBaseUrl->setPlaceholderText("https://openrouter.ai/api/v1");
    gl->addWidget(m_edBaseUrl, 1, 3);

    gl->addWidget(new QLabel(QString::fromUtf8("api_key（可选）:"), g2), 2, 0);
    QHBoxLayout *keyRow = new QHBoxLayout;
    keyRow->setSpacing(8);
    m_edApiKey = new QLineEdit(g2);
    m_edApiKey->setEchoMode(QLineEdit::Password);
    m_edApiKey->setPlaceholderText(QString::fromUtf8("一般留空，改在 .env 里配置对应的 *_API_KEY"));
    m_chkShowKey = new QCheckBox(QString::fromUtf8("显示"), g2);
    keyRow->addWidget(m_edApiKey, 1);
    keyRow->addWidget(m_chkShowKey);
    gl->addLayout(keyRow, 2, 1, 1, 3);

    QHBoxLayout *actRow = new QHBoxLayout;
    actRow->setSpacing(8);
    m_btnSaveModel = makeButton(QString::fromUtf8("保存到 config.yaml"), g2, true);
    m_btnReloadModel = makeButton(QString::fromUtf8("从文件重新读取"), g2);
    m_btnTestModel = makeButton(QString::fromUtf8("测试连接（GET /models）"), g2);
    m_lblModelTest = new QLabel(QString::fromUtf8("尚未测试"), g2);
    m_lblModelTest->setWordWrap(true);
    actRow->addWidget(m_btnSaveModel);
    actRow->addWidget(m_btnReloadModel);
    actRow->addWidget(m_btnTestModel);
    actRow->addSpacing(8);
    actRow->addWidget(m_lblModelTest, 1);
    gl->addLayout(actRow, 3, 0, 1, 4);

    m_lblModelMsg = new QLabel(g2);
    m_lblModelMsg->setWordWrap(true);
    gl->addWidget(m_lblModelMsg, 4, 0, 1, 4);

    gl->setColumnStretch(1, 1);
    gl->setColumnStretch(3, 1);
    lay->addWidget(g2);

    QGroupBox *g3 = new QGroupBox(QString::fromUtf8("③ 当前 config.yaml 中 model 块的原文（只读预览）"), page);
    QVBoxLayout *l3 = new QVBoxLayout(g3);
    l3->setContentsMargins(10, 16, 10, 10);
    m_previewModelBlock = new QPlainTextEdit(g3);
    m_previewModelBlock->setReadOnly(true);
    m_previewModelBlock->setMaximumHeight(120);
    l3->addWidget(m_previewModelBlock);
    lay->addWidget(g3, 1);

    connect(m_cbModelPreset, SIGNAL(currentIndexChanged(int)), this, SLOT(onPresetChanged(int)));
    connect(m_chkShowKey, &QCheckBox::toggled, this, &MainWindow::onShowModelKeyToggled);
    connect(m_btnSaveModel, &QPushButton::clicked, this, &MainWindow::onSaveModelConfig);
    connect(m_btnReloadModel, &QPushButton::clicked, this, &MainWindow::onLoadFromConfig);
    connect(m_btnTestModel, &QPushButton::clicked, this, &MainWindow::onTestModelConnection);
    return page;
}

QWidget *MainWindow::buildEnvPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(8);

    QGroupBox *g1 = new QGroupBox(QString::fromUtf8("① 供应商密钥快捷填写（写入 .env）"), page);
    QGridLayout *gl = new QGridLayout(g1);
    gl->setContentsMargins(10, 16, 10, 10);
    gl->setHorizontalSpacing(10);
    gl->setVerticalSpacing(8);

    gl->addWidget(new QLabel(QString::fromUtf8("供应商:"), g1), 0, 0);
    m_cbEnvPreset = new QComboBox(g1);
    const QList<EnvPreset> eps = envPresets();
    for (int i = 0; i < eps.size(); ++i)
        m_cbEnvPreset->addItem(eps.at(i).label, i);
    gl->addWidget(m_cbEnvPreset, 0, 1);

    gl->addWidget(new QLabel(QString::fromUtf8("API Key 变量名:"), g1), 0, 2);
    m_edEnvKeyName = new QLineEdit(g1);
    gl->addWidget(m_edEnvKeyName, 0, 3);

    gl->addWidget(new QLabel(QString::fromUtf8("API Key 值:"), g1), 1, 0);
    QHBoxLayout *kv = new QHBoxLayout;
    kv->setSpacing(8);
    m_edEnvKeyValue = new QLineEdit(g1);
    m_edEnvKeyValue->setEchoMode(QLineEdit::Password);
    m_edEnvKeyValue->setPlaceholderText(QString::fromUtf8("粘贴 API Key，例如 sk-or-v1-..."));
    m_chkEnvShowKey = new QCheckBox(QString::fromUtf8("显示"), g1);
    kv->addWidget(m_edEnvKeyValue, 1);
    kv->addWidget(m_chkEnvShowKey);
    gl->addLayout(kv, 1, 1, 1, 3);

    gl->addWidget(new QLabel(QString::fromUtf8("Base URL 变量名:"), g1), 2, 0);
    m_edEnvBaseName = new QLineEdit(g1);
    m_edEnvBaseName->setPlaceholderText(QString::fromUtf8("没有可留空，例如 GEMINI_BASE_URL"));
    gl->addWidget(m_edEnvBaseName, 2, 1);

    gl->addWidget(new QLabel(QString::fromUtf8("Base URL 值:"), g1), 2, 2);
    m_edEnvBaseValue = new QLineEdit(g1);
    gl->addWidget(m_edEnvBaseValue, 2, 3);

    QHBoxLayout *b1 = new QHBoxLayout;
    b1->setSpacing(8);
    m_btnEnvWrite = makeButton(QString::fromUtf8("写入 .env"), g1, true);
    m_btnEnvTest = makeButton(QString::fromUtf8("测试这个 Key"), g1);
    m_lblEnvFormMsg = new QLabel(g1);
    m_lblEnvFormMsg->setWordWrap(true);
    b1->addWidget(m_btnEnvWrite);
    b1->addWidget(m_btnEnvTest);
    b1->addSpacing(8);
    b1->addWidget(m_lblEnvFormMsg, 1);
    gl->addLayout(b1, 3, 0, 1, 4);

    gl->setColumnStretch(1, 1);
    gl->setColumnStretch(3, 1);
    lay->addWidget(g1);

    QGroupBox *g2 = new QGroupBox(QString::fromUtf8("② .env 全部变量（渠道令牌如 TELEGRAM_BOT_TOKEN、SLACK_BOT_TOKEN、EMAIL_* 也在这里维护）"), page);
    QVBoxLayout *v2 = new QVBoxLayout(g2);
    v2->setContentsMargins(10, 16, 10, 10);
    v2->setSpacing(6);

    QHBoxLayout *top = new QHBoxLayout;
    top->setSpacing(8);
    m_chkEnvShowAll = new QCheckBox(QString::fromUtf8("显示所有值（不打码）"), g2);
    m_lblEnvTableMsg = new QLabel(g2);
    m_lblEnvTableMsg->setStyleSheet("color:#51677a;");
    top->addWidget(m_chkEnvShowAll);
    top->addStretch();
    top->addWidget(m_lblEnvTableMsg);
    v2->addLayout(top);

    m_tblEnv = makeTable(QStringList()
                             << QString::fromUtf8("变量名")
                             << QString::fromUtf8("值")
                             << QString::fromUtf8("用途"), g2);
    m_tblEnv->horizontalHeader()->setStretchLastSection(false);
    m_tblEnv->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_tblEnv->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_tblEnv->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    v2->addWidget(m_tblEnv, 1);

    QHBoxLayout *editRow = new QHBoxLayout;
    editRow->setSpacing(8);
    editRow->addWidget(new QLabel(QString::fromUtf8("变量名:"), g2));
    m_edEnvVarName = new QLineEdit(g2);
    m_edEnvVarName->setPlaceholderText(QString::fromUtf8("例如 TELEGRAM_BOT_TOKEN"));
    editRow->addWidget(m_edEnvVarName, 1);
    editRow->addWidget(new QLabel(QString::fromUtf8("值:"), g2));
    m_edEnvVarValue = new QLineEdit(g2);
    m_edEnvVarValue->setPlaceholderText(QString::fromUtf8("选中表格某一行后这里会带出它的值"));
    editRow->addWidget(m_edEnvVarValue, 2);
    m_btnEnvSet = makeButton(QString::fromUtf8("添加 / 更新"), g2);
    m_btnEnvDel = makeButton(QString::fromUtf8("删除所选"), g2);
    editRow->addWidget(m_btnEnvSet);
    editRow->addWidget(m_btnEnvDel);
    v2->addLayout(editRow);
    lay->addWidget(g2, 1);

    connect(m_cbEnvPreset, SIGNAL(currentIndexChanged(int)), this, SLOT(onEnvPresetChanged(int)));
    connect(m_chkEnvShowKey, &QCheckBox::toggled, this, [this](bool on) {
        m_edEnvKeyValue->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
    });
    connect(m_btnEnvWrite, &QPushButton::clicked, this, &MainWindow::onEnvWriteProvider);
    connect(m_btnEnvTest, &QPushButton::clicked, this, &MainWindow::onEnvTestConnection);
    connect(m_tblEnv, &QTableWidget::currentCellChanged, this, [this](int row, int, int, int) {
        Q_UNUSED(row);
        onEnvRowChanged();
    });
    connect(m_btnEnvSet, &QPushButton::clicked, this, &MainWindow::onEnvAddOrUpdate);
    connect(m_btnEnvDel, &QPushButton::clicked, this, &MainWindow::onEnvDelete);
    connect(m_chkEnvShowAll, &QCheckBox::toggled, this, &MainWindow::onEnvShowValuesToggled);
    onEnvPresetChanged(0);
    return page;
}

QWidget *MainWindow::buildRunPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(8);

    QGroupBox *g1 = new QGroupBox(QString::fromUtf8("① 选择 HERMES_HOME 与运行时目录"), page);
    QGridLayout *gl = new QGridLayout(g1);
    gl->setContentsMargins(10, 16, 10, 10);
    gl->setHorizontalSpacing(8);
    gl->setVerticalSpacing(6);

    gl->addWidget(new QLabel(QString::fromUtf8("HERMES_HOME:"), g1), 0, 0);
    m_edHome = new QLineEdit(g1);
    m_edHome->setPlaceholderText(QString::fromUtf8("Hermes 数据目录，里面有 config.yaml 和 .env，例如 %USERPROFILE%\\.hermes"));
    m_btnBrowseHome = makeButton(QString::fromUtf8("浏览…"), g1);
    m_btnLoadHome = makeButton(QString::fromUtf8("载入"), g1, true);
    m_btnAutoDetect = makeButton(QString::fromUtf8("自动检测"), g1);
    gl->addWidget(m_edHome, 0, 1);
    gl->addWidget(m_btnBrowseHome, 0, 2);
    gl->addWidget(m_btnLoadHome, 0, 3);
    gl->addWidget(m_btnAutoDetect, 0, 4);

    gl->addWidget(new QLabel(QString::fromUtf8("运行时目录:"), g1), 1, 0);
    m_edRuntime = new QLineEdit(g1);
    m_edRuntime->setPlaceholderText(QString::fromUtf8("含 hermes.exe / hermes.bat / hermes.cmd 的目录（运行按钮用，配置编辑不需要）"));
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
    m_btnRunHermes = makeButton(QString::fromUtf8("启动 Hermes（新窗口）"), g2, true);
    m_btnDoctor = makeButton(QString::fromUtf8("hermes doctor"), g2);
    m_btnSetup = makeButton(QString::fromUtf8("hermes setup"), g2);
    m_btnDocs = makeButton(QString::fromUtf8("官方文档"), g2);
    m_btnHomeFolder = makeButton(QString::fromUtf8("打开 HERMES_HOME"), g2);
    m_btnDiag = makeButton(QString::fromUtf8("重新诊断"), g2);
    h2->addWidget(m_btnRunHermes);
    h2->addWidget(m_btnDoctor);
    h2->addWidget(m_btnSetup);
    h2->addWidget(m_btnDocs);
    h2->addWidget(m_btnHomeFolder);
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

    QGroupBox *g4 = new QGroupBox(QString::fromUtf8("④ 操作记录"), page);
    QVBoxLayout *v4 = new QVBoxLayout(g4);
    v4->setContentsMargins(10, 16, 10, 10);
    m_log = new QPlainTextEdit(g4);
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(500);
    v4->addWidget(m_log);
    lay->addWidget(g4, 2);

    connect(m_btnBrowseHome, &QPushButton::clicked, this, &MainWindow::onBrowseHome);
    connect(m_btnLoadHome, &QPushButton::clicked, this, &MainWindow::onLoadHome);
    connect(m_btnAutoDetect, &QPushButton::clicked, this, &MainWindow::onAutoDetect);
    connect(m_btnBrowseRuntime, &QPushButton::clicked, this, &MainWindow::onBrowseRuntime);
    connect(m_btnLoadRuntime, &QPushButton::clicked, this, &MainWindow::onLoadRuntime);
    connect(m_btnRunHermes, &QPushButton::clicked, this, &MainWindow::onRunHermes);
    connect(m_btnDoctor, &QPushButton::clicked, this, &MainWindow::onRunDoctor);
    connect(m_btnSetup, &QPushButton::clicked, this, &MainWindow::onRunSetup);
    connect(m_btnDocs, &QPushButton::clicked, this, &MainWindow::onOpenDocs);
    connect(m_btnHomeFolder, &QPushButton::clicked, this, &MainWindow::onOpenHomeFolder);
    connect(m_btnDiag, &QPushButton::clicked, this, &MainWindow::onRunDiagnose);
    connect(m_edHome, &QLineEdit::returnPressed, this, &MainWindow::onLoadHome);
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
        "<h2 style='color:#0b4d77'>Hermes Agent 配置上位机 · HermesStudio 1.0.0</h2>"
        "<p>Hermes Agent（Nous Research 开源，MIT）是一个可自托管的个人 AI 代理。"
        "它的配置只分成两处：<code>config.yaml</code> 里的 <code>model</code> 块"
        "（默认模型、provider、base_url），以及 <code>.env</code> 里各家供应商的 API Key 等环境变量。</p>"
        "<h3>页面说明</h3>"
        "<ul>"
        "<li><b>总览</b>：默认模型、推理供应商、.env 中已配置的密钥数量与配置状态。</li>"
        "<li><b>模型配置</b>：按 Hermes 自带 .env.example 内置 9 个供应商模板，"
        "修改 <code>model.default / provider / base_url</code>，按行精确改写 config.yaml，"
        "自动保留 context_length、max_tokens 等其它字段，并备份为 config.yaml.bak。</li>"
        "<li><b>环境变量 (.env)</b>：按供应商快捷写入 <code>*_API_KEY</code> 与 <code>*_BASE_URL</code>，"
        "也支持以「变量名 = 值」方式维护 TELEGRAM_BOT_TOKEN、SLACK_*、EMAIL_* 等渠道令牌；"
        "可对填写的 Key 直接发 GET {base_url}/models 测试连通性。</li>"
        "<li><b>运行与诊断</b>：选择 HERMES_HOME（默认 ~/.hermes），检查 config.yaml / .env / 密钥数量 / "
        "hermes 可执行文件 / uv / python，一键启动 hermes、hermes doctor、hermes setup。</li>"
        "</ul>"
        "<h3>环境</h3>"
        "<p>Qt 5.14.2 · MinGW 7.3 32 位 · C++11 · 仅依赖 Qt Core / Widgets 与系统库 winhttp（WinHTTP 做 HTTPS 测试）、shell32。<br>"
        "官方文档：https://hermes-agent.nousresearch.com/docs/</p>"));
    lay->addWidget(tb);
    return page;
}

/* ============================================================
 *  路径 / 设置
 * ============================================================ */
QString MainWindow::studioDataDir() const
{
    QString d = QCoreApplication::applicationDirPath() + "/hermes_studio_data";
    QDir().mkpath(d);
    return d;
}

QString MainWindow::configYamlPath() const
{
    return m_home + "/config.yaml";
}

QString MainWindow::envFilePath() const
{
    return m_home + "/.env";
}

QString MainWindow::runtimeExecutable() const
{
    if (m_runtimeDir.isEmpty())
        return QString();
    const QStringList names = QStringList() << "hermes.exe" << "hermes.bat" << "hermes.cmd"
                                            << "bin/hermes.exe" << "bin/hermes.bat" << "bin/hermes.cmd";
    for (int i = 0; i < names.size(); ++i) {
        const QString p = QDir::cleanPath(m_runtimeDir + "/" + names.at(i));
        if (QFileInfo::exists(p))
            return p;
    }
    return QString();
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

bool MainWindow::isLoaded() const
{
    return m_loaded;
}

/* ============================================================
 *  文件读写
 * ============================================================ */
bool MainWindow::readTextFile(const QString &path, QString *text, QString *err) const
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (err) *err = f.errorString();
        return false;
    }
    *text = QString::fromUtf8(f.readAll());
    f.close();
    return true;
}

bool MainWindow::writeTextFile(const QString &path, const QString &text, QString *err)
{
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
    f.write(text.toUtf8());
    if (!f.commit()) {
        if (err) *err = f.errorString();
        return false;
    }
    return true;
}

void MainWindow::loadEnv()
{
    m_env.clear();
    m_envOrder.clear();
    QString text;
    if (m_home.isEmpty() || !readTextFile(envFilePath(), &text, nullptr))
        return;
    const QStringList lines = text.split('\n');
    for (int i = 0; i < lines.size(); ++i) {
        QString l = lines.at(i);
        if (l.endsWith('\r'))
            l.chop(1);
        const QString t = l.trimmed();
        if (t.isEmpty() || t.startsWith('#'))
            continue;
        if (t.startsWith("export "))
            l = t.mid(7);
        const int eq = l.indexOf('=');
        if (eq <= 0)
            continue;
        QString key = l.left(eq).trimmed();
        QString val = stripQuotes(l.mid(eq + 1));
        if (key.isEmpty())
            continue;
        if (!m_envOrder.contains(key))
            m_envOrder << key;
        m_env[key] = val;
    }
}

bool MainWindow::writeEnvFile(QString *err)
{
    const QString path = envFilePath();
    QStringList outLines;
    QStringList written;

    /* 先保留原文件的注释与顺序，只替换/删除已有键 */
    QString old;
    if (readTextFile(path, &old, nullptr)) {
        const QStringList lines = old.split('\n');
        for (int i = 0; i < lines.size(); ++i) {
            QString l = lines.at(i);
            if (l.endsWith('\r'))
                l.chop(1);
            const QString t = l.trimmed();
            if (t.isEmpty() || t.startsWith('#')) {
                outLines << l;
                continue;
            }
            QString probe = t.startsWith("export ") ? t.mid(7) : t;
            const int eq = probe.indexOf('=');
            if (eq <= 0) {
                outLines << l;
                continue;
            }
            const QString key = probe.left(eq).trimmed();
            if (m_env.contains(key)) {
                if (!written.contains(key)) {
                    outLines << QString("%1=%2").arg(key, m_env.value(key));
                    written << key;
                }
                /* 同一键重复出现只保留第一处 */
            }
            /* 已删除的键直接丢弃该行 */
        }
    }

    /* 追加新增的键 */
    for (int i = 0; i < m_envOrder.size(); ++i) {
        const QString key = m_envOrder.at(i);
        if (written.contains(key))
            continue;
        outLines << QString("%1=%2").arg(key, m_env.value(key));
        written << key;
    }

    QString text = outLines.join("\n");
    if (!text.endsWith('\n'))
        text += "\n";
    return writeTextFile(path, text, err);
}

QString MainWindow::envValue(const QString &key) const
{
    return m_env.value(key);
}

/* ---- config.yaml 的 model 块 ---- */

static bool isTopLevelLine(const QString &line)
{
    if (line.isEmpty())
        return false;
    const QChar c = line.at(0);
    return !(c == ' ' || c == '\t' || c == '#');
}

bool MainWindow::loadConfigModel(QString *modelDefault, QString *provider, QString *baseUrl, QString *apiKey) const
{
    modelDefault->clear();
    provider->clear();
    baseUrl->clear();
    apiKey->clear();
    QString text;
    if (m_home.isEmpty() || !readTextFile(configYamlPath(), &text, nullptr))
        return false;

    const QStringList lines = text.split('\n');
    int start = -1;
    for (int i = 0; i < lines.size(); ++i) {
        QString l = lines.at(i);
        if (l.endsWith('\r'))
            l.chop(1);
        if (l.trimmed() == "model:" && !l.startsWith(' ') && !l.startsWith('\t')) {
            start = i;
            break;
        }
    }
    if (start < 0)
        return false;

    for (int i = start + 1; i < lines.size(); ++i) {
        QString l = lines.at(i);
        if (l.endsWith('\r'))
            l.chop(1);
        if (isTopLevelLine(l))
            break;
        const QString t = l.trimmed();
        if (t.isEmpty() || t.startsWith('#'))
            continue;
        const int colon = t.indexOf(':');
        if (colon <= 0)
            continue;
        const QString key = t.left(colon).trimmed();
        const QString val = stripQuotes(t.mid(colon + 1));
        if (key == "default" || key == "model")
            *modelDefault = val;
        else if (key == "provider")
            *provider = val;
        else if (key == "base_url")
            *baseUrl = val;
        else if (key == "api_key")
            *apiKey = val;
    }
    return true;
}

bool MainWindow::updateConfigModelBlock(const QString &modelDefault, const QString &provider,
                                        const QString &baseUrl, const QString &apiKey, QString *err)
{
    const QString path = configYamlPath();
    QString text;
    if (!readTextFile(path, &text, nullptr)) {
        /* 文件不存在：新建一个最小 config.yaml */
        text = QString::fromUtf8("# Hermes Agent CLI Configuration\n"
                                 "# 由 HermesStudio 创建\n\n");
    }

    QStringList lines = text.split('\n');
    for (int i = 0; i < lines.size(); ++i) {
        if (lines.at(i).endsWith('\r'))
            lines[i].chop(1);
    }
    /* split 后末尾多出一个空串，去掉方便处理 */
    if (!lines.isEmpty() && lines.last().isEmpty())
        lines.removeLast();

    int start = -1;
    for (int i = 0; i < lines.size(); ++i) {
        if (lines.at(i).trimmed() == "model:" && !lines.at(i).startsWith(' ') && !lines.at(i).startsWith('\t')) {
            start = i;
            break;
        }
    }

    const QString newDefault = QString("  default: \"%1\"").arg(yamlEscape(modelDefault));
    const QString newProvider = QString("  provider: \"%1\"").arg(yamlEscape(provider));
    const QString newBase = QString("  base_url: \"%1\"").arg(yamlEscape(baseUrl));
    const QString newKey = apiKey.trimmed().isEmpty()
                               ? QString()
                               : QString("  api_key: \"%1\"").arg(yamlEscape(apiKey.trimmed()));

    if (start < 0) {
        /* 没有 model 块：追加到文件末尾 */
        if (!lines.isEmpty() && !lines.last().trimmed().isEmpty())
            lines << QString();
        lines << "model:";
        lines << newDefault;
        lines << newProvider;
        lines << newBase;
        if (!newKey.isEmpty())
            lines << newKey;
        QString out = lines.join("\n");
        if (!out.endsWith('\n'))
            out += "\n";
        return writeTextFile(path, out, err);
    }

    int end = lines.size();
    for (int i = start + 1; i < lines.size(); ++i) {
        if (isTopLevelLine(lines.at(i))) {
            end = i;
            break;
        }
    }

    bool hasDefault = false, hasProvider = false, hasBase = false, hasKey = false;
    for (int i = start + 1; i < end; ++i) {
        const QString t = lines.at(i).trimmed();
        if (t.isEmpty() || t.startsWith('#'))
            continue;
        const int colon = t.indexOf(':');
        if (colon <= 0)
            continue;
        const QString key = t.left(colon).trimmed();
        if (key == "default" || key == "model") {
            lines[i] = newDefault;
            hasDefault = true;
        } else if (key == "provider") {
            lines[i] = newProvider;
            hasProvider = true;
        } else if (key == "base_url") {
            lines[i] = newBase;
            hasBase = true;
        } else if (key == "api_key") {
            lines[i] = newKey.isEmpty() ? QString( "  api_key: \"\"") : newKey;
            hasKey = true;
        }
    }

    /* 上面循环中给 lines[i] 赋新值会让 end 位置不再变化（改动都在区间内）；补充缺失的键插在 model: 之后 */
    int insertAt = start + 1;
    if (!hasDefault)
        lines.insert(insertAt++, newDefault);
    if (!hasProvider)
        lines.insert(insertAt++, newProvider);
    if (!hasBase)
        lines.insert(insertAt++, newBase);
    if (!hasKey && !newKey.isEmpty()) {
        /* 放到 base_url 行的下面，语义上更顺 */
        int basePos = -1;
        for (int i = start + 1; i < lines.size(); ++i) {
            if (lines.at(i) == newBase) {
                basePos = i;
                break;
            }
        }
        lines.insert(basePos >= 0 ? basePos + 1 : insertAt, newKey);
    }

    QString out = lines.join("\n");
    if (!out.endsWith('\n'))
        out += "\n";
    return writeTextFile(path, out, err);
}

QString MainWindow::extractModelBlock() const
{
    QString text;
    if (m_home.isEmpty() || !readTextFile(configYamlPath(), &text, nullptr)) {
        if (!m_loaded)
            return QString();
        /* 演示模式：用内存值拼一段预览 */
        QString s = "model:\n";
        s += QString("  default: \"%1\"\n").arg(m_cfgModel);
        s += QString("  provider: \"%1\"\n").arg(m_cfgProvider);
        s += QString("  base_url: \"%1\"\n").arg(m_cfgBaseUrl);
        if (!m_cfgApiKey.isEmpty())
            s += QString("  api_key: \"%1\"\n").arg(maskSecret(m_cfgApiKey));
        return s.trimmed();
    }

    QStringList lines = text.split('\n');
    int start = -1;
    for (int i = 0; i < lines.size(); ++i) {
        QString l = lines.at(i);
        if (l.endsWith('\r'))
            l.chop(1);
        if (l.trimmed() == "model:" && !l.startsWith(' ') && !l.startsWith('\t')) {
            start = i;
            break;
        }
    }
    if (start < 0)
        return QString::fromUtf8("（config.yaml 中没有 model: 块）");

    QStringList out;
    for (int i = start; i < lines.size(); ++i) {
        QString l = lines.at(i);
        if (l.endsWith('\r'))
            l.chop(1);
        if (i > start && isTopLevelLine(l))
            break;
        out << l;
    }
    /* 预览中把 api_key 打码 */
    for (int i = 0; i < out.size(); ++i) {
        const QString t = out.at(i).trimmed();
        if (t.startsWith("api_key:") || t.startsWith("api_key :")) {
            const QString v = stripQuotes(t.section(':', 1));
            if (!v.isEmpty())
                out[i] = QString("  api_key: \"%1\"").arg(maskSecret(v));
        }
    }
    return out.join('\n');
}

void MainWindow::loadAll()
{
    m_loaded = false;
    m_cfgModel.clear();
    m_cfgProvider.clear();
    m_cfgBaseUrl.clear();
    m_cfgApiKey.clear();
    m_env.clear();
    m_envOrder.clear();

    if (m_demo) {
        m_loaded = true;
        m_cfgModel = "anthropic/claude-opus-4.6";
        m_cfgProvider = "openrouter";
        m_cfgBaseUrl = "https://openrouter.ai/api/v1";
        m_cfgApiKey.clear();
        m_envOrder << "OPENROUTER_API_KEY" << "GROQ_API_KEY" << "TELEGRAM_BOT_TOKEN";
        m_env.insert("OPENROUTER_API_KEY", "sk-or-v1-demo000000000000000000000000000000000000");
        m_env.insert("GROQ_API_KEY", "gsk_demo0000000000000000000000000000000000");
        m_env.insert("TELEGRAM_BOT_TOKEN", "123456789:demo-token-xxxxxxxxxxxxxxxxxxxxx");
        return;
    }

    if (m_home.isEmpty())
        return;

    const bool hasCfg = QFileInfo::exists(configYamlPath());
    const bool hasEnv = QFileInfo::exists(envFilePath());
    if (!hasCfg && !hasEnv)
        return;

    m_loaded = true;
    loadConfigModel(&m_cfgModel, &m_cfgProvider, &m_cfgBaseUrl, &m_cfgApiKey);
    loadEnv();
}

void MainWindow::seedDemo()
{
    loadAll();
}

void MainWindow::enableDemoMode()
{
    m_demo = true;
    loadAll();
    loadAll();
    refreshAll();
    appendLog(QString::fromUtf8("演示模式已启用：界面显示的是内置示例数据，不会读写真实文件"));
}

void MainWindow::setHermesHome(const QString &dir)
{
    m_home = normalizeDir(dir);
    saveSetting("hermes_home", m_home);
    loadAll();
    refreshAll();
    if (m_loaded)
        statusBar()->showMessage(QString::fromUtf8("已载入 HERMES_HOME：%1").arg(QDir::toNativeSeparators(m_home)));
    else
        statusBar()->showMessage(QString::fromUtf8("该目录下没有找到 config.yaml 或 .env"));
    appendLog(QString::fromUtf8("设置 HERMES_HOME：%1").arg(QDir::toNativeSeparators(m_home)));
}

void MainWindow::setRuntimeDir(const QString &dir)
{
    m_runtimeDir = normalizeDir(dir);
    saveSetting("runtime_dir", m_runtimeDir);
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

/* ============================================================
 *  刷新
 * ============================================================ */
void MainWindow::refreshAll()
{
    refreshHeaderPill();
    refreshOverview();
    refreshModelPage();
    refreshEnvPage();
    refreshRunPage();
    runDiagnose(false);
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
    if (isLoaded()) {
        m_ovModelVal->setText(m_cfgModel.isEmpty() ? QString::fromUtf8("未设置") : m_cfgModel);
        m_ovModelSub->setText(QString::fromUtf8("config.yaml → model.default"));
        m_ovProviderVal->setText(m_cfgProvider.isEmpty() ? QString::fromUtf8("auto") : m_cfgProvider);
        m_ovProviderSub->setText(m_cfgBaseUrl.isEmpty() ? QString::fromUtf8("未设置 base_url") : m_cfgBaseUrl);
    } else {
        m_ovModelVal->setText(QString::fromUtf8("—"));
        m_ovModelSub->setText(QString::fromUtf8("未载入 config.yaml"));
        m_ovProviderVal->setText(QString::fromUtf8("—"));
        m_ovProviderSub->setText(QString::fromUtf8("未载入 config.yaml"));
    }

    int keyCount = 0, tokenCount = 0;
    for (int i = 0; i < m_envOrder.size(); ++i) {
        const QString k = m_envOrder.at(i);
        if (m_env.value(k).trimmed().isEmpty())
            continue;
        const QString u = k.toUpper();
        if (u.endsWith("_API_KEY") || u.endsWith("_KEY"))
            ++keyCount;
        else if (u.contains("TOKEN") || u.contains("PASSWORD"))
            ++tokenCount;
    }
    m_ovKeysVal->setText(QString::fromUtf8("%1 个").arg(m_env.size()));
    m_ovKeysSub->setText(QString::fromUtf8("%1 个模型 Key · %2 个渠道令牌").arg(keyCount).arg(tokenCount));

    if (!isLoaded()) {
        m_ovStatusVal->setText(QString::fromUtf8("未载入"));
        m_ovStatusVal->setStyleSheet("color:#64748b;");
        m_ovStatusSub->setText(QString::fromUtf8("到「运行与诊断」选择 HERMES_HOME"));
    } else {
        QStringList missing;
        if (!m_demo) {
            if (!QFileInfo::exists(configYamlPath())) missing << "config.yaml";
            if (!QFileInfo::exists(envFilePath())) missing << ".env";
        }
        if (missing.isEmpty()) {
            m_ovStatusVal->setText(QString::fromUtf8("就绪"));
            m_ovStatusVal->setStyleSheet("color:#1b7f4b;");
            m_ovStatusSub->setText(QDir::toNativeSeparators(m_home.isEmpty() ? QString::fromUtf8("演示数据") : m_home));
        } else {
            m_ovStatusVal->setText(QString::fromUtf8("缺少文件"));
            m_ovStatusVal->setStyleSheet("color:#b26a00;");
            m_ovStatusSub->setText(QString::fromUtf8("未找到：%1").arg(missing.join(", ")));
        }
    }

    /* 表格：变量名 / 用途 / 值 */
    auto purposeOf = [](const QString &key) -> QString {
        const QString u = key.toUpper();
        if (u == "OPENROUTER_API_KEY") return QString::fromUtf8("OpenRouter 模型 Key");
        if (u == "GEMINI_API_KEY" || u == "GOOGLE_API_KEY") return QString::fromUtf8("Google Gemini 模型 Key");
        if (u == "GLM_API_KEY") return QString::fromUtf8("z.ai / 智谱 GLM Key");
        if (u == "KIMI_API_KEY" || u == "KIMI_CN_API_KEY") return QString::fromUtf8("Kimi / Moonshot Key");
        if (u == "MINIMAX_API_KEY") return QString::fromUtf8("MiniMax 国际 Key");
        if (u == "MINIMAX_CN_API_KEY") return QString::fromUtf8("MiniMax 中国 Key");
        if (u == "OLLAMA_API_KEY") return QString::fromUtf8("Ollama Cloud Key");
        if (u == "NOVITA_API_KEY") return QString::fromUtf8("Novita AI Key");
        if (u == "GROQ_API_KEY") return QString::fromUtf8("Groq Key");
        if (u == "XIAOMI_API_KEY") return QString::fromUtf8("小米 MiMo Key");
        if (u == "TELEGRAM_BOT_TOKEN") return QString::fromUtf8("Telegram 机器人");
        if (u == "SLACK_BOT_TOKEN" || u == "SLACK_APP_TOKEN") return QString::fromUtf8("Slack 机器人");
        if (u.startsWith("EMAIL_")) return QString::fromUtf8("邮箱通道");
        if (u.endsWith("_BASE_URL")) return QString::fromUtf8("覆盖接口地址");
        return QString::fromUtf8("自定义变量");
    };

    m_ovKeyTable->setRowCount(m_envOrder.size());
    for (int i = 0; i < m_envOrder.size(); ++i) {
        const QString &k = m_envOrder.at(i);
        const QString &v = m_env.value(k);
        m_ovKeyTable->setItem(i, 0, makeItem(k));
        m_ovKeyTable->setItem(i, 1, makeItem(purposeOf(k)));
        m_ovKeyTable->setItem(i, 2, makeItem(isSecretEnvKey(k) ? maskSecret(v) : (v.isEmpty() ? QString::fromUtf8("（空）") : v)));
    }
}

void MainWindow::refreshModelPage()
{
    const bool editable = isLoaded();
    m_edDefaultModel->setEnabled(editable);
    m_cbProvider->setEnabled(editable);
    m_edBaseUrl->setEnabled(editable);
    m_edApiKey->setEnabled(editable);
    m_btnSaveModel->setEnabled(editable);
    m_btnReloadModel->setEnabled(editable);
    m_btnTestModel->setEnabled(editable);
    m_cbModelPreset->setEnabled(editable);

    if (editable) {
        m_edDefaultModel->setText(m_cfgModel);
        m_cbProvider->setEditText(m_cfgProvider.isEmpty() ? QString::fromLatin1("auto") : m_cfgProvider);
        m_edBaseUrl->setText(m_cfgBaseUrl);
        m_edApiKey->setText(m_cfgApiKey);
        if (m_lblModelMsg->text().startsWith(QString::fromUtf8("请先到"))) {
            m_lblModelMsg->clear();
            m_lblModelMsg->setStyleSheet(QString());
        }
    } else {
        m_edDefaultModel->clear();
        m_cbProvider->setEditText("auto");
        m_edBaseUrl->clear();
        m_edApiKey->clear();
        m_lblModelMsg->setText(QString::fromUtf8("请先到「运行与诊断」页选择 HERMES_HOME（包含 config.yaml 的目录）。"));
        m_lblModelMsg->setStyleSheet("color:#51677a;");
    }
    m_previewModelBlock->setPlainText(extractModelBlock());

    /* 备注文字 */
    onPresetChanged(m_cbModelPreset->currentIndex());
}

void MainWindow::refreshEnvPage()
{
    const bool editable = isLoaded();
    m_cbEnvPreset->setEnabled(editable);
    m_edEnvKeyName->setEnabled(editable);
    m_edEnvKeyValue->setEnabled(editable);
    m_edEnvBaseName->setEnabled(editable);
    m_edEnvBaseValue->setEnabled(editable);
    m_btnEnvWrite->setEnabled(editable);
    m_btnEnvTest->setEnabled(editable);
    m_edEnvVarName->setEnabled(editable);
    m_edEnvVarValue->setEnabled(editable);
    m_btnEnvSet->setEnabled(editable);
    m_btnEnvDel->setEnabled(editable);

    const bool showAll = m_chkEnvShowAll->isChecked();
    m_tblEnv->blockSignals(true);
    m_tblEnv->setRowCount(m_envOrder.size());
    for (int i = 0; i < m_envOrder.size(); ++i) {
        const QString &k = m_envOrder.at(i);
        const QString &v = m_env.value(k);
        m_tblEnv->setItem(i, 0, makeItem(k));
        QString shown = v;
        if (!showAll && isSecretEnvKey(k))
            shown = maskSecret(v);
        else if (shown.isEmpty())
            shown = QString::fromUtf8("（空）");
        m_tblEnv->setItem(i, 1, makeItem(shown));
        m_tblEnv->setItem(i, 2, makeItem(isSecretEnvKey(k) ? QString::fromUtf8("敏感（已打码）")
                                                            : QString::fromUtf8("普通变量")));
    }
    if (m_tblEnv->currentRow() < 0 && !m_envOrder.isEmpty())
        m_tblEnv->selectRow(0);
    m_tblEnv->blockSignals(false);

    m_lblEnvTableMsg->setText(QString::fromUtf8("共 %1 个变量 · 文件：%2")
                                  .arg(m_envOrder.size())
                                  .arg(m_demo ? QString::fromUtf8("（演示）") : QDir::toNativeSeparators(envFilePath())));
}

void MainWindow::refreshRunPage()
{
    if (!m_edHome)
        return;
    if (!m_edHome->hasFocus())
        m_edHome->setText(m_demo ? QString() : QDir::toNativeSeparators(m_home));
    if (!m_edRuntime->hasFocus())
        m_edRuntime->setText(m_demo ? QString() : QDir::toNativeSeparators(m_runtimeDir));

    if (m_demo) {
        m_lblRunHint->setText(QString::fromUtf8("演示模式：按钮只写操作记录，不会真的启动进程。"));
    } else if (m_home.isEmpty()) {
        m_lblRunHint->setText(QString::fromUtf8("尚未选择 HERMES_HOME。默认位置一般在 %USERPROFILE%\\.hermes，可点「自动检测」。"));
    } else {
        QStringList parts;
        parts << QString::fromUtf8("config.yaml：%1").arg(QFileInfo::exists(configYamlPath()) ? QString::fromUtf8("找到") : QString::fromUtf8("未找到"));
        parts << QString::fromUtf8(".env：%1").arg(QFileInfo::exists(envFilePath()) ? QString::fromUtf8("找到") : QString::fromUtf8("未找到"));
        if (!runtimeExecutable().isEmpty())
            parts << QString::fromUtf8("hermes：%1").arg(QDir::toNativeSeparators(runtimeExecutable()));
        else
            parts << QString::fromUtf8("运行时：未选择 hermes 可执行文件所在目录（只影响启动按钮）");
        m_lblRunHint->setText(parts.join(QString::fromUtf8("    ")));
    }

    const bool canRun = m_demo || !runtimeExecutable().isEmpty();
    m_btnRunHermes->setEnabled(canRun);
    m_btnDoctor->setEnabled(canRun);
    m_btnSetup->setEnabled(canRun);
    m_btnDocs->setEnabled(true);
    m_btnHomeFolder->setEnabled(true);
    m_btnDiag->setEnabled(true);
}

void MainWindow::appendLog(const QString &line)
{
    if (!m_log)
        return;
    const QString stamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    m_log->appendPlainText(QString::fromUtf8("[%1] %2").arg(stamp, line));
}

/* ============================================================
 *  模型配置页交互
 * ============================================================ */
void MainWindow::onNavChanged(int row)
{
    if (row >= 0 && row < m_stack->count())
        m_stack->setCurrentIndex(row);
    if (row == 3 && m_edHome) {
        m_edHome->setText(m_demo ? QString() : QDir::toNativeSeparators(m_home));
        m_edRuntime->setText(m_demo ? QString() : QDir::toNativeSeparators(m_runtimeDir));
    }
}

void MainWindow::onPresetChanged(int index)
{
    const QList<HermesPreset> ps = hermesPresets();
    if (index < 0 || index >= ps.size())
        return;
    const HermesPreset &p = ps.at(index);
    if (m_lblModelPresetNote) {
        QString note = QString::fromUtf8("provider=%1  ·  base_url=%2  ·  密钥环境变量：%3%4")
                           .arg(p.id, p.baseUrl.isEmpty() ? QString::fromUtf8("（不填）") : p.baseUrl,
                                p.keyEnv.isEmpty() ? QString::fromUtf8("（无）") : p.keyEnv,
                                p.docUrl.isEmpty() ? QString() : QString::fromUtf8("  ·  申请：%1").arg(p.docUrl));
        m_lblModelPresetNote->setText(note);
    }
}

void MainWindow::onShowModelKeyToggled(bool on)
{
    m_edApiKey->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
}

void MainWindow::onLoadFromConfig()
{
    if (!isLoaded()) {
        m_lblModelMsg->setText(QString::fromUtf8("尚未载入 config.yaml"));
        m_lblModelMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    if (!m_demo)
        loadAll();
    refreshAll();
    m_lblModelMsg->setText(QString::fromUtf8("已从 config.yaml 重新读取"));
    m_lblModelMsg->setStyleSheet("color:#51677a;");
}

void MainWindow::onSaveModelConfig()
{
    if (!isLoaded()) {
        m_lblModelMsg->setText(QString::fromUtf8("请先选择 HERMES_HOME"));
        m_lblModelMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    const QString model = m_edDefaultModel->text().trimmed();
    const QString provider = m_cbProvider->currentText().trimmed();
    const QString base = m_edBaseUrl->text().trimmed();
    const QString key = m_edApiKey->text().trimmed();
    if (model.isEmpty()) {
        m_lblModelMsg->setText(QString::fromUtf8("✗ 默认模型不能为空"));
        m_lblModelMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    if (provider.isEmpty()) {
        m_lblModelMsg->setText(QString::fromUtf8("✗ 推理供应商不能为空（不确定就用 auto）"));
        m_lblModelMsg->setStyleSheet("color:#b3261e;");
        return;
    }

    if (m_demo) {
        m_cfgModel = model;
        m_cfgProvider = provider;
        m_cfgBaseUrl = base;
        m_cfgApiKey = key;
        refreshAll();
        m_lblModelMsg->setText(QString::fromUtf8("（演示模式）已更新内存里的 model 块，未写磁盘"));
        m_lblModelMsg->setStyleSheet("color:#51677a;");
        return;
    }

    QString err;
    if (!updateConfigModelBlock(model, provider, base, key, &err)) {
        m_lblModelMsg->setText(QString::fromUtf8("✗ 写回 config.yaml 失败：%1").arg(err));
        m_lblModelMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    loadAll();
    refreshAll();
    m_lblModelMsg->setText(QString::fromUtf8("✓ 已写回 config.yaml（原文件备份为 config.yaml.bak），"
                                             "其它字段保持不变"));
    m_lblModelMsg->setStyleSheet("color:#1b7f4b;");
    appendLog(QString::fromUtf8("保存 model 块：default=%1 provider=%2 base_url=%3").arg(model, provider, base));
}

void MainWindow::onTestModelConnection()
{
    const QString base = m_edBaseUrl->text().trimmed();
    QString key = m_edApiKey->text().trimmed();
    if (key.isEmpty()) {
        /* 表单里没填就去 .env 里按当前 provider 对应的预设找同名环境变量 */
        const QString prov = m_cbProvider->currentText().trimmed();
        const QList<HermesPreset> ps = hermesPresets();
        for (int i = 0; i < ps.size(); ++i) {
            if (ps.at(i).id == prov) {
                key = m_env.value(ps.at(i).keyEnv);
                if (key.isEmpty() && ps.at(i).id == "gemini")
                    key = m_env.value("GOOGLE_API_KEY");
                break;
            }
        }
    }
    if (base.isEmpty() || key.isEmpty()) {
        m_lblModelTest->setText(QString::fromUtf8("✗ 缺少 Base URL 或 API Key（可在 .env 页填写对应 Key）"));
        m_lblModelTest->setStyleSheet("color:#b3261e; font-weight:bold;");
        return;
    }

    m_lblModelTest->setText(QString::fromUtf8("正在测试，请稍候…"));
    m_lblModelTest->setStyleSheet("color:#51677a;");
    QApplication::setOverrideCursor(Qt::BusyCursor);
    QCoreApplication::processEvents();

    QString baseTrim = base;
    while (baseTrim.endsWith('/'))
        baseTrim.chop(1);
    QList<QPair<QByteArray, QByteArray> > headers;
    headers << qMakePair(QByteArray("authorization"), QByteArray("Bearer ") + key.toUtf8())
            << qMakePair(QByteArray("user-agent"), QByteArray("HermesStudio/1.0"));
    const HttpReply rep = httpRequest("GET", baseTrim + "/models", headers, QByteArray(), 15000);
    QApplication::restoreOverrideCursor();

    bool ok = false;
    QString msg;
    if (!rep.ok) {
        msg = QString::fromUtf8("无法连接：%1").arg(rep.error);
    } else if (rep.status >= 200 && rep.status < 300) {
        QString count;
        const QJsonDocument doc = QJsonDocument::fromJson(rep.body.toUtf8());
        if (doc.isObject() && doc.object().value("data").isArray())
            count = QString::fromUtf8("（%1 个模型）").arg(doc.object().value("data").toArray().size());
        msg = QString::fromUtf8("连接成功%1（HTTP %2）").arg(count).arg(rep.status);
        ok = true;
    } else if (rep.status == 401 || rep.status == 403) {
        msg = QString::fromUtf8("API Key 无效或无权限（HTTP %1）").arg(rep.status);
    } else if (rep.status == 400 || rep.status == 404) {
        msg = QString::fromUtf8("端点可达（HTTP %1），但 /models 不可用").arg(rep.status);
        ok = true;
    } else {
        msg = QString::fromUtf8("HTTP %1：%2").arg(rep.status).arg(rep.body.simplified().left(140));
    }

    m_lblModelTest->setText((ok ? QString::fromUtf8("✓ ") : QString::fromUtf8("✗ ")) + msg);
    m_lblModelTest->setStyleSheet(ok ? "color:#1b7f4b; font-weight:bold;" : "color:#b3261e; font-weight:bold;");
    appendLog(QString::fromUtf8("测试模型连接：%1").arg(msg));
}

/* ============================================================
 *  .env 页交互
 * ============================================================ */
void MainWindow::onEnvPresetChanged(int index)
{
    const QList<EnvPreset> ps = envPresets();
    if (index < 0 || index >= ps.size())
        return;
    const EnvPreset &p = ps.at(index);
    m_edEnvKeyName->setText(p.keyEnv);
    m_edEnvKeyValue->clear();
    m_edEnvBaseName->setText(p.baseEnv);
    m_edEnvBaseValue->setText(p.defaultBase);
    m_lblEnvFormMsg->clear();
    /* 若 .env 里已经有值，直接带出来方便查看/覆盖 */
    if (!p.keyEnv.isEmpty() && m_env.contains(p.keyEnv) && !m_env.value(p.keyEnv).isEmpty()) {
        m_edEnvKeyValue->setText(m_env.value(p.keyEnv));
        m_lblEnvFormMsg->setText(QString::fromUtf8("已从 .env 带出 %1 的现值").arg(p.keyEnv));
        m_lblEnvFormMsg->setStyleSheet("color:#51677a;");
    }
}

void MainWindow::onEnvWriteProvider()
{
    if (!isLoaded()) {
        m_lblEnvFormMsg->setText(QString::fromUtf8("请先选择 HERMES_HOME"));
        m_lblEnvFormMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    const QString keyName = m_edEnvKeyName->text().trimmed();
    const QString keyVal = m_edEnvKeyValue->text().trimmed();
    const QString baseName = m_edEnvBaseName->text().trimmed();
    const QString baseVal = m_edEnvBaseValue->text().trimmed();

    auto validName = [](const QString &n) {
        if (n.isEmpty())
            return false;
        for (int i = 0; i < n.size(); ++i) {
            const QChar c = n.at(i);
            if (!(c.isLetterOrNumber() || c == '_'))
                return false;
        }
        return true;
    };
    if (!validName(keyName)) {
        m_lblEnvFormMsg->setText(QString::fromUtf8("✗ 变量名只能包含字母、数字、下划线，且不能为空（自定义模板请手动填写）"));
        m_lblEnvFormMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    if (keyVal.isEmpty()) {
        m_lblEnvFormMsg->setText(QString::fromUtf8("✗ API Key 值不能为空"));
        m_lblEnvFormMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    if (!baseName.isEmpty() && !validName(baseName)) {
        m_lblEnvFormMsg->setText(QString::fromUtf8("✗ Base URL 变量名只能包含字母、数字、下划线"));
        m_lblEnvFormMsg->setStyleSheet("color:#b3261e;");
        return;
    }

    auto setVar = [this](const QString &k, const QString &v) {
        if (!m_envOrder.contains(k))
            m_envOrder << k;
        m_env[k] = v;
    };
    setVar(keyName, keyVal);
    if (!baseName.isEmpty() && !baseVal.isEmpty())
        setVar(baseName, baseVal);

    if (m_demo) {
        refreshAll();
        m_lblEnvFormMsg->setText(QString::fromUtf8("（演示模式）已更新内存中的 .env，未写磁盘"));
        m_lblEnvFormMsg->setStyleSheet("color:#51677a;");
        return;
    }

    QString err;
    if (!writeEnvFile(&err)) {
        m_lblEnvFormMsg->setText(QString::fromUtf8("✗ 写入 .env 失败：%1").arg(err));
        m_lblEnvFormMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    loadEnv();
    refreshAll();
    m_lblEnvFormMsg->setText(QString::fromUtf8("✓ 已写入 .env：%1%2（原文件备份为 .env.bak）")
                                 .arg(keyName, baseName.isEmpty() || baseVal.isEmpty()
                                                   ? QString()
                                                   : QString::fromUtf8(" 和 ") + baseName));
    m_lblEnvFormMsg->setStyleSheet("color:#1b7f4b;");
    appendLog(QString::fromUtf8("写入 .env：%1").arg(keyName));
}

void MainWindow::onEnvTestConnection()
{
    const QString key = m_edEnvKeyValue->text().trimmed();
    QString base = m_edEnvBaseValue->text().trimmed();
    if (key.isEmpty()) {
        m_lblEnvFormMsg->setText(QString::fromUtf8("✗ 请先填写 API Key 值"));
        m_lblEnvFormMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    if (base.isEmpty()) {
        m_lblEnvFormMsg->setText(QString::fromUtf8("✗ 这个供应商需要 Base URL，请先填写（模板已带出默认值）"));
        m_lblEnvFormMsg->setStyleSheet("color:#b3261e;");
        return;
    }
    while (base.endsWith('/'))
        base.chop(1);

    m_lblEnvFormMsg->setText(QString::fromUtf8("正在测试，请稍候…"));
    m_lblEnvFormMsg->setStyleSheet("color:#51677a;");
    QApplication::setOverrideCursor(Qt::BusyCursor);
    QCoreApplication::processEvents();

    QList<QPair<QByteArray, QByteArray> > headers;
    headers << qMakePair(QByteArray("authorization"), QByteArray("Bearer ") + key.toUtf8())
            << qMakePair(QByteArray("user-agent"), QByteArray("HermesStudio/1.0"));
    const HttpReply rep = httpRequest("GET", base + "/models", headers, QByteArray(), 15000);
    QApplication::restoreOverrideCursor();

    bool ok = false;
    QString msg;
    if (!rep.ok) {
        msg = QString::fromUtf8("无法连接：%1").arg(rep.error);
    } else if (rep.status >= 200 && rep.status < 300) {
        QString count;
        const QJsonDocument doc = QJsonDocument::fromJson(rep.body.toUtf8());
        if (doc.isObject() && doc.object().value("data").isArray())
            count = QString::fromUtf8("（%1 个模型）").arg(doc.object().value("data").toArray().size());
        msg = QString::fromUtf8("连接成功%1（HTTP %2）").arg(count).arg(rep.status);
        ok = true;
    } else if (rep.status == 401 || rep.status == 403) {
        msg = QString::fromUtf8("API Key 无效或无权限（HTTP %1）").arg(rep.status);
    } else if (rep.status == 400 || rep.status == 404) {
        msg = QString::fromUtf8("端点可达（HTTP %1），但 /models 不可用").arg(rep.status);
        ok = true;
    } else {
        msg = QString::fromUtf8("HTTP %1：%2").arg(rep.status).arg(rep.body.simplified().left(140));
    }
    m_lblEnvFormMsg->setText((ok ? QString::fromUtf8("✓ ") : QString::fromUtf8("✗ ")) + msg);
    m_lblEnvFormMsg->setStyleSheet(ok ? "color:#1b7f4b; font-weight:bold;" : "color:#b3261e; font-weight:bold;");
    appendLog(QString::fromUtf8("测试 .env 密钥连接：%1").arg(msg));
}

void MainWindow::onEnvRowChanged()
{
    const int row = m_tblEnv->currentRow();
    if (row < 0 || row >= m_envOrder.size())
        return;
    const QString k = m_envOrder.at(row);
    m_edEnvVarName->setText(k);
    m_edEnvVarValue->setText(m_env.value(k));
}

void MainWindow::onEnvShowValuesToggled(bool)
{
    refreshEnvPage();
}

void MainWindow::onEnvAddOrUpdate()
{
    if (!isLoaded()) {
        m_lblEnvTableMsg->setText(QString::fromUtf8("请先选择 HERMES_HOME"));
        return;
    }
    const QString name = m_edEnvVarName->text().trimmed();
    const QString value = m_edEnvVarValue->text();
    if (name.isEmpty()) {
        m_lblEnvTableMsg->setText(QString::fromUtf8("✗ 变量名不能为空"));
        return;
    }
    for (int i = 0; i < name.size(); ++i) {
        const QChar c = name.at(i);
        if (!(c.isLetterOrNumber() || c == '_')) {
            m_lblEnvTableMsg->setText(QString::fromUtf8("✗ 变量名只能包含字母、数字、下划线"));
            return;
        }
    }
    if (!m_envOrder.contains(name))
        m_envOrder << name;
    m_env[name] = value.trimmed();

    if (m_demo) {
        refreshAll();
        m_lblEnvTableMsg->setText(QString::fromUtf8("（演示模式）已更新内存变量 %1，未写磁盘").arg(name));
        return;
    }
    QString err;
    if (!writeEnvFile(&err)) {
        m_lblEnvTableMsg->setText(QString::fromUtf8("✗ 写入 .env 失败：%1").arg(err));
        return;
    }
    loadEnv();
    refreshAll();
    m_lblEnvTableMsg->setText(QString::fromUtf8("✓ 已写入 %1（原文件备份为 .env.bak）").arg(name));
    appendLog(QString::fromUtf8("更新 .env 变量：%1").arg(name));
}

void MainWindow::onEnvDelete()
{
    const int row = m_tblEnv->currentRow();
    if (row < 0 || row >= m_envOrder.size()) {
        m_lblEnvTableMsg->setText(QString::fromUtf8("请先在表格中选择要删除的变量"));
        return;
    }
    const QString name = m_envOrder.at(row);
    if (!m_demo) {
        const auto ans = QMessageBox::question(
            this, QString::fromUtf8("删除变量"),
            QString::fromUtf8("确定从 .env 中删除「%1」吗？").arg(name));
        if (ans != QMessageBox::Yes)
            return;
    }
    m_envOrder.removeAt(row);
    m_env.remove(name);
    m_edEnvVarName->clear();
    m_edEnvVarValue->clear();

    if (m_demo) {
        refreshAll();
        m_lblEnvTableMsg->setText(QString::fromUtf8("（演示模式）已从内存删除 %1").arg(name));
        return;
    }
    QString err;
    if (!writeEnvFile(&err)) {
        m_lblEnvTableMsg->setText(QString::fromUtf8("✗ 写入 .env 失败：%1").arg(err));
        return;
    }
    loadEnv();
    refreshAll();
    m_lblEnvTableMsg->setText(QString::fromUtf8("✓ 已删除 %1（原文件备份为 .env.bak）").arg(name));
    appendLog(QString::fromUtf8("删除 .env 变量：%1").arg(name));
}

/* ============================================================
 *  运行与诊断页交互
 * ============================================================ */
void MainWindow::onBrowseHome()
{
    QString start = m_home.isEmpty() ? QDir::homePath() : m_home;
    const QString dir = QFileDialog::getExistingDirectory(
        this, QString::fromUtf8("选择 HERMES_HOME（包含 config.yaml 和 .env 的目录）"), start);
    if (dir.isEmpty())
        return;
    m_edHome->setText(QDir::toNativeSeparators(dir));
    onLoadHome();
}

void MainWindow::onLoadHome()
{
    const QString d = normalizeDir(m_edHome->text());
    if (d.isEmpty()) {
        statusBar()->showMessage(QString::fromUtf8("请先输入或选择 HERMES_HOME"));
        return;
    }
    if (!QDir(d).exists()) {
        QMessageBox::warning(this, QString::fromUtf8("目录不存在"), QString::fromUtf8("找不到目录：\n%1").arg(d));
        return;
    }
    setHermesHome(d);
}

void MainWindow::onAutoDetect()
{
    QStringList cands;
    const QString home = QDir::homePath();
    cands << home + "/.hermes" << home + "/hermes"
          << qEnvironmentVariable("LOCALAPPDATA") + "/hermes"
          << qEnvironmentVariable("APPDATA") + "/hermes";
    const QString appDir = QCoreApplication::applicationDirPath();
    cands << appDir + "/.hermes" << appDir + "/hermes" << appDir + "/../.hermes"
          << appDir + "/../../.hermes" << appDir + "/../../../.hermes";
    const QFileInfoList drives = QDir::drives();
    for (int i = 0; i < drives.size(); ++i) {
        const QString base = drives.at(i).absoluteFilePath();
        cands << base + QString::fromUtf8("四个智能体/hermes") << base + "hermes" << base + ".hermes";
    }

    for (int i = 0; i < cands.size(); ++i) {
        const QString c = QDir::cleanPath(cands.at(i));
        if (QFileInfo::exists(c + "/config.yaml") || QFileInfo::exists(c + "/.env")) {
            setHermesHome(c);
            statusBar()->showMessage(QString::fromUtf8("已自动找到 HERMES_HOME：%1").arg(QDir::toNativeSeparators(c)));
            return;
        }
    }
    statusBar()->showMessage(QString::fromUtf8("没有自动找到 config.yaml / .env，请手动选择目录"));
}

void MainWindow::onBrowseRuntime()
{
    QString start = m_runtimeDir.isEmpty() ? (m_home.isEmpty() ? QDir::homePath() : m_home) : m_runtimeDir;
    const QString dir = QFileDialog::getExistingDirectory(
        this, QString::fromUtf8("选择含 hermes.exe / hermes.bat / hermes.cmd 的运行时目录"), start);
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

void MainWindow::onRunHermes()
{
    if (m_demo) {
        appendLog(QString::fromUtf8("（演示）启动 Hermes：会设置 HERMES_HOME 后在运行时目录执行 hermes"));
        return;
    }
    const QString exe = runtimeExecutable();
    if (exe.isEmpty()) {
        appendLog(QString::fromUtf8("无法启动：请在「运行诊断」页选择含 hermes.exe / hermes.bat / hermes.cmd 的运行时目录"));
        statusBar()->showMessage(QString::fromUtf8("缺少运行时目录"));
        return;
    }
    if (m_home.isEmpty()) {
        appendLog(QString::fromUtf8("无法启动：尚未选择 HERMES_HOME"));
        return;
    }

    const QString bat = studioDataDir() + "/run_hermes.bat";
    QFile f(bat);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        appendLog(QString::fromUtf8("写启动脚本失败：%1").arg(f.errorString()));
        return;
    }
    const QString exeDir = QFileInfo(exe).absolutePath();
    QStringList lines;
    lines << "@echo off";
    lines << "chcp 65001 >nul";
    lines << "title Hermes Agent";
    lines << QString("set \"HERMES_HOME=%1\"").arg(QDir::toNativeSeparators(m_home));
    lines << QString("cd /d \"%1\"").arg(QDir::toNativeSeparators(exeDir));
    lines << QString("call \"%1\" %*").arg(QDir::toNativeSeparators(exe));
    lines << "echo.";
    lines << "echo [HermesStudio] hermes exited, code=%ERRORLEVEL%";
    lines << "pause";
    f.write(lines.join("\r\n").toLocal8Bit());
    f.close();

    if (shellOpen(bat, exeDir))
        appendLog(QString::fromUtf8("已在新窗口启动 Hermes：HERMES_HOME=%1").arg(QDir::toNativeSeparators(m_home)));
    else
        appendLog(QString::fromUtf8("启动 Hermes 失败"));
}

void MainWindow::onRunDoctor()
{
    if (m_demo) {
        appendLog(QString::fromUtf8("（演示）运行 hermes doctor"));
        return;
    }
    const QString exe = runtimeExecutable();
    if (exe.isEmpty() || m_home.isEmpty()) {
        appendLog(QString::fromUtf8("无法运行 doctor：缺少运行时目录或 HERMES_HOME"));
        return;
    }
    const QString bat = studioDataDir() + "/run_hermes_doctor.bat";
    QFile f(bat);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        appendLog(QString::fromUtf8("写启动脚本失败：%1").arg(f.errorString()));
        return;
    }
    const QString exeDir = QFileInfo(exe).absolutePath();
    QStringList lines;
    lines << "@echo off";
    lines << "chcp 65001 >nul";
    lines << "title Hermes Doctor";
    lines << QString("set \"HERMES_HOME=%1\"").arg(QDir::toNativeSeparators(m_home));
    lines << QString("cd /d \"%1\"").arg(QDir::toNativeSeparators(exeDir));
    lines << QString("call \"%1\" doctor").arg(QDir::toNativeSeparators(exe));
    lines << "echo.";
    lines << "echo [HermesStudio] doctor exited, code=%ERRORLEVEL%";
    lines << "pause";
    f.write(lines.join("\r\n").toLocal8Bit());
    f.close();
    if (shellOpen(bat, exeDir))
        appendLog(QString::fromUtf8("已在新窗口运行 hermes doctor"));
    else
        appendLog(QString::fromUtf8("运行 hermes doctor 失败"));
}

void MainWindow::onRunSetup()
{
    if (m_demo) {
        appendLog(QString::fromUtf8("（演示）运行 hermes setup"));
        return;
    }
    const QString exe = runtimeExecutable();
    if (exe.isEmpty() || m_home.isEmpty()) {
        appendLog(QString::fromUtf8("无法运行 setup：缺少运行时目录或 HERMES_HOME"));
        return;
    }
    const QString bat = studioDataDir() + "/run_hermes_setup.bat";
    QFile f(bat);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        appendLog(QString::fromUtf8("写启动脚本失败：%1").arg(f.errorString()));
        return;
    }
    const QString exeDir = QFileInfo(exe).absolutePath();
    QStringList lines;
    lines << "@echo off";
    lines << "chcp 65001 >nul";
    lines << "title Hermes Setup";
    lines << QString("set \"HERMES_HOME=%1\"").arg(QDir::toNativeSeparators(m_home));
    lines << QString("cd /d \"%1\"").arg(QDir::toNativeSeparators(exeDir));
    lines << QString("call \"%1\" setup").arg(QDir::toNativeSeparators(exe));
    lines << "echo.";
    lines << "echo [HermesStudio] setup exited, code=%ERRORLEVEL%";
    lines << "pause";
    f.write(lines.join("\r\n").toLocal8Bit());
    f.close();
    if (shellOpen(bat, exeDir))
        appendLog(QString::fromUtf8("已在新窗口运行 hermes setup"));
    else
        appendLog(QString::fromUtf8("运行 hermes setup 失败"));
}

void MainWindow::onOpenDocs()
{
    QDesktopServices::openUrl(QUrl("https://hermes-agent.nousresearch.com/docs/"));
    appendLog(QString::fromUtf8("在浏览器打开 Hermes 官方文档：https://hermes-agent.nousresearch.com/docs/"));
}

void MainWindow::onOpenHomeFolder()
{
    QString dir = m_home;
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
        rows << Row{ QString::fromUtf8("HERMES_HOME"), QString::fromUtf8("通过"),
                     QString::fromUtf8("C:\\Users\\Lenovo\\.hermes（演示）"), QColor(green) };
        rows << Row{ QString::fromUtf8("config.yaml"), QString::fromUtf8("通过"),
                     QString::fromUtf8("model.default = anthropic/claude-opus-4.6，provider = openrouter"), QColor(green) };
        rows << Row{ QString::fromUtf8(".env"), QString::fromUtf8("通过"),
                     QString::fromUtf8("3 个变量，其中 2 个模型 Key、1 个渠道令牌"), QColor(green) };
        rows << Row{ QString::fromUtf8("运行时 hermes"), QString::fromUtf8("提示"),
                     QString::fromUtf8("未选择运行时目录（不影响配置编辑）"), QColor(gray) };
        rows << Row{ QString::fromUtf8("uv / python"), QString::fromUtf8("提示"),
                     QString::fromUtf8("演示模式不检测本机 PATH"), QColor(gray) };
        rows << Row{ QString::fromUtf8("当前模型 Key"), QString::fromUtf8("通过"),
                     QString::fromUtf8("OPENROUTER_API_KEY 已填写（42 字符）"), QColor(green) };
    } else {
        const bool hasCfg = !m_home.isEmpty() && QFileInfo::exists(configYamlPath());
        const bool hasEnv = !m_home.isEmpty() && QFileInfo::exists(envFilePath());

        rows << Row{ QString::fromUtf8("HERMES_HOME"),
                     (hasCfg || hasEnv) ? QString::fromUtf8("通过") : QString::fromUtf8("未通过"),
                     (hasCfg || hasEnv) ? QDir::toNativeSeparators(m_home)
                                        : QString::fromUtf8("未找到 config.yaml / .env，请选择目录"),
                     QColor((hasCfg || hasEnv) ? green : red) };

        rows << Row{ QString::fromUtf8("config.yaml"),
                     hasCfg ? QString::fromUtf8("通过") : QString::fromUtf8("提示"),
                     hasCfg ? QString::fromUtf8("model.default = %1，provider = %2")
                                  .arg(m_cfgModel.isEmpty() ? QString::fromUtf8("（空）") : m_cfgModel,
                                       m_cfgProvider.isEmpty() ? QString::fromUtf8("（空）") : m_cfgProvider)
                            : QString::fromUtf8("不存在（首次保存模型配置时会自动创建）"),
                     QColor(hasCfg ? green : orange) };

        int keyCount = 0, tokenCount = 0;
        QStringList keyNames;
        for (int i = 0; i < m_envOrder.size(); ++i) {
            const QString &k = m_envOrder.at(i);
            if (m_env.value(k).trimmed().isEmpty())
                continue;
            const QString u = k.toUpper();
            if (u.endsWith("_API_KEY") || u.endsWith("_KEY")) {
                ++keyCount;
                keyNames << k;
            } else if (u.contains("TOKEN") || u.contains("PASSWORD")) {
                ++tokenCount;
            }
        }
        rows << Row{ QString::fromUtf8(".env"),
                     hasEnv ? (keyCount > 0 ? QString::fromUtf8("通过") : QString::fromUtf8("警告")) : QString::fromUtf8("提示"),
                     hasEnv ? QString::fromUtf8("%1 个变量：%2 个模型 Key（%3），%4 个渠道令牌")
                                  .arg(m_env.size()).arg(keyCount).arg(keyNames.join("、")).arg(tokenCount)
                            : QString::fromUtf8("不存在（首次保存 .env 时会自动创建）"),
                     QColor(!hasEnv ? orange : (keyCount > 0 ? green : orange)) };

        {
            const QString exe = runtimeExecutable();
            rows << Row{ QString::fromUtf8("运行时 hermes"),
                         exe.isEmpty() ? QString::fromUtf8("提示") : QString::fromUtf8("通过"),
                         exe.isEmpty() ? QString::fromUtf8("未选择含 hermes.exe / hermes.bat / hermes.cmd 的目录")
                                       : QDir::toNativeSeparators(exe),
                         QColor(exe.isEmpty() ? gray : green) };
            const QString hermesOnPath = QStandardPaths::findExecutable("hermes");
            const QString uvOnPath = QStandardPaths::findExecutable("uv");
            const QString pyOnPath = QStandardPaths::findExecutable("python");
            QStringList parts;
            parts << QString::fromUtf8("hermes：%1").arg(!exe.isEmpty() ? QDir::toNativeSeparators(exe)
                                                     : (hermesOnPath.isEmpty() ? QString::fromUtf8("PATH 中未找到") : hermesOnPath));
            parts << QString::fromUtf8("uv：%1").arg(uvOnPath.isEmpty() ? QString::fromUtf8("未找到") : uvOnPath);
            parts << QString::fromUtf8("python：%1").arg(pyOnPath.isEmpty() ? QString::fromUtf8("未找到") : pyOnPath);
            rows << Row{ QString::fromUtf8("uv / python"), QString::fromUtf8("提示"),
                         parts.join(QString::fromUtf8("    ")), QColor(gray) };
        }

        {
            /* 当前 provider 对应的 Key 是否在 .env 中存在 */
            const QString prov = m_cfgProvider.trimmed();
            const QList<HermesPreset> ps = hermesPresets();
            if (!prov.isEmpty() && prov != "auto") {
                bool matched = false;
                for (int i = 0; i < ps.size(); ++i) {
                    if (ps.at(i).id == prov) {
                        matched = true;
                        QString key = m_env.value(ps.at(i).keyEnv);
                        if (key.isEmpty() && prov == "gemini")
                            key = m_env.value("GOOGLE_API_KEY");
                        const bool has = !key.trimmed().isEmpty();
                        rows << Row{ QString::fromUtf8("当前模型 Key"),
                                     has ? QString::fromUtf8("通过") : QString::fromUtf8("警告"),
                                     has ? QString::fromUtf8("%1 已填写（%2 字符）").arg(ps.at(i).keyEnv).arg(key.trimmed().size())
                                         : QString::fromUtf8("provider=%1 需要 %2，但 .env 中未填写").arg(prov, ps.at(i).keyEnv),
                                     QColor(has ? green : orange) };
                        break;
                    }
                }
                if (!matched) {
                    rows << Row{ QString::fromUtf8("当前模型 Key"), QString::fromUtf8("提示"),
                                 QString::fromUtf8("provider=%1 不在内置模板里，请确认对应 Key 已写入 .env").arg(prov),
                                 QColor(gray) };
                }
            }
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

} // namespace hermes_page
