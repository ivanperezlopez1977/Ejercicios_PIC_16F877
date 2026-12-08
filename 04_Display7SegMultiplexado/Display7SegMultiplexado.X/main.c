/*
 * ============================================================
 *  Multiplexado de los 4 dígitos del display de 7 segmentos
 *  Placa: BK300   -   Micro: PIC16F877A   -   Cristal: 4 MHz
 *  Compilador: XC8
 *
 *  - Muestra cuatro cifras a la vez en el display.
 *  - Los 4 dígitos comparten las mismas líneas de segmentos,
 *    así que no pueden mostrar números distintos a la vez.
 *    Truco: se enciende un dígito cada vez, muy rápido, y la
 *    persistencia de la visión hace que se vean los cuatro.
 * ============================================================
 */

/* ------------------------------------------------------------
 *  BITS DE CONFIGURACIÓN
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
 *  PORTD es un bus compartido. Cada latch 74HC573 copia PORTD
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
 *
 *  Ojo: en la BK300, RD4 es el dígito de la DERECHA. Con estos
 *  valores DIG1 queda a la derecha y mostrar(1, 2, 3, 4) se ve
 *  como "4321". La corrección (DIG1 = 0x80 ... DIG4 = 0x10)
 *  está en el ejercicio 05.
 * ------------------------------------------------------------ */
#define DIG1    0x10   // 0001 0000 → RD4 (derecha)
#define DIG2    0x20   // 0010 0000 → RD5
#define DIG3    0x40   // 0100 0000 → RD6
#define DIG4    0x80   // 1000 0000 → RD7 (izquierda)
#define NINGUNO 0x00   // todos apagados

/* ------------------------------------------------------------
 *  TABLA DE NÚMEROS (1 = segmento encendido)
 *  bit0 = a, bit1 = b ... bit6 = g, bit7 = punto decimal.
 *
 *        a
 *      f   b
 *        g
 *      e   c
 *        d
 *
 *  'const' la guarda en la flash y no ocupa RAM.
 * ------------------------------------------------------------ */
const unsigned char numeros[10] = {
//   0     1     2     3     4     5     6     7     8     9
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

/* ------------------------------------------------------------
 *  escribirSegmentos: dibuja un patrón en los segmentos.
 *  Ánodo común: un segmento se enciende con un 0, por eso se
 *  invierte con ~ (así la tabla se piensa en "1 = encendido").
 * ------------------------------------------------------------ */
void escribirSegmentos(unsigned char valor) {
    PORTD = ~valor;                               // Dato invertido en el bus
    LATCH_SEG = 1; __delay_us(5); LATCH_SEG = 0;  // Pulso en LE: el latch lo guarda
}

/* ------------------------------------------------------------
 *  escribirDigitos: elige qué dígito está encendido.
 * ------------------------------------------------------------ */
void escribirDigitos(unsigned char valor) {
    PORTD = valor;                                // Dato en el bus (sin invertir)
    LATCH_DIG = 1; __delay_us(5); LATCH_DIG = 0;  // Pulso en LE: el latch lo guarda
}

/* ------------------------------------------------------------
 *  mostrar: una pasada completa de multiplexado.
 *  d1..d4 son cifras de 0 a 9.
 *
 *  Para cada dígito, SIEMPRE en este orden:
 *    1) apagar todos los dígitos
 *    2) poner los segmentos del número
 *    3) encender solo ese dígito y esperar 5 ms
 *
 *  Si se cambiaran los segmentos con un dígito todavía
 *  encendido, durante un instante mostraría el número del
 *  siguiente: son los "fantasmas" (ghosting).
 *
 *  4 dígitos x 5 ms = 20 ms por pasada → 50 pasadas por
 *  segundo (50 Hz), suficiente para que no se note el parpadeo.
 *  Prueba a cambiar los 5 ms por 20 o 200 para verlo despacio.
 * ------------------------------------------------------------ */
void mostrar(unsigned char d1, unsigned char d2,
             unsigned char d3, unsigned char d4) {
    // Dígito 1
    escribirDigitos(NINGUNO);         // 1) apagar todos
    escribirSegmentos(numeros[d1]);   // 2) poner el número
    escribirDigitos(DIG1);            // 3) encender este dígito
    __delay_ms(5);                    //    y dejarlo encendido 5 ms

    // Dígito 2
    escribirDigitos(NINGUNO);
    escribirSegmentos(numeros[d2]);
    escribirDigitos(DIG2);
    __delay_ms(5);

    // Dígito 3
    escribirDigitos(NINGUNO);
    escribirSegmentos(numeros[d3]);
    escribirDigitos(DIG3);
    __delay_ms(5);

    // Dígito 4
    escribirDigitos(NINGUNO);
    escribirSegmentos(numeros[d4]);
    escribirDigitos(DIG4);
    __delay_ms(5);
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

    // --- Bucle infinito ---
    // El multiplexado hay que repetirlo sin parar: si se deja de
    // llamar a mostrar(), solo queda encendido el último dígito.
    while (1) {
        mostrar(1, 2, 3, 4);
    }
}
