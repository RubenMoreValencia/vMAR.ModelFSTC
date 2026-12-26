# H10 · Adaptadores y consumidores

La sesión C abre el intercambio JSON, valida y compila una copia inmutable. El consumidor consulta dimensiones, estado inicial y campo dinámico. Los vectores externos siguen el orden de entidades. Los estados siguen el orden de stocks y luego etapas de retardo. El consumidor decide el método de integración temporal.

## R y Python

El módulo R .Call utiliza punteros externos con finalizador y cierre explícito. El adaptador Python usa ctypes y administra la sesión mediante un gestor de contexto. Ambos requieren la biblioteca nativa. Las pruebas de intérpretes se ejecutan en Release. El perfil sanitizado prueba la API C sin cargar ASan en los intérpretes.

## C instalado

Se instala una configuración CMake con el objetivo vmar_modelfstc::core. El validador instala el candidato en una carpeta de construcción y compila un consumidor independiente contra ese prefijo.

## EQUDIF opcional

Con vMAR.EQUDIF 0.5.0 se compara el campo del modelo con A*x+B*u en un punto suministrado. El consumidor establece las matrices y la correspondencia de entradas y estados. La comparación local no demuestra equivalencia global. No se realiza conversión automática de modelos no lineales ni integración temporal mediante este adaptador.

## Escenarios

examples/lineal.json y escenarios CSV permiten evaluar tres condiciones de aporte. Los datos son sintéticos y las salidas son derivadas instantáneas. No constituyen una calibración científica.

## Validación

El script R configura vMAR 0.2.0 y habilita EQUDIF cuando encuentra su carpeta fuente local. Se puede omitir con MF_SKIP_EQUDIF=1. Las rutas VMAR_SOURCE, VMAR_PREFIX y VMAR_EQUDIF_SOURCE permiten indicar proveedores. Los scripts no realizan operaciones Git.
