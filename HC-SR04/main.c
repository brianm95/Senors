#include <msp430g2553.h>                  // include necessary templates
#include <intrinsics.h>
#include <stdint.h>
#define ECHO BIT1                          //configure Pins
#define TRIG BIT2

volatile unsigned int distance_in_cm=0;   // set up intgers for measuring
volatile unsigned int start_time;
volatile unsigned int total_time;
volatile unsigned int up=0;
int y=0;

void init (void){
    WDTCTL = WDTPW | WDTHOLD;                        //kill watchdog timer
    TACCTL0 |= CM_3 + SCS + CAP + CCIE + CCIS_0;     // set Timer A0 in capture mode
    TA0CTL = TASSEL_2 + ID_0 + MC_2;                 // configure timer A0
    P1DIR = TRIG;                                    // set trigger as output
    P1SEL = ECHO;                                    // set echo as input (capture mode)
}



void main(void) {
init();

__enable_interrupt();                                     // enabling interrupts
while (1){                                                // do this forever

up = 1;                                                   // when pulse is send, up =1 (high edge),  TACCR0 detects rising and falling edges
        P1OUT |= TRIG;                                    // sending pulses for the HC-SR04
           _delay_cycles(20);
           P1OUT &= ~TRIG;
           _delay_cycles(60000);                          // wait long enough for the ISR to kick in
}
}

//------------------------------------------------------
#pragma vector=TIMER0_A0_VECTOR
__interrupt void TIMERA0_ISR (void){
if (up){
start_time = TACCR0;                                      // check for high edge, if so, TACCR0 is the start time
}
else {
total_time = TACCR0 - start_time;                        // when up = 0, your time the pulse went and came back is TACCR0- start time
distance_in_cm = total_time/58;                          // distance is the time divided by 58

    }
up=!up;                                              // after this, up needs to be opposite as it was
TA0CTL &= ~TAIFG;                                    // clear timer flag
TACCTL0 &= ~CCIFG;                                   // clear CCI flag
}
