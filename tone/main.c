#include <msp430.h> 

//Definition of the notes' frequecies in Hertz.
#define c 261
#define d 294
#define e 329
#define f 349
#define g 391
#define gS 415
#define a 2000
#define aS 455
#define b 466
#define cH 523
#define cSH 554
#define dH 587
#define dSH 622
#define eH 659
#define fH 698
#define fSH 740
#define gH 784
#define gSH 830
#define aH 880

/* This two functions stop the main thread for a certain number of milli -or- microseconds.
   They are based on trial and error, but they work fine for the out-of-the-box Launchpad board.
   TI should really add this types of functions as default, just like Arduino does :) .
*/
void delay_ms(unsigned int ms )
{
    unsigned int i;
    for (i = 0; i<= ms; i++)
       __delay_cycles(500); //Built-in function that suspends the execution for 500 cicles
}
void delay_us(unsigned int us )
{
    unsigned int i;
    for (i = 0; i<= us/2; i++)
       __delay_cycles(1);
}
void beep(unsigned int note, unsigned int duration){
    int i;
    long delay = (long)(10000/note);  //This is the semiperiod of each note.
    long time = (long)((duration*100)/(delay*2));  //This is how much time we need to spend on the note.
    for (i=0;i<time;i++){
        P1OUT |= BIT4;     //Set P1.4...
        delay_us(delay);   //...for a semiperiod...
        P1OUT &= ~BIT4;    //...then reset it...
        delay_us(delay);   //...for the other semiperiod.
    }
    delay_ms(20);
}
void play(){beep(500, 1000000);beep(400, 1000000);}

int main( void )
{
    WDTCTL = WDTPW + WDTHOLD;
    P1DIR|=BIT4;
    while(1){play();}
}
