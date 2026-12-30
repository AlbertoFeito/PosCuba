#include "TicketFormatter.h"

#include <QCoreApplication>
#include <QDateTime>

#include "core/Money.h"

namespace {
QString tr(const char *s) { return QCoreApplication::translate("TicketFormatter", s); }

QString serviceLine(const QString &service)
{
    return service == QLatin1String("takeaway") ? tr("PARA LLEVAR") : tr("PARA AQUÍ");
}
} // namespace

int TicketFormatter::columnsForPaper(int paperWidthMm)
{
    return paperWidthMm >= 80 ? 48 : 32;
}

QString TicketFormatter::center(const QString &text, int columns)
{
    const QString t = text.trimmed().left(columns);
    const int pad = (columns - t.size()) / 2;
    return QString(pad, QLatin1Char(' ')) + t;
}

QString TicketFormatter::justify(const QString &left, const QString &right, int columns)
{
    const QString r = right.left(columns);
    const int room = columns - r.size() - 1;
    QString l = left;
    if (l.size() > room)
        l = room > 1 ? l.left(room - 1) + QStringLiteral("…") : QString();
    return l + QString(columns - l.size() - r.size(), QLatin1Char(' ')) + r;
}

QStringList TicketFormatter::wrap(const QString &text, int columns, int indent)
{
    QStringList lines;
    const QString prefix(indent, QLatin1Char(' '));
    const int width = qMax(1, columns - indent);
    QString current;
    const QStringList words = text.simplified().split(QLatin1Char(' '));
    for (QString word : words) {
        while (word.size() > width) {   // palabra mas larga que la linea
            if (!current.isEmpty()) {
                lines << prefix + current;
                current.clear();
            }
            lines << prefix + word.left(width);
            word = word.mid(width);
        }
        if (word.isEmpty())
            continue;
        if (current.isEmpty())
            current = word;
        else if (current.size() + 1 + word.size() <= width)
            current += QLatin1Char(' ') + word;
        else {
            lines << prefix + current;
            current = word;
        }
    }
    if (!current.isEmpty())
        lines << prefix + current;
    return lines;
}

QString TicketFormatter::large(const QString &text)
{
    return QChar(LargeMark) + text;
}

QStringList TicketFormatter::plain(const QStringList &lines, int columns)
{
    QStringList out;
    for (const QString &l : lines)
        out << (l.startsWith(QChar(LargeMark)) ? center(l.mid(1), columns) : l);
    return out;
}

QStringList TicketFormatter::formatKitchen(const SaleDetail &sale, int columns)
{
    QStringList names;
    QVector<qint64> qtys;
    for (const SaleItemDetail &it : sale.items) {
        const qint64 left = it.qtyMilli - it.returnedMilli;
        if (!it.prepared || left <= 0)
            continue;
        const int i = names.indexOf(it.name);
        if (i < 0) {
            names << it.name;
            qtys << left;
        } else {
            qtys[i] += left;
        }
    }
    if (sale.orderId <= 0 || names.isEmpty())
        return QStringList();

    const QString rule(columns, QLatin1Char('-'));
    const QDateTime dt = QDateTime::fromString(sale.createdAt, QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    QStringList out;
    out << large(tr("PEDIDO %1").arg(sale.orderNumber)) << large(serviceLine(sale.service));
    out << center(dt.isValid() ? dt.toString(QStringLiteral("dd/MM/yyyy HH:mm")) : sale.createdAt, columns);
    out << rule;
    for (int i = 0; i < names.size(); ++i) {
        const QString qty = Money::formatMilli(qtys.at(i)) + QStringLiteral(" x ");
        QStringList wrapped = wrap(names.at(i), columns, qty.size());
        if (!wrapped.isEmpty())
            wrapped[0].replace(0, qty.size(), qty);
        out << wrapped;
    }
    out << rule;
    if (!sale.orderNote.isEmpty())
        out << wrap(tr("Nota: %1").arg(sale.orderNote), columns);
    return out;
}

QStringList TicketFormatter::format(const SaleDetail &sale, const TicketInfo &info, int columns)
{
    QStringList out;
    const QString rule(columns, QLatin1Char('-'));

    // Encabezado
    if (!info.businessName.trimmed().isEmpty()) {
        for (const QString &l : wrap(info.businessName.toUpper(), columns))
            out << center(l, columns);
    }
    for (const QString &l : wrap(info.address, columns))
        out << center(l, columns);
    if (!info.phone.trimmed().isEmpty())
        out << center(tr("Tel: %1").arg(info.phone.trimmed()), columns);
    out << rule;
    if (sale.orderId > 0) {
        out << large(tr("PEDIDO %1").arg(sale.orderNumber)) << large(serviceLine(sale.service));
        out << rule;
    }

    const QDateTime dt = QDateTime::fromString(sale.createdAt, QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    out << justify(tr("Ticket: %1").arg(sale.number, 6, 10, QLatin1Char('0')),
                   dt.isValid() ? dt.toString(QStringLiteral("dd/MM/yyyy HH:mm")) : sale.createdAt, columns);
    if (!sale.userName.isEmpty())
        out << tr("Cajero: %1").arg(sale.userName).left(columns);
    if (sale.status == QLatin1String("voided"))
        out << center(tr("*** ANULADA ***"), columns);
    out << rule;

    // Lineas. Con algo de cafeteria, un bloque por area (y su subtotal si hay de las dos).
    const auto addLine = [&out, columns](const SaleItemDetail &it) {
        out << wrap(it.name, columns);
        const QString unit = it.unit == QLatin1String("u") ? QString() : QLatin1Char(' ') + it.unit;
        out << justify(QStringLiteral("  %1%2 x %3").arg(Money::formatMilli(it.qtyMilli), unit,
                                                        Money::formatCents(it.priceCents)),
                       Money::formatCents(it.lineTotalCents), columns);
    };
    int cafeLines = 0;
    for (const SaleItemDetail &it : sale.items)
        cafeLines += it.cafe ? 1 : 0;
    if (info.showAreas && cafeLines > 0) {
        const bool both = cafeLines < sale.items.size();
        for (const bool cafe : {false, true}) {
            if (!cafe && !both)
                continue;
            out << center(cafe ? tr("CAFETERÍA") : tr("MERCADO"), columns);
            qint64 subtotal = 0;
            for (const SaleItemDetail &it : sale.items) {
                if (it.cafe != cafe)
                    continue;
                addLine(it);
                subtotal += it.lineTotalCents;
            }
            if (both)
                out << justify(cafe ? tr("Subtotal cafetería:") : tr("Subtotal mercado:"),
                               Money::formatCents(subtotal), columns);
        }
    } else {
        for (const SaleItemDetail &it : sale.items)
            addLine(it);
    }
    out << rule;

    // Totales
    if (sale.discount > 0) {
        out << justify(tr("Subtotal:"), Money::formatCents(sale.subtotal), columns);
        out << justify(tr("Descuento:"), QStringLiteral("-") + Money::formatCents(sale.discount), columns);
    }
    out << justify(tr("TOTAL %1:").arg(info.baseCurrency), Money::formatCents(sale.total), columns);
    out << rule;

    // Pagos
    for (const PaymentDetail &p : sale.payments) {
        if (p.method == QLatin1String("transfer")) {
            out << justify(tr("Transferencia:"), Money::formatCents(p.amountCents), columns);
            if (!p.reference.isEmpty())
                out << tr("  Ref: %1").arg(p.reference).left(columns);
        } else if (p.currency == info.baseCurrency) {
            out << justify(tr("Efectivo:"), Money::formatCents(p.amountCents), columns);
        } else {
            out << justify(tr("Efectivo %1:").arg(p.currency), Money::formatCents(p.amountCents), columns);
            out << justify(tr("  equivale a"), Money::formatCents(p.baseCents), columns);
        }
    }
    if (sale.credit > 0) {
        out << justify(tr("A crédito:"), Money::formatCents(sale.credit), columns);
        if (!sale.customerName.isEmpty())
            out << wrap(tr("Cliente: %1").arg(sale.customerName), columns, 2);
    }
    if (sale.change > 0)
        out << justify(tr("Vuelto:"), Money::formatCents(sale.change), columns);
    out << rule;

    // Devoluciones de esta venta
    if (!sale.refunds.isEmpty()) {
        for (const RefundInfo &r : sale.refunds) {
            const QDateTime rd = QDateTime::fromString(r.createdAt, QStringLiteral("yyyy-MM-dd HH:mm:ss"));
            out << justify(tr("Devolución #%1").arg(r.number),
                           rd.isValid() ? rd.toString(QStringLiteral("dd/MM HH:mm")) : r.createdAt, columns);
            out << justify(r.method == QLatin1String("transfer") ? tr("  por transferencia")
                           : r.method == QLatin1String("credit") ? tr("  a la cuenta")
                                                                 : tr("  en efectivo"),
                           QStringLiteral("-") + Money::formatCents(r.total), columns);
            if (!r.reason.isEmpty())
                out << wrap(tr("Motivo: %1").arg(r.reason), columns, 2);
        }
        out << justify(tr("NETO %1:").arg(info.baseCurrency), Money::formatCents(sale.total - sale.refundedTotal()),
                       columns);
        out << rule;
    }

    const QString footer = info.footer.trimmed().isEmpty() ? tr("¡Gracias por su compra!") : info.footer;
    for (const QString &l : footer.split(QLatin1Char('\n'))) {
        for (const QString &w : wrap(l, columns))
            out << center(w, columns);
    }
    return out;
}
