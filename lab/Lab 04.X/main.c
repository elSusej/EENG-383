//*****************************************************************
// Name:     Jesus Ledezma and Leland Longan
// Date:    
// Lab:     04
// Purp:    Play Hot Cross Buns (B5, A5, G4) from ISR through terminal
//
// Assisted: The entire EENG 383 class
// Assisted by: Technical documents
//
// Academic Integrity Statement: I certify that, while others may have
// assisted me in brain storming, debugging and validating this program,
// the program itself is my own work. I understand that submitting code
// which is the work of other individuals is a violation of the course
// Academic Integrity Policy and may result in a zero credit for the
// assignment, course failure and a report to the Academic Dishonesty
// Board. I also understand that if I knowingly give my original work to
// another individual that it could also result in a zero credit for the
// assignment, course failure and a report to the Academic Dishonesty
// Board.
//*****************************************************************
#include "mcc_generated_files/mcc.h"
#pragma warning disable 520     // warning: (520) function "xyz" is never called  
#pragma warning disable 1498    // fputc.c:16:: warning: (1498) pointer (unknown)

#define C4 0
#define DS4 1
#define E4 2
#define F4 3
#define FS4 4
#define G4 5
#define GS4 6
#define A5 7
#define AS5 8
#define B5 9
#define C5 10
#define CS5 11
#define D5 12
#define DS5 13
#define E5 14
#define F5 15
#define FS5 16
#define G5 17
#define GS5 18
#define A6 19
#define AS6 20
#define B6 21
#define C6 22
#define CS6 23
#define D6 24

#define NUM_OCTAVES 2
#define HAL 31250
#define QUA 15625
#define HALF 7813
#define SIX 3906
#define DELTA 9375
#define REST 1953
#define NUM_SONGS 4
#define MAX_SONG_LENGTH 56 

//doom, hot cross buns, kirby, spiderman
//background song, test song, success song, failure song
uint16_t notes[NUM_SONGS][MAX_SONG_LENGTH] = {
   {E4, E4, E5, E4, E4, D5, E4, E4, C5, E4, E4, AS5,
    E4, E4, B5, C5, E4, E4, E5, E4, E4, D5, E4, E4, C5, E4,E4,AS5,
    E4, E4, E5, E4, E4, D5, E4, E4, C5, E4, E4, AS5,
    E4, E4, B5, C5, E4, E4, E5, E4, E4, D5, E4, E4, C5, E4,E4, AS5},{B5,A5,G4},
       {F4, G4, A5, B5, A5, B5, C5, G4, C4, G4,//change g4 back in a bit 
        F4, G4, A5, B5, A5, B5, C5, G4, C4, G4,
        F4, G4, A5, B5, A5, B5, C5, G4, C4, G5,
        F5, E5, D5, E5, C5, C6},
            {G4, AS5, G4, AS5, DS5, D5}};
uint16_t duration[NUM_SONGS][MAX_SONG_LENGTH] = {
    {HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF,
HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF,
HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF+HAL,
HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF,
HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF,
HALF, HALF, HALF, HALF, HALF, HALF, HALF, HALF+HAL},{HAL,HAL,HAL},
{HALF, HALF, HALF, HALF, HALF, HALF,
QUA, HALF, QUA, HALF,
HALF, HALF, HALF, HALF, HALF, HALF,
QUA, HALF, QUA, HALF,
HALF, HALF, HALF, HALF, HALF, HALF,
QUA, HALF, QUA, HALF,
QUA, HALF, QUA, HALF, QUA+HALF, QUA+HALF}, 
{HALF, HALF, HALF, HALF, QUA, QUA+HAL}};
uint8_t songLength[NUM_SONGS] = { 56, 3, 36, 6 }; 

uint16_t scale[NUM_OCTAVES*12+1] = {15296,
12864,
12144,
11472,
10816,
10208,
9632,
9088,
8592,
8112,
7648,
7232,
6816,
6432,
6080,
5728,
5408,
5104,
4816,
4560,
4288,
4048,
3824,
3616,
3408,
3216
};

typedef enum{IDLE, PLAY_NOTE, PLAY_REST} tmr0State;
tmr0State tmr0_state = IDLE;
    
uint8_t playNote = false;
uint8_t incNote = false;
uint8_t playingSong = false;
uint8_t song_index = 0;
uint8_t note_index = 0;

void myTMR1ISR(void);
void myTMR0ISR(void);

//*****************************************************************
//*****************************************************************

void main(void) {

    uint8_t i;
    char cmd;
    SYSTEM_Initialize();

    // Not necessary, but this delay allows the baud rate generator to 
    // stablize before printing the splash screen on reset. If you are going to
    // do this, then make sure to put delay BEFORE enabling TMR interrupt.
    TMR1_WriteTimer(0x0000);
    PIR1bits.TMR1IF = 0;
    while (PIR1bits.TMR1IF == 0);

    TMR1_SetInterruptHandler(myTMR1ISR);
    TMR0_SetInterruptHandler(myTMR0ISR);
    INTERRUPT_GlobalInterruptEnable(); // ISR not working? - you probably 
    INTERRUPT_PeripheralInterruptEnable(); // forgot to add these 2 lines
    
printf("MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM+.,,..MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMM:,,,,,,,,,,,,,,,,,MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMMMN,,,,,,,,.......,,,,,,,,MMMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMM::::,,,,..........,,,,,,::,MMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMM,::::,,,,.............,,,,::::MMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMM:::::,,,................,,,,:::::MMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMM=:::::,,..................,,,:::::MMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMM:::::,,....................,,:::~::MMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMM~~:::,,.....................,,::~~:MMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMM~~::,,,,,,,,,,,,,,,,,,,,,,,,,,::~~~MMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMM~~::::=+MMMMMM+~:::=OMMMMMM?~~:::~:MMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMM~~~~=IMMMMMMMMM~~~~$MMMMMMMMM?=~:~IMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMM~~=+MMNNNNNNMM=~:~MMNNNNNNNM8+=~~MMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMM~~~~8888888DDM::::~NDD888888$~~~8MMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMM~~:~ZZZZOO88M:,,,:N88OOZZZZ::~,MMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMM+~::OZOOOOD.,:,.,:,.8OOOZZ=,::NMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMM~~:::,,.,,,,,DM~,,,,,...,,,:~MMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMM===~~~:::,,:N88DM::::::::~~~=MMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMMM+I??+=~:::~~~:~:::~==+???MMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM?+=~~:::::::~~=+?MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM$++=~~~~:::~~=++=MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMO~:+I=======++:=MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM~:,.:..:..,.::~MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM+::,+,,=,:~,::NMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM==,~..,..:.I+MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM===~~~~~===MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMI~====OMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n"
       "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM\r\n");

       
    printf("Lab 04\r\n");
    printf("Interrupt Music Box\r\n");
    printf("RB5 -> LPFin and install LPFout/AMPin jumper\r\n");
    printf("wassup bruh\r\n");
    printf("\r\n> "); // print a nice command prompt
    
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
                    printf("p: play song once\r\n");
                    printf("r: Rhythm practice\r\n");
                    printf("------------------------------\r\n");
                    break;

                    //--------------------------------------------
                    // Start playing note
                    //--------------------------------------------                                          
                case 'p': 
                    //whatever
                    song_index = 0;
                    playingSong = true;
                    tmr0_state = PLAY_NOTE;
                    break;
                case 'r': 
                    //some shit
                    song_index = 1;
                    playingSong = true;
                    uint16_t pressDuration = 0;
                    uint8_t success = true;
                    printf("\nListen to the beat pattern.\r\nUse the upper button to reproduce this pattern.\r\n");
                    
                    while (playingSong == true);
                    
                    for (note_index = 0; note_index < songLength[1]; note_index++) {
                        TMR0IE = 0;
                        while (TOP_BUTTON_GetValue() == 1);
                        TMR0_WriteTimer(0x0000);
                        while (TOP_BUTTON_GetValue() == 0) {
                            pressDuration = TMR0_ReadTimer();
                            playNote = true;
                        }
                        playNote = false;
                        if ((pressDuration < (duration[song_index][note_index] + REST - DELTA)) ||
                                (pressDuration > (duration[song_index][note_index] + REST + DELTA))) {
                            success = false;
                            printf("You lose.\r\n");
                            song_index = 3;
                            break;
                        }
                    }
                    if (success == true) {
                        printf("Winner!\r\n");
                        song_index = 2;
                    }
                    
                    playingSong = true;
                    TMR0IE = 1;
                    break;                                         
                case 'o':
                    printf("k.\r\n");
                    break;

                    //--------------------------------------------
                    // Reset the processor after clearing the terminal
                    //--------------------------------------------                      
                case 'Z':
                    for (i = 0; i < 40; i++) printf("\r\n");
                    RESET();
                    break;

                    //--------------------------------------------
                    // Clear the terminal
                    //--------------------------------------------                      
                case 'z':
                    for (i = 0; i < 40; i++) printf("\r\n");
                    break;

                    //--------------------------------------------
                    // If something unknown is hit, tell user
                    //--------------------------------------------
                default:
                    printf("Unknown key %c\r\n", cmd);
                    break;
                
            } // end switch
        } // end if        
    } // end infinite loop   
    
} // end main



//*****************************************************************
//*****************************************************************

void myTMR1ISR(void) {
    if (playNote == true) {
        TMR1_WriteTimer(0x10000 - scale[notes[song_index][note_index]]);
        SPEAKER_PIN_Toggle();
    }
    PIR1bits.TMR1IF = 0;
}

void myTMR0ISR(void) {
    switch(tmr0_state) {
        case IDLE: 
            if (playingSong == true) {
                playNote = true;
                tmr0_state = PLAY_NOTE;
                note_index = 0;
            }
            break;
        case PLAY_NOTE: 
            playNote = true;
            TMR0_WriteTimer(0x10000-duration[song_index][note_index]);
            tmr0_state = PLAY_REST;
            break;
        case PLAY_REST:
            playNote = false;
            TMR0_WriteTimer(0x10000-REST);

            if (note_index >= songLength[song_index]-1) {
                playingSong = false;
                playNote = false;
                note_index = 0; // Reset to start for next play
                tmr0_state = IDLE;
            }
            else {
                note_index++;
                tmr0_state = PLAY_NOTE;
            }
            break;
        }
    INTCONbits.TMR0IF= 0;
    }
    

