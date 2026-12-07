# 04 · Multiplexado de 4 dígitos

Muestra "1234" usando los cuatro dígitos del display.

## Qué se aprende

- **Multiplexado**: los 4 dígitos comparten los segmentos, así que se encienden de uno en uno, muy rápido.
- **Persistencia de la visión**: por encima de ~50 refrescos por segundo, el ojo los ve todos encendidos a la vez.
- Evitar el **ghosting** (sombras de un dígito en otro).

## Orden por dígito (siempre igual)

1. **Apagar todos los dígitos**
2. **Poner los segmentos** del número
3. **Encender solo ese dígito** y esperar 5 ms

Si se cambian los segmentos con un dígito encendido, durante un instante se ve el número equivocado: eso es el *ghosting*.

```c
void mostrar(unsigned char d1, unsigned char d2,
             unsigned char d3, unsigned char d4) {
    escribirDigitos(NINGUNO);
    escribirSegmentos(numeros[d1]);
    escribirDigitos(DIG1);
    __delay_ms(5);
    // ... igual para d2/DIG2, d3/DIG3 y d4/DIG4
}
```

4 dígitos × 5 ms = **20 ms por pasada → 50 Hz**.

## Selección de dígito

En la BK300, **RD4 es el dígito de la derecha**. Para que el código se lea de izquierda a derecha:

```c
#define DIG1    0x80   // RD7: izquierda
#define DIG2    0x40   // RD6
#define DIG3    0x20   // RD5
#define DIG4    0x10   // RD4: derecha
#define NINGUNO 0x00
```

## Experimentos

| `__delay_ms` por dígito | Qué se ve |
|---|---|
| 5 ms | Los cuatro dígitos fijos |
| 20 ms | Parpadeo visible |
| 200 ms | Cámara lenta: se ven encenderse de uno en uno |

## Problemas encontrados

- **"1234" se veía bien, pero en realidad salía al revés ("4321").** Se descubrió al contar en el ejercicio 05. La solución es **corregir el mapa de pines en los `#define`**, no darle la vuelta a los argumentos de `mostrar()`: un problema se arregla donde nace.
