# H12 · Expediente de cierre local

## Puertas de aceptación

| Puerta | Evidencia y alcance |
|---|---|
| G0 | docs/PROVIDERS_OBSERVED.json registra HEAD consultados en línea. El validador calcula huellas de fuentes locales y versiones declaradas. La equivalencia entre esas fuentes y un commit remoto sigue pendiente de verificación del propietario. |
| G1 | CTest comprueba identificadores, referencias, balances, errores numéricos y contratos negativos. Las unidades son etiquetas y los factores de conversión son declarados. El análisis dimensional automático completo sigue pendiente. |
| G2 | Oráculos analíticos, sensibilidad local, banco sintético y convergencia RK4. La prueba de convergencia contrasta tres pasos temporales en un reservorio lineal. |
| G3 | Release y ASan/UBSan, consumidor C instalado, R .Call y Python en Release, vMAR y EQUDIF cuando se habilita. Cada ejecución acredita su propia plataforma. |
| G4 | SHA-256, versiones, límites, resultados CSV y resumen de aceptación local. La distribución se crea únicamente después de pasar los contratos requeridos. |

## Ejecución

Desde RStudio, en la raíz de este paquete, ejecute source("validar_h12.R"). El script usa los mismos proveedores locales del flujo H11. Puede definir VMAR_SOURCE, VMAR_PREFIX y VMAR_EQUDIF_SOURCE. MF_SKIP_EQUDIF=1 omite el adaptador opcional.

La ejecución escribe logs en evidence/H12/R_*. Tras las pruebas genera build-h12-distribution/<ejecución>/vMAR.ModelFSTC. Esta carpeta contiene el código completo, documentación, RELEASE_ID.json, sumas y acceptance/H12 con resumen y CSV. La carpeta de distribución excluye compilaciones y logs locales. Un error detiene el proceso. La aprobación formal y publicación siguen a cargo del propietario.

En Linux se puede ejecutar bash scripts/validar_linux.sh. Para sanitizadores use MF_SANITIZE=1. Este recorrido directo comprueba el núcleo con un compilador y Expat. La validación completa con proveedores, CMake e intérpretes requiere el validador R.

## Límites y uso científico

El banco usa casos sintéticos. La consistencia numérica no acredita causalidad empírica ni validez externa. Las polaridades se estiman localmente. La lectura XMILE cubre un subconjunto experimental y no ha sido certificada por aplicaciones externas. Los retardos son aproximaciones por etapas. La comparación EQUDIF es local para campos lineales suministrados. La ABI 0.x es experimental.

Las referencias remotas se consultaron en línea en modo lectura. Un SHA remoto y una huella local de archivos tienen significados distintos. La procedencia de proveedores compilados desde un prefijo instalado requiere evidencia adicional. La licencia del proyecto debe decidirla el propietario. Véase LICENSE_STATUS.md.
