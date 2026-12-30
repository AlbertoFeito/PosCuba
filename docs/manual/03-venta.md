# Vender

La pantalla **Venta** (Ctrl+1) tiene a la izquierda el **buscador** y el **carrito**, y a la derecha los **totales** y los botones.

Para vender, la caja debe estar abierta. Si está cerrada, la pantalla lo indica: pulsa **Abrir caja (F8)** y escribe el fondo inicial. Ver [Caja](ayuda:caja).

## Agregar productos

El cursor siempre vuelve al buscador (F2), así que se puede trabajar solo con el teclado o el lector de barras.

- **Con lector de código de barras**: escanea. El producto se agrega solo.
- **Por código**: escribe el código del producto y pulsa **Enter**.
- **Por nombre**: escribe parte del nombre (por ejemplo `arroz`). Aparece una lista con los que coinciden, su stock y su precio. Baja con **↓**, elige con **Enter** o haz clic. Si solo hay uno, Enter lo agrega directamente; si además coincide algo agotado, se avisa y se deja elegir en la lista.
- **Con cantidad**: escribe la cantidad, un asterisco y el código o nombre: `3*7501055300`, `2.5*arroz`. Sin asterisco la cantidad es 1.

Si escaneas o agregas un producto que ya está en el carrito, se suma a la misma línea.

Si algo se rechaza (agotado, no alcanza o no se encuentra), lo escrito queda **seleccionado**: el siguiente escaneo lo reemplaza, sin borrar nada a mano.

Los productos **desactivados** no aparecen. No se puede agregar más de lo que queda, ni nada agotado: lo agotado no sale en la lista y, si se escanea, se avisa. Si las existencias bajan con la cuenta abierta, la línea muestra *stock insuficiente* en amarillo y no se puede cobrar hasta corregirla.

## Cambiar el carrito

Primero elige la línea: haz clic en ella o usa **Ctrl+↑ / Ctrl+↓** (o **↑ / ↓** desde el buscador vacío). La línea elegida se ve resaltada.

| Acción | Cómo |
|---|---|
| Sumar o restar 1 | Escribe **+** o **−** con el buscador vacío |
| Cambiar la cantidad | **F3**, doble clic en la línea o botón *Cantidad* |
| Quitar la línea | **Supr** con el buscador vacío, Ctrl+Supr o *Quitar línea* |
| Vaciar todo | **Esc** con el buscador vacío, o *Cancelar venta* (pide confirmación) |

En la ventana **Cantidad** se aceptan decimales para productos por peso o medida (`1.5` lb, `0.25` kg). Enter acepta, Esc cancela.

## Descuento (F7)

El descuento se aplica a **toda la venta**, no a una línea:

1. Pulsa **F7** o *Descuento*.
2. Elige **Importe** (por ejemplo `50.00`) o **Porcentaje** (por ejemplo `10`). **Tab** cambia entre los dos.
3. **Enter** para aplicar. *Quitar descuento* lo elimina.

El descuento no puede ser mayor que el subtotal. A la derecha se ve el subtotal, el descuento y el **TOTAL** en la moneda base.

## Cobrar (F4)

Pulsa **F4** o **Cobrar**. Se abre la ventana de cobro: ver [Cobrar y dar vuelto](ayuda:cobro).

Al terminar, el carrito queda vacío y en el centro se muestra el número de la venta y el **vuelto** que hay que dar, para no olvidarlo. El mensaje desaparece al agregar el siguiente producto.

## Ventas recientes y reimprimir (F10)

**F10** muestra las últimas 50 ventas con la vista previa de su ticket. Desde ahí se puede reimprimir, volver a generar el PDF del día, o **devolver productos y anular la venta**. Ver [Tickets](ayuda:tickets) y [Devoluciones y anulaciones](ayuda:devoluciones).

<!-- mercado -->
<!-- varias-areas -->
## En PosCuba Mercado: las dos áreas

Arriba dice **Venta · Mercado** o **Venta · Cafetería**: es el área abierta, que se cambia con el selector de la barra, **Ctrl+M** o **F5**. Los botones, las categorías, el buscador y el lector son **solo de esa área**.
<!-- /varias-areas -->
<!-- una-area -->
## En PosCuba Mercado: tu área

Arriba dice **Venta** y el nombre de tu área. Los botones, las categorías, el buscador y el lector son **solo de ella**.
<!-- /una-area -->

- Cada botón dice cuántos quedan. Lo que se acaba **desaparece** de los botones y del buscador, y vuelve solo cuando se le da entrada.
- Un producto sin botón se agrega con el buscador o el lector.
<!-- varias-areas -->
- Si el código es de un producto de la otra área, no se agrega y se avisa, por ejemplo «Arroz es de Mercado. Cambia de área para venderlo.». Si ese producto está también en el área abierta, se toma el de esta.
- La cuenta es **una sola** aunque lleve cosas de las dos áreas: sale en dos bloques, **Mercado** y **Cafetería**, cada uno con su subtotal, con un solo total y un solo cobro.
<!-- /varias-areas -->
<!-- una-area -->
- Si el código es de un producto que no es de tu área, no se agrega y se avisa: ese lo cobra otra persona.
<!-- /una-area -->
- El botón **+** se apaga al llegar a lo que hay.
<!-- cafe -->
- En la Cafetería un icono distingue lo que se **elabora** de lo que se vende **listo** (cerrado, como un refresco frío).
- El mismo refresco puede estar en las dos áreas: son dos productos, cada uno con su precio y su existencia, con el mismo código de barras. El lector toma el del área abierta. <!-- varias-areas -->

**Solo cuando hay algo elaborado en la cuenta** aparecen:

- **Para aquí** o **Para llevar** (F6).
- **Nota para cocina**.
- **Envase**: agrega el envase configurado y lo cobra.

Al quitar la última línea elaborada desaparecen, y lo que se puso con el botón **Envase** sale de la cuenta con un aviso. Lo que agregaste a mano, aunque sea el mismo producto, se queda. Lo cerrado, también el de la cafetería, no crea pedido ni comanda.

Al cobrar una cuenta con algo elaborado sale en grande el número del [pedido](ayuda:pedidos) y el vuelto. El cliente paga antes; si quiere algo más, es otra venta.

<!-- varias-areas -->
**Traer del Mercado** (arriba, en la Venta de la Cafetería, para quien atiende las dos áreas) pasa latas o botellas del Mercado a la nevera: busca el producto, escribe cuántas pasan y confirma. Se ve cuántas hay en cada lado y cuántas quedarían. Si el producto todavía no existe en la Cafetería, lo crea el administrador.

<!-- /varias-areas -->
Los [insumos](ayuda:elaboracion) no se venden: no aparecen en el buscador.
<!-- /cafe -->
<!-- /mercado -->

## Atajos de esta pantalla

| Tecla | Acción |
|---|---|
| F2 | Ir al buscador |
| Enter | Agregar lo escrito |
| F3 | Cantidad de la línea elegida |
| + / − | Sumar o restar 1 a la línea elegida |
| Supr | Quitar la línea elegida |
| F7 | Descuento |
| F4 | Cobrar |
| F5 | Cambiar de área (Mercado) | <!-- varias-areas -->
| F6 | Para aquí / para llevar, con algo elaborado (Mercado) | <!-- cafe -->
| F10 | Ventas recientes: reimprimir, devolver o anular |
| F8 | Abrir caja (si está cerrada) |
| Esc | Limpiar el buscador o cancelar la venta |
