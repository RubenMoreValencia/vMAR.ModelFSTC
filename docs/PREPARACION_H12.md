# Verificación durante la preparación

En Linux se ejecutaron los 11 contratos C del recorrido directo en modo optimizado y con ASan/UBSan. En la ejecución de preparación se desactivó la detección de fugas mediante ASAN_OPTIONS=detect_leaks=0. Por tanto, esa ejecución no acredita ausencia de fugas.

También se compilaron y ejecutaron directamente test_vmar y test_equdif con las fuentes de las copias proporcionadas de vMAR y EQUDIF. Esto no acredita identidad con las fuentes instaladas en el equipo del propietario.

CMake, R .Call, instalación y pruebas completas de Python se validan mediante validar_h12.R en el equipo del propietario. La verificación de preparación no sustituye la ejecución local.
