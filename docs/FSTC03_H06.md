# H06 — Intercambio XMILE

## Alcance
Se amplía el subconjunto XMILE 1.0 con lectura y escritura de sim_specs.
Se reconocen Euler y RK4, unidades temporales y dt directo o recíproco.
El exportador escribe dt directo. Las API previas siguen disponibles.
La cabecera básica puede leerse y se descarta al exportar.

## Contrato
mf_import_xmile_ex devuelve las especificaciones temporales por separado.
present=0 indica ausencia. mf_export_xmile_ex acepta estas especificaciones
de forma opcional. Las configura el consumidor al integrar.
El modelo conserva niveles, flujos, auxiliares y constantes compatibles.
Se rechazan configuraciones incompletas o métodos desconocidos.

## Pruebas
examples/xmile_h06.stmx incluye cabecera, especificaciones temporales
y dt recíproco. xmile_specs_contract verifica importación, exportación,
reimportación, balance dinámico y rechazo de configuraciones inválidas.
Los contratos C previos y la prueba nueva ASan/UBSan se ejecutaron
directamente en Linux. Pendiente validar Release y SAN en macOS.

## Límites
Continúa siendo un subconjunto experimental. Entradas externas,
retardos, eventos, arreglos, factores de conversión y ciertas expresiones
no se intercambian de forma completa. La exportación rechaza estructuras
no soportadas según el contrato existente. No se ha certificado compatibilidad
con aplicaciones externas ni conformidad completa con el esquema XMILE.
