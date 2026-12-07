#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON
#pragma config LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#include <xc.h>
#define _XTAL_FREQ 4000000

#define LATCH_OE   PORTAbits.RA3
#define LATCH_SEG  PORTCbits.RC3
#define LATCH_DIG  PORTCbits.RC4

#define DIG1    0x10
#define DIG2    0x20
#define DIG3    0x40
#define DIG4    0x80
#define NINGUNO 0x00

const unsigned char numeros[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

void escribirSegmentos(unsigned char valor) {
    PORTD = ~valor;                       // ánodo común
    LATCH_SEG = 1; __delay_us(5); LATCH_SEG = 0;
}

void escribirDigitos(unsigned char valor) {
    PORTD = valor;
    LATCH_DIG = 1; __delay_us(5); LATCH_DIG = 0;
}

void mostrar(unsigned char d1, unsigned char d2,
             unsigned char d3, unsigned char d4) {
    // Dígito 1
    escribirDigitos(NINGUNO);         // 1) apagar todos
    escribirSegmentos(numeros[d1]);   // 2) poner el número
    escribirDigitos(DIG1);            // 3) encender este dígito
    __delay_ms(5);

    // Dígito 2: TU PARTE
    escribirDigitos(NINGUNO);         // 1) apagar todos
    escribirSegmentos(numeros[d2]);   // 2) poner el número
    escribirDigitos(DIG2);            // 3) encender este dígito
    __delay_ms(5);
    
    // Dígito 3: TU PARTE
    escribirDigitos(NINGUNO);         // 1) apagar todos
    escribirSegmentos(numeros[d3]);   // 2) poner el número
    escribirDigitos(DIG3);            // 3) encender este dígito
    __delay_ms(5);
    
    // Dígito 4: TU PARTE
    escribirDigitos(NINGUNO);         // 1) apagar todos
    escribirSegmentos(numeros[d4]);   // 2) poner el número
    escribirDigitos(DIG4);            // 3) encender este dígito
    __delay_ms(5);
}

void main(void) {
    ADCON1 = 0x06;
    TRISA = 0x00; TRISC = 0x00; TRISD = 0x00;
    PORTC = 0x00;
    LATCH_OE = 0;

    while (1) {
        mostrar(1, 2, 3, 4);
    }
}