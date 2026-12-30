#pragma once

#include <QString>
#include <QtGlobal>

// Insumos de elaboracion: lo que queda, lo que sale para la cocina y lo que se trae del mercado.

namespace SupplyLimits {
constexpr qint64 maxQtyMilli = 1000000000LL;   // un millon de unidades
constexpr int maxNote = 120;
} // namespace SupplyLimits

struct SupplyRow
{
    int productId = 0;
    QString name;
    QString unit;
    qint64 stockMilli = 0;
    qint64 minStockMilli = 0;
    qint64 costCents = 0;
    qint64 usedTodayMilli = 0;   // salido hoy menos devuelto
};

struct SupplyActivity
{
    QString createdAt;
    QString userName;
    QString supplyName;
    QString unit;
    qint64 qtyMilli = 0;   // con signo, respecto al insumo
    QString flow;          // MovementFlow: used | moved_in
    QString note;
};

// Traslado 1 a 1 de un producto cerrado a su gemelo de la otra area.
struct TransferRequest
{
    int productId = 0;        // del que sale
    qint64 qtyMilli = 0;
    QString note;
    // Solo para crear el gemelo si no existe (administrador). price < 0 = no crear.
    QString newName;          // vacio = el mismo nombre
    qint64 newPriceCents = -1;
    qint64 newMinMilli = 0;
};

// Destino de un traslado: un insumo que existe o los datos para crear uno.
struct MoveRequest
{
    int productId = 0;        // producto de venta del que sale
    int supplyId = 0;         // 0 = crear uno nuevo con los datos de abajo
    QString newName;
    QString newUnit;
    qint64 newMinMilli = 0;
    qint64 outMilli = 0;      // cantidad que sale
    qint64 inMilli = 0;       // cantidad que entra (0 = la misma que sale)
    QString note;
};
