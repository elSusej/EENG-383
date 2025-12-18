//--------------------------------------------------------------------
// Name:            Jesus Ledezma and Leland Longan
// Date:             
// Purp:            Lab 09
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
#include "mcc_generated_files/mcc.h"
#include "sdCard.h"
#pragma warning disable 520     // warning: (520) function "xyz" is never called  3
#pragma warning disable 1498    // fputc.c:16:: warning: (1498) pointer (unknown)

#define BLOCK_SIZE          512
#define MAX_NUM_BLOCKS      4
#define SINE_WAVE_ARRAY_LENGTH 26

uint8_t redBuffer[BLOCK_SIZE];
uint8_t blueBuffer[BLOCK_SIZE];

// Large arrays need to be defined as global even though you may only need to 
// use them in main.  This quirk will be important in the next two assignments.

void myTMR0ISR(void);
typedef enum {BLUE, RED} buffer;
buffer bufferToFill = BLUE;

uint8_t redBufferFull = false;
uint8_t blueBufferFull = false;
uint8_t fillBuffer = false;
uint16_t bufferIdx = 0;

uint16_t sampleRate = 1600; //need 100 us interrupt 

//----------------------------------------------
// Main "function"
//----------------------------------------------

void main(void) {
    
    uint8_t status;
    uint16_t i;
    uint32_t sdCardAddress = 0x00000000;
    char cmd, letter;

    letter = '0';

    SYSTEM_Initialize();
    CS_SetHigh();

    // Provide Baud rate generator time to stabilize before splash screen
    TMR0_WriteTimer(0x0000);
    INTCONbits.TMR0IF = 0;
    while (INTCONbits.TMR0IF == 0);

    TMR0_SetInterruptHandler(myTMR0ISR);

    INTERRUPT_GlobalInterruptEnable();
    INTERRUPT_PeripheralInterruptEnable();

    printf("Lab 09\r\n");
    printf("Signal Acquisition\r\n");
    printf("Dev'21\r\n");
    printf("No configuration of development board\r\n> "); // print a nice command prompt    
    
    SPI2_Close();
    SPI2_Open(SPI2_DEFAULT);
    
    for (;;) {

        if (EUSART1_DataReady) { // wait for incoming data on USART
            cmd = EUSART1_Read();
            switch (cmd) { // and do what it tells you to do

                    //--------------------------------------------
                    // Reply with help menu
                    //--------------------------------------------
                case '?':
                    printf("\r\n-------------------------------------------------\r\n");
                    printf("SD card address:  ");
                    printf("%04x", sdCardAddress >> 16);
                    printf(":");
                    printf("%04x", sdCardAddress & 0X0000FFFF);
                    printf("\r\n");
                    printf("-------------------------------------------------\r\n");
                    printf("?: help menu\r\n");
                    printf("o: k\r\n");
                    printf("Z: Reset processor\r\n");
                    printf("z: Clear the terminal\r\n");
                    printf("----------------SPI TEST-------------------------\r\n");
                    printf("t: send a Test character over SPI\r\n");
                    printf("-------------------------------------------------\r\n");
                    printf("i: Initialize SD card\r\n");
                    printf("-------------------------------------------------\r\n");
                    printf("a/A decrease/increase read address\r\n");
                    printf("r: read a block of %d bytes from SD card\r\n", BLOCK_SIZE);
                    printf("1: write perfect 26 value sine wave to 128 blocks\r\n");
                    printf("-------------------------------------------------\r\n");
                    printf("+/-: Increase/Decrease the sample rate by 10 us\r\n");
                    printf("W: Write microphone => SD card at 1600 us\r\n");
                    printf("s: spool memory to a csv file\r\n");
                    printf("-------------------------------------------------\r\n");
                    
                    //printf("w: write a block of %d bytes to SD card\r\n", BLOCK_SIZE);
                    //printf("-------------------------------------------------\r\n");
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

                    //--------------------------------------------
                    // Clear the terminal
                    //--------------------------------------------                      
                case 't':                    
                    printf("    Connect oscilloscope channel 1 to PIC header pin RB1 (vertical scale 2v/div)\r\n");
                    printf("    Connect oscilloscope channel 2 to PIC header pin RB3 (vertical scale 2v/div)\r\n");
                    printf("    Trigger on channel 1\r\n");
                    printf("    Set the horizontal scale to 500ns/div\r\n");
                    printf("    Hit any key when ready\r\n");
                    while (!EUSART1_DataReady);
                    (void) EUSART1_Read();

                    printf("sent: %02x  received: %02x\r\n", letter, SPI2_ExchangeByte(letter));
                    letter += 1;
                    break;

                    //-------------------------------------------- 
                    // Init SD card to get it read to perform read/write
                    // Will hang in infinite loop on error.
                    //--------------------------------------------    
                case 'i':
                    SPI2_Close();
                    SPI2_Open(SPI2_DEFAULT);    // Reset the SPI channel for SD card communication
                    SDCARD_Initialize(true);
                    break;

                    //--------------------------------------------
                    // Increase or decrease block address
                    //--------------------------------------------                 
                case 'A':
                case 'a':
                    if (cmd == 'a') {
                        sdCardAddress -= BLOCK_SIZE;
                        if (sdCardAddress >= 0x04000000) {
                            printf("Underflowed to high address\r\n");
                            sdCardAddress = 0x04000000 - BLOCK_SIZE;
                        } else {
                            printf("Decreased address\r\n");
                        }
                    } else {
                        sdCardAddress += BLOCK_SIZE;
                        if (sdCardAddress >= 0x04000000) {
                            printf("Overflowed to low address\r\n");
                            sdCardAddress = 0x00000000;
                        } else {
                            printf("Increased address\r\n");
                        }
                    }

                    // 32-bit integers need printed as a pair of 16-bit integers
                    printf("SD card address:  ");
                    printf("%04x", sdCardAddress >> 16);
                    printf(":");
                    printf("%04x", sdCardAddress & 0X0000FFFF);
                    printf("\r\n");
                    break;

                    //--------------------------------------------
                    // w: write a block of BLOCK_SIZE bytes to SD card
                    //--------------------------------------------
                    
                /*case 'w':
                    for (i = 0; i < BLOCK_SIZE; i++) sdCardBuffer[i] = 255 - i;
                    WRITE_TIME_PIN_SetHigh();
                    SDCARD_WriteBlock(sdCardAddress, sdCardBuffer);
                    while ((status = SDCARD_PollWriteComplete()) == WRITE_NOT_COMPLETE);
                    WRITE_TIME_PIN_SetLow();
                    
                    printf("Write block of decremented 8-bit values:\r\n");
                    printf("    Address:    ");
                    printf("%04x", sdCardAddress >> 16);
                    printf(":");
                    printf("%04x", sdCardAddress & 0X0000FFFF);
                    printf("\r\n");
                    printf("    Status:     %02x\r\n", status);
                    break;
                */
                    //--------------------------------------------
                    // r: read a block of BLOCK_SIZE bytes from SD card                
                    //--------------------------------------------
                case 'r':
                    READ_TIME_PIN_SetHigh();
                    SDCARD_ReadBlock(sdCardAddress, redBuffer);
                    READ_TIME_PIN_SetLow();
                    printf("Read block: \r\n");
                    printf("    Address:    ");
                    printf("%04x", sdCardAddress >> 16);
                    printf(":");
                    printf("%04x", sdCardAddress & 0X0000FFFF);
                    printf("\r\n");
                    hexDumpBuffer(redBuffer);
                    break;
                case '1':
                    const uint8_t sin[SINE_WAVE_ARRAY_LENGTH] = {128, 159, 187, 213, 233, 248,
                        255, 255, 248, 233, 213, 187, 159, 128, 97, 69, 43, 23,
                        8, 1, 1, 8, 23, 43, 69, 97};
                    uint32_t sineIdx = 0;
                    uint32_t loopSDcardAddress = 0x00000000;
                    
                    for (uint8_t blockCount = 0; blockCount < MAX_NUM_BLOCKS; blockCount++) {
                        
                        
                        //for loop to fill the redBuffer with 512 sin wave samples
                        for (i = 0; i < BLOCK_SIZE; i++) { //Needs fixing
                            redBuffer[i] = sin[sineIdx % SINE_WAVE_ARRAY_LENGTH];
                            sineIdx++;
                        }
                        
                        SDCARD_WriteBlock(loopSDcardAddress, redBuffer); //might need separate variable loopSDcardAddress
                        while ((status = SDCARD_PollWriteComplete()) == WRITE_NOT_COMPLETE);
                        
                        loopSDcardAddress += 512; //needed???
                        
                        // Slow down the write sequence to insure that blocks are written
                        TMR1_WriteTimer(0x0000);
                        PIR1bits.TMR1IF = 0;
                        while (PIR1bits.TMR1IF == 0);
                        
                        
                    } // end for blockCount
                    printf("4 blocks have been stored");
                    break;
                case '+':
                case '-':
                    if (cmd == '+') {
                        sampleRate -= 160;
                        printf("sample rate increased\r\n");
                    }
                    else {
                        if (sampleRate - 160 >= 320) sampleRate += 160;
                        printf("sample rate decreased\r\n");
                    }
                    break;
                    //--------------------------------------------
                    // If something unknown is hit, tell user
                    //--------------------------------------------
                case 'W':
                    printf("Press any key to start recording audio and press any key to stop recording..\r\n");
                    sdCardAddress = 0x00000000;
                    ADC_SelectChannel(4);
                    
                    while(EUSART1_DataReady == false); //wait until key is pressed
                    (void) EUSART1_Read(); // clear flag
                    
                    while(EUSART1_DataReady == false) {
                        fillBuffer = true;
                        if (redBufferFull == true) {
                            SDCARD_WriteBlock(sdCardAddress, redBuffer);
                            while ((status = SDCARD_PollWriteComplete()) == WRITE_NOT_COMPLETE);
                            redBufferFull = false;
                            sdCardAddress += BLOCK_SIZE; //this is needed to write continuous blocks right?
                            
                            TMR1_WriteTimer(0x0000);
                            PIR1bits.TMR1IF = 0;
                            while (PIR1bits.TMR1IF == 0);
                        }
                        else if (blueBufferFull == true) {
                            SDCARD_WriteBlock(sdCardAddress, blueBuffer);
                            while ((status = SDCARD_PollWriteComplete()) == WRITE_NOT_COMPLETE);
                            blueBufferFull = false;
                            sdCardAddress += BLOCK_SIZE; //this is needed to write continuous blocks right?
                            
                            TMR1_WriteTimer(0x0000);
                            PIR1bits.TMR1IF = 0;
                            while (PIR1bits.TMR1IF == 0);
                        }
                    }
                    fillBuffer = false;
                    (void) EUSART1_Read();
                    
                    break;
                case 's':
                    printf("You may terminate spooling at anytime with a keypress.\r\n");
                    printf("To spool terminal contents into a file follow these instructions:\r\n");
                    printf("Right mouse click on the upper left of the PuTTY window\r\n");
                    printf("Select: Change settings...\r\n");
                    printf("Select: Logging\r\n");
                    printf("Select: Session logging: All session output\r\n");
                    printf("Log file name: Browse and provide a .csv extension to your file name\r\n");
                    printf("Select: Apply\r\n");
                    printf("Press any key to start\r\n");
                    
                    sdCardAddress = 0x00000000;
                    
                    while(EUSART1_DataReady == false); //wait until key is pressed
                    (void) EUSART1_Read(); // clear flag
                    
                    while(EUSART1_DataReady == false){
                        SDCARD_ReadBlock(sdCardAddress, redBuffer);
                        for(i = 0; i < BLOCK_SIZE; i++) printf("%d\r\n", redBuffer[i]);
                        sdCardAddress += BLOCK_SIZE;
                        if (sdCardAddress >= 0x04000000) {
                            printf("Spooled 512 out of the 512 blocks.\r\n ");
                            break;
                        }
                    } 
                    (void) EUSART1_Read();
                    
                    
                    printf("To close the file follow these instructions:\r\n");
                    printf("\r\nRight mouse click on the upper left of the PuTTY window\r\n");
                    printf("Select: Change settings...\r\n");
                    printf("Select: Logging\r\n");
                    printf("Select: Session logging: None\r\n");
                    printf("Select: Apply\r\n");
                    
                    break;
                default:
                    printf("Unknown key %c\r\n", cmd);
                    break;
            } // end switch

        } // end if
    } // end while 
} // end main


//----------------------------------------------
// As configured, we are hoping to get a toggle
// every 100us - this will require some work.
//
// You will be starting an ADC conversion here and
// storing the results (when you reenter) into a global
// variable and setting a flag, alerting main that 
// it can read a new value.
//
// !!!MAKE SURE THAT TMR0 has 0 TIMER PERIOD in MCC!!!!
//----------------------------------------------

void myTMR0ISR(void) {
    static uint8_t micSample;
     //might cause errors? is this always going to set bufferIdx to 0??
    
    if (fillBuffer == true) {
       ADCON0bits.GO_NOT_DONE = 1; 
       
       //while(ADCON0bits.GO_NOT_DONE); // Wait until the bit clears
       
       micSample = ADRESH;
       
       switch(bufferToFill) {
           case BLUE:
               if (bufferIdx == BLOCK_SIZE) {
                   blueBufferFull = true;
                   bufferToFill = RED;
                   bufferIdx = 0;
                   break;
               }
               blueBuffer[bufferIdx] = micSample;
               bufferIdx++;
               break;
               
           case RED:
               if (bufferIdx == BLOCK_SIZE) {
                   redBufferFull = true;
                   bufferToFill = BLUE;
                   bufferIdx = 0;
                   break;
               }
               redBuffer[bufferIdx] = micSample;
               bufferIdx++;
               break;
       }
    }
    
    TMR0_WriteTimer(TMR0_ReadTimer() + (0x10000 - sampleRate));   // More accurate
    INTCONbits.TMR0IF = 0;

}

/* end of file */
