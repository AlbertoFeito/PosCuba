#include "QrItem.h"

#include <QPainter>

#include "qrcodegen.hpp"

QrItem::QrItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(false);
}

void QrItem::setText(const QString &text)
{
    if (m_text == text)
        return;
    m_text = text;
    m_image = render(text);
    emit textChanged();
    update();
}

QImage QrItem::render(const QString &text)
{
    if (text.isEmpty())
        return QImage();
    try {
        const qrcodegen::QrCode qr = qrcodegen::QrCode::encodeText(text.toUtf8().constData(),
                                                                  qrcodegen::QrCode::Ecc::MEDIUM);
        const int margin = 4;
        const int size = qr.getSize();
        QImage image(size + 2 * margin, size + 2 * margin, QImage::Format_RGB32);
        image.fill(Qt::white);
        for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
                if (qr.getModule(x, y))
                    image.setPixel(x + margin, y + margin, qRgb(0, 0, 0));
            }
        }
        return image;
    } catch (const qrcodegen::data_too_long &) {
        return QImage();
    }
}

void QrItem::paint(QPainter *painter)
{
    painter->fillRect(boundingRect(), Qt::white);
    if (m_image.isNull())
        return;
    // Modulos de tamano entero para que los bordes queden nitidos.
    const int module = qMax(1, int(qMin(width(), height())) / m_image.width());
    const int side = module * m_image.width();
    painter->setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter->drawImage(QRectF(int(width() - side) / 2, int(height() - side) / 2, side, side), m_image);
}
