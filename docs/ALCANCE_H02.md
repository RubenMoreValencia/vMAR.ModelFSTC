# FSTC-H02 · Candidato

Representación interna con identificadores únicos, copia de cadenas, niveles, flujos,
auxiliares, constantes, entradas y retardos declarativos. Se almacenan expresiones,
valores iniciales, extremos de flujo e hipótesis causales. NULL representa frontera externa.
Se verifican referencias de extremos y completitud básica. La compilación crea una copia
interna independiente. El contrato H01 se amplía con mf_validate.

H02 aún no evalúa expresiones ni verifica dimensiones, polaridades o balances numéricos.
Estas funciones corresponden a H03–H06. No existe integración con vMAR ni exportación
gráfica en este candidato. La ABI sigue experimental. H01 permanece sujeto a revisión.

## Validación

Compilar Release y ejecutar CTest. Repetir con MF_SANITIZE=ON cuando el compilador
y el sistema admitan sanitizadores. Registrar compilador, resultados y diferencias.
La prueba de contrato cubre duplicados, referencias inválidas, valores no finitos,
completitud y liberación independiente de la copia compilada.

## GitHub

La consulta remota es en línea y de solo lectura. El investigador controla
sus repositorios y publicación. Este candidato no requiere operaciones Git.
