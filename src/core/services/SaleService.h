#pragma once

#include <QSqlDatabase>
#include <QVector>

#include "core/Market.h"
#include "core/Sale.h"
#include "core/services/CustomerService.h"
#include "core/services/InventoryService.h"
#include "data/repositories/CashRepository.h"
#include "data/repositories/CurrencyRepository.h"
#include "data/repositories/OrderRepository.h"
#include "data/repositories/SaleRepository.h"

class SaleService
{
public:
    explicit SaleService(QSqlDatabase db);

    // Registra la venta completa en una transaccion: venta, lineas, pagos y descuento de stock.
    // Las tasas de cambio se toman de la tabla de monedas (no del llamador).
    // Nunca se vende sin existencias: si algun producto no alcanza no guarda nada y devuelve
    // la lista en result.stockIssues (y en result.error). Un cajero limitado a un area no vende
    // productos de la otra (salvo el envase configurado).
    // Si hay lineas de elaboracion crea el pedido (service, note) en la misma transaccion.
    // Un pago PaymentMethod::credit() deja esa parte a credito del cliente customerId (fiado).
    CheckoutResult checkout(const QVector<CartLine> &lines, qint64 discountCents, QVector<Payment> payments,
                            int userId, int customerId = 0,
                            const QString &service = ServiceType::here(), const QString &note = QString());

private:
    QSqlDatabase m_db;
    SaleRepository m_sales;
    CashRepository m_cash;
    CurrencyRepository m_currencies;
    InventoryService m_inventory;
    CustomerService m_customers;
    OrderRepository m_orders;
};
