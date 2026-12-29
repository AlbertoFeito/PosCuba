#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QVariantMap>

#include "core/Session.h"
#include "core/TransfermovilQr.h"
#include "data/repositories/SettingsRepository.h"

class QMimeData;

// QR de Transfermovil: datos del negocio y contenido de los QR al cobrar.
class TransfermovilController : public QObject
{
    Q_OBJECT
    // card, phone, provider, onlineRaw, onlineWithAmount
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)
    Q_PROPERTY(bool hasTransfer READ hasTransfer NOTIFY settingsChanged)
    Q_PROPERTY(bool hasOnline READ hasOnline NOTIFY settingsChanged)

public:
    TransfermovilController(QSqlDatabase db, const Session *session, QObject *parent = nullptr);

    QVariantMap settings() const;
    bool hasTransfer() const { return m_config.hasTransfer(); }
    bool hasOnline() const { return m_config.hasOnline(); }

    // Salida: { ok, error }
    Q_INVOKABLE QVariantMap saveSettings(const QVariantMap &form);

    // kind: "transfer" | "online". Salida: { ok, error, payload, carriesAmount, amountText, card, phone, provider }
    Q_INVOKABLE QVariantMap qr(const QString &kind, const QString &amount, const QString &currency) const;

    // Leen un QR ya existente del portapapeles (imagen, archivo copiado o texto) o de un archivo arrastrado.
    // Salida: { ok, error, content, kind ("transfer" | "online" | "unknown"), card, phone, provider, hasAmount }
    Q_INVOKABLE QVariantMap readClipboard() const;
    Q_INVOKABLE QVariantMap readFile(const QString &url) const;
    Q_INVOKABLE bool hasAmountField(const QString &content) const { return TransfermovilQr::hasAmountField(content); }

public slots:
    void reload();

signals:
    void settingsChanged();

private:
    static QVariantMap describe(const QString &content);

    const Session *m_session;
    SettingsRepository m_settings;
    TransfermovilConfig m_config;
};
