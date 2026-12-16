#include "FormattingManager.h"

#include "FormattingStrategies.h"

namespace diary {

FormattingManager::FormattingManager()
    : m_strategy(std::make_unique<BoldFormattingStrategy>())
{
}

void FormattingManager::setStrategy(std::unique_ptr<IFormattingStrategy> strategy)
{
    if (strategy) {
        m_strategy = std::move(strategy);
    }
}

bool FormattingManager::setStrategyById(const QString &strategyId)
{
    auto next = createStrategy(strategyId);
    if (!next) {
        return false;
    }
    m_strategy = std::move(next);
    return true;
}

FormatResult FormattingManager::format(const FormatContext &ctx) const
{
    if (!m_strategy) {
        return {};
    }
    return m_strategy->apply(ctx);
}

std::unique_ptr<IFormattingStrategy> FormattingManager::createStrategy(const QString &strategyId)
{
    if (strategyId == QStringLiteral("bold")) {
        return std::make_unique<BoldFormattingStrategy>();
    }
    if (strategyId == QStringLiteral("italic")) {
        return std::make_unique<ItalicFormattingStrategy>();
    }
    if (strategyId == QStringLiteral("heading")) {
        return std::make_unique<HeadingFormattingStrategy>();
    }
    if (strategyId == QStringLiteral("list")) {
        return std::make_unique<BulletListFormattingStrategy>();
    }
    if (strategyId == QStringLiteral("link")) {
        return std::make_unique<LinkFormattingStrategy>();
    }
    if (strategyId == QStringLiteral("image")) {
        return std::make_unique<ImageFormattingStrategy>();
    }
    return nullptr;
}

} // namespace diary
