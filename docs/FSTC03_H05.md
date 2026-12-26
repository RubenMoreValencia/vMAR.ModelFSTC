# H05 — Retardo fijo de transporte

## Contrato
Un canal transmite una entidad fuente a una entrada con retardo tau > 0.
Antes del inicio se usa una prehistoria constante. A partir de la llegada
se interpola la historia almacenada. El adaptador divide los pasos para
no consultar datos futuros. max_step debe ser positivo y no superar tau.
Las muestras devueltas siguen los tiempos solicitados.

## Interfaces
C: mf_pipeline_create, mf_pipeline_append, mf_pipeline_value,
mf_pipeline_destroy y mf_vmar_pipeline.
Python: Model.integrate_pipeline(times, source, input_id, tau, past, max_step).

## Verificación
Prueba de interpolación y límites, integración vMAR frente a una solución
analítica por tramos y prueba Python de realimentación con retardo.
La prueba de integración nueva pasó con ASan/UBSan en Linux.
Se requiere validación macOS Release y SAN.

## Límites
La interpolación lineal limita la precisión incluso con RK4. La fuente
debe ser continua dentro de los intervalos interpolados. Los saltos de
la fuente requieren segmentación específica. Se admite un canal por llamada.
No se incorpora todavía esta configuración al JSON/XMILE ni al tipo
DELAY distribuido. Se recomienda comprobar convergencia reduciendo max_step.
