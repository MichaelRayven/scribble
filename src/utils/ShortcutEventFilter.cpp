#include "ShortcutEventFilter.h"

#include "controllers/DiaryController.h"

#include <QEvent>
#include <QHash>
#include <QKeyEvent>

namespace diary {

ShortcutEventFilter::ShortcutEventFilter(DiaryController *controller, QObject *parent)
    : QObject(parent)
    , m_controller(controller)
{
}

QString ShortcutEventFilter::keyEventToCanonicalSequence(int key, Qt::KeyboardModifiers mods, const QString &text)
{
    const bool hasCtrl = mods.testFlag(Qt::ControlModifier);
    const bool hasAlt = mods.testFlag(Qt::AltModifier);
    const bool hasShift = mods.testFlag(Qt::ShiftModifier);

    // Only intercept Ctrl / Alt combinations (never interfere with normal typing)
    if (!hasCtrl && !hasAlt) {
        return {};
    }

    if (key == Qt::Key_Control || key == Qt::Key_Shift || key == Qt::Key_Alt || key == Qt::Key_Meta) {
        return {};
    }

    QString keyStr;
    if (key >= Qt::Key_A && key <= Qt::Key_Z) {
        keyStr = QString(QChar(key));
    } else if (key >= Qt::Key_0 && key <= Qt::Key_9) {
        keyStr = QString(QChar(key));
    } else if (key >= Qt::Key_F1 && key <= Qt::Key_F12) {
        keyStr = QStringLiteral("F%1").arg(key - Qt::Key_F1 + 1);
    } else {
        // Map Russian Cyrillic layout key codes (Qt::Key == Unicode code point 0x0410..0x044F) to Latin equivalents
        static const QHash<QChar, QString> ruToEn = {
            {QChar(0x0439), QStringLiteral("Q")}, {QChar(0x0446), QStringLiteral("W")},
            {QChar(0x0443), QStringLiteral("E")}, {QChar(0x043A), QStringLiteral("R")},
            {QChar(0x0435), QStringLiteral("T")}, {QChar(0x043D), QStringLiteral("Y")},
            {QChar(0x0433), QStringLiteral("U")}, {QChar(0x0448), QStringLiteral("I")},
            {QChar(0x0449), QStringLiteral("O")}, {QChar(0x0437), QStringLiteral("P")},
            {QChar(0x0444), QStringLiteral("A")}, {QChar(0x044B), QStringLiteral("S")},
            {QChar(0x0432), QStringLiteral("D")}, {QChar(0x0430), QStringLiteral("F")},
            {QChar(0x043F), QStringLiteral("G")}, {QChar(0x0440), QStringLiteral("H")},
            {QChar(0x043E), QStringLiteral("J")}, {QChar(0x043B), QStringLiteral("K")},
            {QChar(0x0434), QStringLiteral("L")}, {QChar(0x044F), QStringLiteral("Z")},
            {QChar(0x0447), QStringLiteral("X")}, {QChar(0x0441), QStringLiteral("C")},
            {QChar(0x043C), QStringLiteral("V")}, {QChar(0x0438), QStringLiteral("B")},
            {QChar(0x0442), QStringLiteral("N")}, {QChar(0x044C), QStringLiteral("M")}
        };

        QChar ch;
        if (key >= 0x0410 && key <= 0x044F) {
            ch = QChar(key).toLower();
        } else if (!text.isEmpty()) {
            ch = text.at(0).toLower();
        }

        if (!ch.isNull() && ruToEn.contains(ch)) {
            keyStr = ruToEn.value(ch);
        } else {
            return {};
        }
    }

    QStringList parts;
    if (hasCtrl) parts << QStringLiteral("Ctrl");
    if (hasAlt) parts << QStringLiteral("Alt");
    if (hasShift) parts << QStringLiteral("Shift");
    parts << keyStr;
    return parts.join(QLatin1Char('+'));
}

bool ShortcutEventFilter::eventFilter(QObject *watched, QEvent *event)
{
    if (!m_controller || m_controller->shortcutsSuspended()) {
        return QObject::eventFilter(watched, event);
    }

    if (event->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(event);
        const QString seq = keyEventToCanonicalSequence(ke->key(), ke->modifiers(), ke->text());
        if (!seq.isEmpty()) {
            const QString action = m_controller->actionForShortcut(seq);
            if (!action.isEmpty()) {
                m_controller->triggerShortcutAction(action);
                return true;
            }
            // Also support Ctrl+Z on Russian layout (Ctrl+Я) for Undo Toast
            if (seq == QStringLiteral("Ctrl+Z") && ke->key() >= 0x0410 && ke->key() <= 0x044F) {
                m_controller->triggerShortcutAction(QStringLiteral("undoToast"));
                return false; // Let TextArea still handle its own Ctrl+Z if focused
            }
        }
    }

    return QObject::eventFilter(watched, event);
}

} // namespace diary
