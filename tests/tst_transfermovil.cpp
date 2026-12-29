#include <QtTest>

#include <QClipboard>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QTemporaryDir>

#include "controllers/TransfermovilController.h"
#include "core/TransfermovilQr.h"
#include "core/User.h"
#include "data/Database.h"
#include "data/Migrator.h"
#include "qr/QrImageReader.h"
#include "qr/QrItem.h"

namespace {
const QString Card = QStringLiteral("9200000000000001");
const QString Phone = QStringLiteral("51234567");
const QString TransferText = QStringLiteral("TRANSFERMOVIL_ETECSA,TRANSFERENCIA,9200000000000001,51234567,");
const QString OnlineText = QStringLiteral(
    "{\"id_transaccion\":\"ESTATICO\",\"importe\":0,\"moneda\":\"CUP\",\"numero_proveedor\":12345,\"version\":\"5\"}");

QImage picture(const QString &text, int module = 6)
{
    const QImage qr = QrItem::render(text);
    return qr.scaled(qr.width() * module, qr.height() * module);
}
} // namespace

// QR de Transfermovil: contenido, dibujo, lectura de imagenes y ajustes.
class TstTransfermovil : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    Session m_admin;

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QString error;
        QVERIFY2(Database::open(m_dir.filePath(QStringLiteral("t.db")), &error), qPrintable(error));
        QVERIFY2(Migrator::run(Database::connection(), &error), qPrintable(error));
        m_admin.userId = 1;
        m_admin.role = Role::admin();
    }

    void normalizes()
    {
        QCOMPARE(TransfermovilQr::normalizeCard(QStringLiteral(" 9200 0000-0000 0001 ")), Card);
        QCOMPARE(TransfermovilQr::normalizeCard(QStringLiteral("920000000000001")), QString());
        QCOMPARE(TransfermovilQr::normalizeCard(QStringLiteral("92000000000000AB")), QString());
        QCOMPARE(TransfermovilQr::normalizePhone(QStringLiteral("+53 5123 4567")), Phone);
        QCOMPARE(TransfermovilQr::normalizePhone(QStringLiteral("5351234567")), Phone);
        QCOMPARE(TransfermovilQr::normalizePhone(QStringLiteral("53123456")), QStringLiteral("53123456"));
        QCOMPARE(TransfermovilQr::normalizePhone(QStringLiteral("5123456")), QString());
    }

    void transferPayload()
    {
        TransfermovilConfig c;
        QVERIFY(!c.hasTransfer());
        QCOMPARE(TransfermovilQr::transferPayload(c), QString());
        c.card = QStringLiteral("9200 0000 0000 0001");
        QVERIFY(!TransfermovilQr::validate(&c).isEmpty());   // falta el movil
        c.phone = QStringLiteral("+5351234567");
        QCOMPARE(TransfermovilQr::validate(&c), QString());
        QCOMPARE(TransfermovilQr::transferPayload(c), TransferText);
    }

    void onlineFromProvider()
    {
        TransfermovilConfig c;
        c.provider = QStringLiteral("12a");
        QVERIFY(!TransfermovilQr::validate(&c).isEmpty());
        c.provider = QStringLiteral("12345");
        QCOMPARE(TransfermovilQr::validate(&c), QString());
        QVERIFY(TransfermovilQr::onlineCarriesAmount(c));
        const QJsonObject o = QJsonDocument::fromJson(
            TransfermovilQr::onlinePayload(c, 125005, QStringLiteral("CUP")).toUtf8()).object();
        QCOMPARE(o.value(QStringLiteral("importe")).toString(), QStringLiteral("1250.05"));
        QCOMPARE(o.value(QStringLiteral("moneda")).toString(), QStringLiteral("CUP"));
        QCOMPARE(o.value(QStringLiteral("numero_proveedor")).toString(), QStringLiteral("12345"));
        QVERIFY(o.contains(QStringLiteral("id_transaccion")));
        QVERIFY(o.contains(QStringLiteral("version")));
    }

    void officialKeepsEverythingButAmount()
    {
        TransfermovilConfig c;
        c.onlineRaw = OnlineText;
        QString expected = OnlineText;
        expected.replace(QStringLiteral("\"importe\":0"), QStringLiteral("\"importe\":1250.50"));
        QCOMPARE(TransfermovilQr::onlinePayload(c, 125050, QStringLiteral("CUP")), expected);
        c.onlineWithAmount = false;
        QVERIFY(!TransfermovilQr::onlineCarriesAmount(c));
        QCOMPARE(TransfermovilQr::onlinePayload(c, 125050, QStringLiteral("CUP")), OnlineText);
    }

    void replacesAmount_data()
    {
        QTest::addColumn<QString>("in");
        QTest::addColumn<QString>("out");
        QTest::newRow("texto") << QStringLiteral("{\"importe\" : \"\",\"numero_proveedor\":\"1\"}")
                               << QStringLiteral("{\"importe\" : \"99.90\",\"numero_proveedor\":\"1\"}");
        QTest::newRow("null") << QStringLiteral("{\"numero_proveedor\":\"1\",\"importe\":null}")
                              << QStringLiteral("{\"numero_proveedor\":\"1\",\"importe\":\"99.90\"}");
        QTest::newRow("enlace")
            << QStringLiteral("https://transfermovil.app/action?id_transaccion=X&importe=&moneda=CUP&numero_proveedor=1")
            << QStringLiteral("https://transfermovil.app/action?id_transaccion=X&importe=99.90&moneda=CUP&numero_proveedor=1");
        QTest::newRow("sin importe") << QStringLiteral("{\"numero_proveedor\":\"1\"}")
                                     << QStringLiteral("{\"numero_proveedor\":\"1\"}");
    }
    void replacesAmount()
    {
        QFETCH(QString, in);
        QFETCH(QString, out);
        QCOMPARE(TransfermovilQr::replaceAmount(in, 9990), out);
        QCOMPARE(TransfermovilQr::hasAmountField(in), in != out);
    }

    void parses()
    {
        TransfermovilQr::Parsed p = TransfermovilQr::parse(QStringLiteral(" TRANSFERMOVIL_ETECSA, TRANSFERENCIA,9200000000000001,5351234567"));
        QVERIFY(p.kind == TransfermovilQr::Kind::Transfer);
        QCOMPARE(p.card, Card);
        QCOMPARE(p.phone, Phone);
        p = TransfermovilQr::parse(OnlineText);
        QVERIFY(p.kind == TransfermovilQr::Kind::Online);
        QCOMPARE(p.provider, QStringLiteral("12345"));
        p = TransfermovilQr::parse(QStringLiteral("transfermovil://tm_compra_en_linea/action?id_transaccion=1&importe=1&numero_proveedor=77"));
        QVERIFY(p.kind == TransfermovilQr::Kind::Online);
        QCOMPARE(p.provider, QStringLiteral("77"));
        for (const char *s : {"", "https://ejemplo.cu/?numero_proveedor=1", "{\"a\":1}", "{roto",
                              "TRANSFERMOVIL_ETECSA,TRANSFERENCIA,123,51234567,", "WIFI:S:x;;"})
            QVERIFY2(TransfermovilQr::parse(QString::fromUtf8(s)).kind == TransfermovilQr::Kind::Unknown, s);
    }

    // Lo que se dibuja se puede volver a leer con un lector independiente del generador.
    void drawnQrIsReadable()
    {
        for (const QString &text : {TransferText, OnlineText, QStringLiteral("Panadería ñ")}) {
            QCOMPARE(QrImageReader::read(picture(text, 3)), text);
            QCOMPARE(QrImageReader::read(picture(text, 8)), text);
        }
        QVERIFY(QrItem::render(QString()).isNull());
        QVERIFY(QrItem::render(QString(5000, QLatin1Char('x'))).isNull());
        QVERIFY(QrImageReader::read(QImage()).isEmpty());
    }

    // Foto grande, girada y con poco contraste.
    void readsPhoto()
    {
        QImage photo(3000, 4000, QImage::Format_RGB32);
        photo.fill(QColor(190, 185, 170));
        QPainter p(&photo);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.translate(1500, 2000);
        p.rotate(12);
        p.setOpacity(0.8);
        p.drawImage(QRect(-700, -700, 1400, 1400), picture(OnlineText, 10));
        p.end();
        QCOMPARE(QrImageReader::read(photo), OnlineText);
    }

    void controllerSavesAndBuilds()
    {
        TransfermovilController c(Database::connection(), &m_admin);
        c.reload();
        QVERIFY(!c.hasTransfer() && !c.hasOnline());
        QVERIFY(!c.qr(QStringLiteral("transfer"), QStringLiteral("10"), QStringLiteral("CUP")).value(QStringLiteral("ok")).toBool());

        QVariantMap r = c.saveSettings({{QStringLiteral("card"), QStringLiteral("123")}, {QStringLiteral("phone"), Phone}});
        QVERIFY(!r.value(QStringLiteral("ok")).toBool());
        QVERIFY(!c.hasTransfer());

        r = c.saveSettings({{QStringLiteral("card"), Card}, {QStringLiteral("phone"), Phone},
                            {QStringLiteral("provider"), QStringLiteral("12345")}, {QStringLiteral("onlineRaw"), OnlineText}});
        QVERIFY2(r.value(QStringLiteral("ok")).toBool(), qPrintable(r.value(QStringLiteral("error")).toString()));

        TransfermovilController again(Database::connection(), &m_admin);
        again.reload();
        QVERIFY(again.hasTransfer() && again.hasOnline());
        r = again.qr(QStringLiteral("transfer"), QStringLiteral("1250.50"), QStringLiteral("CUP"));
        QCOMPARE(r.value(QStringLiteral("payload")).toString(), TransferText);
        QCOMPARE(r.value(QStringLiteral("carriesAmount")).toBool(), false);
        r = again.qr(QStringLiteral("online"), QStringLiteral("1250.50"), QStringLiteral("CUP"));
        QVERIFY(r.value(QStringLiteral("payload")).toString().contains(QStringLiteral("\"importe\":1250.50,")));
        QCOMPARE(r.value(QStringLiteral("carriesAmount")).toBool(), true);
        QVERIFY(!again.qr(QStringLiteral("online"), QStringLiteral("0"), QStringLiteral("CUP")).value(QStringLiteral("ok")).toBool());

        Session cashier;
        cashier.userId = 2;
        TransfermovilController noAdmin(Database::connection(), &cashier);
        QVERIFY(!noAdmin.saveSettings({}).value(QStringLiteral("ok")).toBool());
    }

    void readsFileAndClipboard()
    {
        TransfermovilController c(Database::connection(), &m_admin);
        const QString path = m_dir.filePath(QStringLiteral("mi qr ñ.png"));
        QVERIFY(picture(TransferText).save(path));
        QVariantMap r = c.readFile(QUrl::fromLocalFile(path).toString());
        QCOMPARE(r.value(QStringLiteral("kind")).toString(), QStringLiteral("transfer"));
        QCOMPARE(r.value(QStringLiteral("card")).toString(), Card);
        QVERIFY(!c.readFile(QStringLiteral("file:///no/existe.png")).value(QStringLiteral("ok")).toBool());

        QGuiApplication::clipboard()->setImage(picture(OnlineText));
        r = c.readClipboard();
        QCOMPARE(r.value(QStringLiteral("kind")).toString(), QStringLiteral("online"));
        QCOMPARE(r.value(QStringLiteral("hasAmount")).toBool(), true);
        QGuiApplication::clipboard()->setText(QStringLiteral("otra cosa"));
        QCOMPARE(c.readClipboard().value(QStringLiteral("kind")).toString(), QStringLiteral("unknown"));
    }
};

QTEST_MAIN(TstTransfermovil)
#include "tst_transfermovil.moc"
