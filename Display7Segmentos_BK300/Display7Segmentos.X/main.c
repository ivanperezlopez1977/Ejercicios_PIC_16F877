/*
 * Ejercicio: contador 0-9 en un display de 7 segmentos
 * Microcontrolador: PIC16F877A
 * Compilador: XC8 (MPLAB X)
 *
 * Conexion (ajustala a como lo tengas en la BK300 o en la protoboard):
 *   RD0 -> segmento a
 *   RD1 -> segmento b
 *   RD2 -> segmento c
 *   RD3 -> segmento d
 *   RD4 -> segmento e
 *   RD5 -> segmento f
 *   RD6 -> segmento g
 *   RD7 -> punto decimal (dp)
 *   Comun del display (catodo comun) -> GND
 *   Cada segmento con su resistencia de 330 ohm en serie.
 *
 *        a
 *      -----
 *   f |     | b
 *     |  g  |
 *      -----
 *   e |     | c
 *     |     |
 *      -----  . dp
 *        d
 */

/* ---------- Bits de configuracion ---------- */
#pragma config FOSC  = XT    // Oscilador de cristal XT (4 MHz)
#pragma config WDTE  = OFF   // Watchdog desactivado (si no, reinicia el PIC)
#pragma config PWRTE = ON    // Espera al arrancar hasta que la tension es estable
#pragma config BOREN = ON    // Reset si la tension cae demasiado
#pragma config LVP   = OFF   // Programacion en baja tension desactivada (RB3 libre)
#pragma config CPD   = OFF   // Sin proteccion de la EEPROM
#pragma config WRT   = OFF   // Sin proteccion de escritura de la Flash
#pragma config CP    = OFF   // Sin proteccion del codigo

#define _XTAL_FREQ 4000000   // Frecuencia del cristal; la usa __delay_ms()

#include <xc.h>

/*
 * Tabla de conversion: numero -> segmentos encendidos.
 * Display de CATODO comun: un 1 enciende el segmento.
 * Bit:   7  6  5  4  3  2  1  0
 * Seg:  dp  g  f  e  d  c  b  a
 */
const unsigned char digitos[10] = {
    0x3F,   // 0 -> a b c d e f
    0x06,   // 1 -> b c
    0x5B,   // 2 -> a b d e g
    0x4F,   // 3 -> a b c d g
    0x66,   // 4 -> b c f g
    0x6D,   // 5 -> a c d f g
    0x7D,   // 6 -> a c d e f g
    0x07,   // 7 -> a b c
    0x7F,   // 8 -> todos
    0x6F    // 9 -> a b c d f g
};
/* Si tu display es de ANODO comun, el comun va a +5V y hay que invertir
 * los bits: PORTD = ~digitos[n]; */

void main(void)
{
    unsigned char n = 0;     // Numero que se muestra (0 a 9)

    ADCON1 = 0x06;           // PORTA y PORTE como digitales (por defecto son analogicos)
    TRISD  = 0x00;           // Todo PORTD como salida (0 = salida, 1 = entrada)
    PORTD  = 0x00;           // Display apagado al arrancar

    while (1)                // Bucle infinito: un microcontrolador nunca "termina"
    {
        PORTD = digitos[n];  // Saca por PORTD el patron del numero actual
        __delay_ms(1000);    // Espera 1 segundo

        n++;                 // Pasa al siguiente numero
        if (n > 9)           // Despues del 9...
            n = 0;           // ...vuelve a empezar en 0
    }
}