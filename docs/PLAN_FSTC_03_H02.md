# H02 · Dimensiones y expansión escalar

El perfil experimental vmar.modelfstc.family/0.1 permite declarar hasta cuatro
dimensiones compartidas. Cada entidad declara indexed=true o false. Las
etiquetas son identificadores ASCII con letras iniciales y sin doble
subrayado ni subrayado inicial/final. El producto cartesiano tiene un límite
de 4096 elementos. La última dimensión varía más rápido.

Una referencia {Inventario} se expande a Inventario__Uva__Piura según
la coordenada. Los identificadores sin llaves conservan su significado
escalar. Los extremos de flujo admiten una referencia con llaves o un
identificador escalar. Los flujos del perfil usan factores 1 y no son
firmados. El perfil no incluye retardos, matrices iniciales ni expresiones
vectoriales generales. Los datos iniciales se difunden a cada elemento.

La API C mf_family_expand emite identificador, expresión, coordenadas y
ordinal mediante callback. Las cadenas son prestadas durante la llamada.
Si el callback falla, el consumidor administra las emisiones previas.
La importación JSON construye un modelo independiente y lo descarta si falla.

La sesión y el integrador reciben el modelo escalar expandido. Los IDs
conservan las etiquetas. El agrupamiento original y las dimensiones aún
no se conservan como metadatos del modelo compilado. H03 deberá definir
esa trazabilidad y la exportación agrupada. Una exportación XMILE actual
del modelo expandido no recupera las dimensiones originales.

Ejemplo en examples/familias_h02.json. Pruebas family_contract y
family_json_contract verifican orden, expansión, referencias, balances
escalares y errores. Los hitos H03–H08 permanecen abiertos.
