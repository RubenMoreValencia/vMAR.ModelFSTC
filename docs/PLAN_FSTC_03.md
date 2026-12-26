# Evolución 0.3.0

## H00 · Contrato de partida

Base local 0.2.0, API y ABI experimentales. Se conservan los tipos STOCK, FLOW,
AUX, CONSTANT, INPUT y DELAY, el balance por incidencia y las sesiones.
El retardo existente utiliza etapas. XMILE conserva su alcance experimental.
La referencia de procedencia es el árbol local recibido. No se atribuye un
commit Git a este árbol sin metadatos verificables.

## H01 · Visor reutilizable

Se incorpora `viewer.h` y el exportador C de HTML autónomo. Recibe series
con tiempos y valores por entidad. La evaluación y la integración se realizan
antes de exportar. La reproducción interpola muestras para presentación.
El visor muestra niveles, transferencias declaradas, valores, unidades y una
curva seleccionable. Los demás tipos se muestran como entidades del modelo.
No representa automáticamente todas las dependencias causales ni calcula
nuevos escenarios dentro del navegador.

El binding Python ofrece `Model.export_viewer`. Las entradas utilizadas para
evaluar cada trayectoria deben coincidir con las de su integración. Cada
serie debe corresponder a la misma sesión y sus parámetros. Para modelos con
retardos se entrega el estado dinámico completo.

El recurso HTML se mantiene en viewer/template.html. Tras editarlo, ejecutar
`python3 viewer/generate_header.py` para regenerar el recurso C incluido.
No hay dependencias JavaScript externas. Las restricciones del navegador o
de Kaggle pueden impedir la ejecución de scripts embebidos.

## Hitos pendientes

| Hito | Alcance | Criterio de aceptación |
|---|---|---|
| H02 | Dimensiones y expansión escalar | Equivalencia con modelos escalares |
| H03 | Balances y diagramas indexados | Conservación y trazabilidad por índice |
| H04 | Eventos temporales | Integración con discontinuidades conocidas |
| H05 | Retardo fijo | Historia e inventario en tránsito verificados |
| H06 | XMILE ampliado | Ida y vuelta con tolerancias declaradas |
| H07 | Casos científicos | Salud, renal y logística con procedencia |
| H08 | Cierre | CTest, sanitizadores, Python, R y plataformas |

H00 y H01 son candidatos locales para verificación del propietario. La versión
0.3.0 completa requiere los hitos restantes. La publicación queda a cargo del
propietario.

## Avance H02

Se implementó expansión de familias con dimensiones compartidas en C y
el perfil JSON experimental. Consultar docs/PLAN_FSTC_03_H02.md para
límites y pruebas. La evidencia macOS de H00–H01 se registra por separado.
