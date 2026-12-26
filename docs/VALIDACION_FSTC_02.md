# Validación local

## RStudio

Abrir la raíz de vMAR.ModelFSTC como directorio de trabajo. Se requieren CMake, compilador C23/C2x, Expat, R, Python 3 y los repositorios hermanos vMAR y vMAR.NumAlg.

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.ModelFSTC")
source("validar_fstc02.R")
```

Si los proveedores están en otra ubicación, configurar VMAR_SOURCE y NUMALG_SOURCE con sus rutas antes de ejecutar. El script instala los proveedores en un prefijo dentro de build-fstc02-r, compila y ejecuta CTest en Release y con ASan/UBSan. Las pruebas de R y Python se ejecutan en Release. CMake y RStudio requieren validación en el equipo del propietario.

## Lion C

Desde la raíz del proyecto

```sh
VMAR_SOURCE="/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR" \
  sh scripts/validar_fstc02.sh
```

Este recorrido directo prueba los contratos C y Python, incluida la integración vMAR. La prueba espectral requiere el proveedor NumAlg y se ejecuta mediante CMake/RStudio.

## Consumidor Python

Después de compilar con MF_WITH_VMAR=ON, configurar MODELFSTC_LIBRARY con la ruta de la biblioteca compartida y PYTHONPATH con bindings/python.

```python
from modelfstc import Model

with Model("examples/friberg_entrada.json") as modelo:
    modelo.set_input("Edrug", lambda t: 0.4 if 0 <= t < 2 else 0.0)
    with modelo.with_parameters(Gamma=0.85) as escenario:
        trayectoria = escenario.integrate(0, 0.01, 4000, method="rk4")
        tiempo, estado = trayectoria[1300]
        escenario.visual("forrester.dot", "forrester", "dot",
                         state=estado, time=tiempo)
        escenario.visual("causal.mmd", "causal", "mmd",
                         state=estado, time=tiempo)
```

El ejemplo utiliza una señal sintética y sus parámetros no representan recomendaciones clínicas.
