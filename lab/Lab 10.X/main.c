//--------------------------------------------------------------------
// Name:             Jesus Ledezma and Leland Longan
// Date:            
// Purp:            Lab10
//------------------------------------------------------------------------
#include "mcc_generated_files/mcc.h"
#include "sdCard.h"
#pragma warning disable 520     // warning: (520) function "xyz" is never called  3
#pragma warning disable 1498    // fputc.c:16:: warning: (1498) pointer (unknown)

#define N                   32
#define RATE                3200           // 1:1 prescaler at (3200 counts) * (1us / 16 counts) = 200 us

#define BLOCK_SIZE          512
#define MAX_NUM_BLOCKS      4
#define SINE_WAVE_ARRAY_LENGTH 26

uint8_t redBuffer[BLOCK_SIZE];
uint8_t blueBuffer[BLOCK_SIZE];

void myTMR0ISR(void);
typedef enum {BLUE, RED} buffer;
buffer bufferToFill = BLUE;

uint8_t redBufferFull = false;
uint8_t blueBufferFull = false;
uint8_t fillBuffer = false;

uint8_t redBufferEmpty = false; //redBuffer used for playback and case 'r'
uint8_t pullAudio = false;
uint8_t sdReadDone = false;
typedef enum {BEING_EMPTIED, WAITING, IDLE} state;
buffer isrPlayState = WAITING;

uint16_t sampleRate = 1600; //need 100 us interrupt 
//----------------------------------------------
// Main "function"
//----------------------------------------------

void main(void) {
   
    uint8_t status;
    uint32_t sdCardAddress = 0x00000000;
    //uint8_t sin[N] = {128, 153, 177, 199, 219, 234, 246, 254, 255, 254, 246, 234, 219, 199, 177, 153, 128, 103, 79, 57, 37, 22, 10, 2, 0, 2, 10, 22, 37, 57, 79, 103};
    uint16_t i;
    char cmd;
    uint8_t volumeAdjust = 1;

    SYSTEM_Initialize();
    CS_SetHigh();
    EPWM1_LoadDutyValue(0);
    // Provide Baud rate generator time to stabilize before splash screen
    TMR0_WriteTimer(0x0000);
    INTCONbits.TMR0IF = 0;
    while (INTCONbits.TMR0IF == 0);
    
    TMR0_SetInterruptHandler(myTMR0ISR);

    INTERRUPT_GlobalInterruptEnable();
    INTERRUPT_PeripheralInterruptEnable();

    printf("Lab 10\r\n");
    printf("Analog waveform generator\r\n");
    printf("Dev'21\r\n");
    printf("\r\n> "); // print a nice command prompt
    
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
                    printf("-------------------------------------------------\r\n");
                    printf("i: Initialize SD card\r\n");
                    printf("-------------------------------------------------\r\n");
                    printf("a/A decrease/increase read address\r\n");
                    printf("r: read a block of %d bytes from SD card\r\n", BLOCK_SIZE);
                    printf("1: write perfect 26 value sine wave to 128 blocks\r\n");
                    printf("-------------------------------------------------\r\n");
                    printf("+/-: Increase/Decrease the sample rate by 10 us\r\n");
                    printf("W: Write microphone => SD card at 1600 us\r\n");
                    printf("P: Play from SD card to PWM -> LPF -> Audio\r\n");
                    printf("s: spool memory to a csv file\r\n");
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


                //case '+':
                 //   volumeAdjust -= 1;
                   // break;

                //case '-':
                  //  volumeAdjust += 1;
                    //break;

                    //---------------------------------------------------------------
                    // write to the PIC's PWM to generate sine wave
                    //---------------------------------------------------------------
                case 'S':
                    printf("Connect jumper over the RC2/LPF_in header pins.\r\n");
                    printf("Connect Channel 1 scope probe to RC2.\r\n");
                    printf("Connect Channel 2 scope probe to LPF_out.\r\n");

                    EPWM1_LoadDutyValue(0);
                    printf("Currently generating a 0%% duty cycle PWM waveform on RC2.\r\n");
                    printf("Press any key to change this to 100%.\r\n");
                    while (EUSART1_DataReady == false);
                    (void) EUSART1_Read();

                    EPWM1_LoadDutyValue(256);
                    printf("Currently generating a 100%% duty cycle PWM waveform on RC2.\r\n");
                    printf("Press any key to exit.\r\n");
                    while (EUSART1_DataReady == false);
                    (void) EUSART1_Read();

                    break;


                    //---------------------------------------------------------------
                    // write to the PIC's PWM to generate sine wave
                    //---------------------------------------------------------------
                /*case 's':
                    printf("Connect jumper over the RC2/LPF_in header pins.\r\n");
                    printf("Connect Channel 1 scope probe to RC2.\r\n");
                    printf("Connect Channel 2 scope probe to LPF_out.\r\n");
                    printf("Press ""x"" to exit.\r\n");
                    printf("Press any other key to step through sine table.\r\n\n");

                    index = 0;
                    do {
                        EPWM1_LoadDutyValue(sin[index]);
                        printf("Current LoadDutyValue = %d\r\n", sin[index]);
                        while (EUSART1_DataReady == false);
                        index = (index + 1)&0b00011111;
                    } while (EUSART1_Read() != 'x');

                    EPWM1_LoadDutyValue(0); // Park PWM at 0% duty cycle
                    printf("Exit PWM\r\n");
                    break;
                 */ 
                    //---------------------------------------------------------------
                    // write to the PIC's PWM to generate sine wave
                    //---------------------------------------------------------------
                /*case 'p':
                    printf("Connect jumper over the RC2/LPF_in header pins.\r\n");
                    printf("Connect Channel 1 scope probe to RC2.\r\n");
                    printf("Connect Channel 2 scope probe to LPF_out.\r\n");
                    printf("Press any key to exit.\r\n");

                    while (EUSART1_DataReady == false) {

                        TMR0_WriteTimer(TMR0_ReadTimer() + 0xFFFF - RATE);
                        INTCONbits.TMR0IF = 0;
                        while (TMR0_HasOverflowOccured() == false);

                        // EPWM1_LoadDutyValue(sin[index]);
                        EPWM1_LoadDutyValue(sin[index] >> volumeAdjust);
                        index = (index + 1)&0b00011111;

                    } // end while

                    EPWM1_LoadDutyValue(0); // Park PWM at 0% duty cycle
                    (void) EUSART1_Read(); // discard the junk character used to get us out of the loop                
                    printf("Exit PWM\r\n");
                    break;
                 */
                case 'P':
                    
                    printf("You may terminate playback at anytime with a keypress.\r\n");
                    printf("Press any key to start\r\n");
                    
                    while(EUSART1_DataReady == false); //wait until key is pressed
                    (void) EUSART1_Read(); // clear flag
                    
                    sdCardAddress = 0x00000000;
                    pullAudio = true;
                    SDCARD_ReadBlock(sdCardAddress, redBuffer);
                    
                    while(EUSART1_DataReady == false){
                        if (redBufferEmpty == true) {
                            sdCardAddress += BLOCK_SIZE;
                            if (sdCardAddress >= 0x04000000) {
                                printf("Playback Complete.\r\n ");
                                break;
                            }
                            sdReadDone = false;
                            SDCARD_ReadBlock(sdCardAddress, redBuffer);
                            sdReadDone = true;
                        }   
                    }
                    pullAudio = false;
                    EPWM1_LoadDutyValue(0);
                    sdCardAddress = 0x00000000;
                    (void) EUSART1_Read();
                    
                    
                    
                    break;
                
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
                        printf("Hi");
                        while ((status = SDCARD_PollWriteComplete()) == WRITE_NOT_COMPLETE);
                        
                        loopSDcardAddress += 512; //needed???
                        
                        // Slow down the write sequence to insure that blocks are written
                        TMR1_WriteTimer(0x0000);
                        PIR1bits.TMR1IF = 0;
                        while (PIR1bits.TMR1IF == 0);
                        
                        
                    } // end for blockCount
                    printf("4 blocks have been stored\r\n");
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
                            printf("%04x", sdCardAddress >> 16);
                            TMR1_WriteTimer(0x0000);
                            PIR1bits.TMR1IF = 0;
                            while (PIR1bits.TMR1IF == 0);
                        }
                        else if (blueBufferFull == true) {
                            SDCARD_WriteBlock(sdCardAddress, blueBuffer);
                            while ((status = SDCARD_PollWriteComplete()) == WRITE_NOT_COMPLETE);
                            blueBufferFull = false;
                            sdCardAddress += BLOCK_SIZE; //this is needed to write continuous blocks right?
                            printf("%04x", sdCardAddress >> 16);
                            
                            TMR1_WriteTimer(0x0000);
                            PIR1bits.TMR1IF = 0;
                            while (PIR1bits.TMR1IF == 0);
                        }
                    }
                    fillBuffer = false;
                    (void) EUSART1_Read();
                    
                    printf("%04x", sdCardAddress >> 16);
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
                    
                    sdCardAddress = 0x00000000;
                    
                    
                    printf("To close the file follow these instructions:\r\n");
                    printf("\r\nRight mouse click on the upper left of the PuTTY window\r\n");
                    printf("Select: Change settings...\r\n");
                    printf("Select: Logging\r\n");
                    printf("Select: Session logging: None\r\n");
                    printf("Select: Apply\r\n");
                    
                    break;    
                    //--------------------------------------------
                    // If something unknown is hit, tell user
                    //--------------------------------------------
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
    static uint16_t bufferIdx = 0;
    static uint16_t playbackIdx = 0;
    
    if (fillBuffer == true) {
       ADCON0bits.GO_NOT_DONE = 1; 
       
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
    } else if(pullAudio == true) { 
        
        switch(isrPlayState) {
            case IDLE:
                playbackIdx = 0;
                isrPlayState = BEING_EMPTIED;
                break;
            case BEING_EMPTIED:
                EPWM1_LoadDutyValue(redBuffer[playbackIdx]);
                playbackIdx++;
                if (playbackIdx == BLOCK_SIZE) isrPlayState = WAITING;
                break;
            case WAITING:
                playbackIdx = 0;
                redBufferEmpty = true;
                if (sdReadDone) {
                    isrPlayState = BEING_EMPTIED;
                    redBufferEmpty = false;
                }
                break;
        }
        
        
    }
    
    
    TMR0_WriteTimer(TMR0_ReadTimer() + (0x10000 - sampleRate));   // More accurate
    INTCONbits.TMR0IF = 0;

}