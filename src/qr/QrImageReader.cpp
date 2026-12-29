#include "QrImageReader.h"

#include <cstring>
#include <memory>

#include "quirc.h"

namespace {
QString readGray(const QImage &gray)
{
    std::unique_ptr<quirc, decltype(&quirc_destroy)> q(quirc_new(), &quirc_destroy);
    if (!q || quirc_resize(q.get(), gray.width(), gray.height()) < 0)
        return QString();
    int w = 0, h = 0;
    uint8_t *buffer = quirc_begin(q.get(), &w, &h);
    for (int y = 0; y < h; ++y)
        std::memcpy(buffer + y * w, gray.constScanLine(y), size_t(w));
    quirc_end(q.get());

    auto code = std::make_unique<quirc_code>();
    auto data = std::make_unique<quirc_data>();
    for (int i = 0; i < quirc_count(q.get()); ++i) {
        quirc_extract(q.get(), i, code.get());
        quirc_decode_error_t err = quirc_decode(code.get(), data.get());
        if (err == QUIRC_ERROR_DATA_ECC) {
            quirc_flip(code.get());
            err = quirc_decode(code.get(), data.get());
        }
        if (err == QUIRC_SUCCESS)
            return QString::fromUtf8(reinterpret_cast<const char *>(data->payload), data->payload_len);
    }
    return QString();
}
} // namespace

QString QrImageReader::read(const QImage &image)
{
    if (image.isNull())
        return QString();
    // Fondo blanco: un PNG transparente se leeria negro sobre negro.
    QImage flat(image.size(), QImage::Format_RGB32);
    flat.fill(Qt::white);
    const QImage src = image.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < src.height(); ++y) {
        const QRgb *in = reinterpret_cast<const QRgb *>(src.constScanLine(y));
        QRgb *out = reinterpret_cast<QRgb *>(flat.scanLine(y));
        for (int x = 0; x < src.width(); ++x) {
            const int a = qAlpha(in[x]);
            const auto over = [a](int c) { return (c * a + 255 * (255 - a)) / 255; };
            out[x] = qRgb(over(qRed(in[x])), over(qGreen(in[x])), over(qBlue(in[x])));
        }
    }
    // Fotos grandes: se prueban varios tamanos, que ademas suavizan el ruido.
    const int longest = qMax(flat.width(), flat.height());
    QVector<int> sizes;
    for (const int s : {1200, 700, 2400}) {
        if (s < longest)
            sizes.append(s);
    }
    if (longest <= 2400)
        sizes.prepend(longest);
    for (const int s : sizes) {
        const QImage scaled = s == longest ? flat : flat.scaled(s, s, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        const QString text = readGray(scaled.convertToFormat(QImage::Format_Grayscale8));
        if (!text.isEmpty())
            return text;
    }
    return QString();
}
