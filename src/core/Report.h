#pragma once

#include <QDate>
#include <QString>
#include <QVector>
#include <QtGlobal>

enum class ReportGroup { Day, Week, Month };
enum class TopOrder { Quantity, Revenue, Profit };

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
    qint64 waste = 0;     // merma de elaboracion a costo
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
    qint64 netProfit = 0;   // ganancia - gastos - merma
    int refundsCount = 0;
    qint64 averageTicket = 0;
    int marginPercent = 0;  // ganancia / total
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
};
