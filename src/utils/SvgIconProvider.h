#pragma once

#include <QQuickImageProvider>

namespace diary {

class SvgIconProvider : public QQuickImageProvider {
public:
    SvgIconProvider();

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};

} // namespace diary
