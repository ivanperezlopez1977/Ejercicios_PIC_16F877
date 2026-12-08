<div align="center">

# 🔌 PIC16F877A · Ejercicios con la placa BK300

**Aprendiendo a programar microcontroladores PIC en C, paso a paso.**

![MCU](https://img.shields.io/badge/MCU-PIC16F877A-E21B1B?style=for-the-badge&logo=microchip&logoColor=white)
![Placa](https://img.shields.io/badge/Placa-BK300-1f6feb?style=for-the-badge)
![Lenguaje](https://img.shields.io/badge/Lenguaje-C-A8B9CC?style=for-the-badge&logo=c&logoColor=black)
![Compilador](https://img.shields.io/badge/Compilador-XC8-555555?style=for-the-badge)
![IDE](https://img.shields.io/badge/IDE-MPLAB%20X-555555?style=for-the-badge)

</div>

---

## 📚 Ejercicios

| # | Ejercicio | Proyecto MPLAB X | Conceptos | Estado |
|:-:|---|---|---|:-:|
| 01 | [Coche fantástico](01_CocheFantastico/) | `CocheFantastico.X` | Salidas, latches, desplazamiento de bits | ✅ |
| 02 | [Coche fantástico con velocidad (K17)](02_CocheFantasticoVelocidad/) | `CocheFantasticoVelocidad.X` | Entradas, detección de flanco, retardos variables | ✅ |
| 03 | [Contador 0–9 en un dígito](03_Display7SegContador/) | `Display7SegContador.X` | Display de 7 segmentos, tablas `const` | ✅ |
| 04 | [Multiplexado de 4 dígitos](04_Display7SegMultiplexado/) | `Display7SegMultiplexado.X` | Multiplexado, persistencia de la visión, *ghosting* | ✅ |
| 05 | [Contador de segundos 0000–9999](05_ContadorSegundos/) | `ContadorSegundos.X` | Separar cifras, temporización sin bloquear | ✅ |
| 06 | [Voltímetro](06_Voltimetro/) | — | ADC de 10 bits | 🚧 |

Cada carpeta tiene su propio `README.md` con lo que se aprende, el hardware que usa y los problemas que fueron saliendo.

## 🗂️ Estructura

```
Ejercicios/
├── 01_CocheFantastico/
│   ├── CocheFantastico.X/        ← proyecto MPLAB X
│   │   ├── main.c
│   │   ├── Makefile
│   │   └── nbproject/
│   └── README.md                 ← explicación del ejercicio
├── 02_CocheFantasticoVelocidad/
├── 03_Display7SegContador/
├── 04_Display7SegMultiplexado/
├── 05_ContadorSegundos/
├── 06_Voltimetro/
└── README.md
```

## 🧰 Entorno

| Elemento | Detalle |
|---|---|
| Microcontrolador | PIC16F877A (DIP-40) |
| Placa | BK300 PIC Development Board |
| Cristal | 4 MHz → **usar `FOSC = HS`** (con XT no arranca) |
| IDE | MPLAB X |
| Compilador | XC8 |
| Programador | PICkit 2 + adaptador ZIF |
| Software de grabación | PICkit 2 Programmer v2.61 (MPLAB X ya no es compatible con el PICkit 2) |

## 🔁 Flujo de trabajo

1. **MPLAB X** → *File → Open Project* → la carpeta `*.X` del ejercicio.
2. **Clean and Build** → genera `dist/default/production/*.hex`.
3. **PICkit 2 Programmer** → *File → Import Hex* (siempre otra vez: no recarga solo).
4. VDD a **5,0 V** → **Write** → **Verify**.
5. Pasar el PIC a la BK300 **con la placa apagada** (muesca hacia la palanca del ZIF).
6. Encender o pulsar **RESET**.

> [!TIP]
> **Auto Import Hex + Write Device** graba automáticamente cada vez que se recompila.

## 📌 Mapa de pines de la BK300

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

> [!IMPORTANT]
> **Display de 7 segmentos de ánodo común:** un segmento se enciende con un **0** y un dígito se activa con un **1**.

## 📝 Notas

- Los fuentes están en **UTF-8**. Si MPLAB X muestra caracteres raros: *Project Properties → General → Encoding → UTF-8*.
- Los archivos generados (`build/`, `dist/`, `nbproject/private/`, `nbproject/Makefile-*.mk`) no se suben a git: MPLAB X los regenera al abrir y compilar el proyecto.
