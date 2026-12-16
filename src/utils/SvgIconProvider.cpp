#include "SvgIconProvider.h"

#include <QFile>
#include <QPainter>
#include <QSvgRenderer>

namespace diary {

SvgIconProvider::SvgIconProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

QImage SvgIconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    // Format: "<icon-name>/<rrggbb>"
    const int slash = id.indexOf(QLatin1Char('/'));
    const QString name = (slash > 0) ? id.left(slash) : id;
    const QString colorHex = (slash > 0) ? (QStringLiteral("#") + id.mid(slash + 1)) : QStringLiteral("#766E65");

    const QString resPath = QStringLiteral(":/qt/qml/PersonalDiary/resources/icons/%1.svg").arg(name);
    QFile file(resPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }

    QByteArray svgData = file.readAll();
    svgData.replace("currentColor", colorHex.toUtf8());

    QSvgRenderer renderer(svgData);
    if (!renderer.isValid()) {
        return {};
    }

    const int w = requestedSize.width() > 0 ? requestedSize.width() : 32;
    const int h = requestedSize.height() > 0 ? requestedSize.height() : 32;
    if (size) {
        *size = QSize(w, h);
    }

    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter painter(&img);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    renderer.render(&painter, QRectF(0, 0, w, h));
    painter.end();

    return img;
}

} // namespace diary
