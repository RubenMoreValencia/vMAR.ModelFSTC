# Plan de evolución FSTC-02 · 0.2.0 experimental

Base de trabajo H12, API 0.1. La distribución es una candidata local. La aprobación final y la publicación corresponden al propietario.

| Hito | Alcance | Evidencia de esta entrega |
|---|---|---|
| H00 | Revisar base H12 y contratos | Archivos principales contrastados con main de GitHub |
| H01 | Funciones reales y dominio | test_h02, pruebas de expresión H12 |
| H02 | Dependencias y signos locales | test_h02, test_causal |
| H03 | Diagnóstico de importación y validación | test_h02, test_import |
| H04 | Sesión e integración con vMAR | test_h02_vmar, test_vmar |
| H05 | Binding Python y parámetros por sesión | test_h02_python, test_python |
| H06 | Perfil visual DOT y Mermaid | test_h02, test_h02_python y renderizado DOT |
| H07 | Caso Friberg de cinco estados y XMILE | test_h02, test_xmile |
| H08 | Contraste espectral con NumAlg | test_h02_spectral |
| H09 | Regresión y distribución | pruebas directas y sanitizadores parciales; CMake/R pendientes de ejecución local |

## Criterios

Se mantienen las funciones de la API 0.1 y el esquema JSON 0.1. La API 0.x sigue siendo experimental. La integración reutiliza el núcleo vMAR 0.2.0. NumAlg 1.3.0 se utiliza como proveedor opcional de pruebas espectrales. La derivación de Jacobiano del test espectral usa diferencias centrales sobre el campo nativo y el espectro se calcula con NumAlg.

La evaluación de dominio sucede al ejecutar el campo. Las expresiones se validan sintácticamente al compilar. El diagnóstico JSON informa la entidad cuando puede identificarla y la posición del lector en errores sintácticos. La ubicación exacta de cada token de expresión y el tiempo de fallo del integrador quedan pendientes para una ampliación posterior.

## Aceptación

Ejecutar CMake Release y sanitizadores en el equipo del propietario, además de R y Python. Registrar las versiones de los proveedores y revisar los resultados. El candidato conserva las funciones H12 de EQUDIF como opción. El perfil visual no sustituye las pruebas matemáticas ni certifica compatibilidad con todos los renderizadores Mermaid o dialectos XMILE.
