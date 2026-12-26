# H09 · Intercambio estructurado

## JSON

La API mf_import_json reconstruye un modelo a partir de vmar.modelfstc.exchange/0.1. La exportación incluye ahora hypotheses para conservar las hipótesis declaradas incluso cuando no se proporciona un grafo causal. Para documentos H08 sin ese campo se recuperan las aristas identificadas como hipótesis. Las demás aristas se consideran resultados derivados y se regeneran con las condiciones de evaluación elegidas por el consumidor.

Se validan sintaxis, claves duplicadas, referencias y contrato del modelo. El límite de lectura es 1 MiB, con profundidad máxima 32 y 65536 nodos. La API deja la salida NULL ante error. El llamador administra el archivo.

## XMILE

Se implementa un subconjunto experimental de XMILE 1.0 con stock, flow y aux, ecuaciones aritméticas, unidades textuales e inflow/outflow. Los aux numéricos se interpretan como constantes. Se admiten iniciales numéricas de stocks. La lectura exige la estructura y el espacio de nombres del subconjunto implementado. No se aceptan DTD, entidades externas, vistas, módulos, arreglos ni otras extensiones.

El exportador rechaza retardos, entradas externas, hipótesis, flujos con signo, factores de conversión distintos de uno y expresiones fuera del subconjunto. También rechaza auxiliares formadas solo por literales numéricos y operadores de signo. Los identificadores deben ser ASCII y tener forma de identificador C. Las etiquetas y la procedencia no se conservan en XMILE y metadata_loss informa esa pérdida. JSON es la vía de conservación del modelo completo.

La lectura usa Expat. El límite es 1 MiB, 1024 variables y textos de hasta 8191 bytes. La validación cubre XML bien formado, espacio de nombres, estructura admitida y referencias. Las pruebas comparan evaluaciones y derivadas tras la ida y vuelta. No se acredita conformidad XMILE completa ni interoperabilidad con aplicaciones externas.

Referencia primaria consultada: OASIS, XML Interchange Language for System Dynamics (XMILE) Version 1.0, secciones 2, 3.1 y 4.2.
https://docs.oasis-open.org/xmile/xmile/v1.0/os/xmile-v1.0-os.html
