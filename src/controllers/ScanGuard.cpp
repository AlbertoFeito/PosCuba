#include "controllers/ScanGuard.h"

#include <QKeyEvent>
#include <QMetaObject>
#include <QQuickItem>
#include <QQuickWindow>
#include <QVariant>

namespace {
// El dialogo (Popup) al que pertenece este elemento, si el elemento es su raiz visual.
QObject *popupOf(const QQuickItem *item)
{
    QObject *p = item->parent();
    return p && p->inherits("QQuickPopup") ? p : nullptr;
}

bool isTextField(const QQuickItem *item)
{
    return item && (item->inherits("QQuickTextInput") || item->inherits("QQuickTextEdit"));
}

bool callScanRead(QObject *o, const QString &code)
{
    if (o->metaObject()->indexOfMethod("scanRead(QVariant)") < 0)
        return false;
    QMetaObject::invokeMethod(o, "scanRead", Q_ARG(QVariant, QVariant(code)));
    return true;
}
} // namespace

void ScanGuard::watch(QQuickWindow *window)
{
    if (!window)
        return;
    m_window = window;
    window->installEventFilter(this);
}

bool ScanGuard::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_window || event->type() != QEvent::KeyPress)
        return false;
    const auto *key = static_cast<QKeyEvent *>(event);
    switch (key->key()) {
    case Qt::Key_Shift:
    case Qt::Key_CapsLock:
    case Qt::Key_NumLock:
        return false;   // el lector las usa para las mayusculas y los simbolos
    default:
        break;
    }
    if (key->isAutoRepeat() || (key->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))) {
        m_detector.reset();
        return false;
    }
    const qint64 ms = qint64(key->timestamp());

    if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter || key->key() == Qt::Key_Tab) {
        const QString code = m_detector.end(ms);
        const QPointer<QQuickItem> target = m_target;
        if (code.isEmpty() || !target || !isProtected(target))
            return false;
        restore();
        if (target)
            deliver(target, code);
        emit scanned(code);
        return true;
    }

    const QString text = key->text();
    if (text.size() == 1 && text.at(0).isPrint()) {
        // El filtro va antes que el campo: aqui todavia esta como antes de la rafaga.
        if (m_detector.feed(text.at(0), ms))
            remember();
        return false;
    }
    m_detector.reset();   // borrar, flechas, Esc...
    return false;
}

void ScanGuard::remember()
{
    m_target = m_window->activeFocusItem();
    if (!isTextField(m_target))
        return;
    m_text = m_target->property("text").toString();
    m_cursor = m_target->property("cursorPosition").toInt();
    m_selectionStart = m_target->property("selectionStart").toInt();
    m_selectionEnd = m_target->property("selectionEnd").toInt();
}

void ScanGuard::restore()
{
    if (!isTextField(m_target))
        return;
    if (m_target->property("text").toString() != m_text) {
        m_target->setProperty("text", m_text);
        // Lo que se entera con onTextEdited (no con onTextChanged) tambien vuelve atras.
        if (m_target->metaObject()->indexOfSignal("textEdited()") >= 0)
            QMetaObject::invokeMethod(m_target, "textEdited");
    }
    if (!m_target)
        return;
    if (m_selectionStart == m_selectionEnd) {
        m_target->setProperty("cursorPosition", m_cursor);
    } else {
        // El cursor queda en el extremo donde estaba.
        const bool atStart = m_cursor == m_selectionStart;
        QMetaObject::invokeMethod(m_target, "select",
                                  Q_ARG(int, atStart ? m_selectionEnd : m_selectionStart),
                                  Q_ARG(int, atStart ? m_selectionStart : m_selectionEnd));
    }
}

bool ScanGuard::isProtected(QQuickItem *item)
{
    for (QQuickItem *i = item; i; i = i->parentItem()) {
        const QVariant own = i->property("scanSafe");
        if (own.isValid() && !own.isNull())
            return own.toBool();
        if (QObject *popup = popupOf(i))
            return popup->property("scanSafe").toBool();
    }
    return false;
}

void ScanGuard::deliver(QQuickItem *item, const QString &code)
{
    for (QQuickItem *i = item; i; i = i->parentItem()) {
        if (callScanRead(i, code))
            return;
        if (QObject *popup = popupOf(i)) {
            callScanRead(popup, code);
            return;
        }
    }
}
