#pragma once

#include <QObject>
#include <QPointer>
#include <QString>

#include "core/ScanDetector.h"

class QQuickItem;
class QQuickWindow;

// Impide que una lectura del lector se escriba como cantidad, importe u otro dato.
// Filtro de teclado de la ventana (expuesto a QML como "scanGuard"). Un campo esta protegido
// si el, un elemento que lo contiene o su dialogo tiene "scanSafe: true"; gana el mas cercano.
// Cuando la lectura cae en un campo protegido: se restaura lo que habia, se traga el Enter,
// se llama a scanRead(codigo) del mas cercano que la tenga y se emite scanned(codigo).
class ScanGuard : public QObject
{
    Q_OBJECT

public:
    explicit ScanGuard(QObject *parent = nullptr) : QObject(parent) {}
    void watch(QQuickWindow *window);

signals:
    void scanned(const QString &code);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void remember();
    void restore();
    static bool isProtected(QQuickItem *item);
    static void deliver(QQuickItem *item, const QString &code);

    ScanDetector m_detector;
    QPointer<QQuickWindow> m_window;
    // El campo con el foco al empezar la rafaga, tal como estaba.
    QPointer<QQuickItem> m_target;
    QString m_text;
    int m_cursor = 0;
    int m_selectionStart = 0;
    int m_selectionEnd = 0;
};
