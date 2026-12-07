# 05 · Contador de segundos 0000–9999

Cuenta segundos en el display. K17 pone el contador a cero.

## Qué se aprende

- **Separar un número en cifras** con `/` y `%`.
- Usar **`unsigned int`** cuando el valor pasa de 255.
- **Temporizar sin bloquear**: contar el tiempo sin dejar de refrescar el display.
- Separar responsabilidades en **funciones** (`leer_boton()`).

## Separar las cifras

```c
mostrar(contador / 1000,          // millares
        (contador / 100) % 10,    // centenas
        (contador / 10) % 10,     // decenas
        contador % 10);           // unidades
```

| Tipo | Rango |
|---|---|
| `unsigned char` | 0–255 |
| `unsigned int` | 0–65535 |

## Temporizar sin bloquear

`__delay_ms(1000)` apagaría el display durante un segundo, porque no se llamaría a `mostrar()`. En lugar de eso, se cuentan pasadas:

```c
vueltas++;
if (vueltas == 50) {        // 50 × 20 ms ≈ 1 s
    vueltas = 0;
    contador++;
}
if (contador > 9999) contador = 0;
```

Es **aproximado**: la división y las demás instrucciones añaden tiempo a cada pasada. Para que sea exacto hacen falta timers e interrupciones.

## Reinicio con K17

```c
void leer_boton(void) {
    unsigned char actual = PORTBbits.RB0;
    if (anterior == 1 && actual == 0) {
        contador = 0;
        vueltas  = 0;   // para que el primer segundo sea completo
    }
    anterior = actual;
}
```

Se llama una vez por vuelta del `while`, cada ~20 ms, lo que además sirve de antirrebote.

## Problemas encontrados

- **El display seguía mostrando "1234".** La llamada `mostrar(1, 2, 3, 4)` no se había cambiado por las cifras de `contador`.
- **Las unidades salían a la izquierda.** Así se descubrió que RD4 es el dígito de la derecha (ver ejercicio 04).
- **`leer_boton()` estaba definida, pero no se llamaba** desde el `while`.
- **Las flechas `→` de los comentarios salían como `?`.** MPLAB X no estaba guardando en UTF-8: se cambia en las propiedades del proyecto, en *Encoding*.
