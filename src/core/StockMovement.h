#pragma once

#include <QString>
#include <QtGlobal>

namespace MovementType {
inline QString purchase() { return QStringLiteral("purchase"); }
inline QString sale() { return QStringLiteral("sale"); }
inline QString adjust() { return QStringLiteral("adjust"); }
inline QString voidSale() { return QStringLiteral("void"); }
} // namespace MovementType

// Detalle de un ajuste de productos de elaboracion (vacio en los demas movimientos).
namespace MovementDetail {
inline QString portions() { return QStringLiteral("portions"); }
inline QString waste() { return QStringLiteral("waste"); }
} // namespace MovementDetail

// Salidas a la cocina y traslados del mercado a los insumos (vacio en los demas).
namespace MovementFlow {
inline QString used() { return QStringLiteral("used"); }          // sale o vuelve de la cocina
inline QString movedOut() { return QStringLiteral("moved_out"); } // sale del producto de venta
inline QString movedIn() { return QStringLiteral("moved_in"); }   // entra al insumo
} // namespace MovementFlow

struct StockMovement
{
    int id = 0;
    int productId = 0;
    QString productName;      // solo lectura (JOIN)
    QString unit;             // solo lectura (JOIN)
    QString type;
    QString detail;           // MovementDetail
    QString flow;             // MovementFlow
    qint64 qtyMilli = 0;      // con signo
    qint64 costCents = -1;    // -1 = sin costo
    qint64 stockAfterMilli = 0;
    int saleId = 0;
    int purchaseId = 0;
    int userId = 0;
    QString userName;         // solo lectura (JOIN)
    QString note;
    QString createdAt;        // "YYYY-MM-DD HH:MM:SS" hora local
};

// Datos de entrada para aplicar un cambio de stock.
struct StockChange
{
    int productId = 0;
    qint64 deltaMilli = 0;
    QString type;
    QString detail;
    QString flow;
    qint64 costCents = -1;
    int saleId = 0;
    int purchaseId = 0;
    int userId = 0;
    QString note;
};
