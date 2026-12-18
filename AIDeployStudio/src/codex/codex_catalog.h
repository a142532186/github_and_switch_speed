#ifndef CODEX_CATALOG_H
#define CODEX_CATALOG_H

#include <QString>
#include <QStringList>
#include <QVector>

namespace codex_page {

/*
 * Codex CLI（OpenAI 线协议）常见供应商预设，与便携包内置配置中心的目录一致。
 * 仅用来快速填充表单，用户可改成任意 OpenAI 兼容端点。
 */
struct ProviderPreset
{
    QString     id;
    QString     name;
    QString     baseUrl;
    QStringList models;
    QString     keyHint;
    QString     note;
    bool        custom;
};

const QVector<ProviderPreset> &codexPresets();
const ProviderPreset *findCodexPreset(const QString &id);

} // namespace codex_page

#endif // CODEX_CATALOG_H