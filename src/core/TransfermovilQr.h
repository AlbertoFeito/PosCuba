#pragma once

#include <QString>

// Contenido de los QR de Transfermovil. Sin base de datos ni interfaz (testeable).
//
// Transferencia (tarjeta a tarjeta). El QR no lleva importe: lo escribe el cliente.
//     TRANSFERMOVIL_ETECSA,TRANSFERENCIA,<tarjeta 16 digitos>,<movil 8 digitos>,
//
// Pago en linea (comercio con contrato con ETECSA). Lleva el importe.
//     {"id_transaccion":"..","importe":"..","moneda":"CUP","numero_proveedor":"..","version":".."}
//     https://transfermovil.app/action?id_transaccion=..&importe=..&moneda=CUP&numero_proveedor=..
//
// ETECSA no publica estos formatos: salen de programas de codigo abierto que los usan. Por eso el pago en linea
// admite cargar el QR oficial del negocio, que se conserva tal cual y solo se le cambia el importe.
struct TransfermovilConfig
{
    QString card;                  // 16 digitos
    QString phone;                 // 8 digitos
    QString provider;              // numero de proveedor (comercio)
    QString onlineRaw;             // contenido del QR oficial de pago en linea; vacio = se arma con provider
    bool onlineWithAmount = true;  // poner el importe de la venta en el QR oficial

    bool hasTransfer() const { return !card.isEmpty() && !phone.isEmpty(); }
    bool hasOnline() const { return !provider.isEmpty() || !onlineRaw.isEmpty(); }
};

namespace TransfermovilQr {

enum class Kind { Unknown, Transfer, Online };

struct Parsed
{
    Kind kind = Kind::Unknown;
    QString card;
    QString phone;
    QString provider;
};

QString normalizeCard(const QString &text);    // sin espacios ni guiones; vacio si no son 16 digitos
QString normalizePhone(const QString &text);   // sin +53, espacios ni guiones; vacio si no son 8 digitos

// Limpia los datos y los valida. Todo vacio es valido (QR desactivado). Devuelve el error, o vacio si esta bien.
QString validate(TransfermovilConfig *config);

Parsed parse(const QString &content);

// true si el contenido tiene un campo importe que se puede cambiar.
bool hasAmountField(const QString &content);
QString replaceAmount(const QString &content, qint64 cents);

QString transferPayload(const TransfermovilConfig &config);
QString onlinePayload(const TransfermovilConfig &config, qint64 cents, const QString &currency);
// true si el QR de pago en linea lleva el importe; si no, lo escribe el cliente.
bool onlineCarriesAmount(const TransfermovilConfig &config);

} // namespace TransfermovilQr
