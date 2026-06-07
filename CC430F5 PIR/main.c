#include <msp430.h>
#include "stdio.h"
unsigned long int LDR=0,i;
unsigned short int DIM;
float temp,DIMvalue;
char RX,motion;
#define UART_PRINTF
#ifdef UART_PRINTF
int fputc(int _c, register FILE *_fp);
int fputs(const char *_ptr, register FILE *_fp);
#endif
int getanalogvalues(void);
void Initalize()
{
    //PORT
    P1DIR |= 0xFF; P1OUT = 0;
    P2DIR |= 0xFF; P2OUT = 0;
    P3DIR |= 0xFF; P3OUT = 0;
    P5DIR |= 0xFF; P5OUT = 0;
    //CLOCK
    UCSCTL3 |= SELREF_2;                      // Set DCO FLL reference = REFO
    UCSCTL4 |= SELA_2;                        // Set ACLK = REFO
    UCSCTL5 |= DIVS_2;                        //SMCLK/4
    __bis_SR_register(SCG0);                  // Disable the FLL control loop
    UCSCTL0 = 0x0000;                         // Set lowest possible DCOx, MODx
    UCSCTL1 = DCORSEL_6;                      // Select DCO range 4.6~10.7MHz, 39.0~88.0MHz operation
    UCSCTL2 = FLLD_1 + 609;                   // Set DCO Multiplier for 20MHz
                                              // (N + 1) * FLLRef = Fdco
                                              // (609 + 1) * 32768 = 20MHz
                                              // Set FLL Div = fDCOCLK/2
    __bic_SR_register(SCG0);                  // Enable the FLL control loop
    // Worst-case settling time for the DCO when the DCO range bits have been
    // changed is n x 32 x 32 x f_MCLK / f_FLL_reference. See UCS chapter in 5xx
    // UG for optimization.
    // 32 x 32 x 20 MHz / 32,768 Hz = 625000 = MCLK cycles for DCO to settle
    __delay_cycles(625000);
    // Loop until XT1,XT2 & DCO fault flag is cleared
    do
    {
      UCSCTL7 &= ~(XT2OFFG + XT1LFOFFG + XT1HFOFFG + DCOFFG);
                                              // Clear XT2,XT1,DCO fault flags
      SFRIFG1 &= ~OFIFG;                      // Clear fault flags
    }while (SFRIFG1&OFIFG);                   // Test oscillator fault flag
    //PORT
    PMAPPWD = 0x02D52;                        // Get write-access to port mapping regs
    P1MAP3 = PM_UCB0SDA;                      // Map UCB0SDA output to P1.3
    P1MAP2 = PM_UCB0SCL;                      // Map UCB0SCL output to P1.2
    PMAPPWD = 0;                              // Lock port mapping registers
    P3DIR |= BIT1;
    P1SEL |= BIT2 + BIT3;                     // Select P1.2 & P1.3 to I2C function
    P1DIR &= ~BIT1;
    P1IES &= ~BIT1;
    P1IFG &= ~BIT1;
    /*
    /I2C
    UCB0CTL1 |= UCSWRST;                      // Enable SW reset
    UCB0CTL0  = UCMST + UCMODE_3 + UCSYNC;     // I2C Master, synchronous mode
    UCB0CTL1  = UCSSEL_2 + UCSWRST;            // Use SMCLK, keep SW reset
    UCB0BRW = 15;                             // fSCL = SMCLK/3 = ~400kHz
    UCB0BR1 = 0;
    UCB0CTL1 &= ~UCSWRST;                     // Clear SW reset, resume operation
    UCB0I2CSA = 0x2F;                         //SLAVE ADDRESS FOR 10K POT
    while (UCB0CTL1 & UCTXSTP);             // Ensure stop condition got sent
    UCB0CTL1 |= UCTR + UCTXSTT;
    while (!(UCB0IFG & UCTXIFG));
    UCB0TXBUF = 0x00;
    UCB0TXBUF = 0x7E;
    UCB0TXBUF = 0x7E;
    UCB0CTL1 |= UCTXSTP;
    while (UCB0CTL1 & UCTXSTP);
    UCB0CTL1 &=~UCTR;
    UCB0CTL1 |=UCTXSTT;
    while (!(UCB0IFG & UCRXIFG));
    UCB0CTL1 |= UCTXNACK; //generate a NACK
    UCB0CTL1 |= UCTXSTP;  //generate a stop condition
    RX=UCB0RXBUF;
    */
}

#ifdef UART_PRINTF
int fputc(int _c, register FILE *_fp)
{
  while(!(UCA0IFG&UCTXIFG));
  UCA0TXBUF = (unsigned char) _c;
  return((unsigned char)_c);
}
int fputs(const char *_ptr, register FILE *_fp)
{
  unsigned int i,len;
  len = strlen(_ptr);
  for(i=0 ; i<len ; i++)
  {
    while(!(UCA0IFG&UCTXIFG));
    UCA0TXBUF = (unsigned char) _ptr[i];
  }
  return len;
}
#endif
void main(void)
{
    WDTCTL = WDTPW + WDTHOLD;
    Initalize();
    __enable_interrupt();
    while(1)
    {

        if(P1IN&BIT1)
        {
          P3OUT |= BIT1;
          for(i=0;i<1000000;i++){;}
          P3OUT &= ~BIT1;
        }
    }
}

#pragma vector=PORT1_VECTOR
__interrupt void Port_1(void)
{


    __bic_SR_register_on_exit(CPUOFF);
}
