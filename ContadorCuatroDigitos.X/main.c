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
    // 0    1     2     3     4     5     6     7     8     9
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

unsigned int contador = 0;     // 0 a 9999
unsigned char vueltas = 0;     // llamadas a mostrar()

void main(void) {
    ADCON1 = 0x06;
    TRISA = 0x00; TRISC = 0x00; TRISD = 0x00;
    PORTC = 0x00;
    LATCH_OE = 0;

    while (1) {
        mostrar(contador / 1000,
                (contador / 100) % 10,
                (contador / 10) % 10,
                contador % 10);
        
        vueltas++;
        
        if(vueltas==50){
            vueltas=0;  
            contador++;
        }
        
        if(contador>9999){
            contador=0;
        }
    }
}