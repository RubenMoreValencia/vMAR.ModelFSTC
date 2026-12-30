# vMAR.ModelFSTC

Biblioteca C23 para construir modelos Forrester y grafos causales a partir de sistemas y ecuaciones declaradas. Incluye balances, auxiliares, constantes, entradas y retardos por etapas. Ofrece intercambio JSON y un subconjunto experimental XMILE.


## Caso experimental ART01 — Control y auditoría de saturación hospitalaria

El [cuaderno Python](examples/notebooks/ART01_Control_Optimo/art01_control_optimo_determinista_auditoria_homeostatica.ipynb) presenta un modelo ilustrativo de dinámica hospitalaria inspirado en Piura. Compara E0 sin control, E1 con protocolo reactivo por umbral y E2 con una política de control parametrizada y optimizada numéricamente.

El modelo declara stocks, flujos, entradas y auxiliares en JSON. ModelFSTC compila el modelo y exporta los diagramas. La integración temporal utiliza vMAR con RK4. El cuaderno llama a vMAR.Opt mediante ctypes para la búsqueda con cotas y diferencias finitas del gradiente, y a vMAR.HomeoFSTC y vMAR.EntroFSTC para indicadores de viabilidad y entropía. Incluye un análisis de sensibilidad tipo Sobol, tablas LaTeX, figuras y diagramas Forrester y causales.

### Ejecución en Kaggle

1. Cree un notebook con Python y habilite Internet para clonar los repositorios públicos.
2. Abra el cuaderno enlazado y ejecute las celdas en orden. La primera reconstruye bibliotecas en /kaggle/working y elimina allí las carpetas vmar_build y vmar_install antes de compilar.
3. Se requieren Git, CMake, compilador C23/C2x, Expat, Graphviz (dot), NumPy, pandas y Matplotlib. Las bibliotecas nativas y sus bindings deben ser compatibles. Revise la salida de compilación y las versiones antes de continuar.
4. La ejecución genera modelo_hospital.json y fuentes de diagramas en salida_fstc/. El ZIP paquete_manuscrito_piura.zip reúne las figuras y tablas solicitadas en /kaggle/working.

### Alcance experimental

Los parámetros y escenarios son ilustrativos. La solución numérica depende de la parametrización, los límites y el criterio de parada del optimizador. Conviene revisar su estado de terminación y contrastar los indicadores con las unidades y el intervalo de muestreo. El análisis de sensibilidad es exploratorio. La aplicación requiere validación independiente antes de cualquier uso clínico o de planificación real.

Los proveedores se clonan desde sus ramas predeterminadas. Para reproducibilidad estricta, registre y fije sus commits y compruebe la compatibilidad de las API. La disponibilidad de dependencias y la ejecución completa en Kaggle deben verificarse en el entorno del usuario.

## Validación local

Se requieren CMake 3.21+, CTest, compilador C23/C2x, Expat, Python 3 y R. La validación completa utiliza vMAR 0.2.0 y, opcionalmente, vMAR.EQUDIF 0.5.0. Configure VMAR_SOURCE, VMAR_PREFIX y VMAR_EQUDIF_SOURCE según las rutas locales. MF_SKIP_EQUDIF=1 omite el adaptador opcional.

Desde RStudio, en esta carpeta, ejecute

```r
source("validar_h12.R")
```

El validador compila Release y SAN, prueba los consumidores, audita la evidencia y crea una distribución local separada. R y Python se prueban en Release. Consulte docs/CIERRE_H12.md y docs/API_ABI.md. La documentación en inglés está en README.en.md.

## Alcance

El banco científico usa casos sintéticos con referencias analíticas. La validación empírica y la interoperabilidad XMILE completa siguen abiertas. La publicación en GitHub y la elección de licencia corresponden al propietario.

## Candidato 0.2.0 · FSTC-02

Funciones matemáticas reales, diagnóstico de apertura, consulta por ID, integración mediante vMAR y exportación visual semántica DOT/Mermaid. El caso sintético de Friberg se encuentra en cases/scientific/friberg_5.json.

Consultar docs/PLAN_FSTC_02.md, docs/CONTRATO_FSTC_02.md y docs/VALIDACION_FSTC_02.md. Los ejemplos visuales están en examples/salida_semantica. La aprobación de la versión y su publicación permanecen bajo control del propietario.

## Desarrollo 0.3.0 · H00 y H01

Esta entrega incorpora exportación HTML interactiva desde C y Python.
Consulte docs/PLAN_FSTC_03.md para el alcance y los hitos pendientes.

Configure CMake y compile con `-DMF_WITH_VMAR=ON -DMF_WITH_PYTHON=ON`
si dispone de vMAR 0.2.0 instalado. Configure MODELFSTC_LIBRARY con la
ruta de la biblioteca compartida y PYTHONPATH con bindings/python.
Ejecute `python3 examples/viewer_demo.py visor.html`.

En RStudio, desde la raíz, ejecute `source("validar_fstc03.R")`.
Este script valida mediante CMake y CTest desde R. Las pruebas del binding
R y de proveedores opcionales requieren su configuración específica.

## Desarrollo 0.3.0 · H02

El perfil JSON de familias indexadas y la API C se documentan en
docs/PLAN_FSTC_03_H02.md. El validador de esta entrega es
`validar_fstc03_h02.R`.
H02 requiere verificación en macOS. H03–H08 permanecen pendientes.


## H03 · Metadatos y balances por familia

La importación del perfil de familias conserva base, dimensiones, etiquetas,
índices desde cero y ordinal en el modelo compilado. Consulte
`mf_compiled_family_at` y `mf_family_balance` en `family.h`.
El balance devuelve derivadas de stocks en orden de declaración. Los caudales
se suministran en el orden global de `mf_balance_flow_id`.
Las cadenas de consulta son prestadas hasta destruir el modelo compilado.

El intercambio JSON escalar existente y el visor conservan su formato.
La exportación JSON escalar aún no preserva los metadatos de familia.
H03 validado en macOS según las salidas Release y SAN del propietario.
Ejecute `validar_fstc03_h03.R` desde la raíz.


## H04 · Eventos discretos programados

`events.h` define eventos de asignación o incremento de stocks y cambio
persistente de entradas. Las muestras en el instante del evento contienen
el estado posterior. Los empates se procesan en el orden declarado.
El adaptador vMAR divide los pasos en los instantes programados.
Python ofrece `Model.integrate_events(times, events)` con vMAR habilitado.

Ejecute `validar_fstc03_h04.R` en la raíz. H04 validado en macOS según las salidas del propietario.
Consulte `docs/FSTC03_H04.md` para el alcance y los límites.

## H05 · Retardo fijo de transporte

`pipeline.h` implementa historia escalar con prehistoria constante e
interpolación lineal. Con vMAR habilitado, `pipeline_vmar.h` integra un
canal de transporte hacia una entrada del modelo. Python expone
`Model.integrate_pipeline`. Consulte `docs/FSTC03_H05.md`.

Ejecute `validar_fstc03_h05.R` desde la raíz. H05 validado en macOS según las salidas del propietario.

## H06 · Intercambio XMILE

La API `mf_import_xmile_ex` y `mf_export_xmile_ex` permiten intercambiar
configuración temporal Euler/RK4 junto al modelo XMILE compatible.
Se admite lectura de dt recíproco. Consulte `docs/FSTC03_H06.md`.

Ejecute `validar_fstc03_h06.R` desde la raíz. H06 validado en macOS según las salidas del propietario.

## H07 · Casos científicos y procedencia

Casos ilustrativos de cadena de frescos y balance de volúmenes renales en
`cases/h07`. La procedencia y los límites figuran en `procedencia.json` y
`docs/FSTC03_H07.md`. La cadena incluye prueba analítica de cinco etapas
con vMAR. Ejecute `validar_fstc03_h07.R` desde la raíz.
Validación macOS pendiente.

## H08 · Cierre candidato

Consultar docs/FSTC03_H08.md y validar con validar_fstc03_h08.R.

