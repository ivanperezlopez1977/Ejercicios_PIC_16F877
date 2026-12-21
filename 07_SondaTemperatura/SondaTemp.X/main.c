/*
 * ============================================================
 *  08 - Termostato con alarma (DS18B20 + relé + zumbador)
 *  Placa: BK300   -   Micro: PIC16F877A   -   Cristal: 4 MHz
 *  Compilador: XC8
 *
 *  - Muestra la temperatura (como el ejercicio 07).
 *  - RELÉ (calefacción): se activa por debajo del MÍNIMO y se
 *    desactiva al superar el mínimo + 0,5 °C (histéresis).
 *    El punto del último dígito se enciende cuando el relé está activo.
 *  - ZUMBADOR (alarma): pita de forma intermitente por encima del MÁXIMO.
 *
 *  Pulsadores:
 *    K17 (RB0): cambia de modo -> normal / editar mínimo / editar máximo
 *    K18 (RB1): sube el límite que se está editando (+1 °C)
 *    K19 (RB2): baja el límite que se está editando (-1 °C)
 *    K20 (RB3): cambia entre °C y °F (solo en modo normal)
 *               Al cambiar se muestra "°C" o "°F" durante ~1 s.
 *               Los límites y el control siguen siempre en °C.
 *
 *  Display:
 *    " 23.5"  temperatura (modo normal), en °C o en °F
 *    "  °C"   / "  °F"  durante ~1 s al pulsar K20
 *    "L 20"   editando el mínimo (Low)
 *    "H 28"   editando el máximo (High)
 *    "----"   el sensor no responde (relé y zumbador apagados)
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

#define DQ         PORTAbits.RA1   // Bus 1-Wire del DS18B20 (U10)
#define DQ_TRIS    TRISAbits.TRISA1

// Relé y zumbador van a través del ULN2003 (U1): 1 = activado
#define ZUMBADOR   PORTEbits.RE0   // Zumbador ACTIVO: pita solo con ponerlo a 1
#define RELE       PORTEbits.RE1   // Relé (LED9 indica su estado)

// Pulsadores en RB0-RB2, con pull-up: 1 = suelto, 0 = pulsado
#define BTN_MODO   0x01   // K17 (RB0)
#define BTN_MAS    0x02   // K18 (RB1)
#define BTN_MENOS  0x04   // K19 (RB2)
#define BTN_UNIDAD 0x08   // K20 (RB3). RB3 es también PGM, pero con LVP = OFF
                          // queda libre como entrada normal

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
#define SEG_MENOS   0x40   // g          -> "-"
#define SEG_PUNTO   0x80   // punto decimal
#define SEG_L       0x38   // d e f      -> "L"
#define SEG_H       0x76   // b c e f g  -> "H"
#define SEG_GRADO   0x63   // a b f g    -> "°" (cuadradito arriba)
#define SEG_C       0x39   // a d e f    -> "C"
#define SEG_F       0x71   // a e f g    -> "F"

/* ------------------------------------------------------------
 *  MODOS DE FUNCIONAMIENTO
 * ------------------------------------------------------------ */
#define MODO_NORMAL      0
#define MODO_EDITAR_MIN  1
#define MODO_EDITAR_MAX  2

/* ------------------------------------------------------------
 *  VARIABLES GLOBALES
 * ------------------------------------------------------------ */
unsigned char pantalla[4];          // Patrones de los 4 dígitos (izquierda a derecha)

unsigned char modo = MODO_NORMAL;
signed char   tMin = 20;            // Límite mínimo en °C (relé)
signed char   tMax = 28;            // Límite máximo en °C (zumbador)

int           decimas = 0;          // Última temperatura en décimas de °C (235 = 23,5)
unsigned char lecturaValida = 0;    // 1 si el sensor ha respondido
unsigned char alarma = 0;           // 1 si hay que hacer sonar el zumbador

unsigned char fahrenheit = 0;           // 0 = mostrar en °C, 1 = mostrar en °F
unsigned char avisoUnidad = 0;          // Pasadas que quedan mostrando "°C"/"°F"

unsigned char botonesAnterior = 0x0F;   // Estado previo de RB0-RB3 (sueltos)
unsigned char pasadas = 0;              // Contador de pasadas (ritmo del zumbador)

/* ============================================================
 *  DISPLAY
 * ============================================================ */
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

// Una pasada de multiplexado: ~20 ms
void mostrarSegmentos(void) {
    escribirDigitos(NINGUNO); escribirSegmentos(pantalla[0]); escribirDigitos(DIG1); __delay_ms(5);
    escribirDigitos(NINGUNO); escribirSegmentos(pantalla[1]); escribirDigitos(DIG2); __delay_ms(5);
    escribirDigitos(NINGUNO); escribirSegmentos(pantalla[2]); escribirDigitos(DIG3); __delay_ms(5);
    escribirDigitos(NINGUNO); escribirSegmentos(pantalla[3]); escribirDigitos(DIG4); __delay_ms(5);
}

/* ------------------------------------------------------------
 *  pantallaTemperatura: " 23.5", "-4.0"... (igual que el ejercicio 07)
 *  En °F convierte antes de mostrar. Si el relé está activo,
 *  enciende el punto del último dígito.
 * ------------------------------------------------------------ */
void pantallaTemperatura(void) {
    if (!lecturaValida) {
        pantalla[0] = pantalla[1] = pantalla[2] = pantalla[3] = SEG_MENOS;
        return;
    }

    // °F = °C x 9/5 + 32. En décimas: F10 = C10 x 9 / 5 + 320
    // (125 °C = 1250 -> x9 = 11250, cabe en un int de 16 bits)
    // Rango del sensor: -55 °C ... 125 °C  =  -67,0 °F ... 257,0 °F
    int v = fahrenheit ? (decimas * 9) / 5 + 320 : decimas;
    unsigned char negativo = 0;
    if (v < 0) { negativo = 1; v = -v; }

    unsigned char centenas = (unsigned char)(v / 1000);
    unsigned char decenas  = (unsigned char)((v / 100) % 10);
    unsigned char unidades = (unsigned char)((v / 10) % 10);
    unsigned char decima   = (unsigned char)(v % 10);

    pantalla[2] = numeros[unidades] | SEG_PUNTO;
    pantalla[3] = numeros[decima];

    if (negativo) {
        if (decenas > 0) { pantalla[0] = SEG_MENOS;  pantalla[1] = numeros[decenas]; }
        else             { pantalla[0] = SEG_BLANCO; pantalla[1] = SEG_MENOS; }
    } else {
        if (centenas > 0) { pantalla[0] = numeros[centenas]; pantalla[1] = numeros[decenas]; }
        else {
            pantalla[0] = SEG_BLANCO;
            pantalla[1] = (decenas > 0) ? numeros[decenas] : SEG_BLANCO;
        }
    }

    // Indicador de calefacción: punto en el último dígito
    if (RELE) pantalla[3] |= SEG_PUNTO;
}

/* ------------------------------------------------------------
 *  pantallaLimite: "L 20", "H 28", "L -5"
 *  Letra a la izquierda y el valor alineado a la derecha.
 *  Los límites van de -9 a 99 °C, así que caben en 3 dígitos.
 * ------------------------------------------------------------ */
void pantallaLimite(unsigned char letra, signed char valor) {
    pantalla[0] = letra;

    if (valor < 0) {
        pantalla[1] = SEG_BLANCO;
        pantalla[2] = SEG_MENOS;
        pantalla[3] = numeros[-valor];             // -9 ... -1
    } else if (valor < 10) {
        pantalla[1] = SEG_BLANCO;
        pantalla[2] = SEG_BLANCO;
        pantalla[3] = numeros[valor];              // 0 ... 9
    } else {
        pantalla[1] = SEG_BLANCO;
        pantalla[2] = numeros[valor / 10];         // 10 ... 99
        pantalla[3] = numeros[valor % 10];
    }
}

/* ------------------------------------------------------------
 *  pantallaUnidad: "  °C" o "  °F", para confirmar el cambio
 * ------------------------------------------------------------ */
void pantallaUnidad(void) {
    pantalla[0] = SEG_BLANCO;
    pantalla[1] = SEG_BLANCO;
    pantalla[2] = SEG_GRADO;
    pantalla[3] = fahrenheit ? SEG_F : SEG_C;
}

// Decide qué se ve según el modo actual
void actualizarPantalla(void) {
    if (avisoUnidad > 0)              pantallaUnidad();
    else if (modo == MODO_EDITAR_MIN) pantallaLimite(SEG_L, tMin);
    else if (modo == MODO_EDITAR_MAX) pantallaLimite(SEG_H, tMax);
    else                              pantallaTemperatura();
}

/* ============================================================
 *  1-WIRE (igual que el ejercicio 07)
 * ============================================================ */
unsigned char ow_reset(void) {
    unsigned char presencia;
    DQ = 0;
    DQ_TRIS = 0;
    __delay_us(480);
    DQ_TRIS = 1;
    __delay_us(70);
    presencia = (DQ == 0);
    __delay_us(410);
    return presencia;
}

void ow_escribirBit(unsigned char bit) {
    if (bit) {
        DQ = 0; DQ_TRIS = 0;
        __delay_us(3);
        DQ_TRIS = 1;
        __delay_us(60);
    } else {
        DQ = 0; DQ_TRIS = 0;
        __delay_us(60);
        DQ_TRIS = 1;
        __delay_us(5);
    }
}

unsigned char ow_leerBit(void) {
    unsigned char bit;
    DQ = 0; DQ_TRIS = 0;
    __delay_us(1);
    DQ_TRIS = 1;
    __delay_us(5);
    bit = DQ;
    __delay_us(55);
    return bit;
}

void ow_escribirByte(unsigned char valor) {
    for (unsigned char i = 0; i < 8; i++) {
        ow_escribirBit(valor & 0x01);
        valor >>= 1;
    }
}

unsigned char ow_leerByte(void) {
    unsigned char valor = 0;
    for (unsigned char i = 0; i < 8; i++) {
        valor >>= 1;
        if (ow_leerBit()) valor |= 0x80;
    }
    return valor;
}

#define DS_SKIP_ROM   0xCC
#define DS_CONVERT_T  0x44
#define DS_READ_PAD   0xBE

/* ============================================================
 *  PULSADORES
 *
 *  Leemos los tres a la vez y detectamos los flancos con
 *  operaciones de bits, sin un if por cada botón:
 *
 *    anterior  = 1 1 1   (todos sueltos)
 *    actual    = 1 0 1   (K18 pulsado)
 *    ~actual   = 0 1 0
 *    pulsados  = anterior & ~actual = 0 1 0  -> K18 acaba de pulsarse
 *
 *  Un bit sale a 1 solo si ANTES estaba suelto (1) y AHORA
 *  está pulsado (0): es la misma detección de flanco de
 *  siempre, pero para varios botones de golpe.
 * ============================================================ */
void leerPulsadores(void) {
    unsigned char actual   = PORTB & 0x0F;              // Solo RB0-RB3
    unsigned char pulsados = botonesAnterior & (unsigned char)~actual;
    botonesAnterior = actual;

    if (pulsados == 0) return;                          // Nada nuevo

    // K17: siguiente modo (normal -> mínimo -> máximo -> normal)
    if (pulsados & BTN_MODO) {
        modo++;
        if (modo > MODO_EDITAR_MAX) modo = MODO_NORMAL;
    }

    // K20: cambiar °C <-> °F (solo en modo normal)
    if ((pulsados & BTN_UNIDAD) && modo == MODO_NORMAL) {
        fahrenheit = !fahrenheit;
        avisoUnidad = 50;           // 50 pasadas x 20 ms = ~1 s mostrando la unidad
    }

    // K18 / K19: ajustar el límite del modo actual.
    // Se mantiene siempre tMin < tMax y dentro de -9 ... 99 °C.
    if (modo == MODO_EDITAR_MIN) {
        if ((pulsados & BTN_MAS)   && tMin < tMax - 1) tMin++;
        if ((pulsados & BTN_MENOS) && tMin > -9)       tMin--;
    } else if (modo == MODO_EDITAR_MAX) {
        if ((pulsados & BTN_MAS)   && tMax < 99)       tMax++;
        if ((pulsados & BTN_MENOS) && tMax > tMin + 1) tMax--;
    }

    actualizarPantalla();   // Que el cambio se vea al instante
}

/* ============================================================
 *  CONTROL: decide el estado del relé y de la alarma
 *  a partir de la última lectura.
 * ============================================================ */
void controlar(void) {
    // Seguridad: si no sabemos la temperatura, todo apagado
    if (!lecturaValida) {
        RELE = 0;
        alarma = 0;
        return;
    }

    // RELÉ con histéresis de 0,5 °C:
    //   enciende por debajo de tMin y apaga al llegar a tMin + 0,5.
    //   Entre ambos valores NO cambia: mantiene su estado anterior.
    int minimo = tMin * 10;                 // En décimas, como 'decimas'
    if (decimas < minimo)           RELE = 1;
    else if (decimas >= minimo + 5) RELE = 0;

    // ALARMA: por encima del máximo
    alarma = (decimas > tMax * 10);
}

/* ------------------------------------------------------------
 *  pasada: lo que se hace cada ~20 ms mientras el sensor mide.
 *  Refresca el display, atiende los pulsadores y hace sonar
 *  el zumbador de forma intermitente si hay alarma.
 * ------------------------------------------------------------ */
void pasada(void) {
    mostrarSegmentos();
    leerPulsadores();

    // Cuenta atrás del aviso "°C"/"°F". Al terminar, vuelve la temperatura
    if (avisoUnidad > 0) {
        avisoUnidad--;
        if (avisoUnidad == 0) actualizarPantalla();
    }

    pasadas++;
    // Bit 4 del contador: cambia cada 16 pasadas (~320 ms)
    // -> pitido de ~0,3 s encendido y ~0,3 s apagado
    if (alarma) ZUMBADOR = (pasadas & 0x10) ? 1 : 0;
    else        ZUMBADOR = 0;
}

/* ============================================================
 *  PROGRAMA PRINCIPAL
 * ============================================================ */
void main(void) {
    ADCON1 = 0x06;          // PORTA y PORTE digitales
    TRISA  = 0x02;          // RA1 entrada (1-Wire), resto salidas
    TRISB  = 0xFF;          // PORTB entradas (pulsadores; el teclado 4x4 queda inactivo)
    TRISC  = 0x00;          // Salidas (LE de los latches)
    TRISD  = 0x00;          // Salidas (bus de datos)
    TRISE  = 0x00;          // RE0 zumbador, RE1 relé (y modo PSP desactivado)
    PORTE  = 0x00;          // Relé y zumbador apagados
    PORTC  = 0x00;          // Latches cerrados al arrancar
    LATCH_OE = 0;           // Salidas de los latches activas

    actualizarPantalla();   // "----" hasta la primera lectura

    while (1) {
        // --- 1) Pedimos una medida ---
        if (ow_reset()) {
            ow_escribirByte(DS_SKIP_ROM);
            ow_escribirByte(DS_CONVERT_T);
        }

        // --- 2) 750 ms de espera: refresco + pulsadores + zumbador ---
        for (unsigned char i = 0; i < 38; i++) {
            pasada();
        }

        // --- 3) Leemos la temperatura ---
        if (ow_reset()) {
            ow_escribirByte(DS_SKIP_ROM);
            ow_escribirByte(DS_READ_PAD);
            unsigned char lsb = ow_leerByte();
            unsigned char msb = ow_leerByte();

            int crudo = (int)(((unsigned int)msb << 8) | lsb);   // 1/16 °C
            decimas = (crudo * 10) / 16;
            lecturaValida = 1;
        } else {
            lecturaValida = 0;
        }

        // --- 4) Relé y alarma según la nueva lectura ---
        controlar();
        actualizarPantalla();
    }
}