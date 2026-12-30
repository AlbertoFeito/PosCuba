#pragma once

#include <QString>
#include <QVector>

// Manual de usuario: un archivo Markdown por seccion en :/docs/manual/NN-id.md.
// El numero ordena las secciones; "id" es el nombre que usan los enlaces (ayuda:id) y la ayuda contextual.
// La primera linea "# Titulo" es el titulo de la seccion.
struct HelpSection
{
    QString id;
    QString title;
    QString markdown;
};

struct HelpHit
{
    int section = -1;   // indice en sections()
    int matches = 0;
    QString snippet;    // texto plano alrededor de la primera coincidencia
};

class HelpCatalog
{
public:
    static QString resourceDir() { return QStringLiteral(":/docs/manual"); }

    // Lee las secciones de una carpeta (por defecto, la de recursos).
    static QVector<HelpSection> load(const QString &dir = resourceDir());

    // Manual de la edicion Tienda: sin los temas, apartados y atajos propios de PosCuba Mercado.
    static QVector<HelpSection> withoutMarket(const QVector<HelpSection> &sections);

    // Manual segun el usuario. role: "admin", "cashier" u otro (sin sesion).
    //  - El cajero no ve los temas de administrador; sin sesion solo "inicio" y "sesion".
    //  - Apartados de administrador dentro de un tema comun (no se ven en pantalla en ningun caso):
    //      <!-- admin -->  ... lineas ...  <!-- /admin -->     (cada marca sola en su linea)
    //      una linea (p. ej. fila de tabla) terminada en <!-- solo-admin -->
    //  - <!-- con-sesion --> ... <!-- /con-sesion -->: solo con un usuario dentro (cajero o admin).
    //  - <!-- cafe --> ... <!-- /cafe --> (o una linea terminada en <!-- cafe -->): no lo ve un cajero que
    //    atiende solo el Mercado (shelf "market"), que tampoco ve los temas "pedidos" y "elaboracion".
    //  - <!-- area-mercado --> ... <!-- /area-mercado -->: al reves, no lo ve quien atiende solo la
    //    Cafeteria (shelf "cafe").
    //  - <!-- varias-areas --> ... <!-- /varias-areas -->: lo de cambiar de area (selector, Ctrl+M, F5,
    //    traslados); no lo ve un cajero de una sola area. <!-- una-area --> ... <!-- /una-area -->: el
    //    texto que ve en su lugar, y nadie mas.
    //  - Las marcas de area tambien valen al final de una linea; si hay varias, deben cumplirse todas.
    //  - Para un cajero de una sola area se quita ademas la etiqueta " (Mercado)" de las lineas.
    //  - <!-- mercado --> ... <!-- /mercado -->: solo PosCuba Mercado (withoutMarket lo quita).
    //  - Los enlaces a temas ocultos quedan como texto.
    static QVector<HelpSection> forRole(const QVector<HelpSection> &sections, const QString &role,
                                        const QString &shelf = QString());

    // Quita los apartados que ese usuario no ve (sin tocar los enlaces).
    static QString stripHidden(const QString &markdown, const QString &role,
                               const QString &shelf = QString());

    // Minusculas y sin tildes: "Configuración" -> "configuracion".
    static QString fold(const QString &text);
    // Markdown -> texto plano aproximado (para buscar y mostrar fragmentos).
    static QString plainText(const QString &markdown);

    // Busca todas las palabras de "query" (sin importar tildes ni mayusculas).
    // Orden: coincidencia en el titulo primero, luego por cantidad de coincidencias.
    static QVector<HelpHit> search(const QVector<HelpSection> &sections, const QString &query);

    // Destinos "ayuda:id" de los enlaces del texto.
    static QStringList links(const QString &markdown);
};
