#include "SupplyController.h"

#include <QDateTime>

#include "core/Market.h"
#include "core/Money.h"

namespace {
QString qtyText(qint64 milli)
{
    return (milli < 0 ? QStringLiteral("-") : QString()) + Money::formatMilli(qAbs(milli));
}

QString timeText(const QString &sqlDate)
{
    const QDateTime dt = QDateTime::fromString(sqlDate, QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    return dt.isValid() ? dt.toString(QStringLiteral("HH:mm")) : sqlDate;
}

QVariantMap saleMap(const Product &p)
{
    return {
        {QStringLiteral("id"), p.id},
        {QStringLiteral("code"), p.code},
        {QStringLiteral("name"), p.name},
        {QStringLiteral("unit"), p.unit},
        {QStringLiteral("stockText"), qtyText(p.stockMilli)},
        {QStringLiteral("supplyId"), p.supplyId},
    };
}
} // namespace

SupplyController::SupplyController(QSqlDatabase db, const Session *session, QObject *parent)
    : QObject(parent)
    , m_service(db)
    , m_products(db)
    , m_session(session)
{
}

void SupplyController::refresh()
{
    m_supplies.clear();
    m_activity.clear();
    m_lowCount = 0;
    if (m_market && seesCafe()) {
        for (const SupplyRow &r : m_service.supplies()) {
            const bool low = r.minStockMilli > 0 && r.stockMilli <= r.minStockMilli;
            if (low)
                ++m_lowCount;
            m_supplies.append(QVariantMap{
                {QStringLiteral("id"), r.productId},
                {QStringLiteral("name"), r.name},
                {QStringLiteral("unit"), r.unit},
                {QStringLiteral("stockText"), qtyText(r.stockMilli)},
                {QStringLiteral("minText"), qtyText(r.minStockMilli)},
                {QStringLiteral("usedTodayText"), qtyText(r.usedTodayMilli)},
                {QStringLiteral("low"), low},
                {QStringLiteral("empty"), r.stockMilli <= 0},
                {QStringLiteral("costText"), isAdmin() ? Money::formatCents(r.costCents) : QString()},
            });
        }
        for (const SupplyActivity &a : m_service.activity()) {
            const bool used = a.flow == MovementFlow::used();
            m_activity.append(QVariantMap{
                {QStringLiteral("timeText"), timeText(a.createdAt)},
                {QStringLiteral("userName"), a.userName},
                {QStringLiteral("supplyName"), a.supplyName},
                {QStringLiteral("qtyText"), Money::formatMilli(qAbs(a.qtyMilli)) + QLatin1Char(' ') + a.unit},
                {QStringLiteral("flow"), a.flow},
                {QStringLiteral("kindText"), !used ? tr("Del mercado")
                                                   : a.qtyMilli < 0 ? tr("A la cocina") : tr("Devuelto")},
                {QStringLiteral("note"), a.note},
            });
        }
    }
    emit changed();
}

QVariantMap SupplyController::done(bool ok, const QString &error)
{
    if (ok) {
        refresh();
        emit stockChanged();
    }
    return {{QStringLiteral("ok"), ok}, {QStringLiteral("error"), error}};
}

QVariantMap SupplyController::takeOut(int supplyId, const QString &text, const QString &note)
{
    qint64 qty = 0;
    if (!active() || !Money::parseMilli(text, &qty))
        return done(false, tr("Cantidad no válida (mayor que cero)."));
    QString error;
    const bool ok = m_service.takeOut(supplyId, qty, note, userId(), &error);
    return done(ok, error);
}

QVariantMap SupplyController::giveBack(int supplyId, const QString &text, const QString &note)
{
    qint64 qty = 0;
    if (!active() || !Money::parseMilli(text, &qty))
        return done(false, tr("Cantidad no válida (mayor que cero)."));
    QString error;
    const bool ok = m_service.giveBack(supplyId, qty, note, userId(), &error);
    return done(ok, error);
}

QVariantMap SupplyController::moveToSupply(int productId, const QVariant &target, const QString &qtyOut,
                                           const QString &qtyIn, const QString &note)
{
    if (!active())
        return done(false, tr("No hay un usuario activo."));
    MoveRequest r;
    r.productId = productId;
    r.note = note;
    if (!Money::parseMilli(qtyOut, &r.outMilli) || r.outMilli <= 0)
        return done(false, tr("Cantidad que sale no válida."));
    if (!qtyIn.trimmed().isEmpty() && (!Money::parseMilli(qtyIn, &r.inMilli) || r.inMilli <= 0))
        return done(false, tr("Cantidad que entra no válida."));

    // QML entrega el objeto como QVariantMap (o QJSValue segun la version de Qt).
    const QVariantMap data = target.toMap();
    bool isNumber = false;
    const int id = target.toInt(&isNumber);
    if (isNumber && id > 0) {
        r.supplyId = id;
    } else {
        if (!isAdmin())
            return done(false, tr("Solo un administrador puede crear insumos. Elige uno de la lista."));
        r.newName = data.value(QStringLiteral("name")).toString();
        r.newUnit = data.value(QStringLiteral("unit")).toString();
        const QString min = data.value(QStringLiteral("minQty")).toString().trimmed();
        if (!min.isEmpty() && !Money::parseMilli(min, &r.newMinMilli))
            return done(false, tr("«Avisar cuando queden» no es válido."));
    }

    int supplyId = 0;
    QString error;
    const bool ok = m_service.moveToSupply(r, userId(), &supplyId, &error);
    QVariantMap out = done(ok, error);
    out.insert(QStringLiteral("supplyId"), supplyId);
    return out;
}

QVariantList SupplyController::supplyChoices(int productId)
{
    QVariantList out;
    if (!active())
        return out;
    Product source;
    const int remembered = m_products.get(productId, &source) ? source.supplyId : 0;
    for (const SupplyRow &r : m_service.supplies()) {
        const QVariantMap map{
            {QStringLiteral("id"), r.productId},
            {QStringLiteral("name"), r.name},
            {QStringLiteral("unit"), r.unit},
            {QStringLiteral("stockText"), qtyText(r.stockMilli)},
            {QStringLiteral("remembered"), r.productId == remembered},
        };
        if (r.productId == remembered)
            out.prepend(map);
        else
            out.append(map);
    }
    return out;
}

QVariantList SupplyController::searchSaleProducts(const QString &text)
{
    QVariantList out;
    if (!active())
        return out;
    ProductFilter f;
    f.text = text;
    f.kind = ProductFilter::Closed;
    f.area = Area::market();
    f.limit = 200;
    for (const Product &p : m_products.find(f)) {
        if (p.stockMilli > 0)
            out.append(saleMap(p));
    }
    return out;
}

QVariantMap SupplyController::saleProduct(int productId)
{
    Product p;
    if (!active() || !m_products.get(productId, &p) || !p.isClosed() || !p.active || p.area != Area::market())
        return QVariantMap();
    return saleMap(p);
}

QVariantList SupplyController::inactiveSupplies()
{
    QVariantList out;
    if (!active() || !isAdmin() || !seesCafe())
        return out;
    ProductFilter f;
    f.kind = ProductFilter::Supply;
    f.includeInactive = true;
    for (const Product &p : m_products.find(f)) {
        if (!p.active)
            out.append(QVariantMap{{QStringLiteral("id"), p.id},
                                   {QStringLiteral("code"), p.code},
                                   {QStringLiteral("name"), p.name}});
    }
    return out;
}

QVariantList SupplyController::transferChoices(const QString &fromArea, const QString &text)
{
    QVariantList out;
    if (!canTransfer() || !Area::isValid(fromArea))
        return out;
    ProductFilter f;
    f.text = text;
    f.kind = ProductFilter::Closed;
    f.area = fromArea;
    f.limit = 200;
    for (const Product &p : m_products.find(f)) {
        if (p.stockMilli <= 0)
            continue;
        Product twin;
        const bool has = p.twinId > 0 && m_products.get(p.twinId, &twin) && twin.active;
        out.append(QVariantMap{
            {QStringLiteral("id"), p.id},
            {QStringLiteral("code"), p.code},
            {QStringLiteral("name"), p.name},
            {QStringLiteral("unit"), p.unit},
            {QStringLiteral("stockText"), qtyText(p.stockMilli)},
            {QStringLiteral("area"), p.area},
            {QStringLiteral("twinId"), has ? twin.id : 0},
            {QStringLiteral("twinStockText"), has ? qtyText(twin.stockMilli) : QString()},
            {QStringLiteral("twinPriceText"), has ? Money::formatCents(twin.priceCents) : QString()},
        });
    }
    return out;
}

QVariantMap SupplyController::twinOf(int productId)
{
    Product p;
    if (!active() || !m_products.get(productId, &p) || !p.isClosed() || !p.active)
        return QVariantMap();
    Product twin;
    const bool has = p.twinId > 0 && m_products.get(p.twinId, &twin) && twin.active;
    const QString other = Area::other(p.area);
    return {
        {QStringLiteral("id"), p.id},
        {QStringLiteral("name"), p.name},
        {QStringLiteral("unit"), p.unit},
        {QStringLiteral("area"), p.area},
        {QStringLiteral("areaText"), Area::name(p.area)},
        {QStringLiteral("stockText"), qtyText(p.stockMilli)},
        {QStringLiteral("priceText"), Money::formatCents(p.priceCents)},
        {QStringLiteral("otherArea"), other},
        {QStringLiteral("otherAreaText"), Area::name(other)},
        {QStringLiteral("exists"), has},
        {QStringLiteral("twinId"), has ? twin.id : 0},
        {QStringLiteral("twinName"), has ? twin.name : QString()},
        {QStringLiteral("twinStockText"), has ? qtyText(twin.stockMilli) : QString()},
        {QStringLiteral("twinPriceText"), has ? Money::formatCents(twin.priceCents) : QString()},
        // Sin gemelo solo puede el administrador (lo crea al trasladar).
        {QStringLiteral("canTransfer"), canTransfer() && p.stockMilli > 0 && (has || (p.twinId == 0 && isAdmin()))},
    };
}

QVariantMap SupplyController::transfer(int productId, const QString &text, const QString &note,
                                       const QVariantMap &create)
{
    if (!active())
        return done(false, tr("No hay un usuario activo."));
    TransferRequest r;
    r.productId = productId;
    r.note = note;
    if (!Money::parseMilli(text, &r.qtyMilli) || r.qtyMilli <= 0)
        return done(false, tr("Cantidad no válida (mayor que cero)."));
    if (!create.isEmpty()) {
        r.newName = create.value(QStringLiteral("name")).toString();
        const QString price = create.value(QStringLiteral("price")).toString().trimmed();
        if (!price.isEmpty() && !Money::parseCents(price, &r.newPriceCents))
            return done(false, tr("Precio de venta no válido (ej.: 150 o 150.00)."));
        const QString min = create.value(QStringLiteral("minQty")).toString().trimmed();
        if (!min.isEmpty() && !Money::parseMilli(min, &r.newMinMilli))
            return done(false, tr("«Avisar cuando queden» no es válido."));
    }
    int targetId = 0;
    QString error;
    const bool ok = m_service.transfer(r, userId(), &targetId, &error);
    QVariantMap out = done(ok, error);
    out.insert(QStringLiteral("targetId"), targetId);
    return out;
}
