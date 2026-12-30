#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QVector>

#include "core/Market.h"
#include "core/services/InventoryService.h"
#include "data/repositories/CashRepository.h"

// Menu, raciones de los productos de elaboracion y mermas.
class MarketService
{
public:
    explicit MarketService(QSqlDatabase db);

    // Productos activos marcados para el menu (withPrepared = false en la edicion Tienda).
    QVector<MenuItem> menu(bool withPrepared, const QString &area);
    QVector<PortionRow> portions();             // elaboracion activos, con lo de hoy
    QVector<PortionActivity> activity();        // hoy, lo mas reciente primero
    QVector<PortionRow> leftovers();            // con raciones > 0 (activos o no)

    bool addPortions(int productId, qint64 qtyMilli, const QString &note, int userId, QString *error);
    // Todo o nada. Las cantidades en cero se ignoran; count = productos registrados.
    bool registerWaste(const QVector<WasteItem> &items, int userId, int *count, QString *error);

private:
    bool checkUser(int userId, QString *error);
    bool preparedProduct(int productId, Product *out, QString *error);

    QSqlDatabase m_db;
    InventoryService m_inventory;
    CashRepository m_cash;
};
