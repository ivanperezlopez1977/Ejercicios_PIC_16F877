# 02 · Velocidad con K17

El mismo coche fantástico del ejercicio 01. Cada pulsación de K17 cambia la velocidad: 100 → 200 → 50 → 100 ms…

## Qué se aprende

- Leer **entradas digitales**.
- **Detección de flanco**: actuar solo en el momento en que se pulsa, no mientras el botón sigue pulsado.
- **Antirrebote por muestreo**: leer el botón cada 10 ms filtra los rebotes mecánicos.
- **Retardos variables**: `__delay_ms()` solo acepta constantes.

## Hardware

| Señal | Pin | Notas |
|---|---|---|
| K17 | RB0 | Pull-up externo: 1 = suelto, 0 = pulsado |

```c
TRISBbits.TRISB0 = 1;   // RB0 como entrada
```

## Retardo variable

`__delay_ms(velocidad)` **no compila**, porque el argumento tiene que ser una constante. La solución es repetir un retardo fijo:

```c
for (unsigned char i = 0; i < velocidad; i++)
    __delay_ms(10);       // velocidad = 15 → 150 ms
```

## Detección de flanco

```c
unsigned char actual = PORTBbits.RB0;

if (anterior == 1 && actual == 0) {
    // acaba de pulsarse
}
anterior = actual;
```

Si se mantiene pulsado, `anterior` y `actual` valen 0 y el `if` no se repite.

## Rotación de velocidades

```c
if (velocidad == 5)       velocidad = 10;
else if (velocidad == 10) velocidad = 20;
else                      velocidad = 5;
```

## Problemas encontrados

- **Se mezclaron milisegundos y unidades de 10 ms.** `velocidad = 200` equivale a 2 s, no a 200 ms.
- **Valor inicial fuera del ciclo (15).** El `else` lo llevaba a 200 y se quedaba ahí para siempre. El valor inicial tiene que ser uno de los del ciclo.
