# Plataforma autonivelante de un eje

Una bandeja que se mantiene nivelada aunque se incline la base. Un STM32 lee un sensor inercial, calcula el ángulo de la bandeja y mueve un servo para corregirlo, 100 veces por segundo.

## Cómo funciona

```
MPU-6500 --I2C--> ángulo --> filtro --> error --> control --PWM--> SG90
    ^                                                                |
    +------------------------- la bandeja se mueve ------------------+
```

Cada 10 ms el firmware:

1. Lee el acelerómetro y el giroscopio en una sola transacción I2C de 14 bytes.
2. Calcula la inclinación con el acelerómetro: `atan2f(X, Z)`.
3. La combina con el giroscopio en un filtro complementario.
4. Compara el resultado con el ángulo de referencia (0.60°, la bandeja a nivel).
5. Si el error pasa de 1°, ajusta la posición del servo.

## Hardware

| Componente | Uso |
|---|---|
| Nucleo-F446RE | Microcontrolador STM32F446RE |
| Módulo GY-9250/6500 (MPU-6500) | Acelerómetro y giroscopio |
| Servo SG90 | Mueve la bandeja |
| Fuente externa de 5 V | Alimenta el servo |
| Cartón, palito de madera y silicona caliente | Estructura |

### Conexiones

| Desde | Hacia |
|---|---|
| MPU-6500 VCC, NCS | 3.3 V |
| MPU-6500 GND, AD0 | GND |
| MPU-6500 SCL | PB8 (D15) |
| MPU-6500 SDA | PB9 (D14) |
| SG90, señal (naranja) | PA6 (D12), TIM3_CH1 |
| SG90, rojo | +5 V de la fuente externa |
| SG90, marrón | GND de la fuente, unido al GND de la Nucleo |

El servo no se alimenta desde la Nucleo. Las tierras sí van unidas, para que el servo tenga la misma referencia que la señal.

## Decisiones de diseño

### Filtro complementario

Cada sensor falla donde el otro funciona bien:

- **Acelerómetro:** conoce la inclinación real, pero confunde los movimientos bruscos con gravedad. En una prueba con un movimiento rápido saltó de -25.7° a -15.0° y volvió a -18.5° en unas décimas de segundo.
- **Giroscopio:** responde suave, pero al integrarlo acumula error. Con la bandeja quieta se corrió unos 0.25° por segundo.

El filtro usa el giroscopio a corto plazo y el acelerómetro para corregir la deriva:

```
predicho = angulo - gyro_y * dt
angulo   = 0.98 * predicho + 0.02 * angulo_acelerometro
```

### Calibración del giroscopio

Al arrancar se promedian 500 lecturas con la bandeja quieta y ese sesgo se resta de las siguientes. Promedios medidos con el sensor en reposo, en cuentas crudas (131 cuentas = 1 °/s):

| Eje | Sin calibrar | Calibrado |
|---|---|---|
| X | 790 | -4.8 |
| Y | 229 | -0.3 |
| Z | -71 | -4.5 |

### Control incremental

El sensor va montado sobre la bandeja, así que mide el resultado de lo que hace el servo. Por eso el control no calcula una posición a partir del error, sino que ajusta la posición actual poco a poco:

```
servo = servo + K * error
```

Cuando el error desaparece, el servo se queda donde está y la bandeja sigue nivelada.

| K | Resultado |
|---|---|
| 0.02 | Estable, pero lento |
| 0.063 | Valor elegido: rápido y estable |

Una zona muerta de 1° evita que el servo corrija errores más pequeños que lo que el mecanismo puede resolver.

### PWM por hardware

El pulso del servo lo genera TIM3 sin ocupar el procesador: 50 Hz, con ancho de 1.0 a 2.0 ms y resolución de 2 µs (prescaler 31, periodo 9999, reloj de 16 MHz).

### Ritmo fijo

El ciclo se controla con `HAL_GetTick()` en lugar de `HAL_Delay()`. El filtro integra velocidad por tiempo, así que necesita que el tiempo entre lecturas sea constante.

## Manejo de fallas

- Al arrancar se verifica la identidad del sensor (`WHO_AM_I = 0x70`) y que no esté en modo de reposo.
- Si falla el inicio o la calibración, el programa se detiene, reporta el código de error por UART, parpadea el LED de la placa y no mueve el servo.
- La posición del servo está limitada tanto en el control como en la función que genera el pulso.

## Problemas encontrados

- **El sensor no respondía (`HAL_BUSY`).** Después de revisar el código y medir las líneas del bus, la causa era un cable dañado: al sensor no le llegaban los 3.3 V.
- **El servo se iba al tope.** En la primera prueba a lazo cerrado, la bandeja terminó en 45.5° con el servo en 0. El signo del control estaba invertido y la corrección aumentaba el error.
- **Los cables frenaban la bandeja.** Salían por un lado del sensor y se tensaban al girar. Se cambió la ruta para que pasen cerca del eje.

## Compilar y ejecutar

1. Importar el proyecto en STM32CubeIDE.
2. Activar *Use float with printf from newlib-nano* en *Properties > C/C++ Build > Settings > MCU Settings*.
3. Compilar y cargar en la Nucleo.
4. Dejar la bandeja quieta unos 6 segundos mientras se calibra.
5. Ver la salida a 115200 baudios. Las columnas son el ángulo filtrado y la posición del servo:

```
picocom -b 115200 /dev/ttyACM0
```

## Limitaciones y siguientes pasos

- Nivela un solo eje. El siguiente paso es agregar el segundo servo.
- El mecanismo tiene algo de juego en el pivote, y el SG90 no responde a cambios muy pequeños.
- Falta descartar lecturas inválidas, como las que llegan en cero si el sensor se reinicia.

## Autor

Juan Aranda. El firmware lo escribí yo, con Claude (Anthropic) como guía para los conceptos y la revisión del código. Este README lo redactó Claude a partir de mis datos y pruebas.
