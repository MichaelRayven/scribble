#include "controllers/DiaryController.h"
#include "utils/ShortcutEventFilter.h"
#include "utils/SvgIconProvider.h"

#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSvgRenderer>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("SibSUTI"));
    app.setApplicationName(QStringLiteral("Scribble"));
    app.setApplicationDisplayName(QStringLiteral("Scribble — Личный дневник"));
    app.setDesktopFileName(QStringLiteral("scribble"));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    // Set multi-size HiDPI application icon rendered from vector SVG
    {
        QSvgRenderer iconRenderer(QStringLiteral(":/qt/qml/PersonalDiary/resources/icons/app_icon.svg"));
        if (iconRenderer.isValid()) {
            QIcon appIcon;
            for (const int sz : {32, 64, 128, 256}) {
                QPixmap pm(sz, sz);
                pm.fill(Qt::transparent);
                QPainter p(&pm);
                p.setRenderHint(QPainter::Antialiasing, true);
                iconRenderer.render(&p, QRectF(0, 0, sz, sz));
                p.end();
                appIcon.addPixmap(pm);
            }
            app.setWindowIcon(appIcon);
        }
    }

    // Register bundled Lora & Inter fonts so there is never a fallback to system fonts
    QFontDatabase::addApplicationFont(QStringLiteral(":/qt/qml/PersonalDiary/resources/fonts/Inter-Variable.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/qt/qml/PersonalDiary/resources/fonts/Lora-Variable.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/qt/qml/PersonalDiary/resources/fonts/Lora-Italic-Variable.ttf"));

    QFont defaultFont(QStringLiteral("Inter"));
    defaultFont.setPixelSize(13);
    app.setFont(defaultFont);

    qmlRegisterUncreatableType<diary::EntryListModel>(
        "PersonalDiary", 1, 0, "EntryListModel",
        QStringLiteral("Managed by DiaryController"));
    qmlRegisterUncreatableType<diary::TagListModel>(
        "PersonalDiary", 1, 0, "TagListModel",
        QStringLiteral("Managed by DiaryController"));
    qmlRegisterUncreatableType<diary::CalendarModel>(
        "PersonalDiary", 1, 0, "CalendarModel",
        QStringLiteral("Managed by DiaryController"));

    diary::DiaryController controller;
    controller.initialize();

    diary::ShortcutEventFilter shortcutFilter(&controller);
    app.installEventFilter(&shortcutFilter);

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("icons"), new diary::SvgIconProvider());
    engine.rootContext()->setContextProperty(QStringLiteral("diaryController"), &controller);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    engine.loadFromModule("PersonalDiary", "Main");
#else
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/PersonalDiary/qml/Main.qml")));
#endif

    return app.exec();
}
