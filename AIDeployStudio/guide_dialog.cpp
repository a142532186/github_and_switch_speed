#include "guide_dialog.h"
#include "httpwin.h"
#include "runtime_control.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QSettings>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStackedWidget>
#include <QTimer>
#include <QUrl>
#include <QUuid>
#include <QVBoxLayout>

#include <windows.h>
#include <shellapi.h>

/* ============================================================
 *  内置供应商目录（新手指南只放最常用、国内好申请的几家）
 * ============================================================ */
QVector<GuideProviderPreset> guidePresets()
{
    QVector<GuideProviderPreset> v;

    v.append({ "deepseek", QString::fromUtf8("DeepSeek（推荐・便宜好用）"),
               QString::fromUtf8("国产大模型，注册送额度，适合第一次用；一个 Key 同时支持下面 4 个 AI"),
               "https://platform.deepseek.com/api_keys",
               "https://api.deepseek.com/anthropic",
               { "deepseek-v4-flash", "deepseek-v4-pro", "deepseek-chat", "deepseek-reasoner" },
               "https://api.deepseek.com/v1",
               { "deepseek-v4-flash", "deepseek-v4-pro", "deepseek-chat", "deepseek-reasoner" } });

    v.append({ "zhipu", QString::fromUtf8("智谱 GLM"),
               QString::fromUtf8("国产大模型，GLM 系列，编程和中文都不错"),
               "https://open.bigmodel.cn/usercenter/apikeys",
               "https://open.bigmodel.cn/api/anthropic",
               { "glm-5.1", "glm-4.6", "glm-4.5-flash" },
               "https://open.bigmodel.cn/api/paas/v4",
               { "glm-5.1", "glm-4.6", "glm-4.5-flash" } });

    v.append({ "kimi", QString::fromUtf8("Kimi / Moonshot 月之暗面"),
               QString::fromUtf8("国产大模型，长文本能力强"),
               "https://platform.moonshot.cn/console/api-keys",
               "https://api.moonshot.cn/anthropic",
               { "kimi-k2.6", "kimi-k2.5", "moonshot-v1-128k" },
               "https://api.moonshot.cn/v1",
               { "kimi-k2.6", "kimi-k2.5", "moonshot-v1-128k" } });

    v.append({ "doubao", QString::fromUtf8("豆包 / 火山引擎"),
               QString::fromUtf8("字节跳动的豆包大模型（在火山方舟控制台创建 Key）"),
               "https://console.volcengine.com/ark",
               "https://ark.cn-beijing.volces.com/api/v3/anthropic",
               { "doubao-seed-1.6", "doubao-seed-1.6-flash", "doubao-1.5-pro-256k" },
               "https://ark.cn-beijing.volces.com/api/v3",
               { "doubao-seed-1.6", "doubao-seed-1.6-flash", "doubao-1.5-pro-256k" } });

    v.append({ "dashscope", QString::fromUtf8("通义千问 / 阿里云百炼"),
               QString::fromUtf8("阿里云通义千问，在百炼控制台申请 API Key"),
               "https://bailian.console.aliyun.com/",
               "https://dashscope.aliyuncs.com/compatible-mode/anthropic",
               { "qwen3.6-plus", "qwen3-coder-plus", "qwen-max-latest" },
               "https://dashscope.aliyuncs.com/compatible-mode/v1",
               { "qwen3.6-plus", "qwen3-coder-plus", "qwen-max-latest" } });

    v.append({ "siliconflow", QString::fromUtf8("硅基流动 SiliconFlow"),
               QString::fromUtf8("国产模型聚合平台，一个 Key 用 DeepSeek / Qwen / GLM / Kimi"),
               "https://cloud.siliconflow.cn/account/ak",
               "https://api.siliconflow.cn/anthropic",
               { "deepseek-ai/DeepSeek-V4-Flash", "deepseek-ai/DeepSeek-V4-Pro", "Qwen/Qwen3.6-Plus", "zai-org/GLM-5.1" },
               "https://api.siliconflow.cn/v1",
               { "deepseek-ai/DeepSeek-V4-Flash", "deepseek-ai/DeepSeek-V4-Pro", "Qwen/Qwen3.6-Plus", "zai-org/GLM-5.1" } });

    v.append({ "openrouter", QString::fromUtf8("OpenRouter（海外聚合）"),
               QString::fromUtf8("海外聚合平台，一个 Key 用 Claude / Gemini / GPT / DeepSeek（可能需要科学上网）"),
               "https://openrouter.ai/keys",
               "https://openrouter.ai/api",
               { "anthropic/claude-sonnet-4-6", "deepseek/deepseek-v4-pro", "google/gemini-3.1-pro-preview" },
               "https://openrouter.ai/api/v1",
               { "anthropic/claude-sonnet-4-6", "deepseek/deepseek-v4-pro", "google/gemini-3.1-pro-preview" } });

    v.append({ "anthropic", QString::fromUtf8("Anthropic 官方（Claude）"),
               QString::fromUtf8("Claude 官方直连，需要海外支付方式；仅 Claude Code 使用"),
               "https://console.anthropic.com/settings/keys",
               "https://api.anthropic.com",
               { "claude-sonnet-4-6", "claude-opus-4-8", "claude-haiku-4-5" },
               QString(), QStringList() });

    v.append({ "openai", QString::fromUtf8("OpenAI 官方"),
               QString::fromUtf8("OpenAI 官方直连，需要海外支付方式；仅 OpenAI 兼容的 AI 使用"),
               "https://platform.openai.com/api-keys",
               QString(), QStringList(),
               "https://api.openai.com/v1",
               { "gpt-5.5", "gpt-5.4", "gpt-5.4-mini", "gpt-4.1" } });

    v.append({ "custom", QString::fromUtf8("自定义（手动填地址和模型）"),
               QString::fromUtf8("你有中转站 / 公司内网 / 本地模型时选这个，Base URL 和模型名自己填"),
               QString(), QString(), QStringList(), QString(), QStringList() });

    return v;
}

QString guideAppName(int appIndex)
{
    switch (appIndex) {
    case 0: return QString::fromUtf8("Claude Code（写代码、改文件、跑命令）");
    case 1: return QString::fromUtf8("Codex CLI（OpenAI 编程智能体）");
    case 2: return QString::fromUtf8("OpenClaw（网页 / 微信 / QQ / 飞书聊天机器人）");
    case 3: return QString::fromUtf8("Hermes Agent（会自己学习的全能助手）");
    default: return QString();
    }
}

QString guideAppExeName(int appIndex)
{
    switch (appIndex) {
    case 0: return "ClaudeStudio.exe";
    case 1: return "CodexStudio.exe";
    case 2: return "OpenClawConsole.exe";
    case 3: return "HermesStudio.exe";
    default: return QString();
    }
}

/* ============================================================
 *  Runtime 位置
 * ============================================================ */
static bool looksLikeRuntimeRoot(const QString &d)
{
    if (d.isEmpty() || !QDir(d).exists())
        return false;
    return QFileInfo::exists(d + "/ClaudeCodePortable/bin/windows-x64/claude.exe")
           || QFileInfo::exists(d + "/CodexPortable-windows-x64/bin/windows-x64/codex.exe")
           || QFileInfo::exists(d + "/OpenClaw/openclaw.cmd")
           || QFileInfo::exists(d + "/Hermes/hermes.cmd");
}

QString locateRuntimeRootFrom(const QString &appDirIn)
{
    const QString appDir = QDir::cleanPath(QDir::fromNativeSeparators(appDirIn));

    /* 设置里手工指定过的优先 */
    {
        QSettings s(appDir + "/deploy_center_data/settings.ini", QSettings::IniFormat);
        const QString saved = QDir::fromNativeSeparators(s.value("runtime_root").toString().trimmed());
        if (looksLikeRuntimeRoot(saved))
            return QDir::cleanPath(saved);
    }

    const QStringList cands = QStringList()
                              << appDir + "/Runtime" << appDir + "/runtime"
                              << appDir + "/../Runtime" << appDir + "/../runtime"
                              << appDir + "/../../Runtime" << appDir + "/../../runtime"
                              << appDir + "/../../00_deploy_center/runtime"
                              << appDir + "/../00_deploy_center/runtime"
                              << appDir + "/../../../00_deploy_center/runtime"
                              << appDir + "/../../../../00_deploy_center/runtime"
                              << QDir::currentPath() + "/Runtime" << QDir::currentPath() + "/runtime"
                              << QDir::currentPath() + "/00_deploy_center/runtime"
                              << QDir::currentPath() + "/../00_deploy_center/runtime"
                              << QDir::currentPath() + "/../../00_deploy_center/runtime"
                              << QDir::homePath() + QString::fromUtf8("/aideploy/00_deploy_center/runtime")
                              << QDir::homePath() + QString::fromUtf8("/aideploy/deployed/AIDeploy-四智能体上位机/Runtime")
                              << QDir::currentPath() + QString::fromUtf8("/AIDeploy-四智能体上位机/Runtime");
    for (int i = 0; i < cands.size(); ++i) {
        const QString c = QDir::cleanPath(cands.at(i));
        if (looksLikeRuntimeRoot(c))
            return c;
    }
    return QString();
}

QString locateRuntimeRoot()
{
    return locateRuntimeRootFrom(QCoreApplication::applicationDirPath());
}

QString guideRuntimePath(const QString &runtimeRoot, int appIndex)
{
    switch (appIndex) {
    case 0: return QDir::cleanPath(runtimeRoot + "/ClaudeCodePortable");
    case 1: return QDir::cleanPath(runtimeRoot + "/CodexPortable-windows-x64");
    case 2: return QDir::cleanPath(runtimeRoot + "/OpenClaw");
    case 3: return QDir::cleanPath(runtimeRoot + "/Hermes");
    default: return QString();
    }
}

bool guideRuntimeReady(const QString &runtimeRoot, int appIndex)
{
    if (runtimeRoot.isEmpty())
        return false;
    const QString d = guideRuntimePath(runtimeRoot, appIndex);
    switch (appIndex) {
    case 0:
        return QFileInfo::exists(d + "/bin/windows-x64/claude.exe") && QFileInfo::exists(d + "/ClaudePortable.bat");
    case 1:
        return QFileInfo::exists(d + "/bin/windows-x64/codex.exe") && QFileInfo::exists(d + "/CodexPortable.bat");
    case 2:
        return QFileInfo::exists(d + "/openclaw.cmd") && QFileInfo::exists(d + "/node.exe");
    case 3:
        return QFileInfo::exists(d + "/hermes.cmd") && QFileInfo::exists(d + "/python/python.exe");
    default:
        return false;
    }
}

/* ============================================================
 *  小工具
 * ============================================================ */
static bool guideShellOpen(const QString &appKey, const QString &file, const QString &workDir = QString())
{
    return ::runtimeShellOpen(appKey, file, workDir) > 0;
}


static bool guideWriteFile(const QString &path, const QByteArray &data, QString *err, bool backup = true)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    if (backup && QFileInfo::exists(path)) {
        const QString bak = path + ".bak";
        if (QFileInfo::exists(bak))
            QFile::remove(bak);
        QFile::copy(path, bak);
    }
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        if (err) *err = QString::fromUtf8("无法写入 %1：%2").arg(QDir::toNativeSeparators(path), f.errorString());
        return false;
    }
    f.write(data);
    if (!f.commit()) {
        if (err) *err = QString::fromUtf8("写入失败 %1：%2").arg(QDir::toNativeSeparators(path), f.errorString());
        return false;
    }
    return true;
}

static QString guideTomlEscape(const QString &s)
{
    QString out;
    out.reserve(s.size() + 4);
    for (int i = 0; i < s.size(); ++i) {
        const QChar c = s.at(i);
        if (c == '\\')
            out += "\\\\";
        else if (c == '"')
            out += "\\\"";
        else
            out += c;
    }
    return out;
}

static QString guideRandomToken()
{
    QString hex;
    for (int i = 0; i < 5; ++i)
        hex += QString("%1").arg(QRandomGenerator::global()->generate(), 8, 16, QChar('0'));
    return hex.left(40);
}

/* ============================================================
 *  连接测试
 * ============================================================ */
QString guideTestConnection(const GuideConfig &cfg, bool *okOut)
{
    bool ok = false;
    QString base = cfg.baseUrl.trimmed();
    while (base.endsWith('/'))
        base.chop(1);

    QString msg;
    if (base.isEmpty() || cfg.apiKey.trimmed().isEmpty()) {
        if (okOut) *okOut = false;
        return QString::fromUtf8("请先填写 Base URL 和 API Key");
    }

    if (cfg.appIndex == 0) {
        /* Claude Code：POST {base}/v1/messages，max_tokens=1 */
        QJsonObject body;
        body.insert("model", cfg.model.trimmed());
        body.insert("max_tokens", 1);
        QJsonArray msgs;
        QJsonObject m;
        m.insert("role", "user");
        m.insert("content", "hi");
        msgs.append(m);
        body.insert("messages", msgs);

        QList<QPair<QByteArray, QByteArray> > headers;
        headers << qMakePair(QByteArray("Content-Type"), QByteArray("application/json"));
        headers << qMakePair(QByteArray("x-api-key"), cfg.apiKey.trimmed().toUtf8());
        headers << qMakePair(QByteArray("anthropic-version"), QByteArray("2023-06-01"));
        const HttpReply r = httpRequest("POST", base + "/v1/messages", headers,
                                        QJsonDocument(body).toJson(QJsonDocument::Compact), 20000);
        if (!r.ok) {
            msg = QString::fromUtf8("网络错误：%1").arg(r.error);
        } else if (r.status >= 200 && r.status < 300) {
            msg = QString::fromUtf8("✓ 连接成功（HTTP %1），Key 和地址都没问题").arg(r.status);
            ok = true;
        } else if (r.status == 401 || r.status == 403) {
            msg = QString::fromUtf8("✗ API Key 无效或没有权限（HTTP %1）").arg(r.status);
        } else if (r.status == 400 || r.status == 404 || r.status == 422) {
            msg = QString::fromUtf8("能连上服务器，但返回 HTTP %1：多半是模型名不对（当前：%2）").arg(r.status).arg(cfg.model);
        } else {
            msg = QString::fromUtf8("服务器返回 HTTP %1：%2").arg(r.status).arg(r.body.left(200));
        }
    } else {
        /* OpenAI 兼容：GET {base}/models */
        QList<QPair<QByteArray, QByteArray> > headers;
        headers << qMakePair(QByteArray("Authorization"), QByteArray("Bearer ") + cfg.apiKey.trimmed().toUtf8());
        headers << qMakePair(QByteArray("Accept"), QByteArray("application/json"));
        const HttpReply r = httpRequest("GET", base + "/models", headers, QByteArray(), 20000);
        if (!r.ok) {
            msg = QString::fromUtf8("网络错误：%1").arg(r.error);
        } else if (r.status >= 200 && r.status < 300) {
            int count = 0;
            const QJsonDocument doc = QJsonDocument::fromJson(r.body.toUtf8());
            if (doc.isObject())
                count = doc.object().value("data").toArray().size();
            msg = count > 0
                      ? QString::fromUtf8("✓ 连接成功（HTTP %1），返回了 %2 个模型").arg(r.status).arg(count)
                      : QString::fromUtf8("✓ 连接成功（HTTP %1）").arg(r.status);
            ok = true;
        } else if (r.status == 401 || r.status == 403) {
            msg = QString::fromUtf8("✗ API Key 无效或没有权限（HTTP %1）").arg(r.status);
        } else if (r.status == 400 || r.status == 404 || r.status == 422) {
            msg = QString::fromUtf8("能连上服务器（Base URL 大概没问题），但 /models 返回 HTTP %1；可以继续保存试试").arg(r.status);
            ok = true;
        } else {
            msg = QString::fromUtf8("服务器返回 HTTP %1：%2").arg(r.status).arg(r.body.left(200));
        }
    }
    if (okOut) *okOut = ok;
    return msg;
}

/* ============================================================
 *  写入配置：各 AI 的配置格式
 * ============================================================ */
static bool ensureCcSwitchTable(QSqlDatabase &db, QString *err)
{
    QSqlQuery q(db);
    if (!q.exec("CREATE TABLE IF NOT EXISTS providers ("
                " id TEXT NOT NULL, app_type TEXT NOT NULL, name TEXT NOT NULL,"
                " settings_config TEXT NOT NULL, website_url TEXT, category TEXT,"
                " created_at INTEGER, sort_index INTEGER, notes TEXT, icon TEXT,"
                " icon_color TEXT, meta TEXT NOT NULL DEFAULT '{}',"
                " is_current BOOLEAN NOT NULL DEFAULT 0,"
                " in_failover_queue BOOLEAN NOT NULL DEFAULT 0,"
                " PRIMARY KEY (id, app_type))")) {
        if (err) *err = q.lastError().text();
        return false;
    }
    return true;
}

/* Claude Code：写入 runtime\ClaudeCodePortable\data\.cc-switch\cc-switch.db */
static bool writeClaudeConfig(const GuideConfig &cfg, const QString &runtimeRoot, QString *err)
{
    const QString root = guideRuntimePath(runtimeRoot, 0);
    const QString dbPath = root + "/data/.cc-switch/cc-switch.db";
    QDir().mkpath(QFileInfo(dbPath).absolutePath());
    QDir().mkpath(root + "/data/.claude");

    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "guide_claude");
        db.setDatabaseName(dbPath);
        if (!db.open()) {
            if (err) *err = db.lastError().text();
            db = QSqlDatabase();
            QSqlDatabase::removeDatabase("guide_claude");
            return false;
        }
        ok = ensureCcSwitchTable(db, err);
        if (ok) {
            QJsonObject env;
            env.insert("ANTHROPIC_BASE_URL", cfg.baseUrl.trimmed());
            env.insert("ANTHROPIC_AUTH_TOKEN", cfg.apiKey.trimmed());
            if (!cfg.model.trimmed().isEmpty()) {
                env.insert("ANTHROPIC_MODEL", cfg.model.trimmed());
                if (cfg.baseUrl.contains("anthropic.com") || cfg.baseUrl.contains("openrouter.ai")) {
                    env.insert("ANTHROPIC_DEFAULT_SONNET_MODEL", cfg.model.trimmed());
                    env.insert("ANTHROPIC_DEFAULT_OPUS_MODEL", cfg.model.trimmed());
                    env.insert("ANTHROPIC_DEFAULT_HAIKU_MODEL", cfg.model.trimmed());
                }
            }
            QJsonObject settings;
            settings.insert("env", env);
            QJsonObject meta;
            meta.insert("apiFormat", "anthropic");
            const QString settingsStr = QString::fromUtf8(QJsonDocument(settings).toJson(QJsonDocument::Compact));
            const QString metaStr = QString::fromUtf8(QJsonDocument(meta).toJson(QJsonDocument::Compact));

            db.transaction();
            QSqlQuery u(db);
            u.exec("UPDATE providers SET is_current=0 WHERE app_type='claude'");

            QString id;
            QSqlQuery find(db);
            find.prepare("SELECT id FROM providers WHERE app_type='claude' AND name=?");
            find.addBindValue(cfg.providerName);
            if (find.exec() && find.next())
                id = find.value(0).toString();
            find.finish();

            if (id.isEmpty()) {
                id = QUuid::createUuid().toString(QUuid::WithoutBraces);
                QSqlQuery ins(db);
                ins.prepare("INSERT INTO providers (id, app_type, name, settings_config,"
                            " created_at, sort_index, meta, is_current)"
                            " VALUES (?, 'claude', ?, ?, ?, 0, ?, 1)");
                ins.addBindValue(id);
                ins.addBindValue(cfg.providerName);
                ins.addBindValue(settingsStr);
                ins.addBindValue(QDateTime::currentMSecsSinceEpoch());
                ins.addBindValue(metaStr);
                ok = ins.exec();
                if (!ok && err) *err = ins.lastError().text();
            } else {
                QSqlQuery upd(db);
                upd.prepare("UPDATE providers SET settings_config=?, meta=?, is_current=1"
                            " WHERE id=? AND app_type='claude'");
                upd.addBindValue(settingsStr);
                upd.addBindValue(metaStr);
                upd.addBindValue(id);
                ok = upd.exec();
                if (!ok && err) *err = upd.lastError().text();
            }
            if (ok)
                ok = db.commit();
            else
                db.rollback();
        }
        db.close();
    }
    QSqlDatabase::removeDatabase("guide_claude");
    return ok;
}

/* Codex：写 cc-switch.db + data\.codex\auth.json + config.toml */
static bool writeCodexConfig(const GuideConfig &cfg, const QString &runtimeRoot, QString *err)
{
    const QString root = guideRuntimePath(runtimeRoot, 1);
    const QString codexHome = root + "/data/.codex";
    QDir().mkpath(codexHome);

    /* 1) cc-switch.db（这样打开 CodexStudio 也能看到这个供应商） */
    {
        const QString dbPath = root + "/data/.cc-switch/cc-switch.db";
        QDir().mkpath(QFileInfo(dbPath).absolutePath());
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "guide_codex");
        db.setDatabaseName(dbPath);
        if (db.open() && ensureCcSwitchTable(db, err)) {
            QJsonObject env;
            env.insert("OPENAI_BASE_URL", cfg.baseUrl.trimmed());
            env.insert("OPENAI_API_KEY", cfg.apiKey.trimmed());
            if (!cfg.model.trimmed().isEmpty())
                env.insert("CODEX_MODEL", cfg.model.trimmed());
            QJsonObject settings;
            settings.insert("env", env);
            QJsonObject meta;
            meta.insert("apiFormat", "openai");
            const QString settingsStr = QString::fromUtf8(QJsonDocument(settings).toJson(QJsonDocument::Compact));
            const QString metaStr = QString::fromUtf8(QJsonDocument(meta).toJson(QJsonDocument::Compact));
            db.transaction();
            QSqlQuery u(db);
            u.exec("UPDATE providers SET is_current=0 WHERE app_type='codex'");
            QString id;
            QSqlQuery find(db);
            find.prepare("SELECT id FROM providers WHERE app_type='codex' AND name=?");
            find.addBindValue(cfg.providerName);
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
                ins.addBindValue(cfg.providerName);
                ins.addBindValue(settingsStr);
                ins.addBindValue(QDateTime::currentMSecsSinceEpoch());
                ins.addBindValue(metaStr);
                ins.exec();
            } else {
                QSqlQuery upd(db);
                upd.prepare("UPDATE providers SET settings_config=?, meta=?, is_current=1"
                            " WHERE id=? AND app_type='codex'");
                upd.addBindValue(settingsStr);
                upd.addBindValue(metaStr);
                upd.addBindValue(id);
                upd.exec();
            }
            db.commit();
        }
        db.close();
        QSqlDatabase::removeDatabase("guide_codex");
    }

    /* 2) auth.json */
    QJsonObject auth;
    auth.insert("OPENAI_API_KEY", cfg.apiKey.trimmed());
    if (!guideWriteFile(codexHome + "/auth.json", QJsonDocument(auth).toJson(QJsonDocument::Indented), err))
        return false;

    /* 3) config.toml */
    const QString base = cfg.baseUrl.trimmed();
    const bool officialOpenai = (base == QLatin1String("https://api.openai.com/v1"));
    QString toml;
    if (!officialOpenai) {
        toml += "model_provider = \"custom\"\n";
        toml += QString("model = \"%1\"\n").arg(guideTomlEscape(cfg.model.trimmed()));
        toml += "\n[model_providers.custom]\n";
        toml += QString("name = \"%1\"\n").arg(guideTomlEscape(cfg.providerName));
        toml += QString("base_url = \"%1\"\n").arg(guideTomlEscape(base));
        toml += "wire_api = \"responses\"\n";
        toml += "env_key = \"OPENAI_API_KEY\"\n";
    } else {
        toml += QString("model = \"%1\"\n").arg(guideTomlEscape(cfg.model.trimmed()));
    }
    return guideWriteFile(codexHome + "/config.toml", toml.toUtf8(), err);
}

/* OpenClaw：写 runtime\OpenClaw\data\.openclaw\openclaw.json */
static bool writeOpenClawConfig(const GuideConfig &cfg, const QString &runtimeRoot, QString *err)
{
    const QString root = guideRuntimePath(runtimeRoot, 2);
    const QString dataDir = root + "/data";
    const QString configPath = dataDir + "/.openclaw/openclaw.json";
    QDir().mkpath(dataDir + "/.openclaw");
    QDir().mkpath(dataDir + "/workspace");

    QJsonObject doc;
    if (QFileInfo::exists(configPath)) {
        QFile f(configPath);
        if (f.open(QIODevice::ReadOnly)) {
            const QJsonDocument old = QJsonDocument::fromJson(f.readAll());
            f.close();
            if (old.isObject())
                doc = old.object();
        }
    }

    const QString pid = cfg.providerId.isEmpty() ? QString("custom") : cfg.providerId;

    /* models.providers.<pid> */
    QJsonObject models = doc.value("models").toObject();
    if (!models.contains("mode"))
        models.insert("mode", "replace");
    QJsonObject providers = models.value("providers").toObject();
    QJsonObject prov;
    prov.insert("api", "openai-completions");
    prov.insert("apiKey", cfg.apiKey.trimmed());
    prov.insert("baseUrl", cfg.baseUrl.trimmed());
    QJsonArray modelArr;
    QJsonObject mobj;
    mobj.insert("id", cfg.model.trimmed());
    mobj.insert("name", cfg.model.trimmed());
    QJsonArray inputArr;
    inputArr.append("text");
    mobj.insert("input", inputArr);
    modelArr.append(mobj);
    prov.insert("models", modelArr);
    providers.insert(pid, prov);
    models.insert("providers", providers);
    doc.insert("models", models);

    /* agents */
    const QString primary = pid + "/" + cfg.model.trimmed();
    QJsonObject agents = doc.value("agents").toObject();
    QJsonObject defaults = agents.value("defaults").toObject();
    QJsonObject model = defaults.value("model").toObject();
    model.insert("primary", primary);
    /* 只保留供应商仍存在的 fallback，且不能等于 primary */
    QJsonArray oldFb = model.value("fallbacks").toArray();
    QJsonArray newFb;
    for (int i = 0; i < oldFb.size(); ++i) {
        const QString fb = oldFb.at(i).toString();
        const int slash = fb.indexOf('/');
        if (slash > 0 && fb != primary && providers.contains(fb.left(slash)))
            newFb.append(fb);
    }
    model.insert("fallbacks", newFb);
    defaults.insert("model", model);

    QJsonObject modelMap = defaults.value("models").toObject();
    modelMap.insert(primary, QJsonObject());
    defaults.insert("models", modelMap);
    defaults.insert("workspace", QDir::toNativeSeparators(dataDir + "/workspace"));
    agents.insert("defaults", defaults);
    if (!agents.contains("list"))
        agents.insert("list", QJsonArray());
    doc.insert("agents", agents);

    /* gateway：本机回环 + 随机令牌 */
    QJsonObject gw = doc.value("gateway").toObject();
    gw.insert("port", gw.value("port").toInt(18789) > 0 ? gw.value("port").toInt(18789) : 18789);
    gw.insert("bind", "loopback");
    gw.insert("mode", "local");
    QJsonObject auth = gw.value("auth").toObject();
    QString token = auth.value("token").toString();
    if (token.isEmpty() || token == "jcc-portable-default-token-2026" || token.size() < 24)
        token = guideRandomToken();
    auth.insert("mode", "token");
    auth.insert("token", token);
    gw.insert("auth", auth);
    QJsonObject ui = gw.value("controlUi").toObject();
    ui.insert("enabled", true);
    ui.insert("allowInsecureAuth", true);
    QJsonArray origins = ui.value("allowedOrigins").toArray();
    if (origins.isEmpty()) {
        origins.append("http://localhost:18789");
        origins.append("http://127.0.0.1:18789");
        origins.append("http://localhost:1420");
        origins.append("http://127.0.0.1:1420");
        origins.append("http://tauri.localhost");
        origins.append("https://tauri.localhost");
        origins.append("tauri://localhost");
    }
    ui.insert("allowedOrigins", origins);
    gw.insert("controlUi", ui);
    doc.insert("gateway", gw);

    if (!doc.contains("tools")) {
        QJsonObject tools;
        tools.insert("profile", "full");
        QJsonObject sessions;
        sessions.insert("visibility", "all");
        tools.insert("sessions", sessions);
        doc.insert("tools", tools);
    }

    return guideWriteFile(configPath, QJsonDocument(doc).toJson(QJsonDocument::Indented), err);
}

/* Hermes：改写 config.yaml 的 model: 块 + .env */
static QString guideYamlQuote(const QString &s)
{
    QString out = s;
    out.replace("\\", "\\\\");
    out.replace("\"", "\\\"");
    return "\"" + out + "\"";
}

static QString rewriteHermesModelBlock(const QString &textIn, const QString &model,
                                       const QString &provider, const QString &baseUrl,
                                       const QString &apiKey)
{
    QStringList lines = textIn.split('\n');
    int modelLine = -1;
    for (int i = 0; i < lines.size(); ++i) {
        const QString &ln = lines.at(i);
        if (ln.trimmed() == "model:" && !ln.startsWith(' ') && !ln.startsWith('\t')) {
            modelLine = i;
            break;
        }
    }

    QString indent = "  ";
    if (modelLine >= 0) {
        /* 找块里的缩进 */
        for (int i = modelLine + 1; i < lines.size(); ++i) {
            const QString &ln = lines.at(i);
            if (ln.trimmed().isEmpty() || ln.trimmed().startsWith('#'))
                continue;
            if (!ln.at(0).isSpace())
                break;
            QString ind;
            for (int k = 0; k < ln.size() && ln.at(k).isSpace(); ++k)
                ind += ln.at(k);
            indent = ind;
            break;
        }
        /* 找块结束（下一个顶层非注释行） */
        int end = lines.size();
        for (int i = modelLine + 1; i < lines.size(); ++i) {
            const QString &ln = lines.at(i);
            if (ln.trimmed().isEmpty() || ln.trimmed().startsWith('#'))
                continue;
            if (!ln.at(0).isSpace()) {
                end = i;
                break;
            }
        }

        bool fDefault = false, fProvider = false, fBase = false, fKey = false;
        for (int i = modelLine + 1; i < end; ++i) {
            QString &ln = lines[i];
            const QString t = ln.trimmed();
            if (t.startsWith("default:")) {
                ln = indent + "default: " + guideYamlQuote(model);
                fDefault = true;
            } else if (t.startsWith("model:") && ln.startsWith(' ')) {
                /* 兼容 "model:" 作为字段名，不常见，忽略 */
            } else if (t.startsWith("provider:")) {
                ln = indent + "provider: " + guideYamlQuote(provider);
                fProvider = true;
            } else if (t.startsWith("base_url:")) {
                ln = indent + "base_url: " + guideYamlQuote(baseUrl);
                fBase = true;
            } else if (t.startsWith("api_key:")) {
                ln = indent + "api_key: " + guideYamlQuote(apiKey);
                fKey = true;
            }
        }
        QStringList inserts;
        if (!fProvider)
            inserts << indent + "provider: " + guideYamlQuote(provider);
        if (!fBase)
            inserts << indent + "base_url: " + guideYamlQuote(baseUrl);
        if (!fKey)
            inserts << indent + "api_key: " + guideYamlQuote(apiKey);
        if (!fDefault)
            inserts.prepend(indent + "default: " + guideYamlQuote(model));
        for (int k = inserts.size() - 1; k >= 0; --k)
            lines.insert(modelLine + 1, inserts.at(k));
        return lines.join('\n');
    }

    /* 没有 model: 块 —— 追加在文件末尾 */
    QString out = textIn;
    if (!out.endsWith('\n') && !out.isEmpty())
        out += "\n";
    out += "model:\n";
    out += indent + "default: " + guideYamlQuote(model) + "\n";
    out += indent + "provider: " + guideYamlQuote(provider) + "\n";
    out += indent + "base_url: " + guideYamlQuote(baseUrl) + "\n";
    out += indent + "api_key: " + guideYamlQuote(apiKey) + "\n";
    return out;
}

static QString upsertEnvText(const QString &textIn, const QList<QPair<QString, QString> > &kv)
{
    QStringList lines = textIn.split('\n');
    for (int k = 0; k < kv.size(); ++k) {
        const QString key = kv.at(k).first;
        const QString val = kv.at(k).second;
        bool found = false;
        for (int i = 0; i < lines.size(); ++i) {
            const QString t = lines.at(i).trimmed();
            if (t.startsWith(key + "=")) {
                lines[i] = key + "=" + val;
                found = true;
                break;
            }
        }
        if (!found)
            lines.append(key + "=" + val);
    }
    return lines.join('\n');
}

static bool writeHermesConfig(const GuideConfig &cfg, const QString &runtimeRoot, QString *err)
{
    const QString home = guideRuntimePath(runtimeRoot, 3) + "/home";
    QDir().mkpath(home);

    const QString configPath = home + "/config.yaml";
    QFile f(configPath);
    if (!f.open(QIODevice::ReadOnly)) {
        if (err) *err = QString::fromUtf8("打不开 %1：%2").arg(QDir::toNativeSeparators(configPath), f.errorString());
        return false;
    }
    QString yaml = QString::fromUtf8(f.readAll());
    f.close();

    /* Hermes 中：OpenRouter 用 provider=openrouter；其他 OpenAI 兼容端点用 provider=custom */
    const QString provider = (cfg.providerId == "openrouter") ? "openrouter" : "custom";
    const QString newYaml = rewriteHermesModelBlock(yaml, cfg.model.trimmed(), provider,
                                                    cfg.baseUrl.trimmed(), cfg.apiKey.trimmed());
    if (!guideWriteFile(configPath, newYaml.toUtf8(), err))
        return false;

    const QString envPath = home + "/.env";
    QString envText;
    QFile ef(envPath);
    if (ef.open(QIODevice::ReadOnly)) {
        envText = QString::fromUtf8(ef.readAll());
        ef.close();
    }
    QList<QPair<QString, QString> > kv;
    if (provider == "openrouter") {
        kv.append(qMakePair(QString("OPENROUTER_API_KEY"), cfg.apiKey.trimmed()));
    } else {
        kv.append(qMakePair(QString("OPENAI_API_KEY"), cfg.apiKey.trimmed()));
        kv.append(qMakePair(QString("OPENAI_BASE_URL"), cfg.baseUrl.trimmed()));
    }
    const QString newEnv = upsertEnvText(envText, kv);
    return guideWriteFile(envPath, newEnv.toUtf8(), err);
}

bool guideApplyConfig(const GuideConfig &cfg, const QString &runtimeRoot, QString *err)
{
    if (!guideRuntimeReady(runtimeRoot, cfg.appIndex)) {
        if (err) *err = QString::fromUtf8("找不到 %1 的运行程序（Runtime 不完整）").arg(guideAppName(cfg.appIndex));
        return false;
    }
    switch (cfg.appIndex) {
    case 0: return writeClaudeConfig(cfg, runtimeRoot, err);
    case 1: return writeCodexConfig(cfg, runtimeRoot, err);
    case 2: return writeOpenClawConfig(cfg, runtimeRoot, err);
    case 3: return writeHermesConfig(cfg, runtimeRoot, err);
    default:
        if (err) *err = QString::fromUtf8("未知的 AI 编号");
        return false;
    }
}

QString guideApplyTargetDesc(const GuideConfig &cfg, const QString &runtimeRoot)
{
    switch (cfg.appIndex) {
    case 0: return QDir::toNativeSeparators(guideRuntimePath(runtimeRoot, 0) + "/data/.cc-switch/cc-switch.db");
    case 1: return QDir::toNativeSeparators(guideRuntimePath(runtimeRoot, 1) + "/data/.codex/auth.json + config.toml");
    case 2: return QDir::toNativeSeparators(guideRuntimePath(runtimeRoot, 2) + "/data/.openclaw/openclaw.json");
    case 3: return QDir::toNativeSeparators(guideRuntimePath(runtimeRoot, 3) + "/home/config.yaml + .env");
    default: return QString();
    }
}

/* ============================================================
 *  启动 AI
 * ============================================================ */
bool guideLaunchApp(const GuideConfig &cfg, const QString &runtimeRoot, QString *err)
{
    const QString dir = guideRuntimePath(runtimeRoot, cfg.appIndex);
    const QString nativeDir = QDir::toNativeSeparators(dir);

    if (cfg.appIndex == 0 || cfg.appIndex == 1) {
        const QString bat = dir + (cfg.appIndex == 0 ? "/ClaudePortable.bat" : "/CodexPortable.bat");
        if (!QFileInfo::exists(bat)) {
            if (err) *err = QString::fromUtf8("找不到启动脚本：%1").arg(QDir::toNativeSeparators(bat));
            return false;
        }
        if (!guideShellOpen(cfg.appIndex == 0 ? "claude" : "codex", bat, dir)) {
            if (err) *err = QString::fromUtf8("无法启动：%1").arg(QDir::toNativeSeparators(bat));
            return false;
        }
        return true;
    }

    if (cfg.appIndex == 2) {
        const QString dataDir = dir + "/data";
        const QString bat = dir + "/run_gateway.bat";
        QStringList lines;
        lines << "@echo off";
        lines << "chcp 65001 >nul";
        lines << "title OpenClaw Gateway";
        lines << QString("set \"OPENCLAW_STATE_DIR=%1\"").arg(QDir::toNativeSeparators(dataDir + "/.openclaw"));
        lines << QString("cd /d \"%1\"").arg(nativeDir);
        lines << QString("call \"%1\" gateway").arg(QDir::toNativeSeparators(dir + "/openclaw.cmd"));
        lines << "echo.";
        lines << "echo [OpenClaw] gateway exited, code=%ERRORLEVEL%";
        lines << "pause";
        QString e;
        if (!guideWriteFile(bat, lines.join("\r\n").toUtf8(), &e, false)) {
            if (err) *err = e;
            return false;
        }
        if (!guideShellOpen("openclaw", bat, dir)) {
            if (err) *err = QString::fromUtf8("无法启动 OpenClaw 网关");
            return false;
        }
        /* 网关启动需要几秒，稍后自动打开 Web 控制台 */
        QTimer::singleShot(6000, []() {
            QDesktopServices::openUrl(QUrl("http://127.0.0.1:18789/"));
        });
        return true;
    }

    if (cfg.appIndex == 3) {
        const QString home = dir + "/home";
        const QString bat = dir + "/run_hermes.bat";
        QStringList lines;
        lines << "@echo off";
        lines << "chcp 65001 >nul";
        lines << "title Hermes Agent";
        lines << QString("set \"HERMES_HOME=%1\"").arg(QDir::toNativeSeparators(home));
        lines << QString("cd /d \"%1\"").arg(nativeDir);
        lines << QString("call \"%1\" chat").arg(QDir::toNativeSeparators(dir + "/hermes.cmd"));
        lines << "echo.";
        lines << "echo [Hermes] exited, code=%ERRORLEVEL%";
        lines << "pause";
        QString e;
        if (!guideWriteFile(bat, lines.join("\r\n").toUtf8(), &e, false)) {
            if (err) *err = e;
            return false;
        }
        if (!guideShellOpen("hermes", bat, dir)) {
            if (err) *err = QString::fromUtf8("无法启动 Hermes");
            return false;
        }
        return true;
    }

    if (err) *err = QString::fromUtf8("未知的 AI 编号");
    return false;
}

/* ============================================================
 *  向导界面
 * ============================================================ */
static const char *kGuideQss =
    "* { font-family: \"Microsoft YaHei UI\", \"Microsoft YaHei\", \"Segoe UI\", sans-serif;"
    "    font-size: 9.5pt; color: #1f2937; }"
    "GuideDialog, QDialog { background: #f3f6f9; }"
    "QFrame#gHeader { background: #123c56; }"
    "QLabel#gTitle { color: #ffffff; font-size: 14pt; font-weight: bold; }"
    "QLabel#gSub { color: #a9c9dc; font-size: 8.5pt; }"
    "QLabel#gStep { color: #0b4d77; font-size: 12pt; font-weight: bold; }"
    "QPushButton#gCard { background: #ffffff; border: 2px solid #d9e2ea; border-radius: 10px;"
    "    text-align: left; padding: 14px 16px; font-size: 10.5pt; color: #1f3a4d; }"
    "QPushButton#gCard:hover { border-color: #7fb2d3; background: #f7fbfe; }"
    "QPushButton#gCard:checked { border: 2px solid #166a9a; background: #e6f2fa; color: #0b4d77; }"
    "QLabel#gOk { color: #1b7f4b; font-size: 8.5pt; }"
    "QLabel#gBad { color: #b26a00; font-size: 8.5pt; }"
    "QPushButton { background: #ffffff; border: 1px solid #bccbd8; border-radius: 5px;"
    "    padding: 7px 14px; color: #1f3a4d; }"
    "QPushButton:hover { background: #eaf3fa; border-color: #9fc0d8; }"
    "QPushButton[primary=\"true\"] { background: #166a9a; color: #ffffff; border: 1px solid #166a9a; font-weight: bold; }"
    "QPushButton[primary=\"true\"]:hover { background: #1d7eb4; }"
    "QPushButton[primary=\"true\"]:disabled { background: #9fc0d3; border-color: #9fc0d3; }"
    "QLineEdit, QComboBox { background: #ffffff; border: 1px solid #c7d3de; border-radius: 5px;"
    "    padding: 5px 8px; selection-background-color: #bcdcf3; selection-color: #0f2f44; }"
    "QLineEdit:focus, QComboBox:focus { border: 1px solid #2380b5; }"
    "QLabel#gSummary { color: #1f3a4d; font-size: 10.5pt; }"
    "QLabel#gNote { color: #51677a; font-size: 9pt; }"
    "QLabel#gTest { font-size: 9pt; }";

static QPushButton *guideMakeButton(const QString &text, QWidget *parent, bool primary = false)
{
    QPushButton *b = new QPushButton(text, parent);
    if (primary)
        b->setProperty("primary", true);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

GuideDialog::GuideDialog(const QString &runtimeRoot, QWidget *parent)
    : QDialog(parent), m_runtimeRoot(runtimeRoot), m_app(-1), m_step(0),
      m_stepLbl(nullptr), m_stack(nullptr), m_summary(nullptr),
      m_btnNext(nullptr), m_btnStart(nullptr), m_btnSaveOnly(nullptr), m_btnBack(nullptr)
{
    setWindowTitle(QString::fromUtf8("AIDeploy 新手向导 —— 三步用上 AI"));
    setStyleSheet(QString::fromLatin1(kGuideQss));
    resize(860, 600);
    setMinimumSize(800, 560);

    for (int i = 0; i < 4; ++i) {
        m_cards[i] = nullptr;
        m_cardStatus[i] = nullptr;
    }

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    QFrame *header = new QFrame(this);
    header->setObjectName("gHeader");
    header->setFixedHeight(62);
    QHBoxLayout *hl = new QHBoxLayout(header);
    hl->setContentsMargins(18, 8, 18, 8);
    QVBoxLayout *ht = new QVBoxLayout;
    ht->setSpacing(1);
    QLabel *title = new QLabel(QString::fromUtf8("AIDeploy 新手向导"), header);
    title->setObjectName("gTitle");
    QLabel *sub = new QLabel(QString::fromUtf8("不用懂配置：选一个 AI → 粘贴 API Key → 自动写配置并启动，三步搞定"), header);
    sub->setObjectName("gSub");
    ht->addWidget(title);
    ht->addWidget(sub);
    hl->addLayout(ht);
    hl->addStretch();
    root->addWidget(header);

    QWidget *body = new QWidget(this);
    QVBoxLayout *bl = new QVBoxLayout(body);
    bl->setContentsMargins(18, 14, 18, 14);
    bl->setSpacing(10);

    m_stepLbl = new QLabel(body);
    m_stepLbl->setObjectName("gStep");
    bl->addWidget(m_stepLbl);

    m_stack = new QStackedWidget(body);
    bl->addWidget(m_stack, 1);

    /* ---------- 第 1 页：选 AI ---------- */
    QWidget *page0 = new QWidget;
    QVBoxLayout *p0 = new QVBoxLayout(page0);
    p0->setContentsMargins(0, 0, 0, 0);
    p0->setSpacing(10);

    QGridLayout *grid = new QGridLayout;
    grid->setSpacing(10);
    const QStringList cardTexts = QStringList()
        << QString::fromUtf8("① Claude Code\n写代码、改文件、跑命令的终端助手\n（推荐第一次用）")
        << QString::fromUtf8("② Codex CLI\nOpenAI 的编程智能体，终端里改代码\n（OpenAI 兼容协议）")
        << QString::fromUtf8("③ OpenClaw\n聊天机器人：网页聊天，可接微信/QQ/飞书\n（OpenAI 兼容协议）")
        << QString::fromUtf8("④ Hermes Agent\n会自己学习、有记忆的全能助手\n（OpenAI 兼容协议）");
    for (int i = 0; i < 4; ++i) {
        QPushButton *card = new QPushButton(cardTexts.at(i), page0);
        card->setObjectName("gCard");
        card->setCheckable(true);
        card->setMinimumHeight(118);
        card->setCursor(Qt::PointingHandCursor);
        connect(card, &QPushButton::clicked, this, [this, i]() {
            m_app = i;
            refreshCards();
        });
        m_cards[i] = card;

        QLabel *st = new QLabel(page0);
        m_cardStatus[i] = st;
        grid->addWidget(card, i / 2, i % 2);

        /* 状态行叠在卡片下面：为了简单，直接在卡片下方加一行文字 */
        QWidget *cell = new QWidget(page0);
        QVBoxLayout *cl = new QVBoxLayout(cell);
        cl->setContentsMargins(2, 0, 2, 0);
        cl->setSpacing(2);
        QVBoxLayout *wrap = new QVBoxLayout;
        wrap->setContentsMargins(0, 0, 0, 0);
        wrap->addWidget(card);
        wrap->addWidget(st);
        cl->addLayout(wrap);
        grid->removeWidget(card);
        grid->addWidget(cell, i / 2, i % 2);
    }
    p0->addLayout(grid);
    QLabel *hint = new QLabel(QString::fromUtf8(
        "第一次用建议先试 ① Claude Code 或 ② Codex CLI：程序会选供应商 → 让你粘贴 API Key → 自动写好配置并打开黑窗口，在里面直接打字提问即可。\n"
        "所有 AI 的运行程序都已经内置在本文件夹的 Runtime 里，不需要再安装任何东西。"), page0);
    hint->setObjectName("gNote");
    hint->setWordWrap(true);
    p0->addWidget(hint);
    p0->addStretch();

    QHBoxLayout *bar0 = new QHBoxLayout;
    bar0->addStretch();
    QPushButton *cancel0 = guideMakeButton(QString::fromUtf8("取消"), page0);
    m_btnNext = guideMakeButton(QString::fromUtf8("下一步：填写 API Key  >"), page0, true);
    m_btnNext->setEnabled(false);
    bar0->addWidget(cancel0);
    bar0->addWidget(m_btnNext);
    p0->addLayout(bar0);

    connect(cancel0, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_btnNext, &QPushButton::clicked, this, &GuideDialog::onNext);

    /* ---------- 第 2 页：确认并启动 ---------- */
    QWidget *page1 = new QWidget;
    QVBoxLayout *p1 = new QVBoxLayout(page1);
    p1->setContentsMargins(0, 0, 0, 0);
    p1->setSpacing(12);

    QFrame *card = new QFrame(page1);
    card->setStyleSheet("QFrame { background:#ffffff; border:1px solid #d9e2ea; border-radius:10px; }");
    QVBoxLayout *cl = new QVBoxLayout(card);
    cl->setContentsMargins(20, 18, 20, 18);
    m_summary = new QLabel(card);
    m_summary->setObjectName("gSummary");
    m_summary->setWordWrap(true);
    m_summary->setTextFormat(Qt::RichText);
    cl->addWidget(m_summary);
    p1->addWidget(card);

    QLabel *note = new QLabel(QString::fromUtf8(
        "点「写入配置并启动 AI」后会做两件事：\n"
        "  1. 把你的供应商 / 模型 / API Key 写进这个 AI 的配置文件；\n"
        "  2. 新开一个黑色窗口运行 AI。窗口别关，在里面输入问题按回车即可。\n"
        "以后每次想用，也可以直接双击本文件夹里的「一键开始.bat」再走一遍。"), page1);
    note->setObjectName("gNote");
    note->setWordWrap(true);
    p1->addWidget(note);
    p1->addStretch();

    QHBoxLayout *bar1 = new QHBoxLayout;
    m_btnBack = guideMakeButton(QString::fromUtf8("< 上一步"), page1);
    m_btnSaveOnly = guideMakeButton(QString::fromUtf8("只保存配置，不启动"), page1);
    m_btnStart = guideMakeButton(QString::fromUtf8("写入配置并启动 AI（推荐）"), page1, true);
    m_btnStart->setMinimumHeight(40);
    bar1->addWidget(m_btnBack);
    bar1->addStretch();
    bar1->addWidget(m_btnSaveOnly);
    bar1->addWidget(m_btnStart);
    p1->addLayout(bar1);

    connect(m_btnBack, &QPushButton::clicked, this, &GuideDialog::onBack);
    connect(m_btnStart, &QPushButton::clicked, this, &GuideDialog::onStart);
    connect(m_btnSaveOnly, &QPushButton::clicked, this, &GuideDialog::onSaveOnly);

    m_stack->addWidget(page0);
    m_stack->addWidget(page1);
    m_stack->setCurrentIndex(0);

    root->addWidget(body, 1);

    m_stepLbl->setText(QString::fromUtf8("第 1 步 / 共 2 步：点一下你想用的 AI"));
    refreshCards();
}

void GuideDialog::refreshCards()
{
    for (int i = 0; i < 4; ++i) {
        if (!m_cards[i])
            continue;
        m_cards[i]->setChecked(i == m_app);
        const bool ready = guideRuntimeReady(m_runtimeRoot, i);
        if (ready) {
            m_cardStatus[i]->setText(QString::fromUtf8("✓ 运行程序已内置，可以直接用"));
            m_cardStatus[i]->setObjectName("gOk");
        } else {
            m_cardStatus[i]->setText(QString::fromUtf8("⚠ 没有找到运行程序（请重新「一键部署」生成完整文件夹）"));
            m_cardStatus[i]->setObjectName("gBad");
        }
        m_cardStatus[i]->setStyleSheet(ready ? "color:#1b7f4b; font-size:8.5pt;" : "color:#b26a00; font-size:8.5pt;");
    }
    if (m_btnNext)
        m_btnNext->setEnabled(m_app >= 0 && guideRuntimeReady(m_runtimeRoot, m_app));
}

void GuideDialog::onNext()
{
    if (m_app < 0)
        return;
    if (!guideRuntimeReady(m_runtimeRoot, m_app)) {
        QMessageBox::warning(this, QString::fromUtf8("缺少运行程序"),
                             QString::fromUtf8("这个 AI 的运行程序还没有部署完整，请回到部署中心重新点「一键部署（全部 4 个程序）」。"));
        return;
    }
    if (!showProviderDialog())
        return;

    updateSummary();
    m_step = 1;
    m_stack->setCurrentIndex(1);
    m_stepLbl->setText(QString::fromUtf8("第 2 步 / 共 2 步：确认信息，然后启动"));
}

void GuideDialog::onBack()
{
    m_step = 0;
    m_stack->setCurrentIndex(0);
    m_stepLbl->setText(QString::fromUtf8("第 1 步 / 共 2 步：点一下你想用的 AI"));
}

void GuideDialog::updateSummary()
{
    QString keyMasked = m_cfg.apiKey;
    if (keyMasked.size() > 12)
        keyMasked = keyMasked.left(6) + "……" + keyMasked.right(4);

    QString html;
    html += QString::fromUtf8("<p style='font-size:11pt;'><b>将要启动：</b>%1</p>").arg(guideAppName(m_cfg.appIndex).toHtmlEscaped());
    html += QString::fromUtf8("<table cellspacing='6'>");
    html += QString::fromUtf8("<tr><td style='color:#64748b;'>供应商</td><td><b>%1</b></td></tr>").arg(m_cfg.providerName.toHtmlEscaped());
    html += QString::fromUtf8("<tr><td style='color:#64748b;'>模型</td><td><b>%1</b></td></tr>").arg(m_cfg.model.toHtmlEscaped());
    html += QString::fromUtf8("<tr><td style='color:#64748b;'>Base URL</td><td>%1</td></tr>").arg(m_cfg.baseUrl.toHtmlEscaped());
    html += QString::fromUtf8("<tr><td style='color:#64748b;'>API Key</td><td>%1</td></tr>").arg(keyMasked.toHtmlEscaped());
    html += QString::fromUtf8("<tr><td style='color:#64748b;'>写入位置</td><td style='color:#51677a; font-size:9pt;'>%1</td></tr>")
                .arg(guideApplyTargetDesc(m_cfg, m_runtimeRoot).toHtmlEscaped());
    html += QString::fromUtf8("</table>");
    html += QString::fromUtf8("<p style='color:#b26a00;'>提示：API Key 只保存在你本机的配置文件里，不会上传到任何其他地方。</p>");
    m_summary->setText(html);
}

bool GuideDialog::showProviderDialog()
{
    const QVector<GuideProviderPreset> all = guidePresets();
    QVector<GuideProviderPreset> list;
    for (int i = 0; i < all.size(); ++i) {
        const GuideProviderPreset &p = all.at(i);
        if (p.id == "custom") {
            list.append(p);
        } else if (m_app == 0) {
            if (!p.claudeBase.isEmpty())
                list.append(p);
        } else {
            if (!p.openaiBase.isEmpty())
                list.append(p);
        }
    }

    QDialog dlg(this);
    dlg.setWindowTitle(QString::fromUtf8("填写 API Key —— %1").arg(guideAppName(m_app)));
    dlg.setStyleSheet(QString::fromLatin1(kGuideQss));
    dlg.resize(600, 460);
    dlg.setMinimumWidth(560);

    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(18, 16, 18, 14);
    lay->setSpacing(10);

    QLabel *head = new QLabel(QString::fromUtf8("选择模型供应商，粘贴你的 API Key"), &dlg);
    head->setStyleSheet("font-size:12pt; font-weight:bold; color:#0b4d77;");
    lay->addWidget(head);

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight);
    form->setHorizontalSpacing(10);
    form->setVerticalSpacing(9);

    QComboBox *cbProv = new QComboBox(&dlg);
    for (int i = 0; i < list.size(); ++i)
        cbProv->addItem(list.at(i).name);
    form->addRow(QString::fromUtf8("供应商："), cbProv);

    QLabel *lblNote = new QLabel(&dlg);
    lblNote->setWordWrap(true);
    lblNote->setStyleSheet("color:#51677a; font-size:9pt;");
    form->addRow(QString(), lblNote);

    QPushButton *btnKey = guideMakeButton(QString::fromUtf8("去申请 API Key（打开网页）"), &dlg);
    form->addRow(QString(), btnKey);

    QLineEdit *edBase = new QLineEdit(&dlg);
    edBase->setPlaceholderText("https://...");
    form->addRow(QString::fromUtf8("Base URL："), edBase);

    QComboBox *cbModel = new QComboBox(&dlg);
    cbModel->setEditable(true);
    form->addRow(QString::fromUtf8("模型："), cbModel);

    QHBoxLayout *keyRow = new QHBoxLayout;
    QLineEdit *edKey = new QLineEdit(&dlg);
    edKey->setEchoMode(QLineEdit::Password);
    edKey->setPlaceholderText(QString::fromUtf8("把供应商网站上的 API Key 粘贴到这里（一般 sk- 开头）"));
    QCheckBox *chkShow = new QCheckBox(QString::fromUtf8("显示"), &dlg);
    keyRow->addWidget(edKey, 1);
    keyRow->addWidget(chkShow);
    form->addRow(QString::fromUtf8("API Key："), keyRow);

    lay->addLayout(form);

    QHBoxLayout *testRow = new QHBoxLayout;
    QPushButton *btnTest = guideMakeButton(QString::fromUtf8("测试连接"), &dlg);
    QLabel *lblTest = new QLabel(QString::fromUtf8("填好后可以点右边按钮试一下，确认 Key 能用"), &dlg);
    lblTest->setWordWrap(true);
    lblTest->setStyleSheet("color:#64748b; font-size:9pt;");
    testRow->addWidget(btnTest);
    testRow->addWidget(lblTest, 0);
    lay->addLayout(testRow);

    lay->addStretch();

    QHBoxLayout *bar = new QHBoxLayout;
    QPushButton *btnCancel = guideMakeButton(QString::fromUtf8("取消"), &dlg);
    QPushButton *btnOk = guideMakeButton(QString::fromUtf8("保存并继续 >"), &dlg, true);
    bar->addStretch();
    bar->addWidget(btnCancel);
    bar->addWidget(btnOk);
    lay->addLayout(bar);

    QString currentKeyUrl;
    bool tested = false;
    bool testOk = false;

    auto applyPreset = [&](int idx) {
        if (idx < 0 || idx >= list.size())
            return;
        const GuideProviderPreset &p = list.at(idx);
        const bool custom = (p.id == "custom");
        edBase->setReadOnly(custom);
        lblNote->setText(p.note);
        currentKeyUrl = p.keyUrl;
        btnKey->setVisible(!p.keyUrl.isEmpty());
        cbModel->clear();
        if (custom) {
            edBase->clear();
            cbModel->setEditText(QString());
            cbModel->setEditable(true);
            edBase->setPlaceholderText(QString::fromUtf8("手动填写 Base URL（例如 https://api.xxx.com/v1）"));
            return;
        }
        const QString base = (m_app == 0) ? p.claudeBase : p.openaiBase;
        const QStringList models = (m_app == 0) ? p.claudeModels : p.openaiModels;
        edBase->setText(base);
        cbModel->addItems(models);
        if (!models.isEmpty())
            cbModel->setCurrentIndex(0);
    };

    connect(cbProv, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, [&](int idx) {
        tested = false;
        applyPreset(idx);
    });
    connect(btnKey, &QPushButton::clicked, &dlg, [&]() {
        if (!currentKeyUrl.isEmpty())
            QDesktopServices::openUrl(QUrl(currentKeyUrl));
    });
    connect(chkShow, &QCheckBox::toggled, &dlg, [&](bool on) {
        edKey->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
    });

    auto gather = [&]() {
        GuideConfig c;
        c.appIndex = m_app;
        c.providerId = list.at(cbProv->currentIndex()).id;
        c.providerName = list.at(cbProv->currentIndex()).id == "custom"
                             ? QString::fromUtf8("自定义")
                             : list.at(cbProv->currentIndex()).name;
        c.baseUrl = edBase->text().trimmed();
        c.model = cbModel->currentText().trimmed();
        c.apiKey = edKey->text().trimmed();
        c.keyUrl = currentKeyUrl;
        return c;
    };

    connect(btnTest, &QPushButton::clicked, &dlg, [&]() {
        const GuideConfig c = gather();
        if (c.baseUrl.isEmpty() || c.model.isEmpty() || c.apiKey.isEmpty()) {
            lblTest->setText(QString::fromUtf8("请先填好 Base URL、模型和 API Key"));
            lblTest->setStyleSheet("color:#b26a00; font-size:9pt;");
            return;
        }
        lblTest->setText(QString::fromUtf8("正在测试，请稍等…"));
        lblTest->setStyleSheet("color:#64748b; font-size:9pt;");
        QApplication::processEvents();
        bool ok = false;
        const QString msg = guideTestConnection(c, &ok);
        tested = true;
        testOk = ok;
        lblTest->setText(msg);
        lblTest->setStyleSheet(ok ? "color:#1b7f4b; font-size:9pt;" : "color:#b26a00; font-size:9pt;");
    });

    connect(btnCancel, &QPushButton::clicked, &dlg, &QDialog::reject);
    connect(btnOk, &QPushButton::clicked, &dlg, [&]() {
        const GuideConfig c = gather();
        if (c.apiKey.isEmpty()) {
            QMessageBox::warning(&dlg, QString::fromUtf8("还没填 Key"),
                                 QString::fromUtf8("API Key 是空的。请先去供应商网站复制一个 Key 粘贴进来。"));
            return;
        }
        if (c.apiKey.size() < 8) {
            QMessageBox::warning(&dlg, QString::fromUtf8("Key 太短"),
                                 QString::fromUtf8("API Key 看起来太短了，请确认复制完整。"));
            return;
        }
        if (c.baseUrl.isEmpty() || c.model.isEmpty()) {
            QMessageBox::warning(&dlg, QString::fromUtf8("信息不完整"),
                                 QString::fromUtf8("Base URL 和模型名都不能为空。"));
            return;
        }
        if (!tested || !testOk) {
            const auto ans = QMessageBox::question(
                &dlg, QString::fromUtf8("还没有测试通过"),
                tested ? QString::fromUtf8("刚才测试连接没有完全成功。仍然保存这个配置吗？")
                       : QString::fromUtf8("你还没有点「测试连接」。仍然保存这个配置吗？"));
            if (ans != QMessageBox::Yes)
                return;
        }
        m_cfg = c;
        dlg.accept();
    });

    applyPreset(0);
    if (dlg.exec() == QDialog::Accepted)
        return true;
    return false;
}

void GuideDialog::doApply(bool launch)
{
    QString err;
    if (!guideApplyConfig(m_cfg, m_runtimeRoot, &err)) {
        QMessageBox::critical(this, QString::fromUtf8("写入配置失败"),
                              QString::fromUtf8("配置没有写入成功：\n%1\n\n请确认本文件夹没有被杀毒软件拦截，或重新部署后再试。").arg(err));
        return;
    }

    QString nextHint;
    if (launch) {
        if (!guideLaunchApp(m_cfg, m_runtimeRoot, &err)) {
            QMessageBox::warning(this, QString::fromUtf8("已保存，但启动失败"),
                                 QString::fromUtf8("配置已经保存好了，但打开 AI 窗口失败：\n%1").arg(err));
            return;
        }
        switch (m_cfg.appIndex) {
        case 0:
            nextHint = QString::fromUtf8("Claude Code 已经在新打开的黑色窗口里启动。\n在里面直接打字提问，按回车发送；关闭窗口即退出。");
            break;
        case 1:
            nextHint = QString::fromUtf8("Codex CLI 已经在新打开的黑色窗口里启动。\n在里面直接打字提问，按回车发送；关闭窗口即退出。");
            break;
        case 2:
            nextHint = QString::fromUtf8("OpenClaw 网关正在新窗口里启动，大约 6 秒后浏览器会自动打开网页控制台：\nhttp://127.0.0.1:18789/\n\n不要关闭那个黑色窗口（关了机器人就下线）；在浏览器网页里即可对话。");
            break;
        case 3:
            nextHint = QString::fromUtf8("Hermes Agent 已经在新窗口里启动。\n在里面直接打字聊天即可；关闭窗口即退出。");
            break;
        }
    } else {
        nextHint = QString::fromUtf8("配置已经保存（没有启动）。\n以后双击本文件夹的「一键开始.bat」，再选同一个 AI 即可直接启动。");
    }

    QMessageBox box(this);
    box.setWindowTitle(QString::fromUtf8("搞定！"));
    box.setIcon(QMessageBox::Information);
    box.setText(QString::fromUtf8("配置已写入：\n%1").arg(guideApplyTargetDesc(m_cfg, m_runtimeRoot)));
    box.setInformativeText(nextHint);
    box.addButton(QString::fromUtf8("好的"), QMessageBox::AcceptRole);
    box.exec();
    accept();
}

void GuideDialog::onStart()
{
    doApply(true);
}

void GuideDialog::onSaveOnly()
{
    doApply(false);
}