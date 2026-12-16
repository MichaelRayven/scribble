#pragma once

#include <QString>

namespace diary {

struct FormatContext {
    QString fullText;
    int cursorPosition = 0;
    int selectionStart = 0;
    int selectionEnd = 0;
    QString extraArg; // e.g., selected image path or URL
};

struct FormatResult {
    QString insertion;
    int replaceStart = 0;
    int replaceEnd = 0;
    int selectStart = 0;
    int selectEnd = 0;
};

class IFormattingStrategy {
public:
    virtual ~IFormattingStrategy() = default;
    virtual QString id() const = 0;
    virtual FormatResult apply(const FormatContext &ctx) const = 0;
};

} // namespace diary
