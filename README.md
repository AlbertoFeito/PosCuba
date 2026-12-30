# PosCuba

[![CI](https://github.com/AlbertoFeito/PosCuba/actions/workflows/ci.yml/badge.svg)](https://github.com/AlbertoFeito/PosCuba/actions/workflows/ci.yml)

Punto de venta de escritorio para negocios pequeños (bodegas, cafeterías, talleres, mipymes).
Funciona 100 % sin internet. C++ / Qt Quick (QML) / SQLite. Compila con **Qt 5.14+ y Qt 6.x**.

## Compilar

### Qt Creator
Abrir `CMakeLists.txt` como proyecto, elegir el kit (MinGW o MSVC) y compilar. Salen dos ejecutables: `PosCuba.exe` (Tienda) y `PosCubaMercado.exe` (Mercado).

### PowerShell
```powershell
# Qt 6 + MinGW (ajusta las rutas a tu instalación)
.\scripts\build.ps1 -QtDir C:\Qt\6.8.3\mingw_64 -MingwBin C:\Qt\Tools\mingw1310_64\bin -Test -Run

# Qt 5.14 + MinGW
.\scripts\build.ps1 -QtDir C:\Qt\5.14.2\mingw73_64 -MingwBin C:\Qt\Tools\mingw730_64\bin -Test -Run
```
Opciones: `-Config Release`, `-Clean`, `-Test` (ejecuta los tests), `-Run`, `-Market` (con `-Run`, abre PosCuba Mercado), `-Software` (render por software).

### Distribuir
```powershell
.\scripts\deploy.ps1 -QtDir C:\Qt\6.8.3\mingw_64 -MingwBin C:\Qt\Tools\mingw1310_64\bin
```
Genera `dist\PosCuba\` (Release, sin consola, con `windeployqt`), un `.zip` y, si está instalado [Inno Setup 6.3+](https://jrsoftware.org/isdl.php), el instalador `dist\PosCuba-<versión>-Setup.exe` (`installer\PosCuba.iss`; `-NoInstaller` lo omite). El instalador no pide permisos de administrador, permite instalar las dos ediciones o solo Mercado, crea los accesos directos (también el modo compatible) y al actualizar o desinstalar conserva los datos. La carpeta también funciona sin instalar: se copia a la otra PC y se abre `PosCuba.exe` o `PosCubaMercado.exe`.
El CI de GitHub publica los dos: `PosCuba-windows-mingw` (carpeta) y `PosCuba-instalador` (Setup.exe).
Si en una PC vieja la ventana sale en negro, usar `PosCuba (modo compatible).bat` (o el de Mercado).

## Dos ediciones (1.6 en adelante)
- **PosCuba** (Tienda): solo productos cerrados.
- **PosCuba Mercado**: dos áreas separadas, **Mercado** (lo que se vende cerrado) y **Cafetería** (lo elaborado y lo frío listo para tomar), cada una con su color, productos, precios y existencias. La cuenta es una sola.
  - Un mismo producto puede estar en las dos áreas con el mismo código de barras; hay traslados entre ellas y las compras eligen el destino.
  - Cafetería: menú con botones, pedidos numerados cada día (para aquí / para llevar), comanda, raciones y mermas.
  - Insumos de elaboración con existencia aparte, que nunca se venden.
  - Un cajero puede atender las dos áreas o solo una.

Es el mismo código y la **misma base de datos**; por eso solo se puede tener una abierta a la vez.

## Ayuda para el usuario
- **Manual de usuario** dentro del programa: **F1** (o *Ayuda* en la barra izquierda, o el botón **?** de cada pantalla) lo abre en la sección de la pantalla o ventana que se tiene delante. Tiene índice, buscador (sin importar tildes), enlaces entre secciones y **Guardar en PDF** (`Documentos\PosCuba\Manual_PosCuba.pdf`).
- **Ayudas emergentes**: al dejar el mouse quieto sobre un botón, campo o columna aparece una explicación corta. Se apagan con la casilla *Mostrar ayudas al pasar el mouse* del manual.
- El texto del manual está en [`docs/manual`](docs/manual) (un Markdown por sección, compilado en los recursos).

## Primer uso
1. Crear el PIN del **Administrador** (4 a 8 dígitos).
2. **Configuración** (Ctrl+6): datos del negocio, salida del ticket (PDF o impresora), monedas y tasas.
3. **Usuarios** (Ctrl+7): crear los cajeros con su PIN.
4. **Productos** (Ctrl+2) e **Inventario** (Ctrl+3): cargar productos y registrar las entradas de mercancía.
5. **Venta** (Ctrl+1): abrir caja con el fondo inicial y vender.

## Atajos
| Pantalla | Teclas |
|---|---|
| General | F1 manual · Ctrl+1…9 pantallas · Ctrl+Shift+C clientes · Ctrl+Shift+G gastos · Ctrl+Shift+P compras · Ctrl+L cerrar sesión · Ctrl+Q salir |
| Mercado y Cafetería | Ctrl+M cambiar de área (F5 en Venta) · Ctrl+Shift+O pedidos · Ctrl+Shift+E raciones · Ctrl+Shift+I insumos |
| Venta | F2 buscar · `3*código` cantidad · F3 cantidad · `+`/`−` ajustar · Supr quitar línea · F7 descuento · F4 cobrar · F10 ventas recientes (reimprimir, devolver, anular) · F8 abrir caja · Esc cancelar |
| Cobro | Enter confirmar · F6 cambiar moneda del efectivo · F8 QR de Transfermóvil · F9 lo que falta a crédito · Tab siguiente campo · Esc volver |
| Productos | Ctrl+N nuevo · Ctrl+P cambiar precios · Ctrl+I importar/exportar · Ctrl+B botón de Venta (Mercado) · F2 buscar · Enter/F3 editar · Supr desactivar · Ctrl+S guardar |
| Inventario | F5 entrada · F6 ajuste |
| Caja | F8 abrir · F9 cerrar (arqueo) |
| Clientes | Ctrl+N nuevo · F2 buscar · Enter/F3 editar · F5 abono |
| Gastos | Ctrl+N nuevo · Supr borrar |
| Compras | Ctrl+N nueva compra o proveedor · Ctrl+Tab cambiar pestaña · F2 buscar · Supr anular · F5 pago · Enter/F3 editar proveedor · Ctrl+D quitar línea · Ctrl+S guardar |
| Respaldos | Ctrl+B respaldar ahora |

## Funciones de catálogo, devoluciones, fiado, gastos y compras
- **Devoluciones y anulaciones** (F10 → *Devolver / anular…*): parciales o de toda la venta, en efectivo o por transferencia, con o sin reintegro al inventario. El importe incluye la parte del descuento de la venta; al completar la venta se devuelve exactamente lo que falta. Un cajero necesita el PIN de un administrador. Caja, inventario, reportes y ticket se ajustan solos.
- **Cambiar precios en lote** (Productos → *Cambiar precios…*): % sobre el precio o costo + % de ganancia, por categoría, con redondeo a 1/5/10/50/100 hacia arriba o al más cercano y vista previa.
- **Clientes y fiado** (1.3): venta a crédito total o parcial (F9 en el cobro), límite de crédito por cliente, cuenta con saldo, abonos en efectivo o transferencia que entran a la caja, devoluciones a la cuenta, CSV de cuentas por cobrar.
- **Gastos y ganancia neta** (1.3): gastos por categoría pagados de la caja (crean un retiro) o con otro dinero, gastos fijos mensuales que se registran solos, ganancia neta en Reportes.
- **Proveedores y compras** (1.4): compras con varias líneas que suben el stock y pueden actualizar el costo, pagadas, parciales o a deber (de la caja o de otro dinero), cuentas por pagar con CSV, anulación e historial de precios de compra.
- **QR de Transfermóvil** (1.5): F8 en el cobro muestra el QR de **transferencia** (tarjeta y móvil; el importe lo escribe el cliente) o de **pago en línea** (lleva el importe). Se configura en Configuración → Transfermóvil, a mano o cargando la imagen del QR oficial. ETECSA no publica los formatos: hacer un pago de prueba antes de usarlo. Código de terceros en `third_party/`.
- **Importar / exportar productos** (Productos → *Importar / exportar…*): CSV de Excel (`;` o `,`, UTF-8 o Windows-1252), columnas reconocidas por nombre, revisión fila por fila antes de guardar, todo en una transacción; plantilla incluida.

## Roles
- **Administrador**: todo.
- **Cajero**: Venta, Caja (abrir, cerrar, ingresos y retiros, reimprimir) y Clientes (crear, ver cuentas, abonos; el límite de crédito lo pone el administrador).

Los permisos se comprueban también en el código C++, no solo en la interfaz.

## Dónde están los datos
| Qué | Dónde |
|---|---|
| Base de datos | `%APPDATA%\PosCuba\PosCuba\pos.db` |
| Respaldos | `Documentos\PosCuba\Respaldos` (o la USB elegida: `X:\PosCuba_Respaldos`) |
| Tickets PDF | `Documentos\PosCuba\Tickets\tickets_AAAA-MM-DD.pdf`: un PDF por día, cada venta en hoja nueva |
| Reportes CSV | `Documentos\PosCuba\Reportes` |

Respaldo automático una vez al día y al cerrar caja; se conservan los últimos 30. Los manuales nunca se borran.

## Decisiones técnicas
- **Dinero** en enteros (centavos) y **cantidades** en milésimas: sin errores de redondeo con decimales.
- **Venta en una transacción**: venta, líneas, pagos y descuento de stock se guardan juntos o no se guarda nada.
- **Sin existencias no se vende**: se comprueba en la pantalla y otra vez al guardar la venta.
- **Ganancia neta**: ganancia bruta menos gastos y pérdidas (merma, roto o vencido), a costo. Lo devuelto que no vuelve al inventario también cuenta como pérdida.
- **Monedas**: precios en la moneda base; otras monedas se aceptan en efectivo con su tasa. Cada pago guarda la tasa usada.
- **PIN**: SHA-256 con sal por usuario; bloqueo de 30 s tras 5 fallos.
- **Migraciones** versionadas (`PRAGMA user_version`); los respaldos viejos se migran al restaurar.
- **Ticket**: texto monoespaciado de 32/48 columnas impreso con `QPrinter` (cualquier impresora con driver de Windows) o PDF diario (una venta por hoja; un ticket largo continúa en hojas de hasta 297 mm).

## Estructura
```
src/core        dominio y servicios (sin QML)   src/data        SQLite: conexión, migraciones, repositorios
src/models      modelos de lista para QML        src/controllers objetos expuestos a QML
src/printing    impresión de tickets             qml/            pantallas, diálogos, tema
tests/          QtTest (23 suites)               scripts/        build.ps1, deploy.ps1
docs/manual/    manual de usuario (Markdown)     installer/      script de Inno Setup
```

## Tests
`.\scripts\build.ps1 ... -Test` o `ctest` en la carpeta de compilación. Cubren dinero, productos, inventario, cálculo de venta y vuelto, venta completa y cierre de caja, ticket, impresión a PDF, reportes, usuarios, respaldos, monedas, devoluciones, cambio de precios, importación de productos, fiado, gastos, compras, áreas, pedidos, raciones, insumos, el lector de códigos y el manual (secciones, enlaces, búsqueda y que cada tema de ayuda que pide la interfaz exista). `tst_week` simula semanas de operaciones al azar y compara caja, existencias, deudas y ganancias con cuentas aparte.
