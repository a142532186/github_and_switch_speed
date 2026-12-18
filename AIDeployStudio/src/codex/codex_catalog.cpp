#include "codex_catalog.h"

namespace codex_page {

QVector<ProviderPreset> buildCodexPresets()
{
    QVector<ProviderPreset> v;

    v.append({"openai", QString::fromUtf8("OpenAI 官方"), "https://api.openai.com/v1",
              {"gpt-5.5", "gpt-5.5-codex", "gpt-5.1", "gpt-5.1-mini", "o4", "o4-mini"},
              "sk-...",
              QString::fromUtf8("官方直连，GPT-5.5 / Codex 最新"), false});

    v.append({"openrouter", QString::fromUtf8("OpenRouter"), "https://openrouter.ai/api/v1",
              {"openai/gpt-5.5", "anthropic/claude-opus-4.8",
               "google/gemini-3.1-pro-preview", "deepseek/deepseek-v4-pro",
               "x-ai/grok-4.3", "qwen/qwen3.6-max"},
              "sk-or-...",
              QString::fromUtf8("聚合平台，一个 Key 用所有模型"), false});

    v.append({"deepseek", QString::fromUtf8("DeepSeek"), "https://api.deepseek.com/v1",
              {"deepseek-v4-pro", "deepseek-v4-flash", "deepseek-chat", "deepseek-reasoner"},
              "sk-...",
              QString::fromUtf8("国产，性价比极高，V4 系列最新"), false});

    v.append({"minimax", QString::fromUtf8("MiniMax (海螺)"), "https://api.minimaxi.com/v1",
              {"MiniMax-M2.7", "MiniMax-M2.7-highspeed", "MiniMax-M2.5"},
              QString::fromUtf8("粘贴 MiniMax API Key"),
              QString::fromUtf8("国产，OpenAI 兼容，速度快"), false});

    v.append({"zhipu", QString::fromUtf8("智谱 GLM"), "https://open.bigmodel.cn/api/paas/v4",
              {"glm-5.1", "glm-5", "glm-4.6", "glm-4.5-air", "glm-4.5-flash"},
              QString::fromUtf8("粘贴智谱 API Key"),
              QString::fromUtf8("国产，GLM-5 系列最新"), false});

    v.append({"kimi", QString::fromUtf8("Kimi / Moonshot"), "https://api.moonshot.cn/v1",
              {"kimi-k2.6", "kimi-k2.5", "kimi-k2-thinking-turbo", "moonshot-v1-128k"},
              "sk-...",
              QString::fromUtf8("国产，K2.6 最新，长上下文"), false});

    v.append({"doubao", QString::fromUtf8("豆包 / 火山引擎"), "https://ark.cn-beijing.volces.com/api/v3",
              {"doubao-seed-1.6", "doubao-seed-1.6-thinking", "doubao-1.5-pro-256k"},
              QString::fromUtf8("粘贴火山引擎 API Key"),
              QString::fromUtf8("字节跳动，Seed 1.6 最新"), false});

    v.append({"dashscope", QString::fromUtf8("通义千问 / 阿里"), "https://dashscope.aliyuncs.com/compatible-mode/v1",
              {"qwen3.6-max", "qwen3.6-plus", "qwen3-coder-plus", "qwen-max-latest"},
              "sk-...",
              QString::fromUtf8("阿里云，Qwen 3.6 最新"), false});

    v.append({"siliconflow", QString::fromUtf8("SiliconFlow (硅基流动)"), "https://api.siliconflow.cn/v1",
              {"deepseek-ai/DeepSeek-V4-Pro", "Qwen/Qwen3.6-Max", "moonshotai/Kimi-K2.6"},
              "sk-...",
              QString::fromUtf8("国产聚合，多模型一站式"), false});

    v.append({"groq", QString::fromUtf8("Groq"), "https://api.groq.com/openai/v1",
              {"llama-4-scout-17b-16e-instruct", "llama-3.3-70b-versatile",
               "llama-3.1-8b-instant"},
              "gsk_...",
              QString::fromUtf8("超快推理，免费额度"), false});

    v.append({"custom", QString::fromUtf8("自定义 / 中转站"), "",
              {},
              QString::fromUtf8("粘贴中转站 API Key"),
              QString::fromUtf8("填写中转站/自建网关的 base_url"), true});

    return v;
}

const QVector<ProviderPreset> &codexPresets()
{
    static const QVector<ProviderPreset> presets = buildCodexPresets();
    return presets;
}

const ProviderPreset *findCodexPreset(const QString &id)
{
    const QVector<ProviderPreset> &list = codexPresets();
    for (int i = 0; i < list.size(); ++i) {
        if (list.at(i).id == id)
            return &list.at(i);
    }
    return nullptr;
}

} // namespace codex_page
