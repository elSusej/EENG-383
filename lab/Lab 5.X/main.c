//--------------------------------------------------------------------
// Name:           Jesus Ledezma and Leland Longan 
// Date:             
// Purp:           Lab05
//
// Assisted:         
// Assisted by:     Microchips 18F26K22 Tech Docs 
//-
//- Academic Integrity Statement: I certify that, while others may have
//- assisted me in brain storming, debugging and validating this program,
//- the program itself is my own work. I understand that submitting code
//- which is the work of other individuals is a violation of the course
//- Academic Integrity Policy and may result in a zero credit for the
//- assignment, or course failure and a report to the Academic Dishonesty
//- Board. I also understand that if I knowingly give my original work to
//- another individual that it could also result in a zero credit for the
//- assignment, or course failure and a report to the Academic Dishonesty
//- Board.
//------------------------------------------------------------------------
#include "mcc_generated_files/mcc.h"
#include <inttypes.h>
#pragma warning disable 520     // warning: (520) function "xyz" is never called  
#pragma warning disable 1498    // fputc.c:16:: warning: (1498) pointer (unknown)

#define DUTY_INC    0x08
#define PERIOD_ADJUST 13 //13 * 16 results in a 208 millisecond adjustment
#define NUM_COLOR 6

uint8_t duty1 = 255; //EPWM1 is r s
uint8_t duty2 = 255; //EPWM2 is g
uint8_t duty3 = 255; //EPWM3 is b

uint8_t colorTour = false;
uint8_t edgeIdx = 0;
uint8_t overflowCounts = 0;
uint16_t step;


void changePWM(char color, uint8_t changeType);
void colorTourISR(void);

#if NUM_COLOR == 6

uint16_t deltaRed[NUM_COLOR] = {0x0000, 0x0000, 0x0001, 0x0000, 0x0000, 0xFFFF};
uint16_t deltaGre[NUM_COLOR] = {0x0001, 0x0000, 0x0000, 0xFFFF, 0x0000, 0x0000};
uint16_t deltaBlu[NUM_COLOR] = {0x0000, 0xFFFF, 0x0000, 0x0000, 0x0001, 0x0000};

//indices of following 
//arrays rep vertices:        yellow, red, fuchsia, blue, turquoise, green
uint16_t initRed[NUM_COLOR] = {0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF};
uint16_t initGre[NUM_COLOR] = {0x00, 0xFF, 0xFF, 0xFF, 0x00, 0x00};
uint16_t initBlu[NUM_COLOR] = {0xFF, 0xFF, 0x00, 0x00, 0x00, 0xFF};

#elif NUM_COLOR == 3

uint16_t deltaRed[NUM_COLOR] = {0x0000, 0x0001, 0xFFFF};
uint16_t deltaGre[NUM_COLOR] = {0x0001, 0xFFFF, 0x0000};
uint16_t deltaBlu[NUM_COLOR] = {0xFFFF, 0x0000, 0x0001};

//indices of following 
//arrays rep vertices:        yellow, fuchsia,  turquoise
uint16_t initRed[NUM_COLOR] = {0x00, 0x00, 0xFF};
uint16_t initGre[NUM_COLOR] = {0x00, 0xFF, 0x00};
uint16_t initBlu[NUM_COLOR] = {0xFF, 0x00, 0x00};
#endif

//----------------------------------------------
// Main "function"
//----------------------------------------------

void main(void) {
    uint8_t i;
    
    char cmd;

    SYSTEM_Initialize();
    
    // Not necessary, but this delay allows the baud rate generator to 
    // stablize before printing the splash screen on reset. If you are going to
    // do this, then make sure to put delay BEFORE enabling TMR interrupt.
    TMR0_WriteTimer(0x0000);
    INTCONbits.TMR0IF = 0;
    while(TMR0_HasOverflowOccured() == false);
    
    INTERRUPT_GlobalInterruptEnable(); // ISR not working? - you probably 
    INTERRUPT_PeripheralInterruptEnable(); // forgot to add these 2 lines
    TMR2_SetInterruptHandler(colorTourISR);
    
    EPWM1_LoadDutyValue(duty1);
    EPWM2_LoadDutyValue(duty2);
    EPWM3_LoadDutyValue(duty3);
    
    printf("inLab 05\r\n");
    printf("Color Cube\r\n");
    printf("Dev'21 board wiring\r\n");
    printf("RC2 <-> Red LED");
    printf("\r\n> "); // print a nice command prompt

    for (;;) {
        if (EUSART1_DataReady) { // wait for incoming data on USART
            cmd = EUSART1_Read();
            switch (cmd) { // and do what it tellsa you to do
                case '?':
                    printf("------------------------------\r\n");
                    printf("Red:   %x\r\n", duty1);
                    printf("Green: %x\r\n", duty2);
                    printf("Blue:  %x\r\n", duty3);
                    printf("------------------------------\r\n");
                    
                    printf("?: Help menu\r\n");
                    printf("Z: Reset processor\r\n");
                    printf("z: Clear the terminal\r\n");
                    printf("R/r: increase/decrease Red intensity\r\n");
                    printf("G/g: increase/decrease Green intensity\r\n");
                    printf("B/b: increase/decrease Blue intensity\r\n");
                    printf("C/c: start/stop color cycle\r\n");
                    printf("a: All LEDs off\r\n");
                    printf("+/-: increase/decrease the color tour speed\r\n");
                    //above are commands wanted for the lab
                    printf("------------------------------\r\n");
                    break;
                    //--------------------------------------------
                    // Reset the processor after clearing the terminal
                    //--------------------------------------------                      
                case 'Z':
                    for (i = 0; i < 40; i++) printf("\n");
                    RESET();
                    break;

                    //--------------------------------------------
                    // Clear the terminal
                    //--------------------------------------------                      
                case 'z':
                    for (i = 0; i < 40; i++) printf("\n");
                    break;

                    //--------------------------------------------
                    // If something unknown is hit, tell user
                    //--------------------------------------------
                case'R':
                    changePWM('r', true);
                    break;
                case 'r':
                    changePWM('r', false);
                    break;
                case 'G':
                    changePWM('g', true);
                    break;
                case 'g':
                    changePWM('g', false);
                    break;
                case 'B':
                    changePWM('b', true);
                    break;
                case 'b':
                    changePWM('b', false);
                    break;
                case 'C':
                    printf("colorTour = true\r\n");
                    colorTour = true;
                    edgeIdx = 0; // if want to start at first vertex at start of every color tour
                    break;
                case 'c':
                    printf("colorTour = false\r\n");               
                    colorTour = false;
                    break;
                case 'a':
                    printf("turn off leds\r\n");
                    
                    duty1 = 0xFF;
                    duty2 = 0xFF;
                    duty3 = 0xFF;
                           
                    EPWM1_LoadDutyValue(duty1);
                    EPWM2_LoadDutyValue(duty2);
                    EPWM3_LoadDutyValue(duty3);
                    break;
                case '+':
                    if (PR2 <= 0xFF - PERIOD_ADJUST) PR2 += PERIOD_ADJUST;
                    break;
                case '-':
                    if (PR2 > PERIOD_ADJUST) PR2 -= PERIOD_ADJUST; 
                    break;
                default:
                    printf("Unknown key %c\r\n", cmd);
                    break;
            } // end switch
        } // end if
    } // end while 
} // end main


void changePWM(char color, uint8_t changeType) { //if changeType = true, increase, else decrease
    switch (color) {
        case 'r':
            if (changeType) {
                if (duty1 <= 0xFF - DUTY_INC) duty1 += DUTY_INC;
                EPWM1_LoadDutyValue(duty1);
            }
            else{
                if (duty1 >= DUTY_INC) duty1 -= DUTY_INC;
                EPWM1_LoadDutyValue(duty1);
            }
            break;
        case 'g':
            if (changeType) {
                if (duty2 <= 0xFF - DUTY_INC) duty2 += DUTY_INC;
                EPWM2_LoadDutyValue(duty2);
            }
            else{
                if (duty2 >= DUTY_INC) duty2 -= DUTY_INC;
                EPWM2_LoadDutyValue(duty2);
            }
            break;
        case 'b':
            if (changeType) {
                if (duty3 <= 0xFF - DUTY_INC) duty3 += DUTY_INC;
                EPWM3_LoadDutyValue(duty3);
            }
            else{
                if (duty3 >= DUTY_INC) duty3 -= DUTY_INC;
                EPWM3_LoadDutyValue(duty3);
            }
            break;
    }
    
}

void colorTourISR(void){
    overflowCounts++;
    if (overflowCounts >= 16) {
        overflowCounts = 0;
        if (colorTour) {
        
        duty1 += deltaRed[edgeIdx];
        duty2 += deltaGre[edgeIdx];
        duty3 += deltaBlu[edgeIdx];
        
        EPWM1_LoadDutyValue(duty1);
        EPWM2_LoadDutyValue(duty2);
        EPWM3_LoadDutyValue(duty3);
        
        step++;
        if (step >= 256) {
            step = 0;
            edgeIdx = (edgeIdx + 1) % NUM_COLOR;
            
            duty1 = initRed[edgeIdx];
            duty2 = initGre[edgeIdx];
            duty3 = initBlu[edgeIdx];
            
            EPWM1_LoadDutyValue(duty1);
            EPWM2_LoadDutyValue(duty2);
            EPWM3_LoadDutyValue(duty3);
         
        }
        
    } /*else {  
            // Ensure LEDs stay off when the tour is stopped
            EPWM1_LoadDutyValue(0xFF);
            EPWM2_LoadDutyValue(0xFF);
            EPWM3_LoadDutyValue(0xFF);
        }
        else {
        EPWM1_LoadDutyValue(initRed[edgeIdx]);
        EPWM2_LoadDutyValue(initGre[edgeIdx]);
        EPWM3_LoadDutyValue(initBlu[edgeIdx]);
    }*/
    }
    PIR1bits.TMR2IF = 0;
}
