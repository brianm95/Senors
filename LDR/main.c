#include <msp430.h>
unsigned int ADCReading=0,LDR[200],i=0;
void ConfigureAdc(void){
ADC10CTL1 =INCH_0 | CONSEQ_0;              //A5-- , single sequence of channels
ADC10CTL0 = ADC10SHT_2 | MSC | ADC10ON;
while (ADC10CTL1 & BUSY);
ADC10DTC1 = 0x01;                // 3 conversions
ADC10AE0 |= BIT0;                // ADC10 option select
}
unsigned int getanalogvalues(){
ADCReading=0;
ADC10CTL0 &= ~ENC;                                 //Disable Conversion
while (ADC10CTL1 & BUSY);                         //Wait while ADC is busy
ADC10SA = (unsigned)&ADCReading;             //RAM Address of ADC Data, must be reset every conversion
ADC10CTL0 |= (ENC | ADC10SC);                     //Start ADC Conversion
while (ADC10CTL1 & BUSY);                         //Wait while ADC is busy
return ADCReading;
}


void delayms(int msec){
    TA0CTL|=TACLR+TAIFG;
    TA0CCTL0|=CCIE;
    TA0CCR0|=12*msec;            //Period: ~~~~1ms|1000Hz
    TA0CTL|=TASSEL_1+MC_1;
    _BIS_SR(LPM3_bits+GIE);
}
 main(void)
{
WDTCTL = WDTPW + WDTHOLD;                     // Stop WDT
BCSCTL1&=~XTS;
BCSCTL3|=LFXT1S_2;
P1DIR=0x00;
P1OUT=0x00;
ConfigureAdc();
__delay_cycles(50);
while(1){
    LDR[i]=getanalogvalues();i++;
    delayms(1000);
}
}

#pragma vector=TIMER0_A0_VECTOR
__interrupt void TIMER0_A0 (void)
{
        TA0CTL=0X00;
        TA0CCR0=0x00;
        TA0CCR1=0x00;
        TA0CCTL0=0X00;
        TA0CCTL1=0X00;
        TA0CCTL2=0X00;
        __bic_SR_register_on_exit(CPUOFF);
}
