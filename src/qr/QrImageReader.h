#pragma once

#include <QImage>
#include <QString>

// Lee el primer codigo QR de una imagen (foto o captura). Devuelve su texto, o vacio si no hay ninguno legible.
namespace QrImageReader {
QString read(const QImage &image);
}
