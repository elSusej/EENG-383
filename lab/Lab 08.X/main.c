//--------------------------------------------------------------------
// Name:            Jesus Ledezma and Leland Longan
// Date:             
// Purp:            Lab08
//
// Assisted:        The entire class of EENG 383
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
#include <pic18f25k22.h>

#include "mcc_generated_files/mcc.h"
#pragma warning disable 520     // warning: (520) function "xyz" is never called  3
#pragma warning disable 1498    // fputc.c:16:: warning: (1498) pointer (unknown)

#define     NUM_SAMPLES     256
uint8_t NEW_SAMPLE = false; //from inlab, remove later perchance

void INIT_PIC(void);
void myTMR0ISR(void);

typedef enum {MIC_IDLE, MIC_WAIT_FOR_TRIGGER,MIC_ACQUIRE} myTMR0states_t;
myTMR0states_t currentState = MIC_IDLE;
uint8_t upperThreshold = 138;
uint8_t lowerThreshold = 118;
uint8_t fillBuffer = false;
uint16_t bufferIndex = 0;

uint8_t S[NUM_SAMPLES] = {0};
uint16_t crossings[30];

//----------------------------------------------
// Main "function"
//----------------------------------------------

void main(void) {
    
    uint16_t i;
    char cmd;
    uint8_t crossingsIdx;
    uint16_t sum;
    uint16_t avgT;

    SYSTEM_Initialize();

    // BEFORE enabling interrupts, otherwise that while loop becomes an
    // infinite loop.  Doing this to give EUSART1's baud rate generator time
    // to stablize - this will make the splash screen looks better
    TMR0_WriteTimer(0x0000);
    INTCONbits.TMR0IF = 0;
    while (INTCONbits.TMR0IF == 0);

    TMR0_SetInterruptHandler(myTMR0ISR);
    INTERRUPT_GlobalInterruptEnable();
    INTERRUPT_PeripheralInterruptEnable();

    printf("inLab 08\r\n");
    printf("Microphone Lab, NO JUMPERS NEEDED\r\n");
    printf("Dev'21\r\n");
    printf("> "); // print a nice command prompt

    for (;;) {

        if (EUSART1_DataReady) { // wait for incoming data on USART
            cmd = EUSART1_Read();
            switch (cmd) { // and do what it tells you to do

                case '?':
                    printf("------------------------------\r\n");
                    printf("?: Help menu\r\n");
                    printf("o: k\r\n");
                    printf("Z: Reset processor\r\n");
                    printf("z: Clear the terminal\r\n");
                    printf("T/t: Increase/decrease threshold 138 - 118\r\n");
                    printf("f: gather 512 sample from the microphone and calculate the frequency\r\n");
                    printf("s: gather %d samples from ADC\r\n", NUM_SAMPLES);
                    printf("0-9: switch sampled channel to ANx\r\n");
                    printf("------------------------------\r\n");
                    break;

                    //--------------------------------------------
                    // Reply with "k", used for PC to PIC test
                    //--------------------------------------------    
                case 'o':
                    printf(" k\r\n>");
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
                    for (i = 0; i < 40; i++) printf("\n>");
                    break;
                case 't':
                case 'T':
                    if (cmd == 't') {
                        printf("Threshold Decreased\r\n");
                        upperThreshold -= 5;
                        lowerThreshold += 5;
                        printf("Upper: %d\r\n", upperThreshold);
                        printf("Lower: %d\r\n", lowerThreshold);
                    }
                    else {
                        printf("Threshold Increased\r\n");
                        
                        upperThreshold += 5;
                        lowerThreshold -= 5;
                        
                        printf("Upper: %d\r\n", upperThreshold);
                        printf("Lower: %d\r\n", lowerThreshold);
                    }
                    break;
                case 'f':
                    ADC_SelectChannel(4);
                    fillBuffer = true;
                    
                    while (fillBuffer == true); //wait until samples are collected
                    
                    printf("The last %d ADC samples from the microphone are:\r\n", NUM_SAMPLES);
                    //printf("test element: %d", S[415]);
                    
                    for (i = 0; i <  NUM_SAMPLES; i+=16){ //check this for loop condition
                        printf("\r\nS[%d] ", i);
                        for (uint8_t j = 0; j < 16; j++) {
                            printf("%d ", S[i+j]);
                            //if (S[i+j] <= 128 && S[i+j+1] > 128 && (i+j) != 511) 
                            //{   
                            //    crossings[crossingsIdx] = i+j; 
                            //    crossingsIdx++;
                            
                            //}
                        }
                    }
                    //uint8_t crossingsIdx = 0;
                    crossingsIdx = 0;
                    for (i = 0; i < NUM_SAMPLES - 1; i++) {
                        if ((S[i] <= 128) && (S[i+1] > 128)) {
                            crossings[crossingsIdx++] = i;
                        }
                    }

                    printf("\r\nThe sound wave crossed at the following indicies:\r\n");
                    
                    for(i = 0; i < crossingsIdx; i++) {
                        printf("%d ", crossings[i]);
                    }
                    
                    printf("\r\nThe sound wave had %d periods\r\n", crossingsIdx);
                   
                    sum = 0;
                    
                    for(i = 1; i < crossingsIdx; i++) {
                        sum += crossings[i]-crossings[i-1];
                        printf("%d - %d = %d\r\n", crossings[i],crossings[i-1], crossings[i]-crossings[i-1] );
                    }
                    
                    avgT = sum*25/(crossingsIdx-1); //fix back
                    
                    printf("average period = %d us\r\n", avgT);
                    
                    printf("average frequency = %d Hz\r\n", 1000000/avgT);  
                break;
                default:
                    printf("Unknown key %c\r\n", cmd);
                    break;
            } // end switch
        } // end if
    } // end while 

} // end main

//-----------------------------------------------------------------------------
// Start an analog to digital conversion every 100uS.  Toggle RC1 so that users
// can check how fast conversions are being performed.
//-----------------------------------------------------------------------------


void myTMR0ISR(void) { 
    static uint8_t micSample;
    ADCON0bits.GO_NOT_DONE = 1;
    
    switch(currentState) {
        case MIC_IDLE:
            bufferIndex = 0;
            if (fillBuffer == true) currentState = MIC_WAIT_FOR_TRIGGER;
            break;
        case MIC_WAIT_FOR_TRIGGER:
            micSample = ADRESH;
            if ((micSample > upperThreshold) || (micSample < lowerThreshold)) { //is true?
                //putchar('H');
                //printf("%d", ADRESH);
                currentState = MIC_ACQUIRE; //goes through all states good
            }
            //go to acquire if mic > upperThreshold or mic < lowerThreshold
            
            break;
        case MIC_ACQUIRE:
            micSample = ADRESH;
            S[bufferIndex] = micSample;
            bufferIndex++;
             //it is in fact incrementing a full 512 times
            
            if (bufferIndex == NUM_SAMPLES) {
                currentState = MIC_IDLE;
                fillBuffer = false;
            }
            
            break;
    }
    
    
    TMR0_WriteTimer(0x10000 - (400 - TMR0_ReadTimer()));
    INTCONbits.TMR0IF = 0;
    
    //TEST_PIN_SetHigh(); // Set high when every we start a new conversion
    //NEW_SAMPLE = true; // tell main that we have a new value
    
    //TEST_PIN_SetLow(); // Monitor pulse width to determine how long we are in ISR
// if doesn't work as if TMR0IF is needed here, not needed in inlab apparently
} // end myTMR0ISR
