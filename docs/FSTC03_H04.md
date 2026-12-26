# H04 — Eventos discretos programados

## Alcance
Eventos de tiempo conocido: STOCK_SET, STOCK_ADD e INPUT_SET.
Se requieren tiempos finitos ordenados y dentro del intervalo de muestras.
Los empates respetan el orden de entrada. La muestra en un evento refleja
el estado posterior. Las entradas sustituidas permanecen activas durante
la integración. La función basal de entrada sigue evaluándose y su resultado
se sustituye para las entradas activas.

## Integración
`mf_events_integrate` recibe una función de avance proporcionada por el
consumidor. `mf_vmar_integrate_events` utiliza Euler o RK4 de vMAR y corta
en cada evento y muestra. El lado anterior del cambio se usa durante todas
las etapas del paso que termina en el evento. La resolución entre muestras
depende del paso elegido por el consumidor. Un fallo de avance conserva
las filas completas anteriores y comunica su cantidad mediante written.

## Python
Con MF_WITH_VMAR=ON, `Model.integrate_events` acepta una lista de diccionarios
con time, kind, id y value. Los tipos son stock_set, stock_add e input_set.

## Verificación
Contratos C de orden, empates, límites y referencias. Contrato vMAR con
Euler y RK4 y cambios de entrada. Prueba Python contra solución analítica
del reservorio lineal. Ensayos directos Linux con GCC y SAN de los contratos
nuevos. Se requiere ejecución Release y SAN en macOS.

## Límites
No se detectan cruces de umbral automáticamente. La entrada de eventos
se proporciona por API C o Python y todavía no se serializa en JSON/XMILE.
Los retardos fijos de transporte corresponden a H05.
