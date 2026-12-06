#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON
#pragma config LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#include <xc.h>
#define _XTAL_FREQ 4000000

#define LATCH_OE   PORTAbits.RA3
#define LATCH_SEG  PORTCbits.RC3   // U2: segmentos
#define LATCH_DIG  PORTCbits.RC4   // U3: dígitos

#define DIG1    0x10   // 0001 0000 ? RD4 a 1
#define DIG2    0x20   // 0010 0000 ? RD5 a 1
#define DIG3    0x40   // 0100 0000 ? RD6 a 1
#define DIG4    0x80   // 1000 0000 ? RD7 a 1
#define NINGUNO 0x00   // todos apagados

const unsigned char numeros[10] = {
    0x3F,  // 0 ? a b c d e f
    0x06,  // 1 ? b c
    0x5B,  // 2 ? a b d e g
    0x4F,  // 3 ? a b c d g
    0x66,  // 4 ? b c f g
    0x6D,  // 5 ? a c d f g
    0x7D,  // 6 ? a c d e f g
    0x07,  // 7 ? a b c
    0x7F,  // 8 ? todos
    0x6F   // 9 ? a b c d f g
};

void escribirSegmentos(unsigned char valor) {
    PORTD = ~valor;    // ánodo común: invertimos (1 ? 0 = encendido)
    LATCH_SEG = 1; __delay_us(5); LATCH_SEG = 0;
}

void escribirDigitos(unsigned char valor) {
    PORTD = valor;
    LATCH_DIG = 1; __delay_us(5); LATCH_DIG = 0;
}

void main(void) {
    ADCON1 = 0x06;
    TRISA = 0x00; TRISC = 0x00; TRISD = 0x00;
    PORTC = 0x00;
    LATCH_OE = 0;

    escribirDigitos(DIG1);          // solo el primer dígito activo

    while (1) {
        for (unsigned char i = 0; i < 10; i++) {
            escribirSegmentos(numeros[i]);   // dibuja el número i
            __delay_ms(500);                 // medio segundo
        }
    }
}