# H03 — Metadatos y balances por familia

## Alcance
Se preservan las coordenadas declaradas en el perfil JSON de familias.
La última dimensión varía más rápido. Los índices empiezan en cero.
Las etiquetas y nombres quedan disponibles tras destruir el modelo editable,
hasta destruir el compilado. Los escalares no tienen familia.

## Contrato
`mf_compiled_family_at` entrega una vista prestada.
`mf_family_balance` selecciona niveles por base y calcula sus derivadas
con la incidencia y las tasas globales de flujo. El resultado sigue el orden
de declaración. Con salida NULL y capacidad cero consulta el tamaño.
La capacidad insuficiente no modifica el vector de salida.

## Verificación
`family_metadata_contract` comprueba cuatro coordenadas, etiquetas,
vida útil, ausencia de familia en escalares, tamaños y balances.
Se mantienen los contratos previos. El ensayo directo C y ASan/UBSan del
nuevo contrato se ejecutaron en Linux con GCC. Se requiere validar en macOS.

## Límites
No se modifican los perfiles XML/XMILE ni el JSON escalar. La exportación
escalar no conserva la estructura de familias. Las consultas se exponen
en C; la interfaz Python para metadatos queda pendiente. H03 no implementa
eventos ni retardos fijos.
