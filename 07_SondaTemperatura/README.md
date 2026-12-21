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

## Estructura del repositorio

```
pic-bk300/
├── .gitignore
├── README.md                  ← este archivo
├── 01_CocheFantastico/
│   ├── README.md              ← resumen del ejercicio
│   ├── main.c                 ← código comentado
│   └── 01_CocheFantastico.X/  ← proyecto MPLAB X (lo creas tú)
├── 02_VelocidadK17/
└── ...
```

### Crear el proyecto de MPLAB X de cada ejercicio

1. **File → New Project → Microchip Embedded → Application Project(s)**
2. Device **PIC16F877A**, Tool *Simulator*, Compiler **XC8**
3. **Project Location:** la carpeta del ejercicio (por ejemplo `pic-bk300\01_CocheFantastico`)
   **Project Name:** el mismo nombre (`01_CocheFantastico`)
4. En el proyecto: clic derecho en **Source Files → Add Existing Item…** → `..\main.c`, con la opción **Relative**
5. **Clean and Build**

El `.gitignore` ya excluye todo lo que genera MPLAB X. Solo se suben `main.c`, el `README.md` y los archivos del proyecto (`Makefile`, `nbproject/configurations.xml` y `nbproject/project.xml`).

> Configura MPLAB X en **UTF-8** (*Tools → Options → Editor* o propiedades del proyecto → *Encoding*) para que las tildes de los comentarios se vean bien.

## Mapa de pines de la BK300

| Periférico | Pines | Notas |
|---|---|---|
| Bus de datos compartido | RD0–RD7 | LEDs, segmentos y dígitos |
| Habilitar salidas de los latches | RA3 | 0 = activas |
| Latch de los 8 LEDs (U5) | RC5 | LE |
| Latch de segmentos (U2) | RC3 | LE. RD0 = a … RD6 = g, RD7 = punto |
| Latch de dígitos (U3) | RC4 | LE. RD4 = derecha … RD7 = izquierda. RD0–RD3 van al motor paso a paso |
| Pulsadores K17–K20 | RB0–RB3 | Pull-up: 1 suelto, 0 pulsado. RB3 (K20) es también PGM: requiere `LVP = OFF` |
| Zumbador (activo) | RE0 | A través del ULN2003: 1 = suena |
| Relé | RE1 | A través del ULN2003: 1 = activado. LED9 indica su estado |
| Teclado 4×4 | RB0–RB7 | |
| Potenciómetro VR1 | RA0 / AN0 | |
| LED PWM (LED10) | RC2 / CCP1 | Se ve encendido aunque no haya PIC |
| DS18B20 (U10) | RA1 | Bus 1-Wire. El sensor no viene incluido; se compra aparte en TO-92 |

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
| 07 | [Termómetro DS18B20](07_Termometro/README.md) | Protocolo 1-Wire, enteros con signo, formateo |
| 08 | [Termostato con alarma](08_Termostato/README.md) | Histéresis, modos, varios botones con bits, °C/°F |