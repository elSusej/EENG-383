//--------------------------------------------------------------------
// Name:            Jesus Ledezma and Leland Longan
// Date:            4/3/2025
// Purp:            Lab11
//------------------------------------------------------------------------
#include "mcc_generated_files/mcc.h"
#pragma warning disable 520     // warning: (520) function "xyz" is never called  3
#pragma warning disable 1498    // fputc.c:16:: warning: (1498) pointer (unknown)

#define ROM_LENGTH          16            // Add an extra array entry for interpolation
#define RATE                488          //Changed to 488 from 2000 for 30.517 us update rate

#define START_PHASE         3
#define END_PHASE           13

uint8_t generateSin = false;

uint16_t convert(void);
uint8_t sin[64] = {128,	140,	152,	165,	176,	188,	198,	208,	218,	226,	234,	240,	245,	250,	253,	254,	255,	254,	253,	250,	245,	240,	234,	226,	218,	208,	198,	188,	176,	165,	152,	140,	128,	115,	103,	90,	79,	67,	57,	47,	37,	29,	21,	15,	10,	5,	2,	1,	0,	1,	2,	5,	10,	15,	21,	29,	37,	47,	57,	67,	79,	90,	103,	115};


uint16_t phaseIncrement = 0;
uint16_t phaseAccumulator = 0;
uint8_t amplitude = 0;

void main(void) {

    //uint8_t sin[ROM_LENGTH] = {128, 176, 218, 245, 255, 245, 218, 176, 128, 79, 37, 10, 0, 10, 37, 79};
    uint8_t i;
    uint16_t sweepPeriod;
    uint16_t startPhaseIncrement = 3;
    uint16_t endPhaseIncrement = 13;
    char cmd;

    //uint16_t a16, b16, c16, d16;
    //uint32_t a32, b32, c32, d32;
    
    //uint8_t index;

    SYSTEM_Initialize();
    
    // Provide Baud rate generator time to stabilize before splash screen
    TMR0_WriteTimer(0x0000);
    INTCONbits.TMR0IF = 0;
    while (INTCONbits.TMR0IF == 0);

    INTERRUPT_GlobalInterruptEnable();    
    INTERRUPT_PeripheralInterruptEnable();
    
    void DDS_TMR0_ISR(void);
    TMR0_SetInterruptHandler(DDS_TMR0_ISR);
    
    EPWM1_LoadDutyValue(0);

    printf("Lab 11\r\n");
    printf("DDS waveform generator\r\n");
    printf("Dev'21 Board wiring\r\n");
    printf("Connect jumper between RC2 and LPF_in.\r\n");
    printf("Connect jumper between LPF_out and AMP_in.\r\n");
    printf("Connect Channel 1 scope probe to RC2.\r\n");
    printf("Connect Channel 2 scope probe to LPF_out.\r\n");
    printf("\r\n> "); // print a nice command prompt

    for (;;) {

        if (EUSART1_DataReady) { // wait for incoming data on USART
            cmd = EUSART1_Read();
            switch (cmd) { // and do what it tells you to do

                    //--------------------------------------------
                    // Reply with help menu
                    //--------------------------------------------
                case '?':
                    printf("-------------------------------------------------\r\n");
                    printf("--	Fixed                       \r\n");
                    printf("--		Frequency:	%dHz        \r\n", phaseIncrement >> 1);
                    printf("--		Amplitude:	%d        \r\n", amplitude);
                    printf("--	Sweep:                       \r\n");
                    printf("--		Starting:	%dHz        \r\n", startPhaseIncrement >> 1);
                    printf("--		Ending:     %dHz            \r\n", endPhaseIncrement >> 1);
                    printf("--		Duration:	%d ms        \r\n", sweepPeriod );
                    printf("-------------------------------------------------\r\n");
                    printf("?:   help menu\r\n");
                    printf("o:   k\r\n");
                    printf("Z:   reset processor\r\n");
                    printf("z:   clear the terminal\r\n");
                    printf("S/s:   Start/stop fixed frequency sine wave\r\n");
                    printf("f: enter frequency\r\n");
                    printf("A/a: increase/decrease Amplitude select amplitude\r\n");
                    printf("W:   sWeep sine wave \r\n");
                    printf("t: enter sTarting frequency\r\n");
                    printf("e: enter Ending frequency\r\n");
                    printf("d: enter Duration\r\n");
                    
                    printf("+/-: increase/decrease phase increment\r\n");   
                    printf("m:   Math time\r\n");
                    printf("-------------------------------------------------\r\n");
                    break;

                    //--------------------------------------------
                    // Reply with "k", used for PC to PIC test
                    //--------------------------------------------
                case 'o':
                    printf("o:	ok\r\n");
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


                    //---------------------------------------------------------------			
                    // create a sine wave using simple DDS
                    //---------------------------------------------------------------     
                case 's':
                case 'S':
                    if (cmd == 'S') {
                        printf("Generating sine wave with fixed frequency\r\n");
                        generateSin = true;
                    }
                    else {
                        printf("Generation terminated\r\n");
                        generateSin = false;
                    }
                    break;
                case 'a':
                case 'A':
                    if (cmd == 'A') {
                        if (amplitude < 15) amplitude++;
                        else printf("Maximum Amplitude Reached\r\n");
                    }
                    else {
                        if(amplitude > 0) amplitude--;
                        else printf("Amplitude is 0!\r\n");
                    }
                    break;
                case 'W':
                    // The following lines of code took far too long to figure out
                        uint64_t numerator = 16000000ULL * (uint64_t)sweepPeriod;
                        uint32_t sub = endPhaseIncrement - startPhaseIncrement;
                        uint32_t finalResult = (uint32_t)(numerator / 1000 / sub);

                        printf("finalResult = %u", finalResult);
                        while (!EUSART1_DataReady) {
                    for (phaseIncrement = startPhaseIncrement; phaseIncrement < endPhaseIncrement; phaseIncrement++) {
                        
                        TMR1_WriteTimer(0xFFFF - finalResult);
                        PIR1bits.TMR1IF = 0;
                        
                        while (TMR1_HasOverflowOccured() == false) {
                            generateSin = true;
                        }
                        generateSin = false;
                    }
                        }
                    break;
                
                case 'f':
                    phaseIncrement = convert() << 1;
                    printf("\r\nPI is set to %d Hz\r\n", phaseIncrement);
                    printf("\r\nFrequency is set to %d Hz\r\n", phaseIncrement >> 1);
                    break;
                case 'd':
                    sweepPeriod = convert();
                    printf("\r\nSweep Period is set to %d milliseconds\r\n", sweepPeriod);
                    break;
                case 't':
                    startPhaseIncrement = convert() << 1;
                    printf("\r\nStarting frequency is set to %d Hz\r\n", startPhaseIncrement >> 1);
                    break;
                case 'e':
                    endPhaseIncrement = convert() << 1;
                    printf("\r\nEnding frequency is set to %d Hz\r\n", endPhaseIncrement >> 1);
                    break;
                    
                default:
                    printf("Unknown key %c\r\n", cmd);
                    break;
            } // end switch

        } // end if
    } // end while 
} // end main

uint16_t convert(void) {
    uint8_t digit;
    uint8_t readChar;
    uint16_t sum = 0;
    
    printf("Type in a multi-digit decimal number, press enter when done\r\n");
    
    readChar = EUSART1_Read();
    
    while(readChar != '\r') {
        if (readChar >= 48 && readChar <= 57) {
            printf("%c", readChar);
            digit = readChar - '0';
            
            sum *= 10;
            sum += digit;
        }
        readChar = EUSART1_Read();
    }
    
    return sum;
}

void DDS_TMR0_ISR() {
    static uint8_t sinIndex = 0; 
    uint8_t local, ampMasked, duty;
    
    if (generateSin) {
        phaseAccumulator += phaseIncrement;
        sinIndex = phaseAccumulator >> 10;
        
        local = sin[sinIndex];
        
        ampMasked = 0b00001111 & amplitude;
        duty = 0;
        
        for (uint8_t i = 0; i < 4; i++) {
            if ((ampMasked & 1) == 1) {
                duty += local >> (4-i);
            }
            ampMasked = ampMasked >> 1;
        }
        
        EPWM1_LoadDutyValue(duty);
    }
    else {
        phaseAccumulator = 0;
        EPWM1_LoadDutyValue(0);
    }
    
    TMR0_WriteTimer(TMR0_ReadTimer() + (0x10000 - RATE));
    INTCONbits.TMR0IF = 0;
}