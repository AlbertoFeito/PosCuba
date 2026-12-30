# Elaboración, raciones e insumos

Solo en **PosCuba Mercado**. Un producto **de elaboración** es el que se prepara en el negocio: pizza, pan con jamón, batido. No lleva recetas: se cuentan las **raciones** listas para vender.

La pantalla tiene dos pestañas: **Raciones** (la comida lista) e **Insumos** (lo que se usa para prepararla).

<!-- admin -->
## Crear el producto

Solo el administrador: **Nuevo producto de elaboración** (Ctrl+N), o en [Productos](ayuda:productos) con el tipo *De elaboración*. Se pone el nombre, el precio, el **costo aproximado por ración** (para calcular la ganancia) y **Avisar cuando queden**.
<!-- /admin -->

## Sumar raciones

En **Elaboración** (Ctrl+Shift+E):

1. Elige el producto en la lista.
2. Toca **+5**, **+10** o **+20** (se van sumando) o escribe la cantidad.
3. Si quieres, escribe una nota.
4. Pulsa **Sumar raciones**.

Lo pueden hacer el administrador y el cajero; queda el nombre de quien lo hizo.

Al vender, las raciones bajan solas. Si no alcanzan, el programa avisa y se puede seguir. En el menú de [Venta](ayuda:venta) se ve cuántas quedan, o *Agotado*.

## La tabla

Para cada producto: cuántas **quedan**, cuántas se **hicieron**, **vendieron** y **botaron** hoy. Debajo, a la derecha, los movimientos del día.
El costo solo lo ve el administrador. <!-- solo-admin -->

## Merma: lo que se botó

Pulsa **Registrar merma**, escribe cuánto se botó de cada producto (vacío es nada) o pulsa **Botar todo**. Lo demás **queda para mañana**. El motivo es opcional.

Antes de cerrar la [caja](ayuda:caja) el programa lo pregunta solo. Puedes *Seguir sin anotar*.

La merma, a costo, se resta de la ganancia neta en [Reportes](ayuda:reportes). <!-- solo-admin -->

## Insumos: qué son

Un **insumo** es lo que se gasta para elaborar: pan, arroz, espaguetis, queso. Tiene **su propia existencia**, aparte del mercado, y **nunca se vende**. Si el mismo pan se vende y también se usa en la cocina, son dos productos: el de venta y el insumo, cada uno con su código y su cuenta.

No hay recetas: nada descuenta insumos solo. **Se anota cada vez** que sale algo para la cocina.

## Sacar para la cocina

En la pestaña **Insumos**:

1. Elige el insumo. A la derecha se ve cuánto queda.
2. En **Sale para la cocina**, escribe la cantidad o toca **+1**, **+5**, **+10**.
3. Si quieres, escribe una nota.
4. Pulsa **Sacar** (o Enter).

No se puede sacar más de lo que hay. Queda anotado quién lo sacó y a qué hora; se ve en **Movimientos de hoy** y en la columna **Sacado hoy**.

## Devolver lo que sobró

Escribe la cantidad y pulsa **Devolver**. No puede ser más de lo sacado hoy.

## Traer del mercado

Cuando falta un insumo y hay en el mercado: **Traer del mercado**, busca el producto, escribe cuánto sale y en qué insumo entra. Si el insumo todavía no existe, pide al administrador que lo cree. Si el insumo usa otra unidad, cambia la **cantidad que entra** (por ejemplo, sale 1 paquete y entran 5 lb). Antes de confirmar se lee la frase completa. El programa recuerda el insumo para la próxima vez.

## Quedan pocos

Los insumos en su mínimo se ven en amarillo (o rojo si no hay) y el número junto a **Elaboración**, en la barra izquierda, dice cuántos son.

<!-- admin -->
## Crear y abastecer insumos

Solo el administrador:

- **Nuevo insumo** (Ctrl+N en la pestaña Insumos, o en [Productos](ayuda:productos) → *Insumos*): nombre, código, unidad, costo y *Avisar cuando queden*.
- Comprarlo en [Compras](ayuda:compras), con el destino **Para elaborar**.
- Corregir su existencia en [Inventario](ayuda:inventario) → *Insumos*.

El cajero saca, devuelve y trae del mercado, pero no ve costos ni crea insumos.

En [Reportes](ayuda:reportes), el **control de insumos** compara lo que salió para la cocina con el costo de lo vendido y botado.
<!-- /admin -->
