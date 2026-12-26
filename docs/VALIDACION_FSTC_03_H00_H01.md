# Evidencia local H00 y H01

## H00

Se verificaron los 110 archivos del manifiesto SHA256SUMS de la base 0.2.0
recibida. Se encontraron cero discrepancias. La base no incluye un directorio
.git verificable. El commit de origen queda sin confirmar.

## H01

Compilación directa Linux GCC con C2x, advertencias estrictas y Expat.
Pruebas C de modelo, balance, expresiones, causalidad, retardos, exportación,
importación, XMILE, sesión, convergencia, banco científico y contrato H02
histórico de la versión 0.2.0 completadas.

Se probaron exportación HTML, múltiples escenarios, escape de texto, tiempos
inválidos y valores no finitos. La prueba Python comprobó los valores del
visor frente a la sesión nativa. El ejemplo con vMAR generó el HTML.
La sintaxis JavaScript pasó node --check.

La prueba C del visor pasó ASan y UBSan con detección de fugas desactivada.
LeakSanitizer falló por restricciones del entorno de ejecución. CMake, R y
la interacción en un navegador real quedan pendientes de validación local.
No se ha verificado la tasa de fotogramas en Kaggle.

## Repetición

Desde la raíz del proyecto en RStudio ejecutar `source("validar_fstc03.R")`.
Para habilitar vMAR configurar CMAKE_PREFIX_PATH con su instalación y
establecer MF03_WITH_VMAR=ON antes de ejecutar el script. Revisar las salidas
Release y SAN de CTest. El script usa la instalación local del propietario.

Los hitos H02 a H08 de la versión 0.3.0 siguen pendientes.
