# H08 · Comprobación preliminar Linux

GCC con -std=c2x, -Wall, -Wextra, -Werror y -pedantic.
Compilación directa de ModelFSTC con el código fuente local de vMAR.
25 ejecutables C aprobados con ASan y UBSan, con detección de fugas
desactivada. 25 ejecutables C y cinco pruebas Python aprobados sin ASan.
También se compiló la biblioteca sin el adaptador vMAR.

Esta ejecución no valida CMake, R, macOS, NumAlg ni EQUDIF.
La aceptación de plataforma queda pendiente del script H08 del propietario.
