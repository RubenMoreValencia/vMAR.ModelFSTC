# H08 · Vistas y exportación

El modelo compilado constituye la fuente de las vistas. La API exporta JSON, Graphviz DOT y Mermaid mediante flujos FILE administrados por el llamador. Un error de escritura se comunica al llamador y puede dejar un archivo parcial.

La vista Forrester representa stocks, flujos y conexiones de información. La vista causal representa las influencias locales del grafo y conserva la identificación de los retardos. Las polaridades numéricas son locales al punto de evaluación y a las tolerancias utilizadas. No constituyen una demostración de causalidad empírica.

El ejemplo del reservorio genera archivos de referencia en examples/salida_referencia. Los SVG se obtuvieron con Graphviz a partir de DOT. El motor C genera las representaciones textuales. La disposición gráfica depende del renderizador.

JSON es una salida experimental de intercambio. H08 no implementa importación ni conformidad XMILE. La identidad del modelo y del grafo suministrado debe corresponder al mismo modelo compilado.

## Validación

Seis contratos independientes cubren modelo, balances, expresiones, causalidad, retardos y exportación. Con vMAR 0.2.0 instalado se añade vmar_integration. El script R ejecuta Release y sanitizadores mediante CMake y CTest. La integración usa el proveedor local y no ejecuta Git.
