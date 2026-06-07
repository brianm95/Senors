#include "msp.h"
int i;

void delayms(int msec,char servo) //MAX m's multiplier ~~4294967 ms @ MCLK=1MHz (1000*msec)/ 2863311 ms @ MCLK=1.5MHz (1500*msec) / 1431655ms @ MCLK=3MHz (3000*msec)
{
    TIMER32_1->LOAD= 1000*msec;// Load Timer32 Counter with initial value
    TIMER32_1->CONTROL = TIMER32_CONTROL_SIZE | TIMER32_CONTROL_ENABLE | TIMER32_CONTROL_IE;   // Start Timer32 and enable interrupt
    if(servo==1)
    {
        TA1CTL|=MC_1;     //Start timer count UP + OUTMOD
    }
    __sleep();
}

void main(){
    WDTCTL = WDTPW + WDTHOLD;
     P1->DIR |= 0xFF; P1->OUT = 0;
     P2->DIR |= 0xFF; P2->OUT = 0;
     P3->DIR |= 0xFF; P3->OUT = 0;
     P4->DIR |= 0xFF; P4->OUT = 0;
     P5->DIR |= 0xFF; P5->OUT = 0;
     P6->DIR |= 0xFF; P6->OUT = 0;
     P7->DIR |= 0xFF; P7->OUT = 0;
     P8->DIR |= 0xFF; P8->OUT = 0;
     P9->DIR |= 0xFF; P9->OUT = 0;
     P10->DIR |= 0xFF; P10->OUT = 0;
     //CLOCK
         CS->KEY = CS_KEY_VAL;                   // Unlock CS module for register access
         CS->CTL0 = 0;                           // Reset tuning parameters
         CS->CTL0 = CS_CTL0_DCORSEL_0 + 0x2E7;   //DCO nominal frequency 1.5MHz, Tune ~ 1MHz (Ntune=-281)
         //CS->CTL0 = CS_CTL0_DCORSEL_3;           // Set DCO to 12MHz (nominal, center of 8-16MHz range)
         CS->CTL1 =  CS_CTL1_SELA_2 |            // ACLK = REFOCLK ~32kHz
                     CS_CTL1_SELS_3 |            // SMCLK = DCO
                     CS_CTL1_SELM_3;             // MCLK = DCO
         CS->KEY = 0;
     //TIMER_A
         /*
     P6->SEL0 |= BIT6;
     TA0CTL|=TACLR;        //Clear TA0
     TA0CTL|=TASSEL_1;//TA0 clock =ACLK~32kHz, TA0 INTERRUPT ENABLED
     TA0CCTL0|=CCIE;
     TA2CTL|=TACLR;        //Clear TA2
     TA2CCR0|=640;         //Period: 20ms|50Hz TA2.3
     TA2CCTL3 =OUTMOD_7;   //PWM type 7  TA2.3
     TA2CCR3|=160;         //Duty cycle  TA2.3
     TA2CTL|=TASSEL_1;     //TA2 clock =ACLK~32kHz
          */
     P7->SEL0 = BIT7;      //TA1.1 OUTMOD
     TA1CTL|=TACLR;        //Clear
     TA1CCR0=20000;         //Period: 20ms|50Hz TA1
     TA1CCTL1 =OUTMOD_7;   //PWM type 7  TA1.0
     TA1CCR1=5000;         //Duty cycle  TA1.0
     TA1CTL|= TASSEL_2;     //TA2 clock =SMCLK~1MHz
     __enable_irq();
     NVIC->ISER[0] |= 1 << ((T32_INT1_IRQn) & 31);              // Enable the Timer32 interrupt in NVIC
     SCB->SCR &= ~SCB_SCR_SLEEPONEXIT_Msk;                      // Disable sleep on exit from ISR
     __DSB();                                                   // Ensures SLEEPONEXIT takes effect immediately
     while(1)
     {
      delayms(5000,1); //(delay time, servo on-1 off-0)
      delayms(5000,0);
     }
}

void T32_INT1_IRQHandler(void)
{
    TIMER32_1->INTCLR |= BIT0;              // Clear Timer32 interrupt flag
    TIMER32_1->CONTROL &= ~(TIMER32_CONTROL_ENABLE |TIMER32_CONTROL_IE);// Disable the timer and interrupt
    if(TIMER_A1->CTL & TIMER_A_CTL_MC_1)
    {
        TIMER_A1->CTL &= ~MC_1;
        for(i=0;i<5;i++)
        {
            TIMER_A1->CCTL[i] &= ~TIMER_A_CCTLN_CCIFG;
        }
    }
}
