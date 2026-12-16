#pragma once

#include "IFormattingStrategy.h"

#include <memory>

namespace diary {

class FormattingManager {
public:
    FormattingManager();

    void setStrategy(std::unique_ptr<IFormattingStrategy> strategy);
    bool setStrategyById(const QString &strategyId);
    FormatResult format(const FormatContext &ctx) const;

    static std::unique_ptr<IFormattingStrategy> createStrategy(const QString &strategyId);

private:
    std::unique_ptr<IFormattingStrategy> m_strategy;
};

} // namespace diary
