# H08 · Cierre de vMAR.ModelFSTC 0.3.0

Candidato de aceptación local. H07 registra 25/25 pruebas SAN en macOS
según la salida del propietario. Los hitos previos se conservan.

## Puertas de aceptación

1. Verificar SHA256SUMS en la carpeta extraída.
2. Configurar Release con vMAR 0.2.0, Python y módulo R habilitados.
3. Ejecutar CTest Release, incluidas las pruebas de bindings.
4. Configurar Debug con ASan y UBSan y vMAR habilitado. Ejecutar CTest.
5. Instalar Release en un prefijo local y compilar y ejecutar el consumidor C.
6. Registrar plataforma, compilador, versiones de proveedores y resultados.

El script validar_fstc03_h08.R ejecuta las puertas 2–5. Requiere CMake,
compilador C23/C2x, Expat, Python 3, R con cabeceras y vMAR instalado.
CMAKE_PREFIX_PATH debe incluir el prefijo de vMAR. Las interfaces Python y R
se prueban en Release para evitar cargar ASan desde intérpretes sin instrumentar.
El proveedor vMAR puede estar sin instrumentar según su instalación.

## Alcance

Se conservan las limitaciones experimentales documentadas para XMILE,
familias, eventos, retardos, visor y casos H07. La aceptación de software
no valida clínicamente los casos ilustrativos ni certifica compatibilidad
XMILE universal. EQUDIF y NumAlg son integraciones opcionales que requieren
sus propios proveedores y pruebas habilitadas. La publicación y la etiqueta
Git corresponden al propietario después de revisar los resultados locales.
