#include <msp430.h>
#include "stdio.h"
unsigned long int LDR=0;
int i;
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
    //UART
    PMAPPWD = 0x02D52;                        // Get write-access to port mapping regs
    P2MAP7 = PM_UCA0RXD;                      // Map UCA0RXD output to P1.5
    P3MAP7 = PM_UCA0TXD;                      // Map UCA0TXD output to P1.6
    PMAPPWD = 0;                              // Lock port mapping registers
    P3DIR |= BIT7;
    P3SEL |= BIT7;
    P2SEL |= BIT7;
    UCA0CTL1 |= UCSWRST;                      // **Put state machine in reset**
      UCA0CTL1 |= UCSSEL_2;                     // SMCLK
      UCA0BR0 = 173;                              //
      UCA0BR1 = 0;                              // 20MHz, 115200
      UCA0MCTL |= UCBRS_5 + UCBRF_0;            // Modulation UCBRSx=5, UCBRFx=0
    UCA0CTL1 &= ~UCSWRST;
    //ADC
    P2SEL = BIT3;
    REFCTL0 |= REFMSTR + REFVSEL_0 + REFON;    // Enable internal 1.5V reference
    ADC12CTL0 = ADC12SHT0_8 | ADC12ON | ADC12REFON;
    ADC12CTL1 =  ADC12SHP | ADC12CSTARTADD_3 | ADC12SSEL_0 | ADC12CONSEQ_0;
    ADC12CTL2 = ADC12RES_1 ;  //12BIT RES, RANGE: 0~4095
    ADC12MCTL3 = ADC12INCH_3|ADC12SREF_1|ADC12EOS;
    ADC12IE = ADC12IE3;           // Enable IFG A3
    //TIMER A0
    //****PWM setup*****
    TA0CTL|=TACLR;
    TA1CCR0|=0xFFFF;               // Period: 20ms|50Hz
    TA1CCTL1 =OUTMOD_2;  //PWM type 7
    TA1CCR1|=0xFFFF;                //Duty cycle
    TA1CTL|=TASSEL_2+MC_1;     //Timer clock =SMCLK~20MHz + Start count up mode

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
  unsigned int i, len;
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
    while(1)
    {
    printf("%d\n\r",getanalogvalues());
    __delay_cycles(40000000);
    }
}
int getanalogvalues(void)
{
LDR=0;
ADC12CTL0 &= ~ADC12ENC;                              //Disable Conversion
while (ADC12CTL1 & ADC12BUSY);                         //Wait while ADC is busy
ADC12CTL0 |= (ADC12ENC + ADC12SC);                     //Start ADC Conversion
__bis_SR_register(LPM4_bits + GIE);
return LDR;
}
#pragma vector=ADC12_VECTOR
__interrupt void ADC12ISR (void)
{
    LDR+=ADC12MEM3;
    __bic_SR_register_on_exit(LPM4_bits);
}
#pragma vector=TIMER0_A0_VECTOR
__interrupt void TIMER0_A0 (void)
{
   __bic_SR_register_on_exit(CPUOFF);
}
