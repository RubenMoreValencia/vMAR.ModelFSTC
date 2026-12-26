# API y ABI

La API C se declara en include/vmar_modelfstc. model.h contiene construcción, compilación y balances. causal.h expone grafos y ciclos. delay.h define estados y campo dinámico. export.h, import.h y xmile.h cubren intercambio. session.h ofrece una sesión opaca para consumidores. Los adaptadores vMAR y EQUDIF requieren sus opciones de compilación.

Los objetos creados se liberan con la función destroy o close correspondiente. Los punteros de consulta son prestados. Los buffers de salida pertenecen al llamador y sus capacidades se expresan en elementos. La sesión contiene una copia compilada.

La versión 0.1.0 mantiene ABI experimental 0.x. No se garantiza compatibilidad binaria entre revisiones. R y Python usan sesiones de la biblioteca compartida. El adaptador EQUDIF compara campos lineales en puntos suministrados. XMILE cubre un subconjunto experimental.
