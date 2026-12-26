# FSTC-H04 · Expresiones y dependencias

Candidato acumulativo H02–H04. H03 fue reportado por el investigador con 2/2
pruebas en Release y 2/2 con sanitizadores en macOS.

## Gramática

Literales decimales y notación científica, identificadores alfanuméricos con
guion bajo, suma, resta, multiplicación, división, signos unarios, paréntesis
y funciones binarias min y max. Los identificadores deben comenzar con letra
o guion bajo para poder usarse en expresiones. Usar punto decimal y configuración
regional numérica C. La profundidad recursiva se limita a 128.

Se resuelven referencias por identificador mediante recorrido de dependencias.
Las referencias ausentes, los ciclos algebraicos entre auxiliares y flujos
y la sintaxis inválida impiden compilar. Los errores de dominio numérico,
como división por cero, se detectan al evaluar. No se infiere validez para
todos los valores posibles a partir de una compilación correcta.

## API

mf_evaluate recibe un vector por orden de declaración de entidades.
STOCK, INPUT y DELAY toman su valor de ese vector. CONSTANT toma el valor
inicial declarado. AUX y FLOW se calculan a partir de sus expresiones.
La salida se conserva ante error. mf_dependencies consulta índices de
dependencias directas de AUX y FLOW en orden de declaración. Las expresiones
de DELAY no se ejecutan en H04. Su semántica dinámica corresponde a H06.

Para consultar flujos y calcular balances, seleccionar los valores FLOW
del resultado en el orden de mf_balance_flow_id y usar mf_balance_evaluate.
Un flujo no firmado negativo se rechaza en el balance.

## Límites

Se mantiene validación dimensional manual. No se implementan potencias,
funciones generales, ecuaciones diferenciales con retardo exacto ni generación
causal. El recorrido recursivo no expone una lista topológica persistente.
La API y ABI siguen experimentales.

## Pruebas

model_contract, balance_contract y expression_contract cubren la continuidad,
orden de dependencias, referencias ausentes, ciclos, sintaxis y errores numéricos.
La validación en macOS debe ejecutarse con validar_h04.R.
