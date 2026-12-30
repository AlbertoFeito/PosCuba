# Cobrar y dar vuelto

La ventana **Cobrar** se abre con **F4** desde la venta. Arriba está el **total a cobrar** en la moneda base (normalmente CUP).

## Formas de pago

Se puede cobrar de cuatro maneras:

- **Efectivo**: escribe lo que entrega el cliente.
- **Transferencia**: escribe el importe transferido y, si quieres, el número de transacción (queda registrado y sale en el ticket).
- **Mixto**: una parte en transferencia y el resto en efectivo. Escribe los dos importes.
- **A crédito (fiado)**: lo que falta queda como deuda de un cliente. Ver abajo.

Debajo se calcula al momento:

- **Falta** (en rojo): lo pagado no alcanza todavía.
- **Vuelto** (en verde): lo que hay que devolver al cliente.

La transferencia no puede ser mayor que el total: el vuelto siempre sale del efectivo.

## QR de Transfermóvil — F8

Si el negocio lo tiene configurado, junto a la transferencia aparece el botón **QR (F8)**. El cliente lo escanea y paga desde su teléfono. **Comprueba el SMS o la notificación del pago** antes de confirmar: PosCuba no recibe aviso del banco. Si el botón no aparece y hace falta, pide al administrador que lo configure.
<!-- admin -->
Ver [Cobrar con QR de Transfermóvil](ayuda:transfermovil).
<!-- /admin -->

## Vender a crédito (fiado) — F9

Cuando el cliente se lleva la mercancía y paga después, todo o en parte:

1. Escribe lo que paga ahora en efectivo o transferencia (puede ser 0).
2. Pulsa **F9** (o marca **Lo que falta**). Se muestra **A crédito:** con el importe que queda debiendo.
3. Elige el cliente en la lista (escribe las primeras letras para buscarlo). Si es nuevo, pulsa **+**, escribe su nombre y teléfono y **Ctrl+S**: queda elegido.
4. Debajo se ve cuánto debe ya y su límite de crédito.
5. **Enter** confirma.

La parte fiada **no entra a la gaveta**: no se suma al efectivo esperado de la caja. Aparece en el recuadro **A crédito (fiado)** de [Caja](ayuda:caja) y en la cuenta del cliente en [Clientes](ayuda:clientes). Si el cliente tiene límite y esta venta lo pasaría, el programa no deja confirmar.

## Botones de importe rápido

Debajo del efectivo hay botones con importes típicos: **Exacto** (el total justo) y el total redondeado hacia arriba a 100, 500 y 1000. Un clic los pone en el campo de efectivo.

## Cobrar en otra moneda (USD, MLC…)

Si el negocio acepta otras monedas, junto al efectivo aparece la lista de monedas:

1. Pulsa **F6** para pasar a la siguiente moneda (o elígela en la lista).
2. Escribe cuánto entrega el cliente **en esa moneda**. Debajo se muestra la tasa: `1 USD = 400.00 CUP`.
3. El programa convierte a la moneda base y calcula el vuelto.

Si falta una moneda o la tasa está vieja, pide al administrador que la actualice.
<!-- admin -->
Las monedas y sus tasas se definen en [Monedas y tasas](ayuda:monedas).
<!-- /admin -->

El **vuelto siempre se da en la moneda base**. Cada pago guarda la tasa que se usó, así que cambiar la tasa después no altera las ventas anteriores.

Ejemplo: total 1 250 CUP, el cliente paga con 5 USD a 400 → recibes 2 000 CUP equivalentes → vuelto 750 CUP.

## Confirmar

- **Enter** (o *Confirmar venta*, o Ctrl+S) registra la venta. Solo se puede confirmar cuando no falta dinero.
- **Esc** (o *Volver*) regresa al carrito sin cobrar.
- La casilla **Agregar ticket al PDF del día** (o **Imprimir ticket**, si la salida es la impresora) decide si se genera el ticket de esta venta. Viene marcada o no según lo que haya elegido el administrador.
<!-- admin -->
Su valor inicial se configura en [Configuración](ayuda:configuracion) → *Al cobrar*.
<!-- /admin -->

La venta, sus líneas, los pagos y la rebaja del stock se guardan **juntos**: o se guarda todo o no se guarda nada. Un corte de luz en ese momento no deja ventas a medias.

## Stock insuficiente

Si algún producto quedaría con stock negativo, aparece una advertencia con la lista:

- **No vender (Esc)**: vuelve al cobro sin registrar nada.
- **Vender igual (Enter)**: registra la venta y el stock queda negativo. Avisa al administrador para que corrija el stock.
<!-- admin -->
  Se corrige con una entrada o un ajuste en [Inventario](ayuda:inventario).
<!-- /admin -->

## Mensajes frecuentes

| Mensaje | Qué hacer |
|---|---|
| Falta por pagar … | Aumenta el efectivo o la transferencia |
| La transferencia no puede superar el total | Baja la transferencia; el vuelto sale del efectivo |
| No hay caja abierta | Abre la caja (F8) |
| Elige el cliente que se lleva la mercancía a crédito | Con F9 marcado hay que elegir un cliente en la lista |
| Supera el límite de crédito … | Cobra más ahora, o pide al administrador que suba el límite en Clientes |
| Venta guardada, pero no se generó el ticket | La venta está bien; revisa la impresora o que el PDF del día no esté abierto. Reimprime con F10 |
