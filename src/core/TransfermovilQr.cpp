#include "TransfermovilQr.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>

namespace {
QString tr(const char *s) { return QCoreApplication::translate("TransfermovilQr", s); }

bool allDigits(const QString &s)
{
    for (const QChar c : s) {
        if (c < QLatin1Char('0') || c > QLatin1Char('9'))
            return false;
    }
    return !s.isEmpty();
}

QString compact(const QString &text)
{
    QString out;
    for (const QChar c : text) {
        if (!c.isSpace() && c != QLatin1Char('-'))
            out += c;
    }
    return out;
}

// Siempre con punto y dos decimales, sin separador de miles.
QString amountText(qint64 cents)
{
    return QStringLiteral("%1.%2").arg(cents / 100).arg(cents % 100, 2, 10, QLatin1Char('0'));
}

QString jsonText(const QJsonValue &v)
{
    return v.isDouble() ? QString::number(v.toDouble(), 'f', 0) : v.toString().trimmed();
}

const QRegularExpression &jsonAmount()
{
    static const QRegularExpression re(QStringLiteral("(\"importe\"\\s*:\\s*)(\"[^\"]*\"|-?[0-9.]+|null)"));
    return re;
}

const QRegularExpression &urlAmount()
{
    static const QRegularExpression re(QStringLiteral("([?&]importe=)([^&#]*)"));
    return re;
}

bool isJson(const QString &content)
{
    return content.trimmed().startsWith(QLatin1Char('{'));
}
} // namespace

QString TransfermovilQr::normalizeCard(const QString &text)
{
    const QString s = compact(text);
    return s.size() == 16 && allDigits(s) ? s : QString();
}

QString TransfermovilQr::normalizePhone(const QString &text)
{
    QString s = compact(text);
    if (s.startsWith(QLatin1Char('+')))
        s = s.mid(1);
    if (s.size() == 10 && s.startsWith(QLatin1String("53")))
        s = s.mid(2);
    return s.size() == 8 && allDigits(s) ? s : QString();
}

QString TransfermovilQr::validate(TransfermovilConfig *config)
{
    const bool wantsTransfer = !config->card.trimmed().isEmpty() || !config->phone.trimmed().isEmpty();
    if (wantsTransfer) {
        const QString card = normalizeCard(config->card);
        if (card.isEmpty())
            return tr("El número de tarjeta debe tener 16 dígitos.");
        const QString phone = normalizePhone(config->phone);
        if (phone.isEmpty())
            return tr("El móvil a confirmar debe tener 8 dígitos.");
        config->card = card;
        config->phone = phone;
    } else {
        config->card.clear();
        config->phone.clear();
    }

    config->provider = compact(config->provider);
    if (!config->provider.isEmpty() && (!allDigits(config->provider) || config->provider.size() > 20))
        return tr("El número de proveedor solo puede tener dígitos.");
    config->onlineRaw = config->onlineRaw.trimmed();
    return QString();
}

TransfermovilQr::Parsed TransfermovilQr::parse(const QString &content)
{
    Parsed r;
    const QString text = content.trimmed();

    if (text.startsWith(QLatin1String("TRANSFERMOVIL_ETECSA"), Qt::CaseInsensitive)) {
        const QStringList parts = text.split(QLatin1Char(','));
        if (parts.size() >= 4 && parts.at(1).trimmed().compare(QLatin1String("TRANSFERENCIA"), Qt::CaseInsensitive) == 0) {
            const QString card = normalizeCard(parts.at(2));
            const QString phone = normalizePhone(parts.at(3));
            if (!card.isEmpty() && !phone.isEmpty()) {
                r.kind = Kind::Transfer;
                r.card = card;
                r.phone = phone;
            }
        }
        return r;
    }

    if (isJson(text)) {
        const QJsonObject o = QJsonDocument::fromJson(text.toUtf8()).object();
        r.provider = jsonText(o.value(QStringLiteral("numero_proveedor")));
    } else if (text.startsWith(QLatin1String("https://transfermovil.app/"), Qt::CaseInsensitive)
               || text.startsWith(QLatin1String("transfermovil://"), Qt::CaseInsensitive)) {
        r.provider = QUrlQuery(QUrl(text)).queryItemValue(QStringLiteral("numero_proveedor")).trimmed();
    }
    if (!r.provider.isEmpty())
        r.kind = Kind::Online;
    return r;
}

bool TransfermovilQr::hasAmountField(const QString &content)
{
    if (parse(content).kind != Kind::Online)
        return false;
    return (isJson(content) ? jsonAmount() : urlAmount()).match(content).hasMatch();
}

QString TransfermovilQr::replaceAmount(const QString &content, qint64 cents)
{
    const bool json = isJson(content);
    const QRegularExpressionMatch m = (json ? jsonAmount() : urlAmount()).match(content);
    if (!m.hasMatch())
        return content;
    // Se respeta la forma original: numero sin comillas o texto entre comillas.
    QString value = amountText(cents);
    if (json && (m.captured(2).startsWith(QLatin1Char('"')) || m.captured(2) == QLatin1String("null")))
        value = QLatin1Char('"') + value + QLatin1Char('"');
    QString out = content;
    out.replace(m.capturedStart(2), m.capturedLength(2), value);
    return out;
}

QString TransfermovilQr::transferPayload(const TransfermovilConfig &config)
{
    if (!config.hasTransfer())
        return QString();
    return QStringLiteral("TRANSFERMOVIL_ETECSA,TRANSFERENCIA,") + config.card + QLatin1Char(',') + config.phone
           + QLatin1Char(',');
}

bool TransfermovilQr::onlineCarriesAmount(const TransfermovilConfig &config)
{
    if (config.onlineRaw.isEmpty())
        return !config.provider.isEmpty();
    return config.onlineWithAmount && hasAmountField(config.onlineRaw);
}

QString TransfermovilQr::onlinePayload(const TransfermovilConfig &config, qint64 cents, const QString &currency)
{
    if (!config.onlineRaw.isEmpty())
        return onlineCarriesAmount(config) ? replaceAmount(config.onlineRaw, cents) : config.onlineRaw;
    if (config.provider.isEmpty())
        return QString();
    // "ESTATICO": identificador de los cobros sin transaccion creada antes en la pasarela de ETECSA.
    return QStringLiteral("{\"id_transaccion\":\"ESTATICO\",\"importe\":\"") + amountText(cents)
           + QStringLiteral("\",\"moneda\":\"") + currency + QStringLiteral("\",\"numero_proveedor\":\"")
           + config.provider + QStringLiteral("\",\"version\":\"1\"}");
}
