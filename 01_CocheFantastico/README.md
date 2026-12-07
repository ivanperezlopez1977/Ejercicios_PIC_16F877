# 01 · Coche fantástico

Una luz recorre los 8 LEDs de un extremo a otro y rebota.

## Qué se aprende

- **Bits de configuración** (`#pragma config`) y `_XTAL_FREQ`.
- **TRIS**: 1 = entrada (*Input*), 0 = salida (*Output*).
- `ADCON1 = 0x06` para que PORTA y PORTE sean digitales (por defecto son analógicos).
- **Latch 74HC573**: los LEDs no van directos a un puerto.
- **Desplazamiento de bits** con `<<` y `>>`.

## Hardware

| Señal | Pin |
|---|---|
| Datos de los LEDs | RD0–RD7 |
| Habilitar salidas (OE) | RA3 = 0 |
| Latch de los LEDs (LE) | RC5 |

## Cómo se escribe en el latch

```c
void escribirLeds(unsigned char valor) {
    PORTD = valor;      // 1) dato en el bus
    LATCH_LED = 1;      // 2) el latch copia PORTD
    __delay_us(5);
    LATCH_LED = 0;      // 3) el latch retiene el valor
}
```

## Lógica del rebote

```c
if (v == 0x80) haciaIzq = 0;   // extremo izquierdo → ahora a la derecha
if (v == 0x01) haciaIzq = 1;   // extremo derecho → ahora a la izquierda

if (haciaIzq == 1) v = (unsigned char)(v << 1);
else               v = (unsigned char)(v >> 1);
```

El cast `(unsigned char)` evita avisos del compilador, porque en C `<<` y `>>` trabajan con `int`.

## Problemas encontrados

- **El PIC no arrancaba con `FOSC = XT`.** Con `FOSC = HS` funciona, aunque el cristal sea de 4 MHz.
- **Fallo al grabar con 2,5 V.** Para borrar y grabar la flash, el 16F877A necesita 5 V.
- **Tras recompilar, se grababa el programa viejo.** PICkit 2 Programmer no recarga el `.hex`: hay que volver a importarlo.
- **Primer intento del rebote:** `0x01 >> 1` da 0 y los LEDs se quedaban apagados. Las direcciones estaban invertidas.
