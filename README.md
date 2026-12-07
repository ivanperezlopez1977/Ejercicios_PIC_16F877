# PIC16F877A en la placa BK300

Ejercicios de aprendizaje de programación de microcontroladores PIC en C.

## Entorno

| Elemento | Detalle |
|---|---|
| Microcontrolador | PIC16F877A (DIP-40) |
| Placa | BK300 PIC Development Board |
| Cristal | 4 MHz → **usar `FOSC = HS`** (con XT no arranca) |
| IDE | MPLAB X |
| Compilador | XC8 |
| Programador | PICkit 2 + adaptador ZIF |
| Software de grabación | PICkit 2 Programmer v2.61 (MPLAB X ya no es compatible con el PICkit 2) |

## Flujo de trabajo

1. MPLAB X → **Clean and Build** → `dist/default/production/*.hex`
2. PICkit 2 Programmer → **File → Import Hex** (siempre otra vez: no recarga solo)
3. VDD a **5,0 V** → **Write** → **Verify**
4. Pasar el PIC a la BK300 con la placa apagada (muesca hacia la palanca del ZIF)
5. Encender o pulsar RESET

> Atajo: **Auto Import Hex + Write Device** graba automáticamente cada vez que se recompila.

## Mapa de pines de la BK300

| Periférico | Pines | Notas |
|---|---|---|
| Bus de datos compartido | RD0–RD7 | LEDs, segmentos y dígitos |
| Habilitar salidas de los latches | RA3 | 0 = activas |
| Latch de los 8 LEDs (U5) | RC5 | LE |
| Latch de segmentos (U2) | RC3 | LE. RD0 = a … RD6 = g, RD7 = punto |
| Latch de dígitos (U3) | RC4 | LE. RD4 = derecha … RD7 = izquierda. RD0–RD3 van al motor paso a paso |
| Pulsadores K17–K20 | RB0–RB3 | Pull-up: 1 suelto, 0 pulsado |
| Teclado 4×4 | RB0–RB7 | |
| Potenciómetro VR1 | RA0 / AN0 | |
| LED PWM (LED10) | RC2 / CCP1 | Se ve encendido aunque no haya PIC |
| DS18B20 (U10) | RA1 | Zócalo vacío: el sensor no viene incluido |

**Display de 7 segmentos: ánodo común.** Un segmento se enciende con un 0 y un dígito se activa con un 1.

## Ejercicios

| # | Ejercicio | Conceptos |
|---|---|---|
| 01 | [Coche fantástico](01_CocheFantastico/README.md) | Salidas, latches, desplazamiento de bits |
| 02 | [Velocidad con K17](02_VelocidadK17/README.md) | Entradas, detección de flanco, retardos variables |
| 03 | [Contador 0–9 en un dígito](03_Contador7Seg/README.md) | Display de 7 segmentos, tablas `const` |
| 04 | [Multiplexado](04_Multiplexado/README.md) | Varios dígitos a la vez |
| 05 | [Contador de segundos](05_ContadorSegundos/README.md) | Separar cifras, temporización sin bloquear |
| 06 | [Voltímetro](06_Voltimetro/README.md) | ADC *(en curso)* |
