#pragma once

#include <QImage>
#include <QQuickPaintedItem>

// Codigo QR en QML: QrItem { text: "..." }. Siempre negro sobre blanco, tambien con el tema oscuro.
class QrItem : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)

public:
    explicit QrItem(QQuickItem *parent = nullptr);

    QString text() const { return m_text; }
    void setText(const QString &text);
    void paint(QPainter *painter) override;

    // Un pixel por modulo, con el margen blanco reglamentario. Nula si el texto esta vacio o no cabe.
    static QImage render(const QString &text);

signals:
    void textChanged();

private:
    QString m_text;
    QImage m_image;
};
