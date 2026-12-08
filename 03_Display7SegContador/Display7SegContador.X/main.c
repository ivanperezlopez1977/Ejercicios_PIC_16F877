/*
 * ============================================================
 *  Contador 0-9 en un dígito del display de 7 segmentos
 *  Placa: BK300   -   Micro: PIC16F877A   -   Cristal: 4 MHz
 *  Compilador: XC8
 *
 *  - Se enciende un solo dígito del display.
 *  - Muestra los números del 0 al 9, cambiando cada 0,5 s,
 *    y vuelve a empezar.
 * ============================================================
 */

/* ------------------------------------------------------------
 *  BITS DE CONFIGURACIÓN
 *  Se graban en el chip junto al programa y fijan cómo arranca
 *  el PIC. No se pueden cambiar desde el código en ejecución.
 * ------------------------------------------------------------ */
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON
#pragma config LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
//  FOSC  = HS   Cristal. En la BK300 XT no arranca: usar HS
//  WDTE  = OFF  Watchdog desactivado (si no, reiniciaría el PIC)
//  PWRTE = ON   Espera al encender a que la tensión se estabilice
//  BOREN = ON   Reinicio si la tensión baja demasiado
//  LVP   = OFF  Sin programación en baja tensión (libera RB3)
//  CPD, WRT, CP = OFF  Sin protecciones de memoria

#include <xc.h>              // Nombres de registros y bits (PORTD, TRISA...)
#define _XTAL_FREQ 4000000   // Frecuencia del cristal: la usa __delay_ms()

/* ------------------------------------------------------------
 *  PINES DE LA BK300
 *  PORTD es un bus compartido por los LEDs y el display.
 *  Cada periférico tiene un latch 74HC573 que copia PORTD
 *  mientras su pin LE vale 1 y lo retiene cuando pasa a 0.
 * ------------------------------------------------------------ */
#define LATCH_OE   PORTAbits.RA3   // Habilita las salidas de los latches (0 = activas)
#define LATCH_SEG  PORTCbits.RC3   // LE del latch de segmentos (U2)
#define LATCH_DIG  PORTCbits.RC4   // LE del latch de selección de dígito (U3)

/* ------------------------------------------------------------
 *  SELECCIÓN DE DÍGITO
 *  Display de ÁNODO COMÚN: un dígito se activa con un 1.
 *  Los dígitos están en RD4-RD7 (RD0-RD3 van al motor paso a
 *  paso y se dejan siempre a 0).
 *  Ojo: en la BK300, RD4 es el dígito de la DERECHA
 *  (se descubrió más tarde, en el ejercicio 05).
 * ------------------------------------------------------------ */
#define DIG1    0x10   // 0001 0000 → RD4 (derecha)
#define DIG2    0x20   // 0010 0000 → RD5
#define DIG3    0x40   // 0100 0000 → RD6
#define DIG4    0x80   // 1000 0000 → RD7 (izquierda)
#define NINGUNO 0x00   // todos apagados

/* ------------------------------------------------------------
 *  TABLA DE NÚMEROS
 *  Cada bit es un segmento: bit0 = a, bit1 = b ... bit6 = g,
 *  bit7 = punto decimal. Aquí 1 = segmento encendido.
 *
 *        a
 *      f   b
 *        g
 *      e   c
 *        d
 *
 *  Ejemplo: el 1 solo usa b y c → 0000 0110 = 0x06
 *
 *  'const' hace que la tabla se guarde en la flash (8K) y no
 *  ocupe la RAM (solo 368 bytes).
 * ------------------------------------------------------------ */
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

/* ------------------------------------------------------------
 *  escribirSegmentos: dibuja un patrón en los segmentos.
 *  En ánodo común un segmento se enciende con un 0, así que
 *  invertimos con ~ para poder pensar siempre en "1 = encendido".
 *    ~0x06 = ~0000 0110 = 1111 1001
 * ------------------------------------------------------------ */
void escribirSegmentos(unsigned char valor) {
    PORTD = ~valor;    // 1) Dato invertido en el bus
    LATCH_SEG = 1;     // 2) El latch copia PORTD
    __delay_us(5);     //    pequeña espera para asegurar la copia
    LATCH_SEG = 0;     // 3) El latch retiene el valor aunque PORTD cambie
}

/* ------------------------------------------------------------
 *  escribirDigitos: elige qué dígitos están encendidos.
 *  Aquí no hace falta invertir: un dígito se activa con un 1.
 * ------------------------------------------------------------ */
void escribirDigitos(unsigned char valor) {
    PORTD = valor;     // 1) Dato en el bus
    LATCH_DIG = 1;     // 2) El latch copia PORTD
    __delay_us(5);
    LATCH_DIG = 0;     // 3) y lo retiene
}

/* ------------------------------------------------------------
 *  PROGRAMA PRINCIPAL
 * ------------------------------------------------------------ */
void main(void) {
    // --- Configuración de puertos ---
    ADCON1 = 0x06;     // PORTA y PORTE digitales (por defecto son analógicos)
    TRISA = 0x00;      // PORTA salidas (necesitamos RA3)
    TRISC = 0x00;      // PORTC salidas (pines LE de los latches)
    TRISD = 0x00;      // PORTD salidas (bus de datos)
    PORTC = 0x00;      // Todos los latches cerrados al arrancar
    LATCH_OE = 0;      // Activamos las salidas de los latches

    // Con un solo dígito no hace falta multiplexar: se selecciona
    // una vez y el latch U3 lo mantiene encendido para siempre.
    escribirDigitos(DIG1);

    // --- Bucle infinito ---
    while (1) {
        // Recorremos la tabla: numeros[0] es el 0, numeros[1] el 1...
        for (unsigned char i = 0; i < 10; i++) {
            escribirSegmentos(numeros[i]);   // Dibujamos el número i
            __delay_ms(500);                 // y lo dejamos medio segundo
        }
        // Al salir del for (i = 10) el while vuelve a empezar desde 0
    }
}
