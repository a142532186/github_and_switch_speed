#include "mainwindow.h"
#include "guide_dialog.h"
#include "runtime_control.h"
#include "src/claude/claude_page.h"
#include "src/codex/codex_page.h"
#include "src/openclaw/openclaw_page.h"
#include "src/hermes/hermes_page.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QStyle>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

static const char *kShellQss =
    "QWidget#shellCentral { background: #eef2f6; }"
    "QFrame#shellHeader { background: #123c56; border: none; }"
    "QLabel#shellTitle { color: #ffffff; font-size: 16pt; font-weight: bold; }"
    "QLabel#shellSub { color: #a9c9dc; font-size: 8.5pt; }"
    "QLabel#shellPill { color: #ffffff; background: rgba(255,255,255,0.14);"
    "    border: 1px solid rgba(255,255,255,0.30); border-radius: 11px; padding: 4px 12px; font-size: 8.5pt; }"
    "QWidget#sidebar { background: #ffffff; border: 1px solid #d9e2ea; border-radius: 8px; }"
    "QListWidget#shellNav { background: transparent; border: none; outline: 0; font-size: 10pt; }"
    "QListWidget#shellNav::item { padding: 10px 12px; border-radius: 6px; margin: 2px 4px; color: #1f3a4d; }"
    "QListWidget#shellNav::item:selected { background: #166a9a; color: #ffffff; font-weight: bold; }"
    "QListWidget#shellNav::item:hover:!selected { background: #eaf3fa; }"
    "QLabel#sideStatus { color: #51677a; font-size: 8.5pt; }"
    "QFrame#guideCard { background: #ffffff; border: 2px solid #2380b5; border-radius: 10px; }"
    "QLabel#guideTitle { color: #0b4d77; font-size: 14pt; font-weight: bold; }"
    "QLabel#guideSub { color: #455a64; font-size: 9.5pt; }"
    "QPushButton#guideBig { background: #166a9a; color: #ffffff; border: 1px solid #166a9a;"
    "    border-radius: 7px; font-size: 12pt; font-weight: bold; padding: 10px 26px; }"
    "QPushButton#guideBig:hover { background: #1d7eb4; }"
    "QPushButton#guideBig:pressed { background: #125a83; }"
    "QPushButton#stopBtn { background: #b42318; color: #ffffff; border: 1px solid #8f1c13;"
    "    border-radius: 6px; padding: 7px 14px; font-weight: bold; }"
    "QPushButton#stopBtn:hover { background: #d92d20; }"
    "QPushButton#stopBtn:pressed { background: #912018; }"
    "QPushButton[danger=\"true\"] { color: #b42318; border-color: #e3a7a0; }"
    "QPushButton[danger=\"true\"]:hover { background: #fef3f2; border-color: #d92d20; }"
    "QLabel#sectionTitle { color: #123c56; font-size: 11pt; font-weight: bold; }"
    "QFrame#appCard { background: #ffffff; border: 1px solid #d9e2ea; border-radius: 8px; }"
    "QLabel#appTitle { color: #0b4d77; font-size: 11pt; font-weight: bold; }"
    "QLabel#appDesc { color: #607d8b; font-size: 8.5pt; }"
    "QLabel#appStatusOk { color: #166534; font-size: 8.5pt; font-weight: bold; }"
    "QLabel#appStatusBad { color: #b45309; font-size: 8.5pt; font-weight: bold; }"
    "QPushButton { background: #ffffff; border: 1px solid #bccbd8; border-radius: 5px;"
    "    padding: 6px 13px; color: #1f3a4d; }"
    "QPushButton:hover { background: #eaf3fa; border-color: #9fc0d8; }"
    "QPushButton:pressed { background: #d8e9f5; }"
    "QPushButton[primary=\"true\"] { background: #166a9a; color: #ffffff; border: 1px solid #166a9a; font-weight: bold; }"
    "QPushButton[primary=\"true\"]:hover { background: #1d7eb4; }"
    "QLabel#footHint { color: #607d8b; font-size: 8.5pt; }";

static QPushButton *makeBtn(const QString &text, QWidget *parent, bool primary = false)
{
    QPushButton *b = new QPushButton(text, parent);
    if (primary)
        b->setProperty("primary", true);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_nav(nullptr)
    , m_stack(nullptr)
    , m_sideStatus(nullptr)
    , m_homeRuntime(nullptr)
    , m_homeGuideBtn(nullptr)
    , m_stopAllBtn(nullptr)
    , m_claude(nullptr)
    , m_codex(nullptr)
    , m_openclaw(nullptr)
    , m_hermes(nullptr)
{
    for (int i = 0; i < 4; ++i)
        m_cardStop[i] = nullptr;
    setWindowTitle(QString::fromUtf8("AIDeploy Studio —— 四合一 AI 桌面工作台"));
    resize(1340, 820);
    setMinimumSize(1280, 780);
    setStyleSheet(QString::fromUtf8(kShellQss));

    QWidget *central = new QWidget(this);
    central->setObjectName("shellCentral");
    QVBoxLayout *rootLay = new QVBoxLayout(central);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);

    /* ---------- 顶栏 ---------- */
    QFrame *header = new QFrame(central);
    header->setObjectName("shellHeader");
    header->setFixedHeight(66);
    QHBoxLayout *hLay = new QHBoxLayout(header);
    hLay->setContentsMargins(18, 8, 16, 8);
    hLay->setSpacing(10);
    QVBoxLayout *titleLay = new QVBoxLayout();
    titleLay->setSpacing(1);
    QLabel *title = new QLabel(QString::fromUtf8("AIDeploy Studio"), header);
    title->setObjectName("shellTitle");
    QLabel *sub = new QLabel(QString::fromUtf8("四合一 AI 桌面工作台 · Claude Code / Codex CLI / OpenClaw / Hermes Agent · 内置运行环境，填个 Key 就能用"), header);
    sub->setObjectName("shellSub");
    titleLay->addWidget(title);
    titleLay->addWidget(sub);
    hLay->addLayout(titleLay, 1);
    m_stopAllBtn = new QPushButton(QString::fromUtf8("■ 停止全部 AI（省 Token）"), header);
    m_stopAllBtn->setObjectName("stopBtn");
    m_stopAllBtn->setCursor(Qt::PointingHandCursor);
    m_stopAllBtn->setToolTip(QString::fromUtf8("一键结束正在运行的 Claude Code / Codex / OpenClaw / Hermes 进程，避免后台继续消耗 Token"));
    connect(m_stopAllBtn, &QPushButton::clicked, this, &MainWindow::onStopAllClicked);
    hLay->addWidget(m_stopAllBtn);
    QLabel *pill = new QLabel(QString::fromUtf8("Qt 5.14.2 · 整合单程序版"), header);
    pill->setObjectName("shellPill");
    hLay->addWidget(pill);
    rootLay->addWidget(header);

    /* ---------- 主体：左侧导航 + 右侧页面 ---------- */
    QWidget *body = new QWidget(central);
    QHBoxLayout *bodyLay = new QHBoxLayout(body);
    bodyLay->setContentsMargins(12, 12, 12, 12);
    bodyLay->setSpacing(12);
    bodyLay->addWidget(buildSidebar());

    m_stack = new QStackedWidget(body);
    m_stack->addWidget(buildHomePage());

    m_claude = new claude_page::MainWindow(m_stack);
    m_codex = new codex_page::MainWindow(m_stack);
    m_openclaw = new openclaw_page::MainWindow(m_stack);
    m_hermes = new hermes_page::MainWindow(m_stack);
    /* QMainWindow 默认带 Qt::Window 标志，嵌入 QStackedWidget 前要改成普通子控件 */
    m_claude->setWindowFlags(Qt::Widget);
    m_codex->setWindowFlags(Qt::Widget);
    m_openclaw->setWindowFlags(Qt::Widget);
    m_hermes->setWindowFlags(Qt::Widget);
    m_stack->addWidget(m_claude);
    m_stack->addWidget(m_codex);
    m_stack->addWidget(m_openclaw);
    m_stack->addWidget(m_hermes);
    bodyLay->addWidget(m_stack, 1);
    rootLay->addWidget(body, 1);
    setCentralWidget(central);

    m_runtimeRoot = locateRuntimeRoot();
    applyRuntimeToPages();
    refreshRuntimeStatus();
}

MainWindow::~MainWindow()
{
}

QWidget *MainWindow::buildSidebar()
{
    QWidget *side = new QWidget(this);
    side->setObjectName("sidebar");
    side->setFixedWidth(214);
    QVBoxLayout *lay = new QVBoxLayout(side);
    lay->setContentsMargins(8, 10, 8, 10);
    lay->setSpacing(8);

    QLabel *navTitle = new QLabel(QString::fromUtf8("功能导航"), side);
    navTitle->setObjectName("sectionTitle");
    lay->addWidget(navTitle);

    m_nav = new QListWidget(side);
    m_nav->setObjectName("shellNav");
    m_nav->addItem(QString::fromUtf8("首页 · 新手开始"));
    m_nav->addItem(QString::fromUtf8("Claude Code"));
    m_nav->addItem(QString::fromUtf8("Codex CLI"));
    m_nav->addItem(QString::fromUtf8("OpenClaw"));
    m_nav->addItem(QString::fromUtf8("Hermes Agent"));
    m_nav->setCurrentRow(0);
    m_nav->setMinimumHeight(250);
    lay->addWidget(m_nav, 1);
    connect(m_nav, &QListWidget::currentRowChanged, this, &MainWindow::onNavChanged);

    m_sideStatus = new QLabel(side);
    m_sideStatus->setObjectName("sideStatus");
    m_sideStatus->setWordWrap(true);
    lay->addWidget(m_sideStatus);

    QPushButton *dirBtn = makeBtn(QString::fromUtf8("打开 Runtime 文件夹"), side);
    connect(dirBtn, &QPushButton::clicked, this, &MainWindow::onOpenRuntimeDir);
    lay->addWidget(dirBtn);

    QPushButton *reBtn = makeBtn(QString::fromUtf8("重新检测运行环境"), side);
    connect(reBtn, &QPushButton::clicked, this, &MainWindow::onRedetectRuntime);
    lay->addWidget(reBtn);
    return side;
}

QWidget *MainWindow::buildHomePage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(2, 2, 2, 2);
    lay->setSpacing(12);

    /* ---------- 新手向导大卡片 ---------- */
    QFrame *guide = new QFrame(page);
    guide->setObjectName("guideCard");
    QVBoxLayout *gLay = new QVBoxLayout(guide);
    gLay->setContentsMargins(22, 16, 22, 16);
    gLay->setSpacing(8);
    QLabel *gTitle = new QLabel(QString::fromUtf8("第一次用？不用懂配置，点这里直接开始"), guide);
    gTitle->setObjectName("guideTitle");
    QLabel *gSub = new QLabel(QString::fromUtf8("跟着向导走 3 步：选一个 AI → 选供应商、粘贴 API Key 并测试连接 → 自动写好配置并启动。\n四个 AI 的运行程序已经内置在本文件夹的 Runtime 里，不需要再安装 Qt、Python、Node 或任何其他东西。"), guide);
    gSub->setObjectName("guideSub");
    gSub->setWordWrap(true);
    m_homeGuideBtn = makeBtn(QString::fromUtf8("新手一键开始（选 AI → 填 API Key → 直接用）"), guide, true);
    m_homeGuideBtn->setObjectName("guideBig");
    m_homeGuideBtn->setMinimumHeight(48);
    connect(m_homeGuideBtn, &QPushButton::clicked, this, &MainWindow::onGuideClicked);
    m_homeRuntime = new QLabel(guide);
    m_homeRuntime->setWordWrap(true);
    QLabel *gTip = new QLabel(QString::fromUtf8("提示：用之前需要到模型厂商官网申请一个 API Key（新手推荐 DeepSeek，充 10 元就够用很久）。详细步骤见程序文件夹里的「新手指南.md」。"), guide);
    gTip->setObjectName("footHint");
    gTip->setWordWrap(true);
    gLay->addWidget(gTitle);
    gLay->addWidget(gSub);
    gLay->addWidget(m_homeGuideBtn, 0, Qt::AlignLeft);
    gLay->addWidget(m_homeRuntime);
    gLay->addWidget(gTip);
    lay->addWidget(guide);

    /* ---------- 四个 AI 的入口卡片 ---------- */
    QLabel *sec = new QLabel(QString::fromUtf8("四个 AI 已整合在本程序里，也可以点下面的卡片进入各自的详细配置页"), page);
    sec->setObjectName("sectionTitle");
    lay->addWidget(sec);

    struct CardInfo {
        const char *title;
        const char *desc;
    };
    const CardInfo infos[4] = {
        { "① Claude Code", "写代码、改文件、跑命令的终端 AI 助手（Anthropic 协议，推荐第一次用）" },
        { "② Codex CLI",    "OpenAI 的编程智能体，在终端里改代码、执行任务（OpenAI 兼容协议）" },
        { "③ OpenClaw",     "聊天机器人网关：浏览器网页聊天，也可接微信 / QQ / 钉钉 / 飞书（OpenAI 兼容协议）" },
        { "④ Hermes Agent", "会自己学习、有记忆的全能终端助手（OpenAI 兼容协议）" }
    };

    QGridLayout *grid = new QGridLayout();
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(12);
    for (int i = 0; i < 4; ++i) {
        QFrame *card = new QFrame(page);
        card->setObjectName("appCard");
        QVBoxLayout *cLay = new QVBoxLayout(card);
        cLay->setContentsMargins(16, 12, 16, 12);
        cLay->setSpacing(6);
        QLabel *t = new QLabel(QString::fromUtf8(infos[i].title), card);
        t->setObjectName("appTitle");
        QLabel *d = new QLabel(QString::fromUtf8(infos[i].desc), card);
        d->setObjectName("appDesc");
        d->setWordWrap(true);
        m_cardStatus[i] = new QLabel(card);
        m_cardStatus[i]->setWordWrap(true);
        QPushButton *btn = makeBtn(QString::fromUtf8("打开配置页  →"), card);
        connect(btn, &QPushButton::clicked, this, [this, i]() { showPage(i + 1); });
        QPushButton *stopBtn = makeBtn(QString::fromUtf8("■ 停止"), card);
        stopBtn->setProperty("danger", true);
        stopBtn->setToolTip(QString::fromUtf8("停止 %1，结束它的全部进程，不再消耗 Token").arg(QString::fromUtf8(infos[i].title)));
        connect(stopBtn, &QPushButton::clicked, this, [this, i]() { stopApp(i, true); });
        m_cardStop[i] = stopBtn;
        QHBoxLayout *btnLay = new QHBoxLayout();
        btnLay->setSpacing(8);
        btnLay->addWidget(btn);
        btnLay->addWidget(stopBtn);
        btnLay->addStretch();
        cLay->addWidget(t);
        cLay->addWidget(d);
        cLay->addWidget(m_cardStatus[i]);
        cLay->addLayout(btnLay);
        cLay->addStretch();
        grid->addWidget(card, i / 2, i % 2);
    }
    lay->addLayout(grid);
    lay->addStretch();
    return page;
}

void MainWindow::setRuntimeRoot(const QString &dir)
{
    m_runtimeRoot = QDir::cleanPath(QDir::fromNativeSeparators(dir.trimmed()));
    applyRuntimeToPages();
    refreshRuntimeStatus();
}

void MainWindow::applyRuntimeToPages()
{
    if (m_runtimeRoot.isEmpty())
        return;
    if (guideRuntimeReady(m_runtimeRoot, 0))
        m_claude->setRootDir(m_runtimeRoot + "/ClaudeCodePortable");
    if (guideRuntimeReady(m_runtimeRoot, 1))
        m_codex->setRootDir(m_runtimeRoot + "/CodexPortable-windows-x64");
    if (guideRuntimeReady(m_runtimeRoot, 2)) {
        m_openclaw->setRuntimeDir(m_runtimeRoot + "/OpenClaw");
        m_openclaw->setDataDir(m_runtimeRoot + "/OpenClaw/data");
    }
    if (guideRuntimeReady(m_runtimeRoot, 3)) {
        m_hermes->setRuntimeDir(m_runtimeRoot + "/Hermes");
        m_hermes->setHermesHome(m_runtimeRoot + "/Hermes/home");
    }
}

void MainWindow::refreshRuntimeStatus()
{
    int ready = 0;
    for (int i = 0; i < 4; ++i) {
        const bool ok = guideRuntimeReady(m_runtimeRoot, i);
        if (ok) ++ready;
        if (m_cardStatus[i]) {
            m_cardStatus[i]->setObjectName(ok ? "appStatusOk" : "appStatusBad");
            m_cardStatus[i]->setText(ok ? QString::fromUtf8("✓ 运行程序已内置，可以直接用")
                                        : QString::fromUtf8("✗ 未找到运行程序（请确认 Runtime 文件夹完整）"));
            m_cardStatus[i]->style()->unpolish(m_cardStatus[i]);
            m_cardStatus[i]->style()->polish(m_cardStatus[i]);
        }
    }
    const QString dirText = m_runtimeRoot.isEmpty()
            ? QString::fromUtf8("未找到 Runtime 目录")
            : QDir::toNativeSeparators(m_runtimeRoot);
    if (m_sideStatus) {
        if (ready == 4)
            m_sideStatus->setText(QString::fromUtf8("运行环境：已就绪 4/4"));
        else
            m_sideStatus->setText(QString::fromUtf8("运行环境：就绪 %1/4").arg(ready));
        m_sideStatus->setToolTip(dirText);
    }
    if (m_homeRuntime) {
        if (ready == 4)
            m_homeRuntime->setText(QString::fromUtf8("✓ 四个 AI 的运行程序都已就绪（Runtime\\：%1）").arg(dirText));
        else
            m_homeRuntime->setText(QString::fromUtf8("⚠ 运行环境就绪 %1/4（Runtime\\：%2）。如果缺失，请把整个程序文件夹一起解压/拷贝，不要单独移动 exe。").arg(ready).arg(dirText));
    }
}

void MainWindow::onNavChanged(int row)
{
    if (m_stack && row >= 0 && row < m_stack->count())
        m_stack->setCurrentIndex(row);
}

void MainWindow::onGuideClicked()
{
    openGuide();
}

void MainWindow::openGuide()
{
    GuideDialog dlg(m_runtimeRoot, this);
    dlg.exec();
    refreshRuntimeStatus();
}

void MainWindow::onOpenRuntimeDir()
{
    if (m_runtimeRoot.isEmpty() || !QDir(m_runtimeRoot).exists()) {
        m_sideStatus->setText(QString::fromUtf8("未找到 Runtime 目录，请确认整个程序文件夹完整。"));
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_runtimeRoot));
}

void MainWindow::onRedetectRuntime()
{
    setRuntimeRoot(locateRuntimeRoot());
}

void MainWindow::showPage(int index)
{
    if (index >= 0 && index < m_nav->count())
        m_nav->setCurrentRow(index);
}

void MainWindow::onStopAllClicked()
{
    stopAllApps(true);
}

int MainWindow::stopApp(int appIndex, bool showResult)
{
    const QString name = runtimeAppName(appIndex);
    const QString key = runtimeAppKey(appIndex);
    const int killed = runtimeStopApp(m_runtimeRoot, key, appIndex);
    if (showResult) {
        if (killed > 0) {
            QMessageBox::information(this, QString::fromUtf8("已停止"),
                QString::fromUtf8("已停止 %1（结束了 %2 个进程），不会再消耗 Token。").arg(name).arg(killed));
        } else {
            QMessageBox::information(this, QString::fromUtf8("未在运行"),
                QString::fromUtf8("%1 当前没有在运行。").arg(name));
        }
    }
    return killed;
}

int MainWindow::stopAllApps(bool showResult)
{
    const int killed = runtimeStopAll(m_runtimeRoot);
    if (showResult) {
        if (killed > 0) {
            QMessageBox::information(this, QString::fromUtf8("已全部停止"),
                QString::fromUtf8("已停止全部 AI（共结束 %1 个进程），不会再消耗 Token。").arg(killed));
        } else {
            QMessageBox::information(this, QString::fromUtf8("未在运行"),
                QString::fromUtf8("四个 AI 当前都没有在运行。"));
        }
    }
    return killed;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (runtimeAnyRunning(m_runtimeRoot)) {
        QMessageBox box(this);
        box.setIcon(QMessageBox::Question);
        box.setWindowTitle(QString::fromUtf8("还有 AI 正在运行"));
        box.setText(QString::fromUtf8("检测到还有 AI 进程在后台运行，继续运行可能持续消耗 Token。"));
        box.setInformativeText(QString::fromUtf8("是否先停止全部 AI 再退出？"));
        QPushButton *stopBtn = box.addButton(QString::fromUtf8("停止全部并退出"), QMessageBox::AcceptRole);
        QPushButton *quitBtn = box.addButton(QString::fromUtf8("不停止，直接退出"), QMessageBox::DestructiveRole);
        box.addButton(QString::fromUtf8("取消"), QMessageBox::RejectRole);
        box.exec();
        if (box.clickedButton() == stopBtn) {
            runtimeStopAll(m_runtimeRoot);
        } else if (box.clickedButton() != quitBtn) {
            event->ignore();
            return;
        }
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::takeSnapshot(const QString &file)
{
    QPixmap pm = grab();
    pm.save(file);
}