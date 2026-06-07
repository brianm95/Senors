/*
This Code Works. Do Not Edit!!!!!
DATE:10/29/2019
*/
#include "msp430.h"
#include "stdio.h"
#include "string.h"
#include <inttypes.h>
#include <stdint.h>

char flag='0',flag1='0',flag2='0',flag3='0',flag4='0',flag5='0',flag6='0',flag7='0',TxData1[3],UARTrx='0', RF='0', UID='0',GetC='0';
uint8_t ByteCtr=0,i=0,j=0,k=0,y=0,d=0;
//k-servo tries, ,flag-uart start condition, flag1-over current, flag2-time too long,
//flag3- dim too long, flag4 - no fixture connected, flag5 - start data collection, flag6 - loop exit
unsigned char I2CDATA[2],RED[4],GREEN[4],BLUE[4],ADDRESS;
unsigned short int COLOR=0, ADCReading[3],LDR=0,VOLTS=0,AMPS=0,LDR1=0,VOLTS1=0, AMPS1=0,h=0; //h-while tries,LDR-INSTANT LDR READING, LDR1- SAVED LDR READING FOR UARTrx


void init_I2C(void);
void Receive(char d);
void delayms();
void COLORSELECT(char p);


void delayms(int msec)
{
    TA0CTL|=TACLR;
    TA0CCTL0|=CCIE;
    TA0CCR0|=12*msec;            //Period: ~~~~1ms|1000Hz  *****Max delay=5.461 sec: msec=5461
    TA0CTL|=TASSEL_1+MC_1;
    __bis_SR_register(CPUOFF+GIE);
}

void init_I2C(void) {
      UCB0CTL1 |= UCSWRST;                      // Enable SW reset
      UCB0CTL0  = UCMST + UCMODE_3 + UCSYNC;     // I2C Master, synchronous mode
      UCB0CTL1  = UCSSEL_2 + UCSWRST;            // Use SMCLK, keep SW reset
      UCB0BR0 = 3;                             // fSCL = SMCLK/3 = ~400kHz
      UCB0BR1 = 0;
      UCB0CTL1 &= ~UCSWRST;                     // Clear SW reset, resume operation
      UCB0I2CSA = 0x44;
      //IE2 = 0X04;
}


int main(void){
  WDTCTL = WDTPW + WDTHOLD;                 // Stop WDT
  DCOCTL  = 0x00;
  BCSCTL1 = CALBC1_1MHZ;
  DCOCTL  = CALDCO_1MHZ;
  BCSCTL3|=LFXT1S_2;
  P1SEL  = BIT6 + BIT7;                     // Assign I2C pins to USCI_B0
  P1SEL2 = BIT6 + BIT7;                     // Assign I2C pins to USCI_B0
  P2DIR |=BIT0;
  P2OUT|=BIT0;
  init_I2C();
  while(1)
  {
    while (UCB0CTL1 & UCTXSTP);             // Ensure stop condition got sent
    UCB0CTL1 |= UCTR + UCTXSTT;
    UCB0TXBUF = 0x1;
    while (UCB0CTL1 & UCTXSTT);
    while ((IFG2 & UCB0TXIFG) != UCB0TXIFG);
    UCB0TXBUF = 0XD;                       //Converts all RGB
    UCB0CTL1 |= UCTXSTP;
    delayms(300);                          //~~~Conversion Time
    for(d=0;d<3;d++)
    {
    if(d==0){
          TxData1[2]=0x0C;
          TxData1[1]=0x0B;
      }
      if(d==2){
          TxData1[2]=0x0A;
          TxData1[1]=0x09;
      }
      if(d==1){
          TxData1[2]=0x0E;
          TxData1[1]=0x0D;
      }
    for(j=2;j>0;j--){
    ByteCtr=2;
    while(ByteCtr>0){
    while (UCB0CTL1 & UCTXSTP);             // Ensure stop condition got sent
    UCB0CTL1 |= UCTR + UCTXSTT;             // I2C TX, start condition
    UCB0TXBUF =TxData1[ByteCtr];
    while (UCB0CTL1 & UCTXSTT);
    while(!(IFG2 & UCB0TXIFG));
    UCB0CTL1 &=~UCTR;
    UCB0CTL1 |=UCTXSTT;
    while (UCB0CTL1 & UCTXSTT);
    UCB0CTL1 |= UCTXNACK; //generate a NACK
    UCB0CTL1 |= UCTXSTP;  //generate a stop condition
    I2CDATA[i]=UCB0RXBUF;
    i++;ByteCtr--;
    }
    i=0;
    }
    COLOR=(I2CDATA[1]<<8) + (I2CDATA[0]&0x00FF);
    COLOR/=257;
if(d==0){
RED[0]=COLOR;
    }
if(d==1){
BLUE[0]=COLOR;
    }
if(d==2){
GREEN[0]=COLOR;
    }
    }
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
        __bic_SR_register_on_exit(CPUOFF + GIE);
}

#pragma vector = USCIAB0TX_VECTOR
__interrupt void USCIAB0TX_ISR(void)
{
    __bic_SR_register_on_exit(CPUOFF + GIE);      // Exit LPM0

}
