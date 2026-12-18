#include "claude_catalog.h"

namespace claude_page {

QVector<ProviderPreset> buildClaudePresets()
{
    QVector<ProviderPreset> v;

    v.append({"anthropic", QString::fromUtf8("Anthropic 官方"), "https://api.anthropic.com",
              {"claude-opus-4-8", "claude-opus-4-7", "claude-sonnet-4-6", "claude-haiku-4-5"},
              "sk-ant-...",
              QString::fromUtf8("官方直连，Opus 4.8 最新 (1M context, 动态工作流)"), false});

    v.append({"openrouter", QString::fromUtf8("OpenRouter"), "https://openrouter.ai/api",
              {"anthropic/claude-opus-4-8", "anthropic/claude-opus-4-7",
               "anthropic/claude-sonnet-4-6", "google/gemini-3.1-pro-preview",
               "google/gemini-3.5-flash", "x-ai/grok-4", "deepseek/deepseek-v4-pro",
               "minimax/minimax-m2.7", "moonshotai/kimi-k2.6", "qwen/qwen3.6-plus"},
              "sk-or-...",
              QString::fromUtf8("聚合平台，一个 Key 用所有模型，含 Gemini/Grok/Kimi"), false});

    v.append({"deepseek", QString::fromUtf8("DeepSeek"), "https://api.deepseek.com/anthropic",
              {"deepseek-v4-pro", "deepseek-v4-flash", "deepseek-chat", "deepseek-reasoner"},
              "sk-...",
              QString::fromUtf8("国产，V4-Pro 1M context，性价比极高，Anthropic 兼容"), false});

    v.append({"minimax", QString::fromUtf8("MiniMax (海螺)"), "https://api.minimaxi.com/anthropic",
              {"MiniMax-M2.7", "MiniMax-M2.7-highspeed", "MiniMax-M2.5", "MiniMax-M2"},
              QString::fromUtf8("粘贴 MiniMax API Key"),
              QString::fromUtf8("国产，M2.7 最新，Anthropic 兼容，速度快"), false});

    v.append({"zhipu", QString::fromUtf8("智谱 GLM"), "https://open.bigmodel.cn/api/anthropic",
              {"glm-5.1", "glm-5", "glm-4.6", "glm-4.5-air", "glm-4.5-flash"},
              QString::fromUtf8("粘贴智谱 API Key"),
              QString::fromUtf8("国产，GLM-5.1 最新，744B MoE，编码 SOTA"), false});

    v.append({"kimi", QString::fromUtf8("Kimi / Moonshot"), "https://api.moonshot.cn/anthropic",
              {"kimi-k2.6", "kimi-k2.5", "kimi-k2-thinking-turbo", "moonshot-v1-128k"},
              "sk-...",
              QString::fromUtf8("国产，K2.6 最新，1T MoE，256K context，多模态"), false});

    v.append({"doubao", QString::fromUtf8("豆包 / 火山引擎"), "https://ark.cn-beijing.volces.com/api/v3/anthropic",
              {"doubao-seed-1.6", "doubao-seed-1.6-thinking", "doubao-seed-1.6-flash",
               "doubao-1.5-pro-256k"},
              QString::fromUtf8("粘贴火山引擎 API Key"),
              QString::fromUtf8("字节跳动，Seed 1.6 最新，256K context，多模态"), false});

    v.append({"dashscope", QString::fromUtf8("通义千问 / 阿里"), "https://dashscope.aliyuncs.com/compatible-mode/anthropic",
              {"qwen3.6-plus", "qwen3.6-35b-a3b", "qwen3-coder-plus", "qwen3-max", "qwen-max-latest"},
              "sk-...",
              QString::fromUtf8("阿里云，Qwen3.6-Plus 最新，1M context，编码 SOTA"), false});

    v.append({"siliconflow", QString::fromUtf8("SiliconFlow (硅基流动)"), "https://api.siliconflow.cn/anthropic",
              {"deepseek-ai/DeepSeek-V4-Pro", "deepseek-ai/DeepSeek-V4-Flash",
               "Qwen/Qwen3.6-Plus", "zai-org/GLM-5.1", "moonshotai/Kimi-K2.6"},
              "sk-...",
              QString::fromUtf8("国产聚合，托管 DeepSeek/Qwen/GLM/Kimi，一站式"), false});

    v.append({"gemini", QString::fromUtf8("Google Gemini"), "https://generativelanguage.googleapis.com/v1beta/anthropic",
              {"gemini-3.1-pro-preview", "gemini-3.5-flash", "gemini-3-pro-preview",
               "gemini-3-flash-preview"},
              "AIza...",
              QString::fromUtf8("Google，Gemini 3.1 Pro 最新，1M context，多模态"), false});

    v.append({"xai", QString::fromUtf8("xAI Grok"), "https://api.x.ai/v1/anthropic",
              {"grok-4", "grok-3", "grok-3-mini"},
              "xai-...",
              QString::fromUtf8("xAI，Grok-4 最新，256K context，推理强"), false});

    v.append({"groq", QString::fromUtf8("Groq"), "https://api.groq.com/anthropic",
              {"meta-llama/llama-4-scout-17b-16e-instruct",
               "meta-llama/llama-4-maverick-17b-128e-instruct", "compound-beta",
               "llama-3.3-70b-versatile"},
              "gsk_...",
              QString::fromUtf8("超快 LPU 推理 >460 tok/s，Llama-4 最新，免费额度"), false});

    v.append({"xiaomi", QString::fromUtf8("小米 MiMo"), "https://token-plan-cn.xiaomimimo.com/anthropic",
              {"mimo-v2.5-pro", "mimo-v2.5", "mimo-v2-pro"},
              "tp-...",
              QString::fromUtf8("小米 MiMo 推理模型，Anthropic 兼容，tp- 开头的 Key"), false});

    v.append({"openai", QString::fromUtf8("OpenAI 官方"), "https://api.openai.com/v1",
              {"gpt-5.5-pro", "gpt-5.5", "gpt-5.4-pro", "gpt-5.4", "gpt-5.4-mini",
               "gpt-5.4-nano", "gpt-5.1-codex-max", "gpt-5.1-codex", "gpt-5.1", "gpt-5-mini",
               "gpt-5-nano", "o4-mini-high", "o4-mini", "o3", "o3-mini", "gpt-4.1", "gpt-4.1-mini"},
              "sk-...",
              QString::fromUtf8("官方直连，GPT-5.5 / Codex / o4 最新"), false});

    v.append({"mistral", QString::fromUtf8("Mistral"), "https://api.mistral.ai/v1",
              {"mistral-large-3", "mistral-large-latest", "mistral-medium-latest",
               "mistral-small-latest", "codestral-latest", "pixtral-large-latest",
               "ministral-8b-latest"},
              QString::fromUtf8("粘贴 Mistral API Key"),
              QString::fromUtf8("Mistral Large 3 最新，Codestral 代码专精"), false});

    v.append({"perplexity", QString::fromUtf8("Perplexity"), "https://api.perplexity.ai",
              {"sonar-pro", "sonar-reasoning-pro", "sonar-deep-research",
               "sonar-reasoning", "sonar"},
              "pplx-...",
              QString::fromUtf8("联网搜索增强，Deep Research 深度研究"), false});

    v.append({"cohere", QString::fromUtf8("Cohere"), "https://api.cohere.com/v2",
              {"command-a", "command-r-plus", "command-r"},
              QString::fromUtf8("粘贴 Cohere API Key"),
              QString::fromUtf8("Command A 最新，企业级 RAG"), false});

    v.append({"amazon", QString::fromUtf8("Amazon (Nova)"), "https://bedrock-runtime.us-east-1.amazonaws.com/v1",
              {"nova-premier-v1", "nova-pro-v1", "nova-lite-v1", "nova-micro-v1"},
              QString::fromUtf8("粘贴 AWS Bedrock API Key"),
              QString::fromUtf8("Amazon Nova 系列，AWS 原生"), false});

    v.append({"together", QString::fromUtf8("Together"), "https://api.together.xyz/v1",
              {"meta-llama/Llama-4-Maverick-17B-128E-Instruct-FP8",
               "deepseek-ai/DeepSeek-V4-Pro", "Qwen/Qwen3-Coder-480B-A35B-Instruct",
               "moonshotai/Kimi-K2.6", "zai-org/GLM-5.1", "MiniMaxAI/MiniMax-M3"},
              QString::fromUtf8("粘贴 Together API Key"),
              QString::fromUtf8("开源模型托管，Llama 4 / V4 Pro"), false});

    v.append({"fireworks", QString::fromUtf8("Fireworks"), "https://api.fireworks.ai/inference/v1",
              {"accounts/fireworks/models/llama4-maverick-instruct-basic",
               "accounts/fireworks/models/llama4-scout-instruct-basic",
               "accounts/fireworks/models/deepseek-v4-pro",
               "accounts/fireworks/models/qwen3-coder-480b-a35b-instruct"},
              QString::fromUtf8("粘贴 Fireworks API Key"),
              QString::fromUtf8("高速推理，Llama 4 / V4 Pro"), false});

    v.append({"deepinfra", QString::fromUtf8("DeepInfra"), "https://api.deepinfra.com/v1/openai",
              {"deepseek-ai/DeepSeek-V4-Pro",
               "meta-llama/Llama-4-Maverick-17B-128E-Instruct", "Qwen/Qwen3-Coder",
               "zai-org/GLM-5.1", "moonshotai/Kimi-K2.6"},
              QString::fromUtf8("粘贴 DeepInfra API Key"),
              QString::fromUtf8("极低价格开源模型"), false});

    v.append({"cerebras", QString::fromUtf8("Cerebras"), "https://api.cerebras.ai/v1",
              {"llama-4-scout-17b-16e-instruct", "llama-4-maverick-17b-128e-instruct",
               "llama3.3-70b", "qwen-3-coder-480b", "qwen-3-32b",
               "deepseek-r1-distill-llama-70b"},
              QString::fromUtf8("粘贴 Cerebras API Key"),
              QString::fromUtf8("1500 tok/s 极速推理，免费额度"), false});

    v.append({"stepfun", QString::fromUtf8("阶跃星辰 (Step)"), "https://api.stepfun.com/v1",
              {"step-3.7-flash", "step-3.5-flash", "step-2-16k", "step-2-mini"},
              QString::fromUtf8("粘贴阶跃星辰 API Key"),
              QString::fromUtf8("Step 3.7 最新，速度快"), false});

    v.append({"baichuan", QString::fromUtf8("百川"), "https://api.baichuan-ai.com/v1",
              {"Baichuan4-Turbo", "Baichuan4-Air", "Baichuan4", "Baichuan3-Turbo"},
              QString::fromUtf8("粘贴百川 API Key"),
              QString::fromUtf8("百川 AI，Baichuan4 最新"), false});

    v.append({"yi", QString::fromUtf8("零一万物"), "https://api.lingyiwanwu.com/v1",
              {"yi-lightning", "yi-large", "yi-large-turbo", "yi-medium", "yi-vision"},
              QString::fromUtf8("粘贴零一万物 API Key"),
              QString::fromUtf8("Yi-Lightning 极速，yi-large 强推理"), false});

    v.append({"spark", QString::fromUtf8("讯飞星火"), "https://spark-api-open.xf-yun.com/v1",
              {"4.0Ultra", "generalv3.5", "generalv3", "lite"},
              QString::fromUtf8("粘贴讯飞 API Key"),
              QString::fromUtf8("科大讯飞，4.0Ultra 最新"), false});

    v.append({"hunyuan", QString::fromUtf8("腾讯混元"), "https://api.hunyuan.cloud.tencent.com/v1",
              {"hunyuan-turbo", "hunyuan-large", "hunyuan-pro", "hunyuan-standard", "hunyuan-lite"},
              QString::fromUtf8("粘贴腾讯混元 API Key"),
              QString::fromUtf8("腾讯混元，Turbo 最新"), false});

    v.append({"ernie", QString::fromUtf8("文心一言 / 百度"), "https://aip.baidubce.com/rpc/2.0/ai_custom/v1/wenxinworkshop/chat",
              {"ernie-4.5-turbo-128k", "ernie-x1-turbo", "ernie-4.0-turbo",
               "ernie-4.0-8k", "ernie-3.5-8k"},
              QString::fromUtf8("粘贴百度 API Key"),
              QString::fromUtf8("百度文心，ERNIE 4.5 最新"), false});

    v.append({"custom", QString::fromUtf8("自定义 / 中转站"), "",
              {},
              QString::fromUtf8("粘贴中转站 API Key"),
              QString::fromUtf8("填写任意 Anthropic 兼容端点的 base_url"), true});

    return v;
}

const QVector<ProviderPreset> &claudePresets()
{
    static const QVector<ProviderPreset> presets = buildClaudePresets();
    return presets;
}

const ProviderPreset *findClaudePreset(const QString &id)
{
    const QVector<ProviderPreset> &list = claudePresets();
    for (int i = 0; i < list.size(); ++i) {
        if (list.at(i).id == id)
            return &list.at(i);
    }
    return nullptr;
}

} // namespace claude_page
