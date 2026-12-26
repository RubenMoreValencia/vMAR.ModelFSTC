# Contratos nuevos

## Expresiones

Se admiten `min(a,b)`, `max(a,b)`, `pow(a,b)`, `exp(a)`, `log(a)`, `sqrt(a)`. El logaritmo es natural. Se rechazan las bases negativas con exponentes no enteros y las potencias de cero con exponente no positivo. Los resultados no finitos devuelven MF_ERR_DOMAIN. El subdesbordamiento finito a cero se acepta. Las fórmulas no incorporan una variable de tiempo implícita.

El grafo causal estima signos locales por diferencias finitas. Las hipótesis declaradas conservan su origen. El signo puede cambiar con el estado o con el dominio de la función.

## Sesión

mf_session_open_ex entrega un diagnóstico por valor. mf_session_open sigue disponible. mf_session_compiled devuelve un puntero prestado que vence al cerrar la sesión. mf_session_entity_index busca índices de entidad por ID. Los índices de entidad y de estado dinámico pueden diferir cuando existen retardos.

mf_dynamic_values evalúa entidades a partir del estado y las entradas. Los estados siguen el orden de stocks y después las etapas de retardo. mf_vmar_integrate utiliza Euler o RK4 con paso fijo, salida por filas y contador de filas completas. El contexto de entradas recibe el tiempo de cada evaluación interna. La función está disponible con MF_WITH_VMAR=ON.

El binding Python admite entradas constantes o funciones de tiempo. with_parameters crea una sesión independiente modificando constantes del JSON. El modelo original conserva sus parámetros. Las entradas no asignadas toman cero en el binding Python.

## Visualización

mf_visual_forrester y mf_visual_causal producen DOT o Mermaid desde la misma estructura. Las opciones controlan valores, unidades, signos, leyenda y una vista compacta que oculta constantes. Los valores deben seguir el orden de entidades y provenir de una evaluación válida.

| Tipo | Color | Forma |
|---|---|---|
| Stock | #DBEAFE | Rectángulo |
| Flujo | #FFEDD5 | Rombo |
| Auxiliar | #DCFCE7 | Elipse DOT, forma redondeada Mermaid |
| Constante | #EDE9FE | Hexágono |
| Entrada | #FEF3C7 | Paralelogramo |
| Retardo | #FCE7F3 | Rectángulo redondeado |

Las líneas continuas en Forrester indican transferencia. Las discontinuas indican dependencia de expresión. El causal incorpora tipo de arista y signo local. DOT colorea las aristas según el signo. Mermaid usa etiquetas y estilos de enlace. El color acompaña a las etiquetas.

## XMILE

El subconjunto experimental acepta las nuevas funciones en expresiones textuales. La prueba de ida y vuelta cubre el caso Friberg autónomo con efecto constante. Las entradas externas, retardos, hipótesis y ciertas conversiones de unidades siguen sujetos a rechazo explícito. El ejemplo con entrada temporal se distribuye en JSON. La interoperabilidad con aplicaciones XMILE de terceros requiere validación adicional.

## Caso científico

El caso usa cinco stocks y seis flujos. Para kc=ktr=k, sin efecto y con estado basal positivo, el polinomio característico es λ(λ+k)^4+γk^5. El primer umbral para γ positivo es aproximadamente 0.5685425. Los escenarios γ=0.5 y γ=0.85 permiten contrastar estabilidad local mediante NumAlg. Son casos sintéticos de verificación matemática y no validaciones clínicas.
