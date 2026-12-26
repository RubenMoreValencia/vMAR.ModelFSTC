# FSTC-H03 · Niveles y flujos

Candidato acumulativo desde H02. El investigador reportó Release y sanitizadores
H02 con CTest 1/1 en macOS. H03 añade dos pruebas registradas en CTest.

## Balance

La matriz S tiene una fila por nivel y una columna por flujo, en orden de declaración.
Una salida aporta un coeficiente negativo y una entrada uno positivo. La tasa de un
flujo se suministra al evaluador. El balance calcula dx/dt = S f.

mf_bind_flow usa factores unitarios. mf_bind_flow_scaled permite factores positivos
de conversión por extremo. El llamador declara la conversión de la tasa a las unidades
del nivel por unidad de tiempo. El ejemplo convierte m3 a litros con factor 1000.
La coherencia dimensional y la conservación física del factor declarado requieren
revisión del dominio. La validación dimensional automática queda pendiente.

Los flujos son no negativos salvo declaración signed_flow. Los valores no finitos,
desbordamientos y tamaños incompatibles se rechazan. La salida numérica se conserva
ante errores. No se impide todavía un estado negativo durante la integración.

## Alcance

Se implementan consulta de forma e identificadores, matriz de incidencia y evaluación
de balances con tasas suministradas. Las expresiones se almacenan y se validarán en H04.
No hay generación causal automática, integrador conectado ni diagrama gráfico aún.
La API y ABI continúan experimentales.

## Pruebas

model_contract conserva las comprobaciones H02. balance_contract cubre transferencias,
entradas y salidas externas, conversión declarada, conservación en unidades compatibles,
flujo firmado, valores inválidos y salida sin cambios ante error.

En el entorno de preparación se compilaron y ejecutaron ambas pruebas con cc en C2x.
ASan/UBSan pasó para balance_contract con detección de fugas desactivada por una
limitación del entorno. CMake, CTest y R requieren validación local.
