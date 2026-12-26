# vMAR.ModelFSTC

Biblioteca C23 para construir modelos Forrester y grafos causales a partir de sistemas y ecuaciones declaradas. Incluye balances, auxiliares, constantes, entradas y retardos por etapas. Ofrece intercambio JSON y un subconjunto experimental XMILE.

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
