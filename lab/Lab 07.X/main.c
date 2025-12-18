//--------------------------------------------------------------------
// Name:            Jesus Ledezma and Leland Longan 
// Date:            3/5/2025 
// Purp:            inLab 7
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
#pragma warning disable 520     // warning: (520) function "xyz" is never called  3
#pragma warning disable 1498    // fputc.c:16:: warning: (1498) pointer (unknown)

#define LED_ON      25 
#define LED_OFF     0
#define MAX_BUFFER_SIZE 32

uint8_t baudRateSelected = 1;
uint16_t bitPeriod[6] = {53333, 13333, 6666, 3333, 1666, 833};
uint8_t userEnter8bit(void);
void decodeIntoASCII(char msg[]);

void myTMR1ISR(void);
char IRtransmitBuffer[MAX_BUFFER_SIZE];
uint8_t transmitStart = false;
uint8_t transmitBusy = false;
uint16_t bitPeriodInTMR1Counts = 13333; // 1200 Baud default

void myEUSART2ISR(void);
char IRreceiveBuffer[MAX_BUFFER_SIZE];
typedef enum{IDLE, RECEIVING, LAST_BYTE} EUSART2_STATE;
EUSART2_STATE currentState = IDLE;
uint8_t rBufferIdx;
uint8_t CS;

uint8_t receiveBusy = false;
uint8_t receiveNewMessage = false;

typedef enum {
    TX_IDLE, TX_START_BIT, TX_DATA_BITS, TX_STOP_BIT
} myTXstates_t;

myTXstates_t tmr1ISRstate = TX_IDLE;
uint8_t checkSumSent = false;

char letter = '0';


//----------------------------------------------
// Main "function"
//----------------------------------------------

void main(void) {

    uint8_t i;
    uint8_t source;
    uint8_t target;
    uint8_t checkSumComputed = 0;
    char cmd;

    SYSTEM_Initialize();
    EPWM2_LoadDutyValue(LED_OFF);

    // BEFORE enabling interrupts, otherwise that while loop becomes an
    // infinite loop.  Doing this to give EUSART1's baud rate generator time
    // to stabelize - this will make the splash screen looks better
    TMR1_WriteTimer(0x0000);
    PIR1bits.TMR1IF = 0;
    while (PIR1bits.TMR1IF == 0);
    

    // Since EUSART2 is double buffered, clear out any garbage with two reads from those buffers
    if (EUSART2_DataReady) (void) EUSART2_Read();
    if (EUSART2_DataReady) (void) EUSART2_Read();

    TMR1_SetInterruptHandler(myTMR1ISR);
    EUSART2_SetRxInterruptHandler(myEUSART2ISR);
    INTERRUPT_PeripheralInterruptEnable();
    INTERRUPT_GlobalInterruptEnable();


    printf("Lab 7\r\n");
    printf("Receive and decode an IR character\r\n");
    printf("Dev'21 Board wiring\r\n");
    printf("Install a jumper wire from RC0 to RB7 ONLY AFTER unplugging PICKit3\r\n");
    printf("Install a jumper over IR_TX header pins\r\n");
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
                    printf("Tx msg: ");
                    for (uint8_t k = 2; k < MAX_BUFFER_SIZE-4; k++) {
                        if (IRtransmitBuffer[k] == '\0') break;
                        printf("%c", IRtransmitBuffer[k]);
                    }
                    printf("\r\nMy identity: %x\r\n", source);
                    printf("TX address: %x\r\n", target);
                    printf("receiveNewMessage = %s\r\n", receiveNewMessage ? "true" : "false");
                    switch (baudRateSelected) {
                        case 0: printf("300 Baud\r\n");
                            break;
                        case 1: printf("1200 Baud\r\n");
                            break;
                        case 2: printf("2400 Baud\r\n");
                            break;
                        case 3: printf("4800 Baud\r\n");
                            break;                                           
                        case 4: printf("9600 Baud\r\n");
                            break;
                        case 5: printf("19200 Baud\r\n");
                            break;
                        default: printf("1200 Baud\r\n");
                            break;
                    }
                    //("PR2: %d\r\n", PR2);
                    printf("-------------------------------------------------\r\n");
                    printf("?: help menu\r\n");
                    printf("o: k\r\n");
                    printf("Z: Reset processor\r\n");
                    printf("z: Clear the terminal\r\n");
                    printf("b: set the Baud rate\r\n");
                    printf("m: create a NULL terminated message with SRC and DEST prefix.\r\n");
                    printf("s: set Source transmit identity\r\n");
                    printf("d: set Destination transmit target\r\n");
                    
                    printf("S: Send ""%c"" using IR transmitter\r\n", letter);
                    printf("R: use EUSART2 to decode character\r\n");
                    
                    printf("M: Monitor all IR traffic.\r\n");
                    printf("x/X: decode tx/RX message.\r\n");
                    
                    printf("r: reset EUSART2\r\n");
                    printf("p/P: decrease/increase PWM period by 1us\r\n");
                    printf("-------------------------------------------------\r\n");
                    break;

                    //--------------------------------------------
                    // Reply with "ok", used for PC to PIC test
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
                    // Transmit letter through ECCP2 IR transmitter   
                    // Determine start-up and shut-down times  IR pulse -> IR decoder
                    // Determine fastest transmission rate to get good characters
                    //--------------------------------------------  
                case 'b':
                    printf("Choose the index of the target baud rate\r\n");
                    printf("0: 300 baud\r\n");
                    printf("1: 1200 baud\r\n");
                    printf("2: 2400 baud\r\n");
                    printf("3: 4800 baud\r\n");                    
                    printf("4: 9600 baud\r\n");
                    printf("5: 19200 baud\r\n");
                    while (EUSART1_DataReady);
                    baudRateSelected = EUSART1_Read() - '0';
                    switch (baudRateSelected) {
                        case 0: SPBRGH2 = 0xD0;
                            SPBRG2 = 0x54;
                            break;
                        case 1: SPBRGH2 = 0x34;
                            SPBRG2 = 0x14;
                            break;
                        case 2: SPBRGH2 = 0x1A;
                            SPBRG2 = 0x0A;
                            break;
                        case 3: SPBRGH2 = 0x0D;
                            SPBRG2 = 0x05;
                            break;                            
                        case 4: SPBRGH2 = 0x06;
                            SPBRG2 = 0x82;
                            break;
                        case 5: SPBRGH2 = 0x03;
                            SPBRG2 = 0x40;
                            break;
                        default: SPBRGH2 = 0x34;
                            SPBRG2 = 0x14;
                            break;
                    }
                    printf("Baud rate assigned %02x:%02x\r\n", SPBRGH2, SPBRG2);
                    break;
                case 'm':
                    uint8_t k;
                    char readChar;
                    checkSumComputed = 0;
                    printf("Enter a message, hit return when done.\r\n");
                    printf("> "); // print a nice command prompt
                    
                    IRtransmitBuffer[0] = source;
                    IRtransmitBuffer[1] = target;
                    
                    checkSumComputed += IRtransmitBuffer[0];
                    checkSumComputed += IRtransmitBuffer[1];
                    
                    while (EUSART1_DataReady);
                    
                    for (k = 2; k < MAX_BUFFER_SIZE-4; k++){
                        readChar = EUSART1_Read();
                        if (readChar == '\r') break;
                        IRtransmitBuffer[k] = readChar;
                        checkSumComputed += IRtransmitBuffer[k];
                        EUSART1_Write(IRtransmitBuffer[k]);
                    }
                    
                    IRtransmitBuffer[k] = '\0';
                    IRtransmitBuffer[k+1] = checkSumComputed;
                    
                    printf("\r\nCreated\r\n");
                    
                    printf("    Message: ");
                    for (k = 2; k < MAX_BUFFER_SIZE-4; k++) {
                        if (IRtransmitBuffer[k] == '\0') break;
                        printf("%c", IRtransmitBuffer[k]);
                    }
                    printf("\r\n    Checksum: %d\r\n", checkSumComputed);
                    break;
                case 's':
                    printf("Enter a 3 digit source address\r\n");
                    source = userEnter8bit();
                    break;
                    
                case 'd':
                    printf("Enter a 3 digit destination address\r\n");
                    target = userEnter8bit();
                    break;
                                    
                case 'S':
                    // Preface character with a '0' bit
                    
                    transmitStart = true;
                    while(transmitStart);
                    
                    printf("Transmitted\r\n");
                    printf("    Message: "); //probably have to fix how message is printed
                        
                        for (k = 2; k < MAX_BUFFER_SIZE-4; k++)
                        {
                            if (IRtransmitBuffer[k] == '\0') break;
                            printf("%c", IRtransmitBuffer[k]);
                        }
                        
                    printf("\r\n    Checksum computed: %d\r\n", checkSumComputed);
                    printf("Sender address:    %d\r\n", IRtransmitBuffer[0]);
                    printf("Target address:    %d\r\n", IRtransmitBuffer[1]);
                    
                
                    break;

                    //--------------------------------------------
                    // Read the a character from EUSART2 FIFO
                    //--------------------------------------------
                case 'R':
                    if (receiveNewMessage) {
                        checkSumComputed = 0;
                        printf("Received\r\n");
                        printf("    Message: "); //probably have to fix how message is printed
                        
                        checkSumComputed += IRreceiveBuffer[0];
                        checkSumComputed += IRreceiveBuffer[1];
                        
                        for (k = 2; k < MAX_BUFFER_SIZE-4; k++)
                        {
                            if (IRreceiveBuffer[k] == '\0') break;
                            printf("%c", IRreceiveBuffer[k]);
                            checkSumComputed += IRreceiveBuffer[k];
                        }
                        
                        printf("\r\n    Checksum computed: %d\r\n", checkSumComputed);
                        
                        for (k = 0; k < MAX_BUFFER_SIZE; k++) {
                            if (IRreceiveBuffer[k] == '\0') {
                                printf("    Checksum received: %d\r\n", IRreceiveBuffer[k+1]);
                                break;
                            }
                        }
                        
                        printf("Sender address:    %d\r\n", IRreceiveBuffer[0]);
                        printf("Target address:    %d\r\n", IRreceiveBuffer[1]);
                        receiveNewMessage = false;
                    }
                    else printf("No message, receiveNewMessage = false\r\n");
                    break;
                    
                case 'M':
                    printf("Hit any key to exit\r\n");
                    printf("SRC DEST    CHECK   MESSAGE\r\n");
                    while(!PIR1bits.RC1IF) { //
                        if (receiveNewMessage) {
                            printf("%d %d   %d  ", IRreceiveBuffer[0], IRreceiveBuffer[1], IRreceiveBuffer[CS]); //probably have to fix how message is printed
                        
                            for (k = 2; k < MAX_BUFFER_SIZE-4; k++)
                            {
                            if (IRreceiveBuffer[k] == '\0') break;
                            printf("%c", IRreceiveBuffer[k]);
                        }   
                            
                            printf("\r\n");
                        }
                        
                        receiveNewMessage = false;
                        
                        
                    }
                    break;
                case 'x':
                case 'X':
                    if (cmd == 'x') {
                        printf("Tx buffer contents\r\n");
                        decodeIntoASCII(IRtransmitBuffer);
                    }
                    else {
                        printf("Rx buffer contents\r\n");
                        decodeIntoASCII(IRreceiveBuffer);
                    }
                    break;
                    //--------------------------------------------
                    // reset EUSART2 in case it needs doing
                    //--------------------------------------------                
                case 'r':
                    RCSTA2bits.CREN = 0; // Try restarting EUSART2
                    RCSTA2bits.CREN = 1;
                    printf("Just reset EUSART2\r\n");
                    break;

                    //--------------------------------------------
                    // Change the period of the PWM and as a consequence the frequency
                    //--------------------------------------------                
                case 'p':
                case 'P':
                    if (cmd == 'p') PR2 -= 4;
                    if (cmd == 'P') PR2 += 4;
                    printf("Period = %d\r\n", PR2);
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
// My TMR1 ISR to handle incoming characters from IR decoder
//----------------------------------------------

void myTMR1ISR(void) { //its NOT an ISR triggering issue -> baud rate perhchance?
    uint8_t bit;
    static uint8_t j;
    static uint8_t mask;
    
        switch (tmr1ISRstate) {
            case TX_IDLE: //can get here good
                EPWM2_LoadDutyValue(LED_OFF);
                j = 0;
                checkSumSent = false;
                if (transmitStart) tmr1ISRstate = TX_START_BIT;
                break;
            case TX_START_BIT: //can get here good as well
                EPWM2_LoadDutyValue(LED_ON);
                letter = IRtransmitBuffer[j];
                mask = 0b00000001;
                bit = 0;
                tmr1ISRstate = TX_DATA_BITS;
                break;
            case TX_DATA_BITS:
                
                 if (mask == 0) {
                    EPWM2_LoadDutyValue(LED_OFF);
                    tmr1ISRstate = TX_STOP_BIT;
                } else {if ((letter & mask) != 0) EPWM2_LoadDutyValue(LED_OFF);
                    else EPWM2_LoadDutyValue(LED_ON);}

                mask = mask << 1;
                bit++;
                //if (bit >= 8) tmr1ISRstate = TX_STOP_BIT; 
                break;
            
            case TX_STOP_BIT:
                //putchar(IRtransmitBuffer[j]);
                
                EPWM2_LoadDutyValue(LED_OFF); //Needed? when mask is 0 this is set anyways?
                
                //if (checkSumSent == true) { //checkSumSent is never true, why?
                if (checkSumSent == true) {
                    tmr1ISRstate = TX_IDLE;
                    transmitStart = false;
                    //receiveNewMessage = true;
                }
                else { //we can get here
                    
                    if (letter == '\0') { //is never '0' -> yes ofc it has to be compared to NULL lmao we get here now
                        checkSumSent = true;
                    }
                    j++;
                    tmr1ISRstate = TX_START_BIT;
                }
                break;  
        }
        TMR1_WriteTimer(0x10000 - bitPeriod[baudRateSelected]); // 6666 = 2400 Baud maybr set this after a full character is sent?
        PIR1bits.TMR1IF = 0;
    }

uint8_t userEnter8bit(void) { //ask about in office hours? //convert back to decimal later
    uint8_t sum = 0;
    char ch;
    printf("Type in numbers and hit return when done\r\n");
    printf("> "); // print a nice command prompt
    
    while (EUSART1_DataReady);
    
    do {
        ch = EUSART1_Read();
        EUSART1_Write(ch);
        if (ch <= '9' && ch >= '0') sum = 10*sum + (ch-'0');
    } while (ch != '\r');
    
    printf("\n");
    
    int s = (int) sum;
    return s;
}

void decodeIntoASCII(char msg[]) {
    for (uint8_t msgIndex = 0; msgIndex < MAX_BUFFER_SIZE; msgIndex++) {
        printf(" %2d: %02x %c\r\n", msgIndex, msg[msgIndex], msg[msgIndex]);
    }
}

void myEUSART2ISR(void) { //not triggering?
    
    if (RCSTA2bits.OERR) {  // Check and clear Overrun Error
        RCSTA2bits.CREN = 0;
        RCSTA2bits.CREN = 1;
    }
    
    switch(currentState) {
        case IDLE:
            rBufferIdx = 0;
            IRreceiveBuffer[rBufferIdx] = RCREG2;
            currentState = RECEIVING;
            receiveBusy = true;
            break;
        case RECEIVING:
            if(receiveBusy) {
                rBufferIdx++;
                IRreceiveBuffer[rBufferIdx] = RCREG2;
                if (IRreceiveBuffer[rBufferIdx] == '\0') currentState = LAST_BYTE; //problematic?
            }
            break;
        case LAST_BYTE:
            rBufferIdx++;
            IRreceiveBuffer[rBufferIdx] = RCREG2;
            CS = rBufferIdx;
            
            currentState = IDLE;
            receiveBusy = false;
            receiveNewMessage = true;
            break;
    }
    PIR3bits.RC2IF = 0;
}