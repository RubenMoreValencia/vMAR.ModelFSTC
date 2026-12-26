# FSTC-H06 · Retardos de información

H05 fue reportado con 4/4 pruebas Release y 4/4 con sanitizadores en macOS.
El candidato H06 incorpora estados de memoria de primer orden y cadenas finitas.

## Modelo

Para un objetivo v y tiempo medio tau > 0, una etapa cumple
 dz/dt = (v-z)/tau.
Para k etapas, cada etapa usa tasa k/tau y recibe la salida de la anterior.
La salida del retardo es la última etapa. La inicialización propuesta asigna
el mismo valor inicial a todas las etapas. Se admiten entre 1 y 64 etapas.

## Contrato

Declarar una entidad MF_DELAY y configurarla con mf_configure_delay.
El objetivo es una expresión de la gramática H04. Se valida al compilar.
mf_dynamic_shape informa el tamaño del estado y el número de entidades.
mf_dynamic_initial entrega primero niveles y luego etapas de cada retardo
en orden de declaración. mf_dynamic_field devuelve sus derivadas en ese orden.
external_values tiene una posición por entidad y solo se lee en entradas INPUT.
El llamador proporciona las entradas en cada evaluación. La salida se conserva
ante error. La integración mediante vMAR corresponde a H07.

## Pruebas

delay_contract compara respuestas a un escalón con soluciones analíticas
de una y dos etapas y comprueba el balance de un nivel integrado.
El RK4 de esta prueba es un oráculo independiente de prueba.
Se prueban tau inválido, referencia ausente y entrada no finita.
Se conservan los cuatro contratos anteriores.

## Límites

El retardo de transporte exacto y la historia interpolada quedan fuera de H06.
Las unidades se declaran y revisan manualmente. La vista causal H05 aún no
representa las etapas internas del retardo. Esa representación requiere
ampliación antes de exportar diagramas completos. No se declara validación
empírica ni ABI estable.
