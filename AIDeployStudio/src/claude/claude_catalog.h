#ifndef CLAUDE_CATALOG_H
#define CLAUDE_CATALOG_H

#include <QString>
#include <QStringList>
#include <QVector>

namespace claude_page {

/*
 * Claude Code 常见 API 供应商预设（与便携包内置配置中心的目录保持一致）。
 * 只用于填充表单，用户任何时候都可以改成自己的地址和模型。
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

const QVector<ProviderPreset> &claudePresets();
const ProviderPreset *findClaudePreset(const QString &id);

} // namespace claude_page

#endif // CLAUDE_CATALOG_H