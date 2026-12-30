#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QVector>

#include "core/StockMovement.h"

class StockMovementRepository
{
public:
    explicit StockMovementRepository(QSqlDatabase db);

    int insert(const StockMovement &m);  // id, o -1 si falla
    // productId 0 = todos los productos. Mas recientes primero.
    // Une los dos movimientos de un traslado (moved_with).
    bool link(int first, int second);
    // productId 0 = todos; area "" = todas ("sale" = solo cerrados de venta | "kitchen").
    QVector<StockMovement> list(int productId, int limit, const QString &dbArea = QString(),
                                const QString &shelf = QString());
    qint64 largestEntry(int productId);   // la mayor compra o entrada, en milesimas; 0 si no hay
    QString lastError() const { return m_lastError; }

private:
    QSqlDatabase m_db;
    QString m_lastError;
};
