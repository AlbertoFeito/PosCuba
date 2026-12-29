# Cobrar con QR de Transfermóvil

El cliente escanea un QR en la pantalla con **Transfermóvil** y paga desde su teléfono. PosCuba funciona sin Internet: solo dibuja el QR, y la conexión la pone el teléfono del cliente.

## Los dos tipos de QR

| Tipo | A dónde va el dinero | Importe | Qué necesitas |
|---|---|---|---|
| **Transferencia** | A la tarjeta del negocio | Lo escribe el cliente | Número de tarjeta y móvil a confirmar |
| **Pago en línea** | Al comercio contratado con ETECSA | Va dentro del QR | Contrato de pago en línea y su número de proveedor, o el QR oficial |

## Configurarlo (administrador)

En [Configuración](ayuda:configuracion) → **Transfermóvil**:

1. **Transferencia**: escribe los 16 dígitos de la tarjeta y los 8 del móvil que recibe el SMS.
2. **Pago en línea**: carga el QR oficial del comercio. Si no lo tienes a mano, escribe el número de proveedor.
3. **Guardar (Ctrl+S)**.

Para cargar un QR que ya tienes, arrastra su foto o captura al recuadro, o cópiala y pulsa **Pegar**. El programa reconoce de qué tipo es y rellena los datos.

> **Haz una prueba antes de usarlo con clientes.** ETECSA no publica el formato de estos QR. Paga un importe pequeño con cada uno y comprueba que llega a tu cuenta.

Si Transfermóvil no acepta el QR oficial con el importe puesto, desmarca **Poner el importe de cada venta en el QR**: se muestra el oficial sin cambios y el importe lo escribe el cliente.

## Cobrar

1. En [Cobrar](ayuda:cobro) pulsa **F8** (o el botón **QR**).
2. Elige **Transferencia** o **Pago en línea**. **F8** cambia entre los dos.
3. El cliente escanea el QR con Transfermóvil y paga.
4. **Comprueba el SMS o la notificación del pago.** PosCuba no recibe aviso del banco.
5. Escribe el número de transacción si lo quieres en el ticket y pulsa **Enter** (*Pago recibido*).
6. Confirma la venta con **Enter**.

El QR usa **lo que falta por pagar**. Para un cobro mixto escribe antes el efectivo, o el importe exacto en **Transferencia**.

En [Caja](ayuda:caja) y [Reportes](ayuda:reportes) los dos tipos se suman en **Transferencias**: no entran a la gaveta.
