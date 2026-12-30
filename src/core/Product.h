#pragma once

#include <QString>
#include <QtGlobal>

struct Product
{
    int id = 0;
    QString code;
    QString barcode;
    QString name;
    int categoryId = 0;       // 0 = sin categoria
    QString categoryName;     // solo lectura (JOIN)
    qint64 costCents = 0;
    qint64 priceCents = 0;
    QString unit = QStringLiteral("u");
    qint64 stockMilli = 0;    // solo lectura aqui; lo cambia Inventario
    qint64 minStockMilli = 0;
    bool active = true;
    QString kind = QStringLiteral("closed");   // ProductKind: "closed" | "prepared" | "supply"
    bool inMenu = false;      // sale en los botones del menu

    int supplyId = 0;         // insumo al que se pasa (solo lectura aqui)
    QString area = QStringLiteral("market");   // Area: "market" | "cafe" (elaborados e insumos: cafe)
    int twinId = 0;           // el mismo producto en la otra area (solo lectura aqui)

    bool isSupply() const { return kind == QLatin1String("supply"); }
    bool isClosed() const { return kind == QLatin1String("closed"); }   // cerrado de venta
    bool isPrepared() const { return kind == QLatin1String("prepared"); }
    bool isLowStock() const { return minStockMilli > 0 && stockMilli <= minStockMilli; }
};

struct Category
{
    int id = 0;
    QString name;
};
