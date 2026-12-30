#include <QtTest>

#include <QDirIterator>
#include <QRegularExpression>
#include <QSet>

#include "core/HelpCatalog.h"

// Manual de usuario: contenido, enlaces, busqueda y temas usados por la interfaz.
class TstHelp : public QObject
{
    Q_OBJECT

private:
    QVector<HelpSection> m_sections;

    QSet<QString> ids() const
    {
        QSet<QString> out;
        for (const HelpSection &s : m_sections)
            out.insert(s.id);
        return out;
    }

    static QString withoutCafeNote(const HelpSection &s)
    {
        QString out = s.markdown;
        if (s.id == QLatin1String("reportes")) {
            const int at = out.indexOf(QStringLiteral("En PosCuba (tienda), si comparte los datos y en el período"));
            if (at >= 0)
                out.remove(at, out.indexOf(QLatin1Char('\n'), at) - at);
        }
        return out;
    }

private slots:
    void initTestCase()
    {
        m_sections = HelpCatalog::load();
        QVERIFY2(m_sections.size() >= 15, qPrintable(QString::number(m_sections.size())));
    }

    void sectionsAreComplete()
    {
        QSet<QString> seen;
        for (const HelpSection &s : m_sections) {
            QVERIFY2(!seen.contains(s.id), qPrintable(s.id));
            seen.insert(s.id);
            QVERIFY2(s.markdown.startsWith(QStringLiteral("# ")), qPrintable(s.id));
            QVERIFY2(s.title != s.id && !s.title.isEmpty(), qPrintable(s.id));
            QVERIFY2(s.markdown.size() > 500, qPrintable(s.id));
        }
        QCOMPARE(m_sections.first().id, QStringLiteral("inicio"));
        QCOMPARE(m_sections.first().title, QStringLiteral("Primeros pasos"));
    }

    void linksPointToExistingSections()
    {
        const QSet<QString> known = ids();
        int total = 0;
        for (const HelpSection &s : m_sections) {
            for (const QString &target : HelpCatalog::links(s.markdown)) {
                ++total;
                QVERIFY2(known.contains(target), qPrintable(s.id + QStringLiteral(" -> ") + target));
            }
        }
        QVERIFY(total > 20);
    }

    // Todo tema que la interfaz pide (F1, botones «?», dialogos) debe existir.
    void interfaceTopicsExist()
    {
        const QSet<QString> known = ids();
        const QRegularExpression patterns[] = {
            QRegularExpression(QStringLiteral("help\\.(?:enter|leave)\\(\"([a-z-]+)\"\\)")),
            QRegularExpression(QStringLiteral("\\btopic:\\s*\"([a-z-]+)\"")),
            QRegularExpression(QStringLiteral("openHelp\\(\"([a-z-]+)\"\\)")),
            QRegularExpression(QStringLiteral("helpTopic:.*")),
            QRegularExpression(QStringLiteral("pageTopic:[\\s\\S]*?onPageTopicChanged")),
        };
        const QRegularExpression quoted(QStringLiteral("\"([a-z-]+)\""));
        int checked = 0;
        QDirIterator it(QStringLiteral(POS_SOURCE_DIR "/qml"), {QStringLiteral("*.qml")}, QDir::Files,
                        QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            QFile f(path);
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QString qml = QString::fromUtf8(f.readAll());
            for (const QRegularExpression &re : patterns) {
                auto m = re.globalMatch(qml);
                while (m.hasNext()) {
                    const QRegularExpressionMatch match = m.next();
                    QStringList found;
                    if (re.captureCount() >= 1) {
                        found << match.captured(1);
                    } else {
                        auto q = quoted.globalMatch(match.captured(0));
                        while (q.hasNext())
                            found << q.next().captured(1);
                    }
                    for (const QString &t : found) {
                        ++checked;
                        QVERIFY2(known.contains(t), qPrintable(QFileInfo(path).fileName() + QStringLiteral(": ") + t));
                    }
                }
            }
        }
        QVERIFY2(checked >= 25, qPrintable(QString::number(checked)));
    }

    void foldIgnoresAccentsAndCase()
    {
        QCOMPARE(HelpCatalog::fold(QStringLiteral("Configuración ÑANDÚ")), QStringLiteral("configuracion nandu"));
    }

    void plainTextStripsMarkdown()
    {
        const QString plain = HelpCatalog::plainText(
            QStringLiteral("# Título\n\n| A | B |\n|---|---|\n| **x** | `y` |\n\nVer [Caja](ayuda:caja). *Nota* 3*7 y 2*arroz"));
        QVERIFY(!plain.contains(QLatin1Char('#')));
        QVERIFY(!plain.contains(QLatin1String("---")));
        QVERIFY(!plain.contains(QLatin1String("**")));
        QVERIFY(!plain.contains(QLatin1String("ayuda:")));
        QVERIFY(plain.contains(QLatin1String("Ver Caja.")));
        QVERIFY(plain.contains(QLatin1String("x y")));
        QVERIFY(plain.contains(QLatin1String(" Nota 3*7 y 2*arroz")));
    }

    void searchFindsWithoutAccents()
    {
        const QVector<HelpHit> hits = HelpCatalog::search(m_sections, QStringLiteral("CONFIGURACION"));
        QVERIFY(!hits.isEmpty());
        // La seccion con la palabra en el titulo va primero.
        QCOMPARE(m_sections.at(hits.first().section).id, QStringLiteral("configuracion"));
        QVERIFY(HelpCatalog::fold(hits.first().snippet).contains(QLatin1String("configuracion")));
    }

    void storeManualHidesMarket()
    {
        const QVector<HelpSection> store = HelpCatalog::withoutMarket(m_sections);
        QCOMPARE(store.size(), m_sections.size() - 2);
        QSet<QString> ids;
        for (const HelpSection &s : store)
            ids.insert(s.id);
        QVERIFY(!ids.contains(QStringLiteral("pedidos")) && !ids.contains(QStringLiteral("elaboracion")));
        for (const HelpSection &s : store) {
            QVERIFY2(!s.markdown.contains(QLatin1String("<!-- mercado -->")), qPrintable(s.id));
            // Las dos ediciones dicen que sin existencias no se vende.
            if (s.id == QLatin1String("venta"))
                QVERIFY(s.markdown.contains(QStringLiteral("nada agotado")));
            for (const QString &l : HelpCatalog::links(s.markdown))
                QVERIFY2(ids.contains(l), qPrintable(s.id + QStringLiteral(" -> ") + l));
            if (s.id != QLatin1String("ediciones") && s.id != QLatin1String("inicio"))
                QVERIFY2(!withoutCafeNote(s).contains(QLatin1String("Mercado")), qPrintable(s.id));
        }
    }

    // Ningun enlace a un tema oculto queda fuera de las marcas (si no, sobraria la frase "Ver ...").
    void noLinksToHiddenTopics()
    {
        for (const QVector<HelpSection> &edition : {m_sections, HelpCatalog::withoutMarket(m_sections)}) {
            for (const QString &role : {QStringLiteral("cashier"), QString()}) {
                QStringList visible;
                for (const HelpSection &s : HelpCatalog::forRole(edition, role))
                    visible << s.id;
                for (const HelpSection &s : edition) {
                    if (!visible.contains(s.id))
                        continue;
                    for (const QString &target : HelpCatalog::links(HelpCatalog::stripHidden(s.markdown, role)))
                        QVERIFY2(visible.contains(target),
                                 qPrintable(role + QLatin1Char(' ') + s.id + QStringLiteral(" -> ") + target));
                }
            }
        }
    }

    // El cajero (y quien no ha entrado) no lee nada de administrador.
    void cashierHelpHasNoAdminText()
    {
        const char *const words[] = {"ganancia", "Ctrl+9", "Ctrl+2", "Ctrl+3", "Ctrl+5", "Ctrl+6", "Ctrl+7",
                                     "Ctrl+8", "Ctrl+Shift+G", "Ctrl+Shift+P", "pantalla Estado", "en Configuraci",
                                     "Reportes", "Respaldos", "Usuarios", "Gastos (", "Compras", "Inventario",
                                     "Monedas y tasas", "Importar", "Predeterminada del sistema",
                                     "Preferencias de impresi", "su driver"};
        for (const QVector<HelpSection> &edition : {m_sections, HelpCatalog::withoutMarket(m_sections)}) {
            for (const QString &role : {QStringLiteral("cashier"), QString()}) {
                for (const HelpSection &s : HelpCatalog::forRole(edition, role)) {
                    const QString plain = HelpCatalog::plainText(s.markdown);
                    for (const char *w : words) {
                        // "ganancia" en cualquier forma; los nombres de pantalla, con su mayuscula.
                        const Qt::CaseSensitivity cs = QLatin1String(w) == QLatin1String("ganancia")
                                                           ? Qt::CaseInsensitive : Qt::CaseSensitive;
                        QVERIFY2(!plain.contains(QString::fromUtf8(w), cs),
                                 qPrintable(role + QLatin1Char(' ') + s.id + QStringLiteral(": ") + QLatin1String(w)));
                    }
                }
            }
        }
    }

    void cashierScreensByEdition()
    {
        const auto intro = [](const QVector<HelpSection> &edition) {
            return HelpCatalog::plainText(HelpCatalog::forRole(edition, QStringLiteral("cashier")).first().markdown);
        };
        QVERIFY(intro(m_sections).contains(QStringLiteral("ve además Pedidos, Raciones e Insumos")));
        const QString store = intro(HelpCatalog::withoutMarket(m_sections));
        QVERIFY(store.contains(QStringLiteral("El cajero ve Venta, Caja y Clientes.")));
        QVERIFY(!store.contains(QStringLiteral("Pedidos")));
    }

    // Un cajero de solo Mercado no lee nada de pedidos ni de elaboracion.
    void marketOnlyCashierSeesNoCafe()
    {
        const QVector<HelpSection> market = HelpCatalog::forRole(m_sections, QStringLiteral("cashier"),
                                                                 QStringLiteral("market"));
        QStringList visible;
        for (const HelpSection &s : market)
            visible << s.id;
        QVERIFY(!visible.contains(QStringLiteral("pedidos")) && !visible.contains(QStringLiteral("elaboracion")));
        for (const HelpSection &s : market) {
            for (const QString &target : HelpCatalog::links(s.markdown))
                QVERIFY2(visible.contains(target), qPrintable(s.id + QStringLiteral(" -> ") + target));
            const QString text = HelpCatalog::plainText(s.markdown);
            for (const char *w : {"Para aquí", "Ctrl+Shift+E", "Ctrl+Shift+I", "Ctrl+Shift+O", "Raciones"})
                QVERIFY2(!text.contains(QString::fromUtf8(w)), qPrintable(s.id + QStringLiteral(": ") + QString::fromUtf8(w)));
        }
        // El de las dos areas si los ve.
        const QVector<HelpSection> both = HelpCatalog::forRole(m_sections, QStringLiteral("cashier"));
        QCOMPARE(both.size(), market.size() + 2);
    }

    // Un cajero de una sola area no lee nada de cambiar de area ni de lo que no le toca.
    void oneAreaCashierHelp()
    {
        const QStringList common = {"ctrl\\+m", "selector", "cambi(a|ar) de area", "dos areas", "otra area",
                                    "traer del mercado", "\\bf5\\b"};
        const QStringList cafeWords = {"cafeter", "cocina", "pedido", "racion", "insumo", "elabora", "merma",
                                       "comanda", "para aqui", "para llevar", "envase"};
        const QStringList marketWords = {"mercado\\b"};
        for (const QString &shelf : {QStringLiteral("market"), QStringLiteral("cafe")}) {
            const QStringList words = common + (shelf == QLatin1String("market") ? cafeWords : marketWords);
            for (const HelpSection &s : HelpCatalog::forRole(m_sections, QStringLiteral("cashier"), shelf)) {
                QStringList kept;
                for (QString line : HelpCatalog::plainText(s.markdown).split(QLatin1Char('\n'))) {
                    line.remove(QStringLiteral("PosCuba Mercado"));   // el nombre del programa
                    if (!line.contains(QLatin1String("abono"), Qt::CaseInsensitive))   // F5 en Clientes es el abono
                        kept << line;
                }
                const QString text = HelpCatalog::fold(kept.join(QLatin1Char('\n')));
                QVERIFY2(!text.contains(QLatin1String("<!--")), qPrintable(s.id));
                for (const QString &w : words)
                    QVERIFY2(!text.contains(QRegularExpression(w)),
                             qPrintable(shelf + QLatin1Char(' ') + s.id + QStringLiteral(": ") + w));
            }
        }
        const auto venta = [this](const QString &shelf) {
            for (const HelpSection &s : HelpCatalog::forRole(m_sections, QStringLiteral("cashier"), shelf)) {
                if (s.id == QLatin1String("venta"))
                    return HelpCatalog::plainText(s.markdown);
            }
            return QString();
        };
        QVERIFY(venta(QStringLiteral("cafe")).contains(QStringLiteral("tu área")));
        QVERIFY(venta(QStringLiteral("market")).contains(QStringLiteral("ese lo cobra otra persona")));
        QVERIFY(venta(QString()).contains(QStringLiteral("Ctrl+M")));
        QVERIFY(!venta(QString()).contains(QStringLiteral("tu área")));
        for (const HelpSection &s : HelpCatalog::forRole(m_sections, QStringLiteral("admin")))
            QVERIFY2(!s.markdown.contains(QStringLiteral("## Tu área")), qPrintable(s.id));
    }

    // El manual de la Tienda no habla de lo que solo tiene Mercado (salvo el tema de ediciones).
    void storeManualHasNoMarketWords()
    {
        const char *const words[] = {"elabora", "merma", "insumo", "racion", "raciones", "cafeter", "pedido", "menu", "comanda"};
        for (const HelpSection &s : HelpCatalog::withoutMarket(m_sections)) {
            if (s.id == QLatin1String("ediciones"))
                continue;
            const QString text = HelpCatalog::fold(HelpCatalog::plainText(
                HelpCatalog::stripHidden(withoutCafeNote(s), QStringLiteral("admin"))));
            for (const char *w : words) {
                // "Merma" es tambien un motivo de ajuste de inventario en la Tienda, y Reportes la
                // resta si las dos ediciones comparten los datos.
                if ((s.id == QLatin1String("inventario") || s.id == QLatin1String("reportes"))
                    && QLatin1String(w) == QLatin1String("merma"))
                    continue;
                // Al principio de palabra: "operacion" no cuenta como "racion".
                QVERIFY2(!text.contains(QRegularExpression(QStringLiteral("\\b") + QLatin1String(w))),
                         qPrintable(s.id + QStringLiteral(": ") + QLatin1String(w)));
            }
        }
    }

    void searchRequiresAllWords()
    {
        const QVector<HelpHit> both = HelpCatalog::search(m_sections, QStringLiteral("vuelto moneda"));
        QVERIFY(!both.isEmpty());
        for (const HelpHit &h : both) {
            const QString f = HelpCatalog::fold(HelpCatalog::plainText(m_sections.at(h.section).markdown));
            QVERIFY(f.contains(QLatin1String("vuelto")) && f.contains(QLatin1String("moneda")));
        }
        QVERIFY(HelpCatalog::search(m_sections, QStringLiteral("vuelto zzzqqq")).isEmpty());
        QVERIFY(HelpCatalog::search(m_sections, QStringLiteral("   ")).isEmpty());
    }

    void searchSnippetIsShortAndMarked()
    {
        const QVector<HelpHit> hits = HelpCatalog::search(m_sections, QStringLiteral("arqueo"));
        QVERIFY(!hits.isEmpty());
        for (const HelpHit &h : hits) {
            QVERIFY(h.matches > 0);
            QVERIFY(h.snippet.size() <= 170);
            QVERIFY(!h.snippet.contains(QLatin1Char('\n')));
        }
    }
};

QTEST_GUILESS_MAIN(TstHelp)
#include "tst_help.moc"
