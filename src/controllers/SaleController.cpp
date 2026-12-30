#include "SaleController.h"


#include "core/Area.h"
#include "core/Money.h"
#include "core/SaleCalculator.h"
#include "data/repositories/SettingsRepository.h"

namespace {
QVariantMap addResult(bool ok, int row, const QString &error, bool notFound = false,
                      const QString &otherArea = QString())
{
    return {{QStringLiteral("ok"), ok}, {QStringLiteral("row"), row}, {QStringLiteral("error"), error},
            {QStringLiteral("notFound"), notFound}, {QStringLiteral("otherArea"), otherArea}};
}

QVector<CartLine> linesOf(const QVector<CartLine> &lines, bool cafe)
{
    QVector<CartLine> out;
    for (const CartLine &l : lines) {
        if ((l.area == Area::cafe()) == cafe)
            out.append(l);
    }
    return out;
}
} // namespace

SaleController::SaleController(QSqlDatabase db, const Session *session, QObject *parent)
    : QObject(parent)
    , m_db(db)
    , m_session(session)
    , m_productsRepo(db)
    , m_currencyRepo(db)
    , m_saleService(db)
    , m_cashService(db)
{
    connect(&m_cart, &CartModel::contentChanged, this, &SaleController::totalsChanged);
}

void SaleController::setSearchText(const QString &text)
{
    if (m_searchText == text)
        return;
    m_searchText = text;
    emit searchTextChanged();
    refreshResults();
}

void SaleController::setArea(const QString &area)
{
    if (!Area::isValid(area) || m_area == area)
        return;
    m_area = area;
    refreshResults();
}

void SaleController::refreshResults()
{
    ProductFilter f;
    f.text = m_searchText;
    f.limit = 30;
    f.kind = m_kind;
    f.area = m_area;
    f.inStockOnly = true;   // lo agotado no sale en Venta
    QVector<Product> found;
    if (!m_searchText.trimmed().isEmpty())
        found = m_productsRepo.find(f);
    m_results.setProducts(found);

    // Las existencias pudieron cambiar con la cuenta abierta: la linea lo marca.
    bool changed = false;
    for (const CartLine &l : m_cart.lines()) {
        qint64 stock = 0;
        if (m_productsRepo.stockOf(l.productId, &stock) && stock != l.stockMilli) {
            m_cart.setStock(l.productId, stock);
            changed = true;
        }
    }
    if (changed)
        emit totalsChanged();
}

QString SaleController::soldOutMessage()
{
    ProductFilter f;
    f.text = m_searchText;
    f.limit = 1;
    f.kind = m_kind;
    f.area = m_area;
    if (m_searchText.trimmed().isEmpty() || m_results.rowCount() > 0)
        return QString();
    const QVector<Product> found = m_productsRepo.find(f);
    return found.isEmpty() ? QString() : tr("%1 está agotado.").arg(found.first().name);
}

bool SaleController::hasMarket() const { return !linesOf(m_cart.lines(), false).isEmpty(); }
bool SaleController::hasCafe() const { return !linesOf(m_cart.lines(), true).isEmpty(); }
QString SaleController::marketSubtotalText() const
{
    return Money::formatCents(SaleCalculator::subtotal(linesOf(m_cart.lines(), false)));
}
QString SaleController::cafeSubtotalText() const
{
    return Money::formatCents(SaleCalculator::subtotal(linesOf(m_cart.lines(), true)));
}

bool SaleController::isContainer(int productId)
{
    return SettingsRepository(m_db).value(QStringLiteral("container_product_id")).toInt() == productId;
}

QString SaleController::stockError(const Product &p, qint64 qtyMilli, int exceptRow) const
{
    if (p.stockMilli <= 0)
        return tr("%1 está agotado.").arg(p.name);
    if (m_cart.productQty(p.id, exceptRow) + qtyMilli > p.stockMilli)
        return tr("Solo quedan %1 %2 de %3.").arg(Money::formatMilli(p.stockMilli), p.unit, p.name);
    return QString();
}

QVariantMap SaleController::elsewhere(const Product &p) const
{
    if (!canUse(p.area))
        return addResult(false, -1, tr("%1 es de %2.").arg(p.name, Area::name(p.area)));
    return addResult(false, -1, tr("%1 es de %2. Cambia de área para venderlo.").arg(p.name, Area::name(p.area)),
                     false, p.area);
}

qint64 SaleController::subtotal() const
{
    return SaleCalculator::subtotal(m_cart.lines());
}

qint64 SaleController::discount() const
{
    const qint64 sub = subtotal();
    const qint64 d = m_discountPercent ? SaleCalculator::percentOf(sub, m_discountValue) : m_discountValue;
    return qBound<qint64>(0, d, sub);
}

qint64 SaleController::total() const
{
    return subtotal() - discount();
}

QString SaleController::subtotalText() const { return Money::formatCents(subtotal()); }
QString SaleController::discountText() const { return Money::formatCents(discount()); }
QString SaleController::totalText() const { return Money::formatCents(total()); }

QString SaleController::discountLabel() const
{
    if (m_discountValue <= 0)
        return QString();
    if (m_discountPercent) {
        QString pct = Money::formatCents(m_discountValue);
        if (pct.endsWith(QLatin1String(".00")))
            pct.chop(3);
        return pct + QStringLiteral(" %");
    }
    return QString();
}

QVariantMap SaleController::addLine(const Product &p, qint64 qtyMilli, bool container)
{
    if (qtyMilli <= 0 || qtyMilli > SaleCalculator::MaxQtyMilli)
        return addResult(false, -1, tr("Cantidad no válida."));
    CartLine l;
    l.productId = p.id;
    l.code = p.code;
    l.name = p.name;
    l.unit = p.unit;
    l.qtyMilli = qtyMilli;
    l.priceCents = p.priceCents;
    l.costCents = p.costCents;
    l.stockMilli = p.stockMilli;
    l.prepared = p.isPrepared();
    l.containerMilli = container ? qtyMilli : 0;
    l.area = p.area;
    const QString error = stockError(p, qtyMilli, -1);
    if (!error.isEmpty())
        return addResult(false, -1, error);
    m_cart.setStock(p.id, p.stockMilli);
    return addResult(true, m_cart.add(l), QString());
}

QVariantMap SaleController::addByCode(const QString &rawText)
{
    QString text = rawText.trimmed();
    qint64 qty = 1000;
    const int star = text.indexOf(QLatin1Char('*'));
    if (star > 0) {
        if (!Money::parseMilli(text.left(star), &qty) || qty <= 0)
            return addResult(false, -1, tr("Cantidad no válida antes de «*»."));
        text = text.mid(star + 1).trimmed();
    }
    Product p;
    if (m_productsRepo.findExact(text, &p, m_kind, m_area))
        return canUse(p.area) ? addLine(p, qty) : elsewhere(p);
    // El codigo es de la otra area: vale su gemelo de esta, si lo tiene.
    if (m_kind != ProductFilter::Closed && m_productsRepo.findExact(text, &p, m_kind, Area::other(m_area))) {
        Product twin;
        if (p.twinId > 0 && m_productsRepo.get(p.twinId, &twin) && twin.active && twin.area == m_area
            && canUse(twin.area))
            return addLine(twin, qty);
        return elsewhere(p);
    }
    return addResult(false, -1, tr("No existe un producto con el código «%1».").arg(text), true);
}

QVariantMap SaleController::addProduct(int productId, const QString &qtyText)
{
    qint64 qty = 0;
    if (!Money::parseMilli(qtyText, &qty))
        return addResult(false, -1, tr("Cantidad no válida."));
    Product p;
    if (!m_productsRepo.get(productId, &p) || !p.active || p.isSupply()
        || (m_kind == ProductFilter::Closed && (p.isPrepared() || p.area != Area::market())))
        return addResult(false, -1, tr("El producto no está disponible."));
    if (p.area != m_area || !canUse(p.area))
        return elsewhere(p);
    return addLine(p, qty);
}

QVariantMap SaleController::addContainer(int productId)
{
    Product p;
    if (!hasPrepared() || !m_productsRepo.get(productId, &p) || !p.active || !p.isClosed()
        || (!canUse(p.area) && !isContainer(p.id)))
        return addResult(false, -1, tr("El envase no está disponible."));
    return addLine(p, 1000, true);
}

QVariantMap SaleController::applyQty(int row, qint64 qtyMilli)
{
    if (row < 0 || row >= m_cart.count())
        return addResult(false, row, QString());
    const CartLine line = m_cart.lines().at(row);
    // Bajar la cantidad siempre se puede; subirla, solo con existencias (y en el area del usuario).
    if (qtyMilli > line.qtyMilli) {
        Product p;
        if (!m_productsRepo.get(line.productId, &p))
            return addResult(false, row, tr("El producto no está disponible."));
        if (!canUse(p.area) && !(line.containerMilli == line.qtyMilli && isContainer(p.id)))
            return addResult(false, row, tr("%1 es de %2.").arg(p.name, Area::name(p.area)));
        const QString error = stockError(p, qtyMilli, row);
        m_cart.setStock(p.id, p.stockMilli);
        if (!error.isEmpty())
            return addResult(false, row, error);
    }
    if (!m_cart.setQty(row, qtyMilli))
        return addResult(false, row, tr("Cantidad demasiado grande."));
    return addResult(true, row, QString());
}

QVariantMap SaleController::setQty(int row, const QString &qtyText)
{
    qint64 qty = 0;
    if (!Money::parseMilli(qtyText, &qty) || qty <= 0)
        return addResult(false, row, tr("Cantidad no válida (mayor que cero, hasta 3 decimales)."));
    return applyQty(row, qty);
}

QVariantMap SaleController::changeQty(int row, int deltaUnits)
{
    const qint64 next = m_cart.qtyAt(row) + qint64(deltaUnits) * 1000;
    if (next <= 0)
        return addResult(false, row, QString());
    return applyQty(row, next);
}

QString SaleController::qtyTextAt(int row) const
{
    return Money::formatMilli(m_cart.qtyAt(row));
}

void SaleController::removeLine(int row)
{
    m_cart.remove(row);
    if (!hasPrepared()) {   // sin comida no hay pedido: fuera el envase, el servicio y la nota
        if (m_cart.removeContainers())
            emit containerRemoved();
        resetOrder();
    }
    if (m_cart.count() == 0 && m_discountValue != 0) {
        m_discountValue = 0;
        emit totalsChanged();
    }
}

void SaleController::clearCart()
{
    m_cart.clear();
    m_discountValue = 0;
    m_discountPercent = false;
    resetOrder();
    emit totalsChanged();
}

void SaleController::setService(const QString &service)
{
    if (m_service == service || !ServiceType::isValid(service))
        return;
    m_service = service;
    emit serviceChanged();
}

void SaleController::setOrderNote(const QString &note)
{
    const QString n = note.left(OrderLimits::maxNote);
    const bool changed = m_orderNote != n;
    m_orderNote = n;
    if (changed || n != note)   // el campo se actualiza tambien si se recorto
        emit orderNoteChanged();
}

bool SaleController::hasPrepared() const
{
    for (const CartLine &l : m_cart.lines()) {
        if (l.prepared)
            return true;
    }
    return false;
}

void SaleController::resetOrder()
{
    setService(ServiceType::here());
    setOrderNote(QString());
}

QVariantMap SaleController::setDiscount(const QString &value, bool percent)
{
    const QString v = value.trimmed();
    qint64 parsed = 0;
    if (!v.isEmpty() && !Money::parseCents(v, &parsed))
        return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), tr("Valor no válido.")}};
    if (percent && parsed > 10000)
        return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), tr("El porcentaje no puede superar 100.")}};
    if (!percent && parsed > subtotal())
        return {{QStringLiteral("ok"), false},
                {QStringLiteral("error"), tr("El descuento no puede superar el subtotal (%1).").arg(subtotalText())}};
    m_discountPercent = percent;
    m_discountValue = parsed;
    emit totalsChanged();
    return {{QStringLiteral("ok"), true}, {QStringLiteral("error"), QString()}};
}

bool SaleController::buildPayments(const QVariantMap &form, QVector<Payment> *out, QString *error) const
{
    const QString cashText = form.value(QStringLiteral("cash")).toString().trimmed();
    const QString transferText = form.value(QStringLiteral("transfer")).toString().trimmed();
    QString cashCurrency = form.value(QStringLiteral("cashCurrency")).toString();
    if (cashCurrency.isEmpty())
        cashCurrency = m_baseCurrency;

    qint64 cash = 0;
    qint64 transfer = 0;
    if (!cashText.isEmpty() && !Money::parseCents(cashText, &cash)) {
        *error = tr("Importe en efectivo no válido.");
        return false;
    }
    if (!transferText.isEmpty() && !Money::parseCents(transferText, &transfer)) {
        *error = tr("Importe de transferencia no válido.");
        return false;
    }

    Currency cur;
    if (!m_currencyRepo.get(cashCurrency, &cur)) {
        *error = tr("Moneda no disponible.");
        return false;
    }
    if (cash > 0) {
        Payment p;
        p.method = PaymentMethod::cash();
        p.currency = cur.code;
        p.amountCents = cash;
        p.rateMilli = cur.isBase ? 1000 : cur.rateMilli;
        out->append(p);
    }
    if (transfer > 0) {
        Payment p;
        p.method = PaymentMethod::transfer();
        p.currency = m_baseCurrency;
        p.amountCents = transfer;
        p.reference = form.value(QStringLiteral("reference")).toString();
        out->append(p);
    }
    // Fiado: lo que falta queda a credito del cliente elegido.
    if (form.value(QStringLiteral("credit")).toBool()) {
        const SaleTotals t = SaleCalculator::compute(m_cart.lines(), discount(), *out);
        if (t.remaining > 0) {
            Payment p;
            p.method = PaymentMethod::credit();
            p.currency = m_baseCurrency;
            p.amountCents = t.remaining;
            p.rateMilli = 1000;
            out->append(p);
        }
    }
    return true;
}

QVariantMap SaleController::previewPayment(const QVariantMap &form) const
{
    QVector<Payment> payments;
    QString error;
    QVariantMap r;
    if (!buildPayments(form, &payments, &error)) {
        r.insert(QStringLiteral("valid"), false);
        r.insert(QStringLiteral("error"), error);
        return r;
    }
    const SaleTotals t = SaleCalculator::compute(m_cart.lines(), discount(), payments);
    error = SaleCalculator::validatePayments(t, payments);
    r.insert(QStringLiteral("valid"), error.isEmpty());
    r.insert(QStringLiteral("error"), error);
    r.insert(QStringLiteral("paidText"), Money::formatCents(t.cashPaid + t.transferPaid));   // sin lo fiado
    r.insert(QStringLiteral("changeText"), Money::formatCents(t.change));
    r.insert(QStringLiteral("remainingText"), Money::formatCents(t.remaining));
    r.insert(QStringLiteral("hasChange"), t.change > 0);
    r.insert(QStringLiteral("hasRemaining"), t.remaining > 0);
    r.insert(QStringLiteral("creditText"), Money::formatCents(t.creditPaid));
    r.insert(QStringLiteral("hasCredit"), t.creditPaid > 0);
    return r;
}

QVariantMap SaleController::checkout(const QVariantMap &form)
{
    QVariantMap r;
    QVector<Payment> payments;
    QString error;
    if (!buildPayments(form, &payments, &error)) {
        r.insert(QStringLiteral("ok"), false);
        r.insert(QStringLiteral("error"), error);
        return r;
    }

    const CheckoutResult res = m_saleService.checkout(m_cart.lines(), discount(), payments,
                                                      m_session ? m_session->userId : 0,
                                                      form.value(QStringLiteral("customerId")).toInt(),
                                                      m_service, m_orderNote);
    r.insert(QStringLiteral("ok"), res.ok);
    r.insert(QStringLiteral("error"), res.error);
    r.insert(QStringLiteral("stockIssues"), QVariant(res.stockIssues));
    r.insert(QStringLiteral("number"), res.number);
    r.insert(QStringLiteral("saleId"), res.saleId);
    r.insert(QStringLiteral("changeText"), Money::formatCents(res.change));
    r.insert(QStringLiteral("hasChange"), res.change > 0);
    r.insert(QStringLiteral("hasOrder"), res.hasOrder);
    r.insert(QStringLiteral("orderId"), res.orderId);
    r.insert(QStringLiteral("orderNumber"), res.orderNumber);
    if (res.ok) {
        if (form.value(QStringLiteral("credit")).toBool())
            emit creditSale();
        clearCart();
        emit saleCompleted(res.number);
    } else {
        refreshResults();   // si fue por existencias, las lineas lo marcan
    }
    return r;
}

void SaleController::refreshSession()
{
    const bool open = m_cashService.current(nullptr);
    if (open != m_hasOpenSession) {
        m_hasOpenSession = open;
        emit sessionChanged();
    }
}

void SaleController::refreshCurrencies()
{
    m_currencies.clear();
    for (const Currency &c : m_currencyRepo.active()) {
        if (c.isBase)
            m_baseCurrency = c.code;
        m_currencies.append(QVariantMap{
            {QStringLiteral("code"), c.code},
            {QStringLiteral("symbol"), c.symbol},
            {QStringLiteral("isBase"), c.isBase},
            {QStringLiteral("rateText"), Money::formatMilli(c.rateMilli)},
        });
    }
    emit currenciesChanged();
}
