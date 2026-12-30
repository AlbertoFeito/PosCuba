# Compras y proveedores

La pantalla **Compras** (Ctrl+Shift+P, solo administrador) registra lo que se compra a los proveedores, sube la mercancía al inventario y lleva la cuenta de **lo que se les debe**. Tiene dos pestañas: **Compras** y **Proveedores** (Ctrl+Tab cambia de una a otra).

En la barra izquierda, **Compras (N)** indica a cuántos proveedores se les debe.

## ¿Compra o entrada rápida?

| Usa… | Cuándo |
|---|---|
| **Compra** (esta pantalla) | Llega una factura de un proveedor, sobre todo con varios productos, o queda algo a deber |
| **Entrada rápida** (F5 en [Inventario](ayuda:inventario)) | Entra un solo producto sin proveedor ni deuda: producción propia, donación, algo comprado al paso |

No registres la misma mercancía de las dos formas: entraría dos veces al inventario.

## Registrar una compra (Ctrl+N)

1. En la pestaña **Compras**, pulsa **Nueva compra (Ctrl+N)**.
2. **Proveedor**: escribe parte del nombre, elige con ↑ ↓ y pulsa **Enter**. Para uno nuevo, el botón **+** (o Ctrl+N).
3. **Factura** (opcional) y **fecha**: viene con hoy; puede ser anterior, nunca futura.
4. **Productos**: escanea o escribe código o nombre y pulsa **Enter**. Si el producto ya está en la compra, te lleva a su línea sin repetirlo. Un producto que no existe se crea antes en [Productos](ayuda:productos).
5. En cada línea, **cantidad**, Enter, **costo unitario** (viene con el costo actual), Enter, y vuelves al buscador.
6. **Actualizar costo**: marcado, el costo de la compra pasa a ser el costo del producto y se usa en la ganancia de las ventas siguientes.
7. **Pago ahora** y de dónde sale el dinero.
8. **Ctrl+S** o *Guardar compra*.

Puedes escanear el siguiente producto estando en la cantidad, el costo, el pago, la nota o la factura: no se escribe como número, sino que se añade a la compra (el lector debe estar configurado para terminar en **Enter** o Tab).

**F2** vuelve al buscador de productos, **Ctrl+D** quita la línea elegida y **Esc** cierra; si ya hay líneas, pregunta antes de descartarlas.

Al guardar, la mercancía entra al inventario y en el historial aparece como *Compra #N · proveedor*.

<!-- mercado -->
## En PosCuba Mercado: a dónde va cada línea

Junto al buscador se elige el destino: **Mercado**, **Cafetería** o **Insumos**, cada uno con su color; viene puesto el del área abierta. El buscador muestra lo de ese destino y cada línea lleva su etiqueta. Una compra puede mezclar: de 48 latas, 24 para el Mercado y 24 para la Cafetería, en dos líneas.

Si buscas para la Cafetería algo que solo existe en el Mercado (o al revés), el resultado ofrece **Crear en Cafetería**: escribe el precio de venta y queda añadido. Con destino **Insumos**, **Nuevo insumo** crea uno sin salir de la compra.

La lista muestra las compras que tienen algo del área abierta; marca **Ver las de las dos áreas** para verlas todas. Los proveedores y lo que se les debe son comunes.
<!-- /mercado -->

## A deber, parcial o pagada

| Pago ahora | Qué pasa |
|---|---|
| Vacío o 0 | Queda **todo a deber** |
| Una parte | Se paga esa parte y el resto queda a deber |
| Todo (botón **Pagar todo**) | La compra queda pagada |

## De dónde sale el dinero

- **Efectivo de la caja**: sale de la gaveta. Hace falta la [caja abierta](ayuda:caja) y que haya efectivo suficiente; queda un **retiro** *Pago a proveedor · nombre*.
- **Transferencia**: no toca la caja.
- **Otro dinero**: efectivo que no está en la gaveta (del dueño, guardado aparte). No toca la caja.

No registres además un retiro a mano por ese pago: saldría dos veces.

## Pagar lo que se debe (F5)

1. En la pestaña **Proveedores**, elige el proveedor.
2. Pulsa **Pago (F5)**, escribe el importe (no puede ser mayor que la deuda), elige de dónde sale y **Enter**.

## Proveedores

La lista muestra lo que **le debemos** a cada uno; a la derecha está su **cuenta**: compras, pagos y anulaciones con el saldo después de cada uno.

- **Nuevo proveedor (Ctrl+N)** y **Editar (F3)**: nombre (no se repite), teléfono y nota.
- **Desactivar**: deja de aparecer en las compras nuevas. No se puede mientras se le deba.
- **Borrar un pago**: botón **Borrar** (o Supr sobre el movimiento) si se registró por error. Uno que salió de la caja solo se puede borrar **mientras esa caja siga abierta**; se borra también su retiro.
- **Exportar por pagar**: guarda en CSV (Excel) a quién se le debe y cuánto, en `Documentos\PosCuba\Reportes`.

## Ver y anular una compra

En la pestaña **Compras** se busca (F2) por número, proveedor o factura, y se puede filtrar por proveedor. A la derecha se ven los productos; si el costo cambió, se indica el anterior.

**Anular (Supr)**, después de confirmar:

- la mercancía **sale del inventario**; si ya se vendió y algún producto quedaría en negativo, no se anula y el programa los nombra;
- la deuda de esa compra se quita;
- los **pagos ya hechos no se borran**: quedan como **saldo a favor** con el proveedor;
- el costo del producto vuelve al anterior si sigue siendo el de esta compra.

La compra anulada sigue en la lista, atenuada y marcada.

## Historial de precios

En [Inventario](ayuda:inventario), elige un producto y pulsa **Precios de compra**: a quién se le compró, cuánto, a qué costo y cuánto subió o bajó frente a la compra anterior. Incluye las entradas rápidas que se hicieron con costo y no incluye las compras anuladas.

## No son gastos

Las compras de mercancía y los pagos a proveedores **no se registran además en [Gastos](ayuda:gastos)**: el costo ya se descuenta de la ganancia cuando se vende. Anotarlo como gasto lo contaría dos veces.
