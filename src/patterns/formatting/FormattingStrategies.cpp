#include "FormattingStrategies.h"

#include <QFileInfo>
#include <QUrl>

namespace diary {

namespace {

QString selectedSubstring(const FormatContext &ctx)
{
    if (ctx.selectionEnd > ctx.selectionStart
        && ctx.selectionStart >= 0
        && ctx.selectionEnd <= ctx.fullText.size()) {
        return ctx.fullText.mid(ctx.selectionStart, ctx.selectionEnd - ctx.selectionStart);
    }
    return {};
}

bool needsLeadingNewline(const FormatContext &ctx, int basePos)
{
    return basePos > 0 && basePos <= ctx.fullText.size()
           && ctx.fullText.at(basePos - 1) != QLatin1Char('\n');
}

} // namespace

FormatResult BoldFormattingStrategy::apply(const FormatContext &ctx) const
{
    const bool hasSel = ctx.selectionEnd > ctx.selectionStart;
    const int base = hasSel ? ctx.selectionStart : ctx.cursorPosition;
    const QString sel = selectedSubstring(ctx);

    FormatResult res;
    res.replaceStart = base;
    res.replaceEnd = hasSel ? ctx.selectionEnd : base;

    if (hasSel && sel.startsWith(QStringLiteral("**")) && sel.endsWith(QStringLiteral("**")) && sel.size() >= 4) {
        res.insertion = sel.mid(2, sel.size() - 4);
        res.selectStart = base;
        res.selectEnd = base + res.insertion.size();
    } else {
        const QString inner = hasSel ? sel : QStringLiteral("жирный текст");
        res.insertion = QStringLiteral("**") + inner + QStringLiteral("**");
        res.selectStart = base + 2;
        res.selectEnd = base + 2 + inner.size();
    }
    return res;
}

FormatResult ItalicFormattingStrategy::apply(const FormatContext &ctx) const
{
    const bool hasSel = ctx.selectionEnd > ctx.selectionStart;
    const int base = hasSel ? ctx.selectionStart : ctx.cursorPosition;
    const QString sel = selectedSubstring(ctx);

    FormatResult res;
    res.replaceStart = base;
    res.replaceEnd = hasSel ? ctx.selectionEnd : base;

    if (hasSel && sel.startsWith(QLatin1Char('*')) && sel.endsWith(QLatin1Char('*'))
        && !sel.startsWith(QStringLiteral("**")) && sel.size() >= 2) {
        res.insertion = sel.mid(1, sel.size() - 2);
        res.selectStart = base;
        res.selectEnd = base + res.insertion.size();
    } else {
        const QString inner = hasSel ? sel : QStringLiteral("курсив");
        res.insertion = QStringLiteral("*") + inner + QStringLiteral("*");
        res.selectStart = base + 1;
        res.selectEnd = base + 1 + inner.size();
    }
    return res;
}

FormatResult HeadingFormattingStrategy::apply(const FormatContext &ctx) const
{
    const bool hasSel = ctx.selectionEnd > ctx.selectionStart;
    const int base = hasSel ? ctx.selectionStart : ctx.cursorPosition;
    const QString sel = selectedSubstring(ctx);
    const QString prefix = needsLeadingNewline(ctx, base) ? QStringLiteral("\n## ") : QStringLiteral("## ");
    const QString inner = hasSel ? sel : QStringLiteral("Заголовок");

    FormatResult res;
    res.replaceStart = base;
    res.replaceEnd = hasSel ? ctx.selectionEnd : base;
    res.insertion = prefix + inner;
    res.selectStart = base + prefix.size();
    res.selectEnd = base + res.insertion.size();
    return res;
}

FormatResult BulletListFormattingStrategy::apply(const FormatContext &ctx) const
{
    const bool hasSel = ctx.selectionEnd > ctx.selectionStart;
    const int base = hasSel ? ctx.selectionStart : ctx.cursorPosition;
    const QString sel = selectedSubstring(ctx);
    const QString prefix = needsLeadingNewline(ctx, base) ? QStringLiteral("\n- ") : QStringLiteral("- ");
    const QString inner = hasSel ? sel : QStringLiteral("Пункт списка");

    FormatResult res;
    res.replaceStart = base;
    res.replaceEnd = hasSel ? ctx.selectionEnd : base;
    res.insertion = prefix + inner;
    res.selectStart = base + prefix.size();
    res.selectEnd = base + res.insertion.size();
    return res;
}

FormatResult LinkFormattingStrategy::apply(const FormatContext &ctx) const
{
    const bool hasSel = ctx.selectionEnd > ctx.selectionStart;
    const int base = hasSel ? ctx.selectionStart : ctx.cursorPosition;
    const QString sel = selectedSubstring(ctx);
    const QString inner = hasSel ? sel : QStringLiteral("текст ссылки");
    const QString url = ctx.extraArg.trimmed().isEmpty() ? QStringLiteral("https://") : ctx.extraArg.trimmed();

    FormatResult res;
    res.replaceStart = base;
    res.replaceEnd = hasSel ? ctx.selectionEnd : base;
    res.insertion = QStringLiteral("[%1](%2)").arg(inner, url);
    res.selectStart = base + 1;
    res.selectEnd = base + 1 + inner.size();
    return res;
}

FormatResult ImageFormattingStrategy::apply(const FormatContext &ctx) const
{
    const bool hasSel = ctx.selectionEnd > ctx.selectionStart;
    const int base = hasSel ? ctx.selectionStart : ctx.cursorPosition;
    const QString sel = selectedSubstring(ctx);

    QString path = ctx.extraArg.trimmed();
    const QUrl url(path);
    if (url.isValid() && url.isLocalFile()) {
        path = url.toLocalFile();
    }
    if (path.isEmpty()) {
        path = QStringLiteral("image.png");
    }

    QString alt = sel;
    if (alt.isEmpty()) {
        const QString baseName = QFileInfo(path).completeBaseName();
        alt = baseName.isEmpty() ? QStringLiteral("изображение") : baseName;
    }

    const QString prefix = needsLeadingNewline(ctx, base) ? QStringLiteral("\n") : QString();

    FormatResult res;
    res.replaceStart = base;
    res.replaceEnd = hasSel ? ctx.selectionEnd : base;
    res.insertion = prefix + QStringLiteral("![%1](%2)").arg(alt, path);
    res.selectStart = base + res.insertion.size();
    res.selectEnd = base + res.insertion.size();
    return res;
}

} // namespace diary
