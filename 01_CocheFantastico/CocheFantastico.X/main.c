/*
 * ============================================================
 *  Coche fantástico
 *  Placa: BK300   -   Micro: PIC16F877A   -   Cristal: 4 MHz
 *  Compilador: XC8
 *
 *  - Una luz recorre los 8 LEDs de un lado a otro (rebote).
 * ============================================================
 */

/* ------------------------------------------------------------
 *  BITS DE CONFIGURACIÓN
 *  Se graban en el chip junto al programa y fijan cómo arranca
 *  el PIC. No se pueden cambiar desde el código en ejecución.
 * ------------------------------------------------------------ */
#pragma config FOSC  = HS    // Oscilador de cristal. En esta placa XT no arrancaba
#pragma config WDTE  = OFF   // Watchdog desactivado (si no, reiniciaría el PIC solo)
#pragma config PWRTE = ON    // Espera ~72 ms al encender a que la tensión se estabilice
#pragma config BOREN = ON    // Reinicia el PIC si la tensión baja demasiado
#pragma config LVP   = OFF   // Sin programación en baja tensión: libera el pin RB3
#pragma config CPD   = OFF   // EEPROM sin protección de lectura
#pragma config WRT   = OFF   // Memoria de programa sin protección de escritura
#pragma config CP    = OFF   // Código sin protección (se puede leer con el PICkit)

#include <xc.h>              // Nombres de registros y bits del PIC (PORTD, TRISB...)

// Frecuencia del cristal en Hz. __delay_ms() la usa para calcular
// cuántos ciclos esperar. Si no coincide con el cristal real,
// los tiempos salen mal.
#define _XTAL_FREQ 4000000

/* ------------------------------------------------------------
 *  PINES DE LA BK300 (según el esquema)
 *  Los LEDs y el display comparten el bus PORTD. Cada uno tiene
 *  un latch 74HC573 que "fotografía" PORTD cuando su pin LE
 *  pasa de 1 a 0 y mantiene ese valor después.
 * ------------------------------------------------------------ */
#define LATCH_OE   PORTAbits.RA3   // Habilita las salidas de los latches (0 = activas)
#define LATCH_LED  PORTCbits.RC5   // LE del latch de los 8 LEDs (U5)

/* ------------------------------------------------------------
 *  escribirLeds: muestra un byte en los 8 LEDs.
 *  Cada bit de 'valor' corresponde a un LED.
 * ------------------------------------------------------------ */
void escribirLeds(unsigned char valor) {
    PORTD = valor;       // 1) Ponemos el dato en el bus
    LATCH_LED = 1;       // 2) Latch "transparente": copia lo que hay en PORTD
    __delay_us(5);       //    pequeña espera para asegurar la copia
    LATCH_LED = 0;       // 3) Latch "cerrado": retiene el valor aunque PORTD cambie
}

/* ------------------------------------------------------------
 *  PROGRAMA PRINCIPAL
 * ------------------------------------------------------------ */
void main(void) {
    // --- Configuración de puertos ---
    ADCON1 = 0x06;          // PORTA y PORTE digitales (por defecto son analógicos)

    // TRIS indica la dirección de cada pin: 1 = entrada (I), 0 = salida (O)
    TRISA = 0x00;           // PORTA salidas (necesitamos RA3)
    TRISC = 0x00;           // PORTC salidas (pines LE de los latches)
    TRISD = 0x00;           // PORTD salidas (bus de datos)

    PORTC = 0x00;           // Todos los latches cerrados al arrancar
    LATCH_OE = 0;           // Activamos las salidas de los latches

    // --- Variables del efecto ---
    unsigned char haciaIzq = 1;   // Dirección: 1 = izquierda, 0 = derecha
    unsigned char v = 0x01;       // Patrón de LEDs: un solo bit encendido

    // --- Bucle infinito: un microcontrolador nunca "termina" ---
    while (1) {
        escribirLeds(v);    // Mostramos la posición actual
        __delay_ms(100);    // Velocidad del efecto

        // ¿Hemos llegado a un extremo? Entonces cambiamos de sentido
        if (v == 0x80) haciaIzq = 0;   // 1000 0000: extremo izquierdo
        if (v == 0x01) haciaIzq = 1;   // 0000 0001: extremo derecho

        // Desplazamos el bit encendido una posición
        // El cast (unsigned char) evita avisos: en C, << y >> trabajan con int
        if (haciaIzq == 1)
            v = (unsigned char)(v << 1);
        else
            v = (unsigned char)(v >> 1);
    }
}
