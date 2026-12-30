# Pendientes

## QR de Transfermóvil: probar con la app real

Estado al 29/12/2026: programado en la 1.5.0, **sin comprobar con Transfermóvil**. No había ningún QR oficial a mano y ETECSA no publica los formatos: salen de programas de código abierto que los usan. Las pruebas automáticas solo confirman que el QR se dibuja y se lee bien, no que Transfermóvil lo acepte.

### Transferencia

Formato: `TRANSFERMOVIL_ETECSA,TRANSFERENCIA,<tarjeta>,<móvil>,` (coincide en muchos proyectos).

- [ ] Escanear el QR y comprobar que Transfermóvil rellena la tarjeta y el móvil correctos.
- [ ] Hacer una transferencia pequeña y comprobar que llega, con su SMS.

### Pago en línea

Formato: JSON con `id_transaccion`, `importe`, `moneda`, `numero_proveedor` y `version` (menos seguro). Sin QR oficial, `id_transaccion` va como `ESTATICO` y `version` como `1`: los dos valores son una suposición.

- [ ] Conseguir el QR oficial del comercio (contrato de pago en línea con ETECSA).
- [ ] Cargarlo en Configuración → Transfermóvil y ver si lo reconoce. Si no, anotar aquí la estructura de su contenido, sin datos reales.
- [ ] Pagar un importe pequeño con el importe puesto por PosCuba.
- [ ] Si lo rechaza, desmarcar «Poner el importe de cada venta en el QR» y repetir.
- [ ] Probar también el QR armado solo con el número de proveedor.

### Si algo falla

Los formatos están en `src/core/TransfermovilQr.cpp` y sus pruebas en `tests/tst_transfermovil.cpp`. No subir al repositorio números reales de tarjeta, móvil o proveedor.

## Ideas para la próxima versión

- [ ] Que las búsquedas no distingan acentos («jabon» debe encontrar «Jabón»).
- [ ] En pantallas de 1024 px, los nombres de «Más vendidos» salen muy cortados.
- [ ] En Productos, al marcar «Botón» en una fila cortada por el borde, la lista se desplaza para mostrarla entera.
- [ ] Ctrl+B desde el buscador de Productos no hace nada ni avisa hasta elegir un producto.
- [ ] Reconocer lectores lentos o que no terminan en Enter o Tab.
- [ ] Decidir si el *Consumo interno* también se resta de la ganancia (en la 1.8.4 no se resta).
- [ ] En «Ajuste de stock», tras elegir el motivo, Enter no guarda aunque el botón dice «(Enter)». Ctrl+S sí guarda.

## Falta probar con equipos reales

- [ ] Comanda en una impresora térmica.
- [ ] Escaneo con un lector físico.
