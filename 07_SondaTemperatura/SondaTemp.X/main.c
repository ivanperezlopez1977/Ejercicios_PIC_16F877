/*
 * ============================================================
 *  07 - Termómetro con DS18B20
 *  Placa: BK300   -   Micro: PIC16F877A   -   Cristal: 4 MHz
 *  Compilador: XC8
 *
 *  Lee la temperatura del DS18B20 (U10, bus 1-Wire en RA1) y la
 *  muestra en el display con una cifra decimal: " 23.5", "-4.0"
 *
 *  Si el sensor no responde, el display muestra "----".
 * ============================================================
 */

/* ------------------------------------------------------------
 *  BITS DE CONFIGURACIÓN
 * ------------------------------------------------------------ */
#pragma config FOSC  = HS    // Cristal. En la BK300 XT no arranca: usar HS
#pragma config WDTE  = OFF   // Watchdog desactivado
#pragma config PWRTE = ON    // Espera al encender a que la tensión se estabilice
#pragma config BOREN = ON    // Reinicio si la tensión baja demasiado
#pragma config LVP   = OFF   // Sin programación en baja tensión (libera RB3)
#pragma config CPD   = OFF   // EEPROM sin protección
#pragma config WRT   = OFF   // Flash sin protección de escritura
#pragma config CP    = OFF   // Código sin protección

#include <xc.h>
#define _XTAL_FREQ 4000000   // 4 MHz -> cada instrucción dura 1 µs

/* ------------------------------------------------------------
 *  PINES DE LA BK300
 * ------------------------------------------------------------ */
#define LATCH_OE   PORTAbits.RA3   // Habilita las salidas de los latches (0 = activas)
#define LATCH_SEG  PORTCbits.RC3   // LE del latch de segmentos (U2)
#define LATCH_DIG  PORTCbits.RC4   // LE del latch de dígitos (U3)

// Bus 1-Wire del DS18B20 (U10)
#define DQ         PORTAbits.RA1   // Línea de datos
#define DQ_TRIS    TRISAbits.TRISA1

/* ------------------------------------------------------------
 *  SELECCIÓN DE DÍGITO (ánodo común: 1 = dígito activo)
 * ------------------------------------------------------------ */
#define DIG1    0x80   // RD7: izquierda
#define DIG2    0x40   // RD6
#define DIG3    0x20   // RD5
#define DIG4    0x10   // RD4: derecha
#define NINGUNO 0x00

/* ------------------------------------------------------------
 *  PATRONES DE SEGMENTOS (1 = encendido)
 *  bit0 = a ... bit6 = g, bit7 = punto decimal
 * ------------------------------------------------------------ */
const unsigned char numeros[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};
#define SEG_BLANCO  0x00   // dígito apagado
#define SEG_MENOS   0x40   // solo el segmento g: "-"
#define SEG_PUNTO   0x80   // punto decimal (se combina con | )

/* ------------------------------------------------------------
 *  DISPLAY
 * ------------------------------------------------------------ */
void escribirSegmentos(unsigned char valor) {
    PORTD = ~valor;     // Ánodo común
    LATCH_SEG = 1;
    __delay_us(5);
    LATCH_SEG = 0;
}

void escribirDigitos(unsigned char valor) {
    PORTD = valor;
    LATCH_DIG = 1;
    __delay_us(5);
    LATCH_DIG = 0;
}

/*
 *  mostrarSegmentos: como mostrar() de otros ejercicios, pero
 *  recibe directamente los PATRONES de segmentos en lugar de
 *  números. Así podemos mostrar blancos, el signo menos y el
 *  punto decimal, que no están en la tabla numeros[].
 */
unsigned char pantalla[4];   // Lo que se ve en cada dígito, de izquierda a derecha

void mostrarSegmentos(void) {
    escribirDigitos(NINGUNO); escribirSegmentos(pantalla[0]); escribirDigitos(DIG1); __delay_ms(5);
    escribirDigitos(NINGUNO); escribirSegmentos(pantalla[1]); escribirDigitos(DIG2); __delay_ms(5);
    escribirDigitos(NINGUNO); escribirSegmentos(pantalla[2]); escribirDigitos(DIG3); __delay_ms(5);
    escribirDigitos(NINGUNO); escribirSegmentos(pantalla[3]); escribirDigitos(DIG4); __delay_ms(5);
}

/* ============================================================
 *  1-WIRE
 *
 *  La línea DQ tiene una resistencia de pull-up: en reposo vale 1.
 *  El PIC y el sensor solo pueden BAJARLA, nunca forzar un 1:
 *    - Bajar la línea:  DQ = 0  y  DQ_TRIS = 0  (salida a 0)
 *    - Soltar la línea: DQ_TRIS = 1             (entrada)
 *
 *  DQ = 0 se escribe SIEMPRE justo antes de DQ_TRIS = 0: otras
 *  escrituras en PORTA (como LATCH_OE = 0) pueden haber dejado
 *  un 1 en RA1 y el PIC forzaría la línea a 1.
 *
 *  Toda la comunicación va en "ranuras" de tiempo de ~60 µs.
 *  A 4 MHz cada instrucción tarda 1 µs, así que los tiempos son
 *  ajustados: por eso las decisiones (if) se toman ANTES de
 *  bajar la línea, no después.
 * ============================================================ */

/*
 *  ow_reset: reset del bus. Devuelve 1 si el sensor responde.
 *    PIC baja 480 µs -> suelta -> a los 70 µs el sensor, si está,
 *    mantiene la línea a 0 (pulso de presencia).
 */
unsigned char ow_reset(void) {
    unsigned char presencia;

    DQ = 0;
    DQ_TRIS = 0;            // Bajamos la línea
    __delay_us(480);
    DQ_TRIS = 1;            // La soltamos
    __delay_us(70);
    presencia = (DQ == 0);  // ¿La baja el sensor?
    __delay_us(410);        // Fin de la ranura
    return presencia;
}

/*
 *  ow_escribirBit: escribe un bit.
 *    Bit 1: pulso a 0 MUY CORTO (< 15 µs) y luego línea libre.
 *    Bit 0: línea a 0 durante TODA la ranura (~60 µs).
 *  El sensor mira la línea unos 15-30 µs después del flanco.
 */
void ow_escribirBit(unsigned char bit) {
    if (bit) {
        DQ = 0;
        DQ_TRIS = 0;
        __delay_us(3);      // Pulso corto
        DQ_TRIS = 1;
        __delay_us(60);
    } else {
        DQ = 0;
        DQ_TRIS = 0;
        __delay_us(60);     // Pulso largo
        DQ_TRIS = 1;
        __delay_us(5);      // Tiempo de recuperación
    }
}

/*
 *  ow_leerBit: lee un bit.
 *    El PIC da un pulso corto y suelta la línea. Si el sensor
 *    envía un 0, la mantiene baja; si envía un 1, la deja subir.
 *    Hay que leer ANTES de 15 µs desde el flanco de bajada.
 */
unsigned char ow_leerBit(void) {
    unsigned char bit;

    DQ = 0;
    DQ_TRIS = 0;
    __delay_us(1);          // Pulso de inicio de lectura
    DQ_TRIS = 1;            // Soltamos
    __delay_us(5);          // Damos tiempo a la línea a subir (si es un 1)
    bit = DQ;               // Leemos (~8-10 µs tras el flanco)
    __delay_us(55);         // Fin de la ranura
    return bit;
}

/*
 *  Bytes: 1-Wire envía y recibe el bit MENOS significativo primero.
 */
void ow_escribirByte(unsigned char valor) {
    for (unsigned char i = 0; i < 8; i++) {
        ow_escribirBit(valor & 0x01);   // Bit 0 actual
        valor >>= 1;                    // Siguiente bit a la posición 0
    }
}

unsigned char ow_leerByte(void) {
    unsigned char valor = 0;
    for (unsigned char i = 0; i < 8; i++) {
        valor >>= 1;                    // Hacemos hueco arriba
        if (ow_leerBit()) valor |= 0x80; // El bit leído entra por la izquierda
    }
    return valor;
}

/* ============================================================
 *  DS18B20
 *
 *  Comandos que usamos:
 *    0xCC  SKIP ROM        -> "hablo con el único sensor del bus"
 *    0x44  CONVERT T       -> "mide la temperatura" (tarda hasta 750 ms)
 *    0xBE  READ SCRATCHPAD -> "envíame tu memoria" (los 2 primeros bytes
 *                             son la temperatura)
 *
 *  La temperatura llega como un entero con signo de 16 bits en
 *  unidades de 1/16 °C:  0x0190 = 400 -> 400/16 = 25,0 °C
 *  Al encender, el sensor devuelve 85,0 °C hasta la primera
 *  conversión completa.
 * ============================================================ */
#define DS_SKIP_ROM   0xCC
#define DS_CONVERT_T  0x44
#define DS_READ_PAD   0xBE

/* ------------------------------------------------------------
 *  prepararPantalla: convierte la temperatura en décimas de grado
 *  (235 = 23,5 °C) en los 4 patrones del display.
 *    Formato: [signo o decenas][unidades.][décimas]
 *    -9,9 °C ... 99,9 °C con esta disposición
 * ------------------------------------------------------------ */
void prepararPantalla(int decimas) {
    unsigned char negativo = 0;

    if (decimas < 0) {
        negativo = 1;
        decimas = -decimas;     // Trabajamos con el valor absoluto
    }

    unsigned char centenas = (unsigned char)(decimas / 1000);        // 100 °C o más
    unsigned char decenas  = (unsigned char)((decimas / 100) % 10);
    unsigned char unidades = (unsigned char)((decimas / 10) % 10);
    unsigned char decima   = (unsigned char)(decimas % 10);

    // Dígitos 3 y 4: siempre unidades (con punto) y décimas
    pantalla[2] = numeros[unidades] | SEG_PUNTO;
    pantalla[3] = numeros[decima];

    // Dígitos 1 y 2: depende del signo y del tamaño del número
    if (negativo) {
        if (decenas > 0) {              // "-12.5"
            pantalla[0] = SEG_MENOS;
            pantalla[1] = numeros[decenas];
        } else {                        // " -4.0": el signo pegado a las unidades
            pantalla[0] = SEG_BLANCO;
            pantalla[1] = SEG_MENOS;
        }
    } else {
        if (centenas > 0) {             // "105.0"
            pantalla[0] = numeros[centenas];
            pantalla[1] = numeros[decenas];
        } else {                        // " 23.5" o "  7.2": sin ceros a la izquierda
            pantalla[0] = SEG_BLANCO;
            pantalla[1] = (decenas > 0) ? numeros[decenas] : SEG_BLANCO;
        }
    }
}

/* ------------------------------------------------------------
 *  PROGRAMA PRINCIPAL
 * ------------------------------------------------------------ */
void main(void) {
    ADCON1 = 0x06;          // PORTA y PORTE digitales (RA1 incluido)
    TRISA = 0x02;           // RA1 entrada (1-Wire en reposo), resto salidas
    TRISC = 0x00;           // Salidas (LE de los latches)
    TRISD = 0x00;           // Salidas (bus de datos)
    PORTC = 0x00;           // Latches cerrados al arrancar
    LATCH_OE = 0;           // Salidas de los latches activas

    // Mientras no haya una lectura válida mostramos "----"
    pantalla[0] = pantalla[1] = pantalla[2] = pantalla[3] = SEG_MENOS;

    while (1) {
        // --- 1) Pedimos al sensor que mida ---
        if (ow_reset()) {
            ow_escribirByte(DS_SKIP_ROM);
            ow_escribirByte(DS_CONVERT_T);
        }

        // --- 2) Esperamos la conversión (750 ms) SIN dejar de refrescar ---
        // 38 pasadas x 20 ms = 760 ms. Mientras, se ve la lectura anterior.
        for (unsigned char i = 0; i < 38; i++) {
            mostrarSegmentos();
        }

        // --- 3) Leemos el resultado ---
        if (ow_reset()) {
            ow_escribirByte(DS_SKIP_ROM);
            ow_escribirByte(DS_READ_PAD);

            unsigned char lsb = ow_leerByte();   // Byte bajo
            unsigned char msb = ow_leerByte();   // Byte alto
            // No leemos el resto del scratchpad: el siguiente reset lo corta

            // Juntamos los dos bytes en un entero CON signo (1/16 °C)
            int crudo = (int)(((unsigned int)msb << 8) | lsb);

            // Pasamos a décimas de grado: x10 / 16
            // (125 °C = 2000 -> x10 = 20000, cabe en un int de 16 bits)
            int decimas = (crudo * 10) / 16;

            prepararPantalla(decimas);
        } else {
            // El sensor no responde: "----"
            pantalla[0] = pantalla[1] = pantalla[2] = pantalla[3] = SEG_MENOS;
        }
    }
}