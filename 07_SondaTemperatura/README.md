# 07 · Termostato con alarma

Amplía el termómetro del ejercicio 07:

- **Relé (calefacción):** se activa por debajo del **mínimo** y se desactiva al superar el mínimo + 0,5 °C.
- **Zumbador (alarma):** pita de forma intermitente por encima del **máximo**.
- Los límites se ajustan con pulsadores, y la temperatura se puede ver en **°C o °F**.

## Qué se aprende

- **Histéresis** en un control todo/nada.
- **Modos de funcionamiento**: los mismos botones hacen cosas distintas según el modo.
- Detectar **flancos de varios botones a la vez** con operaciones de bits.
- Mostrar **letras y símbolos** en el display de 7 segmentos.
- **Conversión de unidades** con aritmética entera.
- **Comportamiento seguro ante fallos**: si el sensor no responde, todo se apaga.

## Hardware

| Elemento | Pin | Notas |
|---|---|---|
| DS18B20 | RA1 | Igual que en el ejercicio 07 |
| Zumbador | RE0 | **Activo**: pita con solo poner un 1. Va a través del ULN2003 (U1) |
| Relé | RE1 | A través del ULN2003. LED9 indica su estado |
| K17 | RB0 | Cambiar de modo |
| K18 | RB1 | Subir límite |
| K19 | RB2 | Bajar límite |
| K20 | RB3 | °C / °F. RB3 es también **PGM**: funciona como entrada gracias a `LVP = OFF` |

```c
TRISE = 0x00;   // RE0-RE2 salidas. También deja el bit PSPMODE a 0
TRISB = 0xFF;   // Pulsadores. El teclado 4x4 queda inactivo
```

### Cómo se identificaron el relé y el zumbador

En el esquema no se distinguía qué línea era cada uno. Un programa de prueba activó RE0 y RE1 durante 1 s por turnos:

| Pin | Resultado |
|---|---|
| RE0 | Pitido continuo → **zumbador activo** |
| RE1 | Clic y LED9 encendido → **relé** |

## Uso

| Pulsador | Acción |
|---|---|
| K17 | Temperatura → `L 20` (editar mínimo) → `H 28` (editar máximo) → temperatura |
| K18 | +1 °C al límite que se está editando |
| K19 | −1 °C al límite que se está editando |
| K20 | Cambia entre °C y °F (solo en modo normal). Muestra `  °C` o `  °F` durante ~1 s |

| Display | Significado |
|---|---|
| ` 23.5` | Temperatura |
| ` 19.8.` | Punto en el último dígito: **relé activo** |
| `L 20` / `H 28` | Editando el mínimo o el máximo |
| `----` | El sensor no responde: relé y zumbador apagados |

Los **límites y el control funcionan siempre en °C**. La unidad solo cambia lo que se muestra. Así cada pulsación de K18 o K19 es siempre 1 °C, y no saltos de 1,8 °F.

## Histéresis

```c
int minimo = tMin * 10;                  // en décimas, como 'decimas'
if (decimas < minimo)           RELE = 1;
else if (decimas >= minimo + 5) RELE = 0;
// entre minimo y minimo + 0,5 °C: el relé mantiene su estado
```

Con mínimo = 20 °C:

| Temperatura | 21,0 | 20,0 | **19,9** | 19,5 | 20,0 | 20,4 | **20,5** | 20,0 | **19,9** |
|---|---|---|---|---|---|---|---|---|---|
| Relé | off | off | **ON** | on | on | on | **OFF** | off | **ON** |

Sin histéresis, si la temperatura oscila alrededor de 20,0, el relé conmutaría continuamente. Eso desgasta los contactos y, en una caldera real, la estropea.

## Varios botones con operaciones de bits

```c
unsigned char actual   = PORTB & 0x0F;                 // RB0-RB3
unsigned char pulsados = anterior & (unsigned char)~actual;
anterior = actual;
```

```
anterior  = 1 1 1 1   (todos sueltos)
actual    = 1 0 1 1   (K19 pulsado)
~actual   = 0 1 0 0
pulsados  = 0 1 0 0   → solo K19 acaba de pulsarse
```

Un bit queda a 1 solo si antes estaba suelto (1) y ahora está pulsado (0). Es la misma detección de flanco del ejercicio 02, pero para cuatro botones con una sola operación. Después se comprueba cada uno con una máscara: `if (pulsados & BTN_MAS)`.

## Letras y símbolos

| Símbolo | Segmentos | Valor |
|---|---|---|
| `L` | d e f | `0x38` |
| `H` | b c e f g | `0x76` |
| `°` | a b f g | `0x63` |
| `C` | a d e f | `0x39` |
| `F` | a e f g | `0x71` |
| `-` | g | `0x40` |

## °C → °F con enteros

```c
// °F = °C × 9/5 + 32  →  en décimas: F10 = C10 × 9 / 5 + 320
int v = fahrenheit ? (decimas * 9) / 5 + 320 : decimas;
```

| °C | °F |
|---|---|
| −55,0 | −67,0 |
| 0,0 | 32,0 |
| 23,5 | 74,3 |
| 37,0 | 98,6 |
| 100,0 | 212,0 |
| 125,0 | 257,0 |

El cálculo cabe en un `int` de 16 bits: 1250 × 9 = 11.250.

## Zumbador intermitente

```c
pasadas++;
if (alarma) ZUMBADOR = (pasadas & 0x10) ? 1 : 0;   // cambia cada 16 pasadas ≈ 320 ms
```

El bit 4 de un contador que se incrementa cada 20 ms cambia cada 16 incrementos. Es una forma barata de generar un ritmo sin usar timers.

## Estructura del programa

| Función | Qué hace |
|---|---|
| `pasada()` | Cada ~20 ms: refresca el display, lee los pulsadores y gestiona el zumbador y el aviso de unidad |
| `leerPulsadores()` | Detecta flancos y cambia el modo, los límites o la unidad |
| `controlar()` | Tras cada lectura decide el relé (con histéresis) y la alarma |
| `actualizarPantalla()` | Elige qué mostrar: aviso de unidad, límite o temperatura |
