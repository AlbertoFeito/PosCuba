#pragma once

#include <QDate>
#include <QString>
#include <QVector>
#include <QtGlobal>

enum class ReportGroup { Day, Week, Month };
enum class TopOrder { Quantity, Revenue, Profit };
enum class TopArea { All, Market, Cafe };

// Ventas de un area (mercado o cafeteria), ya restados descuentos y devoluciones.
struct AreaTotals
{
    qint64 total = 0;
    qint64 cost = 0;
    qint64 profit = 0;
};

struct PeriodRow
{
    QDate start;          // dia, lunes de la semana o dia 1 del mes
    QString label;
    int salesCount = 0;
    qint64 total = 0;     // vendido (con descuentos aplicados)
    qint64 cost = 0;
    qint64 profit = 0;
    qint64 discount = 0;
    qint64 refunds = 0;   // devuelto en el periodo (ya restado de total)
    qint64 expenses = 0;  // gastos del periodo
    qint64 waste = 0;     // merma de elaboracion y perdidas de inventario, a costo
};

struct ProductRow
{
    int productId = 0;
    QString name;
    QString unit;
    qint64 qtyMilli = 0;
    qint64 revenue = 0;   // importes de linea (antes del descuento general de la venta)
    qint64 cost = 0;
    qint64 profit = 0;
    bool cafe = false;    // vendido en la cafeteria
};

struct ReportSummary
{
    int salesCount = 0;
    qint64 total = 0;
    qint64 cost = 0;
    qint64 profit = 0;
    qint64 discount = 0;
    qint64 cash = 0;        // efectivo neto (recibido menos vuelto), moneda base
    qint64 transfer = 0;
    qint64 refunds = 0;     // devuelto en el periodo (ya restado de total, efectivo y transferencia)
    qint64 credit = 0;      // vendido a credito (fiado) en el periodo, menos lo devuelto a cuentas
    qint64 creditPayments = 0;  // abonos de clientes cobrados en el periodo
    qint64 expenses = 0;    // gastos del periodo
    qint64 wasteCost = 0;   // merma de elaboracion a costo
    qint64 lossCost = 0;    // roto, vencido o merma anotados con un ajuste, a costo
    qint64 netProfit = 0;   // ganancia - gastos - merma - perdidas
    int refundsCount = 0;
    qint64 averageTicket = 0;
    int marginPercent = 0;  // ganancia / total
    AreaTotals market;      // market + cafe = total, costo y ganancia exactos
    AreaTotals cafe;
    qint64 preparedCost = 0;    // costo de lo elaborado vendido (control de insumos)
    qint64 suppliesUsed = 0;    // insumos que salieron para la cocina, a costo (netos de devueltos)
};

struct SaleReportRow
{
    int number = 0;
    QString createdAt;
    QString userName;
    qint64 subtotal = 0;
    qint64 discount = 0;
    qint64 total = 0;
    qint64 cost = 0;
    qint64 cash = 0;
    qint64 transfer = 0;
    qint64 refunded = 0;  // devuelto de esta venta (en cualquier fecha)
    qint64 credit = 0;    // a credito (fiado)
    QString customerName;
    bool voided = false;
    bool hasMarket = false;
    bool hasCafe = false;
};
