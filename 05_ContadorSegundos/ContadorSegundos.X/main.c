/*
 * ============================================================
 *  Contador de segundos 0000-9999 en el display de 7 segmentos
 *  Placa: BK300   -   Micro: PIC16F877A   -   Cristal: 4 MHz
 *  Compilador: XC8
 *
 *  - Los 4 dígitos se muestran por MULTIPLEXADO: se enciende
 *    un dígito cada vez, tan rápido que el ojo los ve todos.
 *  - El contador sube una unidad por segundo (aproximado).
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
#define _XTAL_FREQ 4000000   // Frecuencia del cristal, la usa __delay_ms()

/* ------------------------------------------------------------
 *  PINES DE LA BK300
 *  PORTD es un bus compartido. Cada latch 74HC573 guarda lo que
 *  hay en PORTD cuando su pin LE pasa de 1 a 0.
 * ------------------------------------------------------------ */
#define LATCH_OE   PORTAbits.RA3   // Habilita las salidas de los latches (0 = activas)
#define LATCH_SEG  PORTCbits.RC3   // LE del latch de segmentos (U2)
#define LATCH_DIG  PORTCbits.RC4   // LE del latch de selección de dígito (U3)

/* ------------------------------------------------------------
 *  SELECCIÓN DE DÍGITO
 *  Display de ÁNODO COMÚN: un dígito se activa con un 1.
 *  Los dígitos están en RD4-RD7 (RD0-RD3 van al motor paso a
 *  paso y se dejan siempre a 0).
 *  En esta placa RD4 es el dígito de la DERECHA, así que los
 *  nombres se asignan para que DIG1 sea el de la izquierda.
 * ------------------------------------------------------------ */
#define DIG1    0x80   // 1000 0000 → RD7: izquierda (millares)
#define DIG2    0x40   // 0100 0000 → RD6: centenas
#define DIG3    0x20   // 0010 0000 → RD5: decenas
#define DIG4    0x10   // 0001 0000 → RD4: derecha (unidades)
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
 * ------------------------------------------------------------ */
void escribirSegmentos(unsigned char valor) {
    PORTD = ~valor;                  // Dato invertido en el bus
    LATCH_SEG = 1;                   // El latch copia PORTD
    __delay_us(5);
    LATCH_SEG = 0;                   // y lo retiene
}

/* ------------------------------------------------------------
 *  escribirDigitos: elige qué dígito está encendido.
 * ------------------------------------------------------------ */
void escribirDigitos(unsigned char valor) {
    PORTD = valor;
    LATCH_DIG = 1;
    __delay_us(5);
    LATCH_DIG = 0;
}

/* ------------------------------------------------------------
 *  mostrar: una pasada completa de multiplexado (~20 ms).
 *  d1..d4 son cifras de 0 a 9, de izquierda a derecha.
 *
 *  Para cada dígito, SIEMPRE en este orden:
 *    1) apagar todos  → evita "fantasmas" (ghosting)
 *    2) poner los segmentos del número
 *    3) encender solo ese dígito y esperar 5 ms
 *
 *  4 dígitos x 5 ms = 20 ms por pasada → 50 pasadas por
 *  segundo, suficiente para que el ojo no note el parpadeo.
 * ------------------------------------------------------------ */
void mostrar(unsigned char d1, unsigned char d2,
             unsigned char d3, unsigned char d4) {
    // Dígito 1 (izquierda)
    escribirDigitos(NINGUNO);
    escribirSegmentos(numeros[d1]);
    escribirDigitos(DIG1);
    __delay_ms(5);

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

    // Dígito 4 (derecha)
    escribirDigitos(NINGUNO);
    escribirSegmentos(numeros[d4]);
    escribirDigitos(DIG4);
    __delay_ms(5);
}

/* ------------------------------------------------------------
 *  VARIABLES GLOBALES
 *  Están fuera de las funciones para que leer_boton() y main()
 *  puedan usarlas y conserven su valor entre llamadas.
 * ------------------------------------------------------------ */
unsigned int  contador = 0;   // 0 a 9999. unsigned int (16 bits) porque
                              // unsigned char solo llega a 255
unsigned char vueltas  = 0;   // Pasadas de mostrar() desde el último segundo
unsigned char anterior = 1;   // Último estado leído de K17 (1 = suelto)

/* ------------------------------------------------------------
 *  leer_boton: pone el contador a cero al pulsar K17 (RB0).
 *
 *  K17 tiene resistencia de pull-up: 1 = suelto, 0 = pulsado.
 *  DETECCIÓN DE FLANCO: solo actuamos en el instante en que
 *  pasa de suelto (1) a pulsado (0). Si se mantiene pulsado,
 *  anterior y actual valen 0 y no se repite.
 *
 *  Se llama una vez por pasada (~20 ms), lo que además filtra
 *  los rebotes mecánicos del pulsador.
 * ------------------------------------------------------------ */
void leer_boton(){
    unsigned char actual = PORTBbits.RB0;   // Estado actual de K17

    if (anterior == 1 && actual == 0) {     // Acaba de pulsarse
        contador = 0;
        vueltas  = 0;   // Para que el primer segundo sea completo
    }

    anterior = actual;   // Guardamos el estado para la próxima comparación
}

/* ------------------------------------------------------------
 *  PROGRAMA PRINCIPAL
 * ------------------------------------------------------------ */
void main(void) {
    ADCON1 = 0x06;          // PORTA y PORTE digitales
    TRISA = 0x00;           // Salidas (RA3)
    TRISC = 0x00;           // Salidas (LE de los latches)
    TRISD = 0x00;           // Salidas (bus de datos)
    PORTC = 0x00;           // Latches cerrados al arrancar
    LATCH_OE = 0;           // Salidas de los latches activas
    
    TRISBbits.TRISB0 = 1;   // RB0 entrada (K17)

    while (1) {
        // Separamos el contador en sus 4 cifras:
        //   /  = división entera   (1234 / 10  = 123)
        //   %  = resto             (1234 % 10  = 4)
        mostrar(contador / 1000,          // millares
                (contador / 100) % 10,    // centenas
                (contador / 10) % 10,     // decenas
                contador % 10);           // unidades

        // NO usamos __delay_ms(1000): durante ese segundo no se
        // llamaría a mostrar() y el display se apagaría.
        // En su lugar contamos pasadas: 50 x 20 ms ≈ 1 segundo.
        vueltas++;
        if (vueltas == 50) {
            vueltas = 0;
            contador++;
        }

        // Al pasar de 9999 vuelve a empezar
        if (contador > 9999) {
            contador = 0;
        }

        // Comprobamos K17 (reinicio del contador)
        leer_boton();
    }
}