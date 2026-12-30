#pragma once

#include <QDate>
#include <QString>
#include <QVector>

// Proveedores y compras. Importes en centavos de la moneda base, cantidades en milesimas.

// Limites de una compra, para que los calculos no desborden.
namespace PurchaseLimits {
constexpr qint64 maxCents = 1000000000000LL;      // 10 mil millones
constexpr qint64 maxQtyMilli = 1000000000000LL;   // mil millones de unidades
}

struct Supplier
{
    int id = 0;
    QString name;
    QString phone;
    QString note;
    bool active = true;
    qint64 balanceCents = 0;       // lo que le debemos (negativo = saldo a nuestro favor)
    QString lastActivity;
};

namespace SupplierEntryKind {
inline QString charge() { return QStringLiteral("charge"); }     // compra
inline QString payment() { return QStringLiteral("payment"); }
inline QString voided() { return QStringLiteral("void"); }       // compra anulada
}

namespace SupplierPayMethod {
inline QString till() { return QStringLiteral("till"); }         // efectivo de la caja abierta
inline QString transfer() { return QStringLiteral("transfer"); }
inline QString other() { return QStringLiteral("other"); }       // dinero fuera de la caja
}

struct SupplierEntry
{
    int id = 0;
    int supplierId = 0;
    QString kind;
    qint64 amountCents = 0;
    int purchaseNumber = 0;
    QString invoice;
    int cashMovementId = 0;
    int cashSessionId = 0;
    QString method;
    QString note;
    QString userName;
    QString createdAt;
    qint64 balanceAfter = 0;
};

struct PurchaseLine
{
    int productId = 0;
    qint64 qtyMilli = 0;
    qint64 costCents = 0;
    bool updateCost = false;
};

// Datos para registrar una compra.
struct PurchaseDraft
{
    int supplierId = 0;
    QString invoice;
    QDate date;
    QString note;
    QVector<PurchaseLine> lines;
    qint64 paidCents = 0;          // pago inicial (0 = todo a credito)
    QString method;
};

struct PurchaseItem
{
    int productId = 0;
    QString name;
    QString unit;
    bool supply = false;           // solo lectura (JOIN): linea para elaborar
    QString area;                  // solo lectura (JOIN): destino "market" | "cafe" | "supply"
    qint64 qtyMilli = 0;
    qint64 costCents = 0;
    qint64 lineTotalCents = 0;
    qint64 previousCostCents = 0;
    bool costUpdated = false;
};

struct Purchase
{
    int id = 0;
    int number = 0;
    int supplierId = 0;
    QString supplierName;
    QString invoice;
    QDate date;
    qint64 totalCents = 0;
    bool voided = false;
    QString note;
    QString userName;
    QString createdAt;
    QString voidedByName;
    QString voidedAt;
    int itemCount = 0;
};

// Una compra de un producto en su historial de precios.
struct PurchasePrice
{
    QDate date;
    QString supplierName;          // vacio en las entradas rapidas de Inventario
    qint64 qtyMilli = 0;
    qint64 costCents = 0;
    qint64 previousCostCents = -1; // -1 = no hay compra anterior
};
