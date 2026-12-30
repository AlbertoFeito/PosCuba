# Usuarios y permisos

La pantalla **Usuarios** (Ctrl+7, solo administrador) gestiona quién puede entrar.

## Roles

| Rol | Puede |
|---|---|
| **Administrador** | Todo: productos, inventario, compras, reportes, configuración, usuarios y respaldos, además de vender y manejar la caja |
| **Cajero** | **Venta**, **Caja** y **Clientes**: vender, reimprimir, abrir y cerrar caja, ingresos y retiros, y cobrar abonos. No ve costos ni ganancias |

En **PosCuba Mercado** el cajero trabaja en el área que atiende. En la Cafetería **entrega pedidos**, **suma raciones**, **anota mermas** y ve cuántas raciones quedan; con los [insumos](ayuda:elaboracion) puede **sacar para la cocina** y **devolver**. Si atiende las dos áreas, también **traslada** productos entre ellas (**Traer del Mercado**), y queda su nombre. No ve costos ni ganancias, y no edita productos, menú ni ajustes. Quien elabora no necesita usuario: recibe la comanda.

<!-- mercado -->
## Qué área atiende (cajeros)

Al crear o editar un cajero, **Atiende** puede ser **Las dos áreas**, **Solo Mercado** o **Solo Cafetería**. Con una sola no cambia de área ni ve lo de la otra, y no traslada. Un cajero de *Solo Cafetería* no puede entrar en la edición Tienda. Los administradores atienden siempre las dos.
<!-- /mercado -->

Los permisos se comprueban también por dentro del programa, no solo ocultando botones.

## La lista

Muestra nombre (el tuyo marcado con *(tú)*), rol, estado (*Activo*, *Sin PIN* o *Inactivo*) y la fecha del último ingreso.

## Crear un usuario (Ctrl+N)

1. **Nombre**: único, hasta 40 caracteres.
2. **Rol**: Administrador o Cajero.
3. **PIN** y **Repetir PIN**: de 4 a 8 dígitos.
4. **Guardar (Enter)**.

## Editar, asignar PIN, desactivar

- **Editar** (Enter o doble clic): cambia nombre y rol.
- **Asignar PIN**: pone un PIN nuevo sin conocer el anterior. Úsalo cuando alguien lo olvida.
- **Desactivar** (Supr): el usuario ya no puede entrar, pero sus ventas y movimientos siguen a su nombre. *Reactivar* lo devuelve.

Reglas que el programa protege:

- No puedes desactivarte a ti mismo.
- Siempre debe quedar **al menos un administrador activo**.

## Recomendaciones

- Un usuario por persona; no compartan PIN. Así cada venta y cada cierre de caja tiene responsable.
- Ten **dos administradores**: si uno olvida su PIN, el otro se lo restablece. Ver [Inicio de sesión y PIN](ayuda:sesion).
- Cuando alguien deja de trabajar, desactívalo.
