# 06 · Voltímetro con el potenciómetro (en curso)

Lee el potenciómetro VR1 con el ADC y muestra el valor en el display.

- **Paso 1:** mostrar el valor en bruto, de 0 a 1023. *(en curso)*
- **Paso 2:** mostrarlo en voltios con el punto decimal, por ejemplo `2.47`.

## Qué se aprende

- **Conversor analógico-digital (ADC)** de 10 bits: de 0–5 V a 0–1023.
- Configurar `ADCON0`, `ADCON1` y `TRISA`.
- Leer un resultado repartido en dos registros (`ADRESH` y `ADRESL`).

## Hardware

| Señal | Pin |
|---|---|
| Potenciómetro VR1 | RA0 / AN0 |

## Configuración

```c
ADCON1 = 0x8E;   // 1000 1110
                 // bit 7 = 1   → resultado alineado a la derecha
                 // PCFG = 1110 → solo AN0 analógico (RA3 sigue siendo digital)

ADCON0 = 0x41;   // 0100 0001
                 // bits 7-6 = 01  → reloj Fosc/8 (TAD = 2 µs a 4 MHz)
                 // bits 5-3 = 000 → canal AN0
                 // bit 0 = 1      → ADC encendido

TRISA = 0x01;    // RA0 entrada, el resto salidas
```

> `ADCON1 = 0x8E` **sustituye** a `0x06`. RA3 tiene que seguir siendo digital porque controla los latches.

## Lectura

1. Esperar ~20 µs (tiempo de adquisición).
2. Arrancar la conversión: `ADCON0bits.GO_nDONE = 1`.
3. Esperar a que `GO_nDONE` vuelva a 0.
4. Resultado: `(ADRESH << 8) | ADRESL`.

```c
unsigned int leerADC(void) {
    // pendiente de completar
}
```
