#pragma once

#include "IFormattingStrategy.h"

namespace diary {

class BoldFormattingStrategy : public IFormattingStrategy {
public:
    QString id() const override { return QStringLiteral("bold"); }
    FormatResult apply(const FormatContext &ctx) const override;
};

class ItalicFormattingStrategy : public IFormattingStrategy {
public:
    QString id() const override { return QStringLiteral("italic"); }
    FormatResult apply(const FormatContext &ctx) const override;
};

class HeadingFormattingStrategy : public IFormattingStrategy {
public:
    QString id() const override { return QStringLiteral("heading"); }
    FormatResult apply(const FormatContext &ctx) const override;
};

class BulletListFormattingStrategy : public IFormattingStrategy {
public:
    QString id() const override { return QStringLiteral("list"); }
    FormatResult apply(const FormatContext &ctx) const override;
};

class LinkFormattingStrategy : public IFormattingStrategy {
public:
    QString id() const override { return QStringLiteral("link"); }
    FormatResult apply(const FormatContext &ctx) const override;
};

class ImageFormattingStrategy : public IFormattingStrategy {
public:
    QString id() const override { return QStringLiteral("image"); }
    FormatResult apply(const FormatContext &ctx) const override;
};

} // namespace diary
