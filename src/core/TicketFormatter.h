#pragma once

#include <QString>
#include <QStringList>

#include "core/Sale.h"

struct TicketInfo
{
    QString businessName;
    QString address;
    QString phone;
    QString footer;
    QString baseCurrency = QStringLiteral("CUP");
    bool showAreas = true;   // encabezados Mercado/Cafeteria (la Tienda no los pone)
};

// Ticket como lineas de texto de ancho fijo (fuente monoespaciada).
// 58 mm = 32 columnas, 80 mm = 48 columnas.
namespace TicketFormatter {

int columnsForPaper(int paperWidthMm);

QStringList format(const SaleDetail &sale, const TicketInfo &info, int columns);
// Comanda para quien elabora: sin precios ni productos cerrados. Vacia si no queda nada que hacer.
QStringList formatKitchen(const SaleDetail &sale, int columns);

// Marca al principio de una linea grande: la impresora la centra en negrita y mas alta.
constexpr ushort LargeMark = 0x01;
QString large(const QString &text);
// Lineas para mostrar como texto (sin marcas, las grandes centradas).
QStringList plain(const QStringList &lines, int columns);

// Utilidades (publicas para tests)
QString center(const QString &text, int columns);
QString justify(const QString &left, const QString &right, int columns);
QStringList wrap(const QString &text, int columns, int indent = 0);

} // namespace TicketFormatter
