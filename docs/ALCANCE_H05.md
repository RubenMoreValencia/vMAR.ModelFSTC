# FSTC-H05 · Grafo y polaridades locales

H04 fue reportado por el investigador con 3/3 pruebas Release y 3/3 con
sanitizadores en macOS. El candidato acumula H02–H05.

## Construcción

mf_causal_graph_create evalúa el modelo en un punto suministrado y crea nodos
en el orden de declaración. Las aristas de expresión corresponden a dependencias
directas. Se estiman pendientes laterales mediante perturbaciones relativas de
cada variable, manteniendo fijos los demás valores directos. Las aristas de
balance llevan signo según el extremo del flujo. Las hipótesis declaradas
se conservan como un tipo de arista separado.

Las pendientes son aproximaciones numéricas locales. El usuario proporciona
paso relativo y tolerancia absoluta de pendiente. Si ambas pendientes son
pequeñas se marca signo localmente nulo. Una discrepancia superior a la
tolerancia más el 5 % de la magnitud mayor, o signos incompatibles, produce
una marca condicional. Un fallo de evaluación lateral deja signo desconocido.
La clasificación depende del punto, escala y paso. No acredita causalidad
empírica ni un signo global. En discontinuidades puede requerirse revisión.

## Bucles

mf_causal_cycles enumera ciclos simples de aristas derivadas, excluyendo
hipótesis y signos localmente nulos. Un producto positivo identifica un bucle
reforzador local y uno negativo un bucle equilibrador local. Signos desconocidos
o condicionales impiden clasificar el producto de forma concluyente.
La búsqueda tiene límites de longitud, ciclos y visitas. El indicador truncated
advierte que la exploración pudo quedar incompleta. El visitante recibe índices
de nodos sin repetir el nodo inicial al final.

## Alcance

La representación conserva identificadores, tipo de arista, signo, pendientes
cuando existen y texto de evidencia. El grafo posee sus datos y puede sobrevivir
al modelo compilado. Las vistas gráficas y exportaciones corresponden a H08.
Los retardos dinámicos se incorporarán en H06. La API es experimental.

## Pruebas

causal_contract comprueba un bucle equilibrador, hipótesis separadas,
una función por regiones y límites de búsqueda. Se conservan los contratos
anteriores. Validar con Release y sanitizadores en macOS.
