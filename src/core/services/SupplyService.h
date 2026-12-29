#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QVector>

#include "core/Supply.h"
#include "core/services/InventoryService.h"
#include "core/services/ProductService.h"

// Insumos de elaboracion. Cada operacion va en su transaccion y queda con su usuario.
// Sin recetas: nada descuenta insumos solo.
class SupplyService
{
public:
    explicit SupplyService(QSqlDatabase db);

    QVector<SupplyRow> supplies();            // insumos activos
    QVector<SupplyActivity> activity();       // hoy, lo mas reciente primero
    qint64 usedToday(int supplyId);           // salido hoy menos devuelto

    // Sale para la cocina. No permite mas de lo que hay.
    bool takeOut(int supplyId, qint64 qtyMilli, const QString &note, int userId, QString *error);
    // Vuelve lo que no se uso, sin superar lo sacado hoy.
    bool giveBack(int supplyId, qint64 qtyMilli, const QString &note, int userId, QString *error);
    // Del producto de venta al insumo, con costo promedio. Recuerda el insumo en el producto.
    // Crear un insumo nuevo es de administrador: lo comprueba el llamador.
    bool moveToSupply(const MoveRequest &request, int userId, int *supplyId, QString *error);

private:
    bool checkUser(int userId, QString *error);
    bool supplyProduct(int productId, Product *out, QString *error);
    bool checkQty(qint64 qtyMilli, QString *error);

    QSqlDatabase m_db;
    InventoryService m_inventory;
    ProductService m_products;
};
