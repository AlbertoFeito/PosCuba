#include "TransfermovilController.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QImage>
#include <QImageReader>
#include <QMimeData>
#include <QUrl>

#include "core/Money.h"
#include "qr/QrImageReader.h"

namespace {
QVariantMap failure(const QString &error)
{
    return {{QStringLiteral("ok"), false}, {QStringLiteral("error"), error}};
}

const QString KeyCard = QStringLiteral("tm_card");
const QString KeyPhone = QStringLiteral("tm_phone");
const QString KeyProvider = QStringLiteral("tm_provider");
const QString KeyOnlineRaw = QStringLiteral("tm_online_raw");
const QString KeyOnlineAmount = QStringLiteral("tm_online_amount");
} // namespace

TransfermovilController::TransfermovilController(QSqlDatabase db, const Session *session, QObject *parent)
    : QObject(parent)
    , m_session(session)
    , m_settings(db)
{
}

void TransfermovilController::reload()
{
    m_config.card = m_settings.value(KeyCard);
    m_config.phone = m_settings.value(KeyPhone);
    m_config.provider = m_settings.value(KeyProvider);
    m_config.onlineRaw = m_settings.value(KeyOnlineRaw);
    m_config.onlineWithAmount = m_settings.value(KeyOnlineAmount) != QLatin1String("0");
    emit settingsChanged();
}

QVariantMap TransfermovilController::settings() const
{
    return {{QStringLiteral("card"), m_config.card},
            {QStringLiteral("phone"), m_config.phone},
            {QStringLiteral("provider"), m_config.provider},
            {QStringLiteral("onlineRaw"), m_config.onlineRaw},
            {QStringLiteral("onlineWithAmount"), m_config.onlineWithAmount}};
}

QVariantMap TransfermovilController::saveSettings(const QVariantMap &form)
{
    if (!m_session || !m_session->isAdmin())
        return failure(tr("Solo un administrador puede hacer esto."));
    TransfermovilConfig c;
    c.card = form.value(QStringLiteral("card")).toString();
    c.phone = form.value(QStringLiteral("phone")).toString();
    c.provider = form.value(QStringLiteral("provider")).toString();
    c.onlineRaw = form.value(QStringLiteral("onlineRaw")).toString();
    c.onlineWithAmount = form.value(QStringLiteral("onlineWithAmount"), true).toBool();
    const QString error = TransfermovilQr::validate(&c);
    if (!error.isEmpty())
        return failure(error);

    const bool saved = m_settings.setValue(KeyCard, c.card) && m_settings.setValue(KeyPhone, c.phone)
                       && m_settings.setValue(KeyProvider, c.provider) && m_settings.setValue(KeyOnlineRaw, c.onlineRaw)
                       && m_settings.setValue(KeyOnlineAmount, c.onlineWithAmount ? QStringLiteral("1") : QStringLiteral("0"));
    reload();
    if (!saved)
        return failure(tr("No se pudo guardar la configuración."));
    return {{QStringLiteral("ok"), true}, {QStringLiteral("error"), QString()}};
}

QVariantMap TransfermovilController::qr(const QString &kind, const QString &amount, const QString &currency) const
{
    qint64 cents = 0;
    if (!Money::parseCents(amount, &cents) || cents <= 0)
        return failure(tr("Importe no válido."));
    const bool online = kind == QLatin1String("online");
    const QString payload = online ? TransfermovilQr::onlinePayload(m_config, cents, currency)
                                   : TransfermovilQr::transferPayload(m_config);
    if (payload.isEmpty())
        return failure(tr("Faltan los datos de este QR en Configuración → Transfermóvil."));
    return {{QStringLiteral("ok"), true},
            {QStringLiteral("error"), QString()},
            {QStringLiteral("payload"), payload},
            {QStringLiteral("carriesAmount"), online && TransfermovilQr::onlineCarriesAmount(m_config)},
            {QStringLiteral("amountText"), Money::formatCents(cents)},
            {QStringLiteral("card"), m_config.card},
            {QStringLiteral("phone"), m_config.phone},
            {QStringLiteral("provider"), m_config.provider}};
}

QVariantMap TransfermovilController::describe(const QString &content)
{
    const TransfermovilQr::Parsed p = TransfermovilQr::parse(content);
    const QString kind = p.kind == TransfermovilQr::Kind::Transfer ? QStringLiteral("transfer")
                         : p.kind == TransfermovilQr::Kind::Online ? QStringLiteral("online")
                                                                   : QStringLiteral("unknown");
    return {{QStringLiteral("ok"), true},
            {QStringLiteral("error"), QString()},
            {QStringLiteral("content"), content.trimmed()},
            {QStringLiteral("kind"), kind},
            {QStringLiteral("card"), p.card},
            {QStringLiteral("phone"), p.phone},
            {QStringLiteral("provider"), p.provider},
            {QStringLiteral("hasAmount"), TransfermovilQr::hasAmountField(content)}};
}

QVariantMap TransfermovilController::readFile(const QString &url) const
{
    const QUrl u(url);
    QImageReader reader(u.isLocalFile() ? u.toLocalFile() : url);
    reader.setAutoTransform(true);
    const QImage image = reader.read();
    if (image.isNull())
        return failure(tr("No se pudo abrir la imagen. Usa un archivo PNG o JPG."));
    const QString text = QrImageReader::read(image);
    if (text.trimmed().isEmpty())
        return failure(tr("No se encontró un QR legible en la imagen. Prueba con una más nítida y de frente."));
    return describe(text);
}

QVariantMap TransfermovilController::readClipboard() const
{
    const QMimeData *mime = QGuiApplication::clipboard()->mimeData();
    if (mime && mime->hasUrls() && mime->urls().first().isLocalFile())
        return readFile(mime->urls().first().toString());
    if (mime && mime->hasImage()) {
        const QString text = QrImageReader::read(qvariant_cast<QImage>(mime->imageData()));
        if (text.trimmed().isEmpty())
            return failure(tr("No se encontró un QR legible en la imagen. Prueba con una más nítida y de frente."));
        return describe(text);
    }
    if (mime && !mime->text().trimmed().isEmpty())
        return describe(mime->text());
    return failure(tr("No hay nada copiado. Copia la imagen del QR y vuelve a pulsar Pegar."));
}
