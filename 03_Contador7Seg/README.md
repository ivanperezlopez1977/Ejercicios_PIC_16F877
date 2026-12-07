# 03 · Contador 0–9 en un dígito

Muestra los números del 0 al 9 en un dígito del display, cambiando cada medio segundo.

## Qué se aprende

- Cómo funciona un **display de 7 segmentos**.
- Averiguar **ánodo común o cátodo común** con una prueba.
- **Tablas `const`**, que se guardan en la flash y no ocupan RAM.
- Invertir bits con `~`.

## Hardware

| Señal | Pin | Notas |
|---|---|---|
| Segmentos | RD0–RD7 vía U2 (LE = RC3) | RD0 = a … RD6 = g, RD7 = punto |
| Dígitos | RD4–RD7 vía U3 (LE = RC4) | RD0–RD3 al motor: dejarlos a 0 |

**Ánodo común:** un segmento se enciende con un **0** y un dígito se activa con un **1**.

### Cómo se averiguó

Se puso una combinación fija y se miró si el display se encendía:

| Segmentos | Dígitos | Resultado |
|---|---|---|
| `0xFF` | `0x00` | Apagado |
| `0x00` | `0xF0` | **8.8.8.8. encendido** → ánodo común |

> Alternar las dos combinaciones con retardos no sirvió: a ojo no se distinguía qué fase era cuál. Una prueba **fija** da un resultado claro.

## Segmentos

```
     a
   f   b
     g
   e   c
     d
```

```c
const unsigned char numeros[10] = {
    0x3F,  // 0 → a b c d e f
    0x06,  // 1 → b c
    0x5B,  // 2 → a b d e g
    0x4F,  // 3 → a b c d g
    0x66,  // 4 → b c f g
    0x6D,  // 5 → a c d f g
    0x7D,  // 6 → a c d e f g
    0x07,  // 7 → a b c
    0x7F,  // 8 → todos
    0x6F   // 9 → a b c d f g
};
```

La tabla usa **1 = encendido**, que es más fácil de leer. La inversión se hace en la función:

```c
void escribirSegmentos(unsigned char valor) {
    PORTD = ~valor;    // ánodo común
    LATCH_SEG = 1; __delay_us(5); LATCH_SEG = 0;
}
```

## `const` en un PIC

| Memoria | Tamaño en el 16F877A |
|---|---|
| Flash (programa) | 8K palabras |
| RAM | 368 bytes |

Sin `const`, la tabla se copia a la RAM. Las tablas fijas se declaran siempre `const`.

## Problemas encontrados

- **Al reescribir `escribirDigitos`, se perdió su parámetro** (quedó `(void)`) y el compilador no reconocía `valor`.
- **Variables del `for` sin inicializar.** En C, una variable sin valor inicial contiene cualquier cosa.
