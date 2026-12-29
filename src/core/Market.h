#pragma once

#include <QString>
#include <QVector>
#include <QtGlobal>

// Datos de PosCuba Mercado: pedidos, menu, raciones y mermas.

namespace ProductKind {
inline QString closed() { return QStringLiteral("closed"); }
inline QString prepared() { return QStringLiteral("prepared"); }
// Insumo de elaboracion. En la base es kind='closed' y area='kitchen' (solo ProductRepository lo sabe).
inline QString supply() { return QStringLiteral("supply"); }
} // namespace ProductKind

namespace ServiceType {
inline QString here() { return QStringLiteral("here"); }
inline QString takeaway() { return QStringLiteral("takeaway"); }
inline bool isValid(const QString &s) { return s == here() || s == takeaway(); }
} // namespace ServiceType

namespace OrderStatus {
inline QString pending() { return QStringLiteral("pending"); }
inline QString delivered() { return QStringLiteral("delivered"); }
inline QString cancelled() { return QStringLiteral("cancelled"); }
} // namespace OrderStatus

namespace OrderLimits {
constexpr int maxNote = 80;
} // namespace OrderLimits

struct OrderLine
{
    QString name;
    qint64 qtyMilli = 0;
};

struct Order
{
    int id = 0;
    int saleId = 0;
    int saleNumber = 0;
    int number = 0;
    QString day;          // 'yyyy-MM-dd'
    QString service;
    QString status;
    QString note;
    QString createdAt;
    QString deliveredAt;
    int minutes = 0;      // desde que se creo
    QVector<OrderLine> lines;   // solo elaboracion, una por producto
};

struct MenuItem
{
    int productId = 0;
    QString name;
    qint64 priceCents = 0;
    bool prepared = false;
    qint64 stockMilli = 0;
    qint64 minStockMilli = 0;
    int categoryId = 0;
    QString categoryName;
};

struct PortionRow
{
    int productId = 0;
    QString name;
    QString categoryName;
    qint64 stockMilli = 0;
    qint64 minStockMilli = 0;
    qint64 costCents = 0;
    qint64 producedMilli = 0;   // hoy
    qint64 soldMilli = 0;       // hoy
    qint64 wastedMilli = 0;     // hoy
};

struct PortionActivity
{
    QString createdAt;
    QString userName;
    QString productName;
    qint64 qtyMilli = 0;   // sin signo
    QString kind;          // "portions" | "waste"
    QString note;
};

struct WasteItem
{
    int productId = 0;
    qint64 qtyMilli = 0;
    QString reason;
};
