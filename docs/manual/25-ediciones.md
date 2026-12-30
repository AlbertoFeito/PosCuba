# PosCuba y PosCuba Mercado

El programa viene en dos **ediciones**. Las dos usan **la misma base de datos**: los productos, ventas, caja, clientes y usuarios son los mismos.

| Edición | Para qué |
|---|---|
| **PosCuba** (Tienda) | Vender productos cerrados, como en una bodega o tienda |
| **PosCuba Mercado** | Dos áreas separadas: **Mercado** (lo mismo que la Tienda) y **Cafetería**, con productos de [elaboración](ayuda:elaboracion), insumos, lo que se vende frío y [pedidos](ayuda:pedidos) |

## Instalar una o las dos

En el instalador se elige qué instalar: solo una edición o las dos. Si más adelante quieres la otra, ejecuta el instalador otra vez y márcala. Los datos se conservan.

## Una sola abierta a la vez

Como comparten los datos, solo puede estar abierta **una** de las dos (y una sola copia). Si intentas abrir otra, sale un aviso: cierra la primera.

## Qué se ve en cada una

En **PosCuba** no aparece nada de la cafetería: ni pedidos, ni elaboración, ni insumos, ni sus productos cerrados. No se borran: al abrir **PosCuba Mercado** siguen ahí. Tampoco entran en el cambio de precios en lote ni al exportar productos desde la Tienda. Un cajero que atiende solo la Cafetería no puede entrar en la Tienda.

En las dos ediciones **sin existencias no se vende**.

Los reportes y la caja incluyen todas las ventas, se hayan hecho en una edición o en la otra.

## Al actualizar

La primera vez que abres una versión nueva, el programa guarda una copia de la base antes de cambiarla (archivo `pos_antes_de_v10.db`, junto a la base de datos). Ver [Respaldos](ayuda:respaldos).
