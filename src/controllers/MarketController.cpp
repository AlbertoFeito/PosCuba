#include "MarketController.h"

#include <QDateTime>
#include <QMap>

#include "core/Money.h"

namespace {
QVariantMap result(bool ok, const QString &error)
{
    return {{QStringLiteral("ok"), ok}, {QStringLiteral("error"), error}};
}

QString timeText(const QString &sqlDate)
{
    const QDateTime dt = QDateTime::fromString(sqlDate, QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    return dt.isValid() ? dt.toString(QStringLiteral("HH:mm")) : sqlDate;
}

QString qtyText(qint64 milli)
{
    return (milli < 0 ? QStringLiteral("-") : QString()) + Money::formatMilli(qAbs(milli));
}

QVariantMap orderMap(const Order &o)
{
    QStringList items;
    qint64 total = 0;
    for (const OrderLine &l : o.lines) {
        items << QStringLiteral("%1 x %2").arg(Money::formatMilli(l.qtyMilli), l.name);
        total += l.qtyMilli;
    }
    return {
        {QStringLiteral("id"), o.id},
        {QStringLiteral("number"), o.number},
        {QStringLiteral("service"), o.service},
        {QStringLiteral("serviceText"), o.service == ServiceType::takeaway() ? MarketController::tr("Para llevar")
                                                                             : MarketController::tr("Para aquí")},
        {QStringLiteral("timeText"), timeText(o.createdAt)},
        {QStringLiteral("minutes"), o.minutes},
        {QStringLiteral("note"), o.note},
        {QStringLiteral("saleId"), o.saleId},
        {QStringLiteral("saleNumber"), o.saleNumber},
        {QStringLiteral("itemsText"), items.join(QLatin1Char('\n'))},
        {QStringLiteral("itemCount"), int(total / 1000)},
        {QStringLiteral("deliveredText"), o.deliveredAt.isEmpty() ? QString() : timeText(o.deliveredAt)},
    };
}
} // namespace

MarketController::MarketController(QSqlDatabase db, const Session *session, QObject *parent)
    : QObject(parent)
    , m_orderService(db)
    , m_service(db)
    , m_productsRepo(db)
    , m_settingsRepo(db)
    , m_session(session)
{
}

void MarketController::refresh()
{
    reloadMenu();
    reloadOrders();
    reloadPortions();
    reloadSettings();
}

void MarketController::reloadMenu()
{
    m_allMenu.clear();
    m_allMenu = m_service.menu(m_market, m_area);

    QVariantList categories{QVariantMap{{QStringLiteral("id"), 0}, {QStringLiteral("name"), tr("Todo")},
                                        {QStringLiteral("count"), m_allMenu.size()}}};
    QMap<int, int> counts;
    for (const MenuItem &m : m_allMenu)
        ++counts[m.categoryId];
    int last = 0;
    bool selectedExists = m_menuCategory == 0;
    for (const MenuItem &m : m_allMenu) {   // vienen ordenados por categoria
        if (m.categoryId == 0 || m.categoryId == last)
            continue;
        last = m.categoryId;
        selectedExists = selectedExists || m.categoryId == m_menuCategory;
        categories.append(QVariantMap{{QStringLiteral("id"), m.categoryId}, {QStringLiteral("name"), m.categoryName},
                                      {QStringLiteral("count"), counts.value(m.categoryId)}});
    }
    if (!selectedExists) {
        m_menuCategory = 0;
        emit menuCategoryChanged();
    }

    QVector<MenuItem> shown;
    for (const MenuItem &m : m_allMenu) {
        if (m_menuCategory == 0 || m.categoryId == m_menuCategory)
            shown.append(m);
    }
    m_menu.setItems(shown);
    if (categories != m_menuCategories) {
        m_menuCategories = categories;
        emit menuChanged();
    }
}

void MarketController::setMenuCategory(int id)
{
    if (m_menuCategory == id)
        return;
    m_menuCategory = id;
    emit menuCategoryChanged();
    reloadMenu();
}

void MarketController::setArea(const QString &area)
{
    if (!m_market || !Area::isValid(area) || m_area == area)
        return;
    m_area = area;
    qSwap(m_menuCategory, m_otherCategory);
    emit menuCategoryChanged();
    reloadMenu();
}

void MarketController::resetCategories()
{
    m_otherCategory = 0;
    setMenuCategory(0);
}

void MarketController::reloadOrders()
{
    m_pending.clear();
    m_delivered.clear();
    if (!seesCafe()) {
        emit ordersChanged();
        return;
    }
    for (const Order &o : m_orderService.orders().pending())
        m_pending.append(orderMap(o));
    for (const Order &o : m_orderService.orders().deliveredToday(50))
        m_delivered.append(orderMap(o));
    emit ordersChanged();
}

void MarketController::reloadPortions()
{
    m_portions.clear();
    m_activity.clear();
    if (!seesCafe()) {
        m_hasLeftovers = false;
        emit portionsChanged();
        return;
    }
    for (const PortionRow &r : m_service.portions()) {
        m_portions.append(QVariantMap{
            {QStringLiteral("id"), r.productId},
            {QStringLiteral("name"), r.name},
            {QStringLiteral("categoryName"), r.categoryName},
            {QStringLiteral("portionsText"), qtyText(r.stockMilli)},
            {QStringLiteral("minText"), qtyText(r.minStockMilli)},
            {QStringLiteral("producedText"), qtyText(r.producedMilli)},
            {QStringLiteral("soldText"), qtyText(r.soldMilli)},
            {QStringLiteral("wastedText"), qtyText(r.wastedMilli)},
            {QStringLiteral("low"), r.minStockMilli > 0 && r.stockMilli <= r.minStockMilli},
            {QStringLiteral("soldOut"), r.stockMilli <= 0},
            {QStringLiteral("costText"), isAdmin() ? Money::formatCents(r.costCents) : QString()},
        });
    }
    for (const PortionActivity &a : m_service.activity()) {
        m_activity.append(QVariantMap{
            {QStringLiteral("timeText"), timeText(a.createdAt)},
            {QStringLiteral("userName"), a.userName},
            {QStringLiteral("productName"), a.productName},
            {QStringLiteral("qtyText"), qtyText(a.qtyMilli)},
            {QStringLiteral("kind"), a.kind},
            {QStringLiteral("kindText"), a.kind == MovementDetail::waste() ? tr("Merma") : tr("Raciones")},
            {QStringLiteral("note"), a.note},
        });
    }
    m_hasLeftovers = m_market && !m_service.leftovers().isEmpty();
    emit portionsChanged();
}

QVariantList MarketController::leftovers()
{
    QVariantList out;
    if (!m_market || !seesCafe())
        return out;
    for (const PortionRow &r : m_service.leftovers()) {
        out.append(QVariantMap{
            {QStringLiteral("id"), r.productId},
            {QStringLiteral("name"), r.name},
            {QStringLiteral("portionsText"), qtyText(r.stockMilli)},
        });
    }
    return out;
}

QVariantMap MarketController::deliver(int orderId)
{
    QString error;
    const bool ok = m_orderService.deliver(orderId, userId(), &error);
    reloadOrders();
    return result(ok, error);
}

QVariantMap MarketController::undeliver(int orderId)
{
    QString error;
    const bool ok = m_orderService.undeliver(orderId, userId(), &error);
    reloadOrders();
    return result(ok, error);
}

QVariantMap MarketController::addPortions(int productId, const QString &text, const QString &note)
{
    qint64 qty = 0;
    if (!Money::parseMilli(text, &qty) || qty <= 0)
        return result(false, tr("Cantidad no válida (mayor que cero)."));
    QString error;
    if (!m_service.addPortions(productId, qty, note, userId(), &error))
        return result(false, error);
    reloadMenu();
    reloadPortions();
    emit stockChanged();
    return result(true, QString());
}

QVariantMap MarketController::registerWaste(const QVariantList &items)
{
    QVariantMap r = result(false, QString());
    r.insert(QStringLiteral("count"), 0);
    QVector<WasteItem> waste;
    for (const QVariant &v : items) {
        const QVariantMap m = v.toMap();
        const QString text = m.value(QStringLiteral("qtyText")).toString().trimmed();
        if (text.isEmpty())
            continue;
        WasteItem w;
        w.productId = m.value(QStringLiteral("id")).toInt();
        w.reason = m.value(QStringLiteral("reason")).toString();
        if (!Money::parseMilli(text, &w.qtyMilli) || w.qtyMilli < 0) {
            r.insert(QStringLiteral("error"), tr("Cantidad no válida: «%1».").arg(text));
            return r;
        }
        waste.append(w);
    }
    int count = 0;
    QString error;
    if (!m_service.registerWaste(waste, userId(), &count, &error)) {
        r.insert(QStringLiteral("error"), error);
        return r;
    }
    if (count > 0) {
        reloadMenu();
        reloadPortions();
        emit stockChanged();
    }
    r.insert(QStringLiteral("ok"), true);
    r.insert(QStringLiteral("count"), count);
    return r;
}

void MarketController::reloadSettings()
{
    int containerId = m_settingsRepo.value(QStringLiteral("container_product_id")).toInt();
    Product p;
    // Un envase desactivado (o que ya no es cerrado) es como no tener envase.
    if (containerId > 0 && (!m_productsRepo.get(containerId, &p) || !p.active || !p.isClosed())) {
        containerId = 0;
        p = Product();
    }
    const QVariantMap settings{
        {QStringLiteral("kitchenTicket"),
         m_settingsRepo.value(QStringLiteral("kitchen_ticket"), QStringLiteral("1")) == QLatin1String("1")},
        {QStringLiteral("kitchenPrinter"), m_settingsRepo.value(QStringLiteral("kitchen_printer"))},
        {QStringLiteral("containerProductId"), containerId > 0 ? containerId : 0},
        {QStringLiteral("containerName"), containerId > 0 ? p.name : QString()},
        {QStringLiteral("containerPriceText"), containerId > 0 ? Money::formatCents(p.priceCents) : QString()},
    };
    if (settings != m_settings) {
        m_settings = settings;
        emit settingsChanged();
    }
}

QVariantMap MarketController::saveSettings(const QVariantMap &values)
{
    if (!isAdmin())
        return result(false, tr("Solo un administrador puede hacer esto."));
    const QString containerKey = QStringLiteral("containerProductId");
    if (values.contains(containerKey)) {
        const int id = values.value(containerKey).toInt();
        Product p;
        if (id != 0 && (!m_productsRepo.get(id, &p) || !p.active || !p.isClosed()))
            return result(false, tr("El envase debe ser un producto cerrado activo."));
        if (!m_settingsRepo.setValue(QStringLiteral("container_product_id"), QString::number(id)))
            return result(false, tr("No se pudo guardar la configuración."));
    }
    const QString ticketKey = QStringLiteral("kitchenTicket");
    if (values.contains(ticketKey)
        && !m_settingsRepo.setValue(QStringLiteral("kitchen_ticket"),
                                    values.value(ticketKey).toBool() ? QStringLiteral("1") : QStringLiteral("0")))
        return result(false, tr("No se pudo guardar la configuración."));
    const QString printerKey = QStringLiteral("kitchenPrinter");
    if (values.contains(printerKey)
        && !m_settingsRepo.setValue(QStringLiteral("kitchen_printer"), values.value(printerKey).toString().trimmed()))
        return result(false, tr("No se pudo guardar la configuración."));
    reloadSettings();
    return result(true, QString());
}

QVariantList MarketController::containerChoices()
{
    QVariantList out{QVariantMap{{QStringLiteral("id"), 0}, {QStringLiteral("name"), tr("Sin envase")}}};
    ProductFilter f;
    f.kind = ProductFilter::Closed;
    f.limit = 100000;
    for (const Product &p : m_productsRepo.find(f))
        out.append(QVariantMap{{QStringLiteral("id"), p.id},
                               {QStringLiteral("name"), p.area == Area::cafe()
                                                            ? tr("%1 (%2)").arg(p.name, Area::name(p.area)) : p.name}});
    return out;
}
