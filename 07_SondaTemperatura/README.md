# 07 · Termómetro con DS18B20

Lee la temperatura del sensor DS18B20 y la muestra en el display con una cifra decimal, por ejemplo ` 23.5` o `-4.0`. Si el sensor no responde, muestra `----`.

Resultado: unos **23,2 °C**, que coinciden con un termómetro de alcohol de la misma habitación.

## Qué se aprende

- **Protocolo 1-Wire**: comunicación por un solo cable, con tiempos de microsegundos.
- **Salida en colector abierto** emulada con `TRIS`.
- Escribir y leer **bit a bit**, con el bit menos significativo primero.
- **Enteros con signo** (`int`) para temperaturas negativas.
- **Formatear valores** para el display: blancos, signo menos y punto decimal.

## Hardware

| Señal | Pin | Notas |
|---|---|---|
| DQ (datos 1-Wire) | RA1 | La pull-up ya está en la placa |
| Sensor | U10 | **No viene montado**: DS18B20 en encapsulado TO-92 |

**Colocación:** mirando la cara plana con las patas hacia abajo, las patas son **GND – DQ – VDD**. Sigue la serigrafía de la placa. Si el sensor **se calienta** al encender, está al revés: apaga enseguida.

## El bus 1-Wire

La línea está en reposo a 1 gracias a la pull-up. El PIC y el sensor solo pueden **bajarla**:

| Acción | Código |
|---|---|
| Bajar la línea | `DQ = 0; DQ_TRIS = 0;` |
| Soltarla (sube a 1) | `DQ_TRIS = 1;` |

> Escribe **siempre `DQ = 0` justo antes de `DQ_TRIS = 0`**. Otras escrituras en PORTA, como `LATCH_OE = 0`, son de tipo *read-modify-write* y pueden dejar un 1 guardado en RA1. Si pasa eso, al poner el pin como salida el PIC forzaría la línea a 1.

### Ranuras de tiempo

| Operación | Qué hace el PIC |
|---|---|
| **Reset** | Baja la línea 480 µs y la suelta. A los 70 µs, el sensor la baja si está presente (**pulso de presencia**) |
| **Escribir 1** | Pulso a 0 corto (~3 µs) y suelta la línea hasta completar ~60 µs |
| **Escribir 0** | Mantiene la línea a 0 los ~60 µs |
| **Leer** | Pulso corto, suelta la línea y lee **antes de 15 µs**: si está a 0, el sensor envió un 0 |

A 4 MHz cada instrucción dura 1 µs, así que los tiempos son ajustados. Por eso los `if` se evalúan **antes** de bajar la línea, no después.

## DS18B20

| Comando | Código | Qué hace |
|---|---|---|
| SKIP ROM | `0xCC` | Habla con el único sensor del bus |
| CONVERT T | `0x44` | Inicia la medida (hasta 750 ms) |
| READ SCRATCHPAD | `0xBE` | Devuelve su memoria; los 2 primeros bytes son la temperatura |

La temperatura llega como un **entero con signo de 16 bits en 1/16 °C**:

```c
int crudo   = (int)(((unsigned int)msb << 8) | lsb);
int decimas = (crudo * 10) / 16;     // 0x0191 = 401 → 250 → 25,0 °C
```

El cálculo cabe en un `int` de 16 bits: 125 °C × 16 × 10 = 20.000.

> Al encender, el sensor devuelve **85,0 °C** hasta que termina la primera conversión.

## Flujo del programa

1. Reset → `0xCC` → `0x44` (el sensor empieza a medir)
2. **38 pasadas de multiplexado** (≈ 760 ms) mientras mide. Así el display no se apaga y sigue mostrando la lectura anterior.
3. Reset → `0xCC` → `0xBE` → leer 2 bytes → convertir → `prepararPantalla()`

## Display: patrones en lugar de números

`mostrarSegmentos()` recibe los **patrones de segmentos** de un array `pantalla[4]`, no números. Así se pueden combinar con:

```c
#define SEG_BLANCO  0x00   // dígito apagado
#define SEG_MENOS   0x40   // segmento g: "-"
#define SEG_PUNTO   0x80   // punto decimal (se combina con |)

pantalla[2] = numeros[unidades] | SEG_PUNTO;   // "3."
```

| Temperatura | Display |
|---|---|
| 125,0 °C | `125.0` |
| 23,5 °C | ` 23.5` |
| 7,2 °C | `  7.2` |
| −4,0 °C | ` -4.0` |
| −25,0 °C | `-25.0` |

## Pasos seguidos

1. **Detección:** mostrar `0001` si `ow_reset()` detecta el pulso de presencia y `0000` si no. Así se comprueban la colocación y el pin antes de complicar el programa.
2. **Lectura completa** de la temperatura.

## Ideas de ampliación

- Máxima y mínima con K17 y K18.
- Alarma con el zumbador y umbral ajustable.
- Termostato con el relé e histéresis.
