# FSTC-H07 · Integración con vMAR

H06 fue reportado con 5/5 pruebas Release y 5/5 con sanitizadores en macOS.
El adaptador H07 entrega el campo aumentado de ModelFSTC a vmar_step.
El integrador permanece en vMAR.

## Contrato

vmar_adapter.h declara contexto, proveedor de entradas, callback, consulta de
workspace y paso Euler/RK4. El modelo compilado debe vivir más que el contexto.
Un contexto no se comparte entre ejecuciones simultáneas. El proveedor recibe
el tiempo de cada evaluación, incluidas las etapas internas de RK4.
Los errores del campo se propagan al llamador. El workspace pertenece al llamador
y debe cumplir las restricciones de vmar_step.

## Proveedor

La integración real requiere vMAR 0.2.0 con vmar::core y la API pública
vmar_step y vmar_workspace_required. MF_WITH_VMAR=ON activa el adaptador.
La compilación independiente H02–H06 sigue disponible con la opción apagada.

El ejecutor R usa el proveedor local ../../vMAR por defecto y construye fuera
de su árbol fuente. Puede indicarse VMAR_SOURCE o un prefijo instalado con
VMAR_PREFIX. Si se usa un prefijo único, la prueba con sanitizadores instrumenta
ModelFSTC y el adaptador, pero no garantiza instrumentación del proveedor.
No se clona, actualiza ni publica ningún repositorio.

## Prueba

vmar_integration evalúa dX/dt=t-X con Euler y RK4, compara con la solución
analítica, comprueba errores de entrada y workspace. Se conservan cinco contratos
anteriores. La integración real requiere 6/6 pruebas por perfil.
