# H11 · Banco científico sintético

Se incorporan cuatro modelos JSON reproducibles. Las unidades son ilustrativas y el tiempo se expresa en días.

| Caso | Estado | Ecuación de referencia | Supuestos |
|---|---|---|---|
| Reservorio | V en m³ | V' = 3 − 0.2 V | Aporte constante de 3 m³/d, descarga proporcional, sin capacidad máxima |
| Contaminante | M en kg | M' = 1.5 − 0.05 M | Carga constante de 1.5 kg/d, degradación de primer orden |
| Salud SIS | I en personas | I' = 0.3 I (100 − I)/100 − 0.1 I | Población cerrada de 100, mezcla homogénea, parámetros constantes |
| Capital | K en soles | K' = 2 − 0.08 K | Inversión constante de 2 soles/d, depreciación proporcional |

Todos parten de x(0)=10. Los valores son sintéticos y no representan observaciones de una población, cuenca o empresa.

## Contratos

Se comprueban la incidencia de entrada y salida y la polaridad local de la salida respecto al stock. Se compara el campo con la ecuación de referencia y la sensibilidad local por diferencias centrales con su derivada analítica. La sensibilidad se evalúa en x=10 y no constituye un análisis global.

El banco integra mediante RK4 de paso 0.05 hasta t=5 y compara con la solución analítica. La tolerancia absoluta del estado es 1e-6. Se comprueba no negatividad durante el recorrido y, para SIS, el límite superior de 100. La integración pertenece al banco de pruebas.

El CSV scientific_bank.csv se escribe en cada carpeta de construcción. Incluye derivada inicial, sensibilidad, estado final, referencia y error absoluto. La prueba CTest scientific_bank falla si se incumple un contrato.

## Límites

Los casos verifican consistencia matemática y numérica bajo los supuestos indicados. No se han calibrado parámetros con datos reales ni se ha validado causalidad empírica. Para investigación aplicada se requieren datos, unidades verificadas, análisis de incertidumbre y evaluación externa. El caso de capital no incluye restricciones financieras ni decisiones endógenas.
