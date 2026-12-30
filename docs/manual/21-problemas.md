# Solución de problemas

## La ventana sale en negro, en blanco o parpadea

Pasa en PCs viejas con drivers de video antiguos. Abre el programa con **PosCuba (modo compatible).bat**, que está en la misma carpeta. Usa dibujo por software: es un poco más lento pero funciona en cualquier PC.

## No puedo vender: «La caja está cerrada»

Abre la caja con **F8** y el fondo inicial. Ver [Caja](ayuda:caja).

## «No existe un producto con el código …»

- Revisa que el código esté bien escrito.
- Si el producto está desactivado o el código de barras es nuevo, avisa al administrador.
<!-- admin -->
- El producto puede estar **desactivado**: búscalo en Productos con *Mostrar inactivos*.
- Si es un código de barras nuevo, agrégalo al producto en Productos → Editar → *Código de barras*.
<!-- /admin -->

## Un producto no sale en Venta, dice «agotado» o no deja subir la cantidad

No queda más: sin existencias no se vende, y el producto desaparece de Venta hasta que se le dé entrada. Si en el estante sí hay, pide al administrador que corrija la existencia.
<!-- admin -->
Se corrige con una entrada o un ajuste en [Inventario](ayuda:inventario).
<!-- /admin -->

<!-- mercado -->
<!-- varias-areas -->
## «… es de Mercado» o no encuentro un producto

El buscador y el lector son solo del área abierta. Cambia de área con el selector de la barra o **Ctrl+M**. Si tu usuario atiende una sola área, pide al administrador que lo venda otra persona o que cambie tu usuario.
<!-- /varias-areas -->
<!-- una-area -->
## No encuentro un producto

El buscador y el lector muestran solo lo de tu área. Si no es de tu área, lo cobra otra persona; si debería serlo, avisa al administrador.
<!-- /una-area -->
<!-- /mercado -->

## El código escaneado se escribió como cantidad o importe

Configura el lector para que termine cada lectura en **Enter** (viene en su hoja de instrucciones): sin él PosCuba no la distingue de lo escrito a mano y el número queda en el campo.

## El lector de barras no hace nada

- Comprueba que el cursor esté en el buscador (**F2**).
- Abre el Bloc de notas y escanea: si no aparece el número, el problema es del lector o del cable.

## «PIN incorrecto. Usuario bloqueado 30 segundos»

Tras 5 errores seguidos hay que esperar 30 segundos. Si el usuario olvidó el PIN, ver [Inicio de sesión y PIN](ayuda:sesion).

## Me equivoqué en una venta

No se borra: haz una devolución o anúlala desde **F10 → Devolver / anular…**. Ver [Devoluciones y anulaciones](ayuda:devoluciones).

## No se genera el PDF del ticket

El PDF del día está abierto en otro programa (visor de PDF, navegador). Ciérralo y, en Venta, pulsa **F10 → PDF del día**. La venta ya está guardada.

## El ticket sale cortado o con márgenes

Pide al administrador que revise la impresora.
<!-- admin -->
En Windows: Panel de control → Dispositivos e impresoras → clic derecho en la impresora → *Preferencias de impresión* → tamaño de papel del rollo (58 u 80 mm). Comprueba también el ancho en [Configuración](ayuda:configuracion).
<!-- /admin -->

## La impresora no aparece en la lista

Pide al administrador que la revise.
<!-- admin -->
Instala su driver de Windows, enciéndela y pulsa **Actualizar** junto a la lista de impresoras.
<!-- /admin -->

<!-- admin -->
## Un producto tiene stock negativo

Viene de ventas hechas con una versión anterior. Corrígelo con una entrada o un ajuste en [Inventario](ayuda:inventario).
<!-- /admin -->

<!-- admin -->
## No puedo anular una compra

Parte de esa mercancía ya se vendió o se ajustó y algún producto quedaría en negativo. Corrige el stock con un ajuste en [Inventario](ayuda:inventario) o deja la compra como está. Ver [Compras](ayuda:compras).
<!-- /admin -->

## La caja no cuadra al cerrar

- ¿Se registraron todos los retiros?
<!-- admin -->
- ¿Un pago a proveedor salió de la gaveta pero se registró como *Transferencia* u *Otro dinero*? ¿O se anotó además como retiro a mano? Ver [Compras](ayuda:compras).
<!-- /admin -->
- ¿Algún pago por transferencia se cobró como efectivo, o al revés?
- ¿El vuelto de un pago en USD/MLC se dio bien? El vuelto siempre es en la moneda base.
- ¿El fondo inicial se contó bien al abrir?
- ¿Se entregó al cliente el dinero de una devolución en efectivo? Aparece en el recuadro *Devoluciones*.
- ¿Alguna venta fiada se cobró en efectivo sin marcar F9, o al revés? Lo fiado no está en la gaveta.
- ¿Un abono se registró como efectivo pero llegó por transferencia?
- Si salió dinero para un gasto y no aparece como retiro, avisa al administrador.
- Un gasto pagado de la caja con *Pagado con dinero de la caja* sin marcar no se resta de la gaveta: bórralo y regístralo de nuevo marcado. <!-- solo-admin -->

<!-- admin -->
## La ganancia sale muy alta

Hay productos sin **precio de costo**: toda su venta cuenta como ganancia. Carga los costos en Productos o al registrar las entradas.
<!-- /admin -->

<!-- admin -->
## La ganancia neta sale negativa

Los gastos del período superan la ganancia bruta. Revisa en [Gastos](ayuda:gastos) que no haya compras de mercancía anotadas como gasto (esas van en [Compras](ayuda:compras) o en Inventario) ni gastos repetidos.
<!-- /admin -->

<!-- admin -->
## El CSV se abre en una sola columna en Excel

Expórtalo con el otro formato (*Excel en español* o *Estándar*). Ver [Reportes](ayuda:reportes).
<!-- /admin -->

<!-- admin -->
## «El respaldo es de una versión más nueva del programa»

Ese respaldo se hizo con un PosCuba más nuevo. Actualiza el programa en esta PC y vuelve a restaurar.
<!-- /admin -->

<!-- admin -->
## «No se pudo restaurar; los datos actuales no cambiaron»

El respaldo está dañado o incompleto. Prueba con otro más antiguo. Tus datos actuales no se tocaron.
<!-- /admin -->

<!-- admin -->
## La pantalla Estado (Ctrl+9)

Muestra dónde está la base de datos, su versión, la de SQLite y la de Qt. Si el programa no puede abrir la base, se abre directamente esta pantalla con el error: anótalo para pedir soporte.
<!-- /admin -->

<!-- admin -->
## Dónde están los datos

| Qué | Dónde |
|---|---|
| Base de datos | `%APPDATA%\PosCuba\PosCuba\pos.db` |
| Respaldos | `Documentos\PosCuba\Respaldos` (o `X:\PosCuba_Respaldos` en la USB) |
| Tickets PDF | `Documentos\PosCuba\Tickets` |
| Reportes CSV | `Documentos\PosCuba\Reportes` |
| Productos exportados y plantilla | `Documentos\PosCuba\Productos` |
| Este manual en PDF | `Documentos\PosCuba\Manual_PosCuba.pdf` |

No copies ni borres `pos.db` con el programa abierto. Para copias de seguridad usa siempre [Respaldos](ayuda:respaldos).
<!-- /admin -->
