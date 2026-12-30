# Reportes

La pantalla **Reportes** (Ctrl+5, solo administrador) resume las ventas de un período. Todos los importes están en la **moneda base**.

## Elegir el período

- Botones rápidos: **Hoy**, **Ayer**, **Esta semana** (desde el lunes), **Este mes**, **Mes anterior**, **30 días** y **Este año**.
- Rango libre: escribe las fechas **desde** y **hasta** con el formato `dd/mm/aaaa` y pulsa **Enter** o *Aplicar*. El rango puede ser de hasta 10 años.

## Resumen

| Recuadro | Qué es |
|---|---|
| Ventas | Cantidad de ventas; debajo, el ticket promedio (total vendido ÷ ventas) |
| Total vendido | Suma de los totales, menos lo devuelto a clientes en el período (debajo, los descuentos y las devoluciones) |
| Ganancia bruta | Total vendido menos el costo de lo vendido; debajo, el margen en % |
| Gastos | Gastos del negocio con fecha en el período (ver [Gastos](ayuda:gastos)) |
| Ganancia neta | Lo que de verdad queda: ganancia bruta − gastos − pérdidas. En rojo si es negativa: el negocio perdió dinero en el período |
| Efectivo | Cobrado en efectivo, convertido a la moneda base y sin el vuelto |
| Transferencias | Cobrado por transferencia |
| A crédito | Vendido fiado en el período; debajo, los abonos que pagaron los clientes (ver [Clientes y fiado](ayuda:clientes)) |

Si debajo de la ganancia neta aparece **pérdidas**, es lo que se rompió, se venció o se botó, a costo: también se resta. Sale de los [ajustes de inventario](ayuda:inventario) con motivo *Merma* o *Rotura o vencido* y de la comida preparada que se botó.

Las **devoluciones** se restan en la fecha en que se hicieron, no en la de la venta. Una venta anulada no cuenta en *Ventas*. Ver [Devoluciones y anulaciones](ayuda:devoluciones).

La venta a crédito cuenta en el total y en la ganancia **el día que se vende**, aunque se cobre después. Los abonos no son ventas nuevas: no suman al total.

En PosCuba (tienda), si comparte los datos y en el período hubo ventas de la Cafetería, una línea lo avisa: los totales las incluyen, pero la lista de productos muestra solo el Mercado.

La **ganancia** usa el costo que tenía cada producto **en el momento de la venta**. Si un producto no tiene costo, toda su venta cuenta como ganancia: carga los costos para que este número sea real.

## En PosCuba Mercado: mercado, cafetería e insumos

Debajo del resumen:

- **Mercado** y **Cafetería**: lo vendido y la ganancia de cada uno según el área del producto vendido (un refresco frío es Cafetería), ya restados descuentos y devoluciones. Las dos sumadas dan el total. El descuento de una venta se reparte según el importe de cada línea.
- **Control de insumos**: cuánto salió para la cocina (a costo, menos lo devuelto) frente al costo aproximado de lo elaborado que se vendió o se botó (lo cerrado no cuenta), y la diferencia. Es **aproximado** (no hay recetas) y sirve para detectar descuidos. **No se resta otra vez** de la ganancia: el costo de la comida ya está en lo vendido.

En *Más vendidos* se puede elegir **Todo**, **Mercado** o **Cafetería**. En *Todo*, cada fila lleva al borde la letra y el color de su área (**M** o **C**). Los CSV de productos y de detalle de ventas traen al final la columna **Área**.

## Ventas por período

El gráfico de barras muestra el total por **Día**, **Semana** o **Mes** (botones a la derecha). Deja el mouse sobre una barra para ver el total, la cantidad de ventas y la ganancia de ese período.

En rangos largos el programa agrupa solo: por semana si son más de 2 meses y por mes si son más de 2 años. Lo indica arriba del gráfico.

Debajo, la tabla con los mismos datos y la columna **Gastos** de cada período. Los períodos sin ventas aparecen atenuados.

## Productos más vendidos

Lista de productos vendidos en el período con cantidad, importe y ganancia. Se puede ordenar por **Cantidad**, **Importe** o **Ganancia**.

Los importes por producto son **antes** de los descuentos aplicados a toda la venta, por eso su suma puede ser mayor que el total vendido.

## Exportar a Excel (CSV)

Abajo, **Exportar CSV**:

- **Ventas por período**: la tabla del gráfico.
- **Productos**: los más vendidos.
- **Detalle de ventas**: una fila por venta, con cajero, subtotal, descuento, total, costo, ganancia, efectivo, transferencia, lo devuelto y el estado (completada, con devolución o anulada).

Los archivos se guardan en `Documentos\PosCuba\Reportes`; **Abrir carpeta** la muestra.

**Formato**:

- **Excel en español (;)**: separador punto y coma y coma decimal. Es el que abre bien con doble clic en un Excel configurado en español.
- **Estándar (,)**: separador coma y punto decimal. Para Excel en inglés, LibreOffice o Google Sheets.

Si al abrir el CSV todo sale en una sola columna, exporta con el otro formato.
