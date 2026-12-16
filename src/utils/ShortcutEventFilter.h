#pragma once

#include <QObject>

namespace diary {

class DiaryController;

class ShortcutEventFilter : public QObject {
    Q_OBJECT
public:
    explicit ShortcutEventFilter(DiaryController *controller, QObject *parent = nullptr);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    static QString keyEventToCanonicalSequence(int key, Qt::KeyboardModifiers mods, const QString &text);

    DiaryController *m_controller = nullptr;
};

} // namespace diary
