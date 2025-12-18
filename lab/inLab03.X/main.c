//*****************************************************************
// Name: Jesus Ledezma and Leland Longan
// Date: 1/30/2025
// Lab:     03
// Purp: Music Box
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
#pragma warning disable 520     
#pragma warning disable 1498

#define NUM_OCTAVES 2
#define HAL 31250
#define QUA 15625
#define small 1953
#define SONG_LENGTH 42

//NOTES
#define DS4 0
#define E4 1
#define F4 2
#define FS4 3
#define G4 4
#define GS4 5
#define A5 6
#define AS5 7
#define B5 8
#define C5 9
#define CS5 10
#define D5 11
#define DS5 12
#define E5 13
#define F5 14
#define FS5 15
#define G5 16
#define GS5 17
#define A6 18
#define AS6 19
#define B6 20
#define C6 21
#define CS6 22
#define D6 23

//*****************************************************************

//*****************************************************************

void main(void) {

uint16_t scale[NUM_OCTAVES*12+1] = {12864,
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
3216};
    uint16_t notes[SONG_LENGTH] = {E4, E4, B5, B5, CS5, CS5, B5,
                                  A5, A5, GS4, GS4, FS4, FS4, E4,
                                  B5, B5, A5, A5, GS4, GS4, FS4,
                                  B5, B5, A5, A5, GS4, GS4, FS4,
                                  E4, E4, B5, B5, CS5, CS5, B5,
                                  A5, A5, GS4, GS4, FS4, FS4, E4};
    uint16_t duration[SONG_LENGTH] = {QUA, QUA, QUA, QUA, QUA, QUA, HAL,
                                      QUA, QUA, QUA, QUA, QUA, QUA, HAL,
                                      QUA, QUA, QUA, QUA, QUA, QUA, HAL,
                                      QUA, QUA, QUA, QUA, QUA, QUA, HAL,
                                      QUA, QUA, QUA, QUA, QUA, QUA, HAL,
                                      QUA, QUA, QUA, QUA, QUA, QUA, HAL};
    
    /*
    uint16_t halfPeriodDelay[N] = {380, 380, 507, 507, 452, 452, 507, 568, 568, 602, 602, 676, 676, 759, 507, 507, 568, 568, 602, 602, 676, 507, 507, 568, 568, 602, 602, 676, 759, 759, 507, 507, 452, 452, 507, 568, 568, 602, 602, 676, 676, 759}; // microseconds
    uint16_t halfPeriodTimer[N] = {6080, 6080, 8112, 8112, 7232 ,7232, 8112, 9088, 9088, 9632, 9632, 10816, 10816, 12144,8112, 8112, 9088, 9088, 9632, 9632, 10816,8112, 8112, 9088, 9088, 9632, 9632, 10816, 12144, 12144, 8112, 8112, 7232 ,7232, 8112, 9088, 9088, 9632, 9632, 10816, 10816, 12144}; // 1:1 timer counts
    */
    SYSTEM_Initialize();

    for (;;) {
        
        //don't know if double if works
        while(TOP_BUTTON_GetValue() == 1);
        while(TOP_BUTTON_GetValue() == 0);
                for(uint8_t i = 0; i < SONG_LENGTH; i++) {
                    TMR0_WriteTimer(0x10000 - duration[i]);
                    INTCONbits.TMR0IF = 0;
                    while (TMR0_HasOverflowOccured() == false) {
                        TMR1_WriteTimer(0x10000 - scale[notes[i]]);
                        PIR1bits.TMR1IF = 0;
                        while (TMR1_HasOverflowOccured() == false);
                        PIR1bits.TMR1IF = 0;
                        SPEAKER_PIN_Toggle();
                }
                    TMR1_WriteTimer(0x10000-small);
                    PIR1bits.TMR1IF = 0;
                    while(TMR1_HasOverflowOccured() == false);
                }
            }
}
        