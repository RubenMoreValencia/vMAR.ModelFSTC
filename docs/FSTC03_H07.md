# H07 — Casos y procedencia

## Cadena de frescos
Referencia conceptual Esteso, Alemany, Ottati y Ortiz (2023),
System dynamics model for improving the robustness of a fresh agri-food
supply chain to disruptions. Operational Research 23, 28.
DOI 10.1007/s12351-023-00769-7.
El artículo estudia cinco etapas y perturbaciones de oferta, demanda,
transporte y operabilidad. La adaptación H07 es una cascada lineal
ilustrativa con entrada, transferencia, venta y merma proporcional.
Los parámetros son sintéticos y no se estimaron del artículo.

Con k=0.8/d, w=0.02/d, u=100 kg/d y estado inicial cero,
x1'=u-(k+w)x1 y xi'=k*x(i-1)-(k+w)xi.
El balance total es u-k*x5-w*sum(xi). La solución analítica de la cascada
se compara con RK4 de vMAR a t=5. También se prueban balances con entrada cero.

## Balance renal ilustrativo
Referencia conceptual Mathematical Modeling of Renal Hemodynamics in
Physiology and Pathophysiology (2015), DOI 10.1016/j.mbs.2015.02.016.
El ejemplo usa dos volúmenes y transferencia lineal sintética. Es una
demostración de balance y no implementa TGF ni autorregulación renal.
Las unidades temporales son didácticas. No hay uso clínico.

## Salud
Se conserva el caso sintético Friberg de cinco compartimentos y sus
contratos H02. La procedencia y los límites están en los archivos previos.

## Alcance de la evidencia
Se verifican ecuaciones implementadas, balances y solución analítica
de la cascada. No se han reproducido los resultados empíricos de los
artículos. H07 requiere validación macOS Release/SAN.
