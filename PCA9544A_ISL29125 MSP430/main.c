/*
This Code Works. Do Not Edit!!!!!
DATE:10/29/2019
*/
#include <msp430.h>
char ByteCtr=0,i=0,j=0,x=0,y=0,TxData1[3],Address, Address1;
unsigned char RxData[6],RED,GREEN,BLUE,RED1,GREEN1,BLUE1,RED2,GREEN2,BLUE2,RED3,GREEN3,BLUE3;
unsigned int COLOR=0;
void init_I2C(void);
unsigned int Receive(char c, char d);
void word(void);
void delayms();
void CHANNEL(char p);
int main(void){
  WDTCTL = WDTPW + WDTHOLD;                 // Stop WDT
  BCSCTL1&=~XTS;
  BCSCTL3|=LFXT1S_2;
  P1SEL  = BIT6 + BIT7;                     // Assign I2C pins to USCI_B0
  P1SEL2 = BIT6 + BIT7;                 // Assign I2C pins to USCI_B0
  P2DIR |=BIT0;
    P2OUT|=BIT0;
  __enable_interrupt();
  init_I2C();
  while(1)
  {
      CHANNEL(0);
      RED=Receive(0,0);
      RED1=Receive(1,0);
      RED2=Receive(2,0);
      RED3=Receive(3,0);
      CHANNEL(1);
      BLUE=Receive(0,2);
      BLUE1=Receive(1,2);
      BLUE2=Receive(2,2);
      BLUE3=Receive(3,2);
      CHANNEL(2);
      GREEN=Receive(0,1);
      GREEN1=Receive(1,1);
      GREEN2=Receive(2,1);
      GREEN3=Receive(3,1);
      i=0;
}
}
void delayms(int msec){
    TA0CTL|=TACLR;
    TA0CCTL0|=CCIE;
    TA0CCR0|=12*msec;            //Period: ~~~~1ms|1000Hz
    TA0CTL|=TASSEL_1+MC_1;
    __bis_SR_register(CPUOFF+GIE);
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
void init_I2C(void) {
      UCB0CTL1 |= UCSWRST;                      // Enable SW reset
      UCB0CTL0  = UCMST + UCMODE_3 + UCSYNC;     // I2C Master, synchronous mode
      UCB0CTL1  = UCSSEL_2 + UCSWRST;            // Use SMCLK, keep SW reset
      UCB0BR0 = 3;                             // fSCL = SMCLK/3 = ~400kHz
      UCB0BR1 = 0;
      UCB0CTL1 &= ~UCSWRST;                     // Clear SW reset, resume operation
      UCB0I2CIE|=UCSTPIE + UCSTTIE + UCNACKIE;               // Enable interrupt;
}
void CHANNEL(char p){
    ////Channel
    for(y=0;y<4;y++){
    UCB0I2CSA = 0x70;
    if (y==0){
      Address1=0x04;
    }
    if (y==1){
      Address1=0x05;
    }
    if (y==2){
      Address1=0x06;
    }
    if (y==3){
      Address1=0x07;
    }
    while (UCB0CTL1 & UCTXSTP);             // Ensure stop condition got sent
      UCB0CTL1 |= UCTR + UCTXSTT;             // I2C TX, start condition
      UCB0TXBUF = Address1;
    while ((IFG2 & UCB0TXIFG) != UCB0TXIFG);
    UCB0CTL1 |= UCTXSTP;
    IFG2 &= ~UCB0TXIFG;
    //////Write
    if(p==0){
        Address=0xA;
    }
    if(p==1){
        Address=0x9;
    }
    if(p==2){
        Address=0xB;
    }
    UCB0I2CSA = 0x44;
    while (UCB0STAT & UCBBUSY);
    UCB0CTL1 |= UCTR + UCTXSTT;
    UCB0TXBUF = 0x01;
    while (UCB0CTL1 & UCTXSTT);
    UCB0TXBUF = Address;
    while(!(IFG2 & UCB0TXIFG));
    UCB0CTL1 |= UCTXSTP;
    IFG2 &= ~UCB0TXIFG;
    }
    delayms(600);
}
unsigned int Receive(char c, char d){
    UCB0I2CSA = 0x70;
        if (c==0){
          Address=0x04;
        }
        if (c==1){
          Address=0x05;
        }
        if (c==2){
          Address=0x06;
        }
        if (c==3){
          Address=0x07;
        }
        while (UCB0CTL1 & UCTXSTP);             // Ensure stop condition got sent
          UCB0CTL1 |= UCTR + UCTXSTT;             // I2C TX, start condition
          UCB0TXBUF = Address;
        while ((IFG2 & UCB0TXIFG) != UCB0TXIFG);
        UCB0CTL1 |= UCTXSTP;
        IFG2 &= ~UCB0TXIFG;
        //////Write
        if(d==0){
            Address=0xA;
            TxData1[2]=0x0C;
            TxData1[1]=0x0B;
        }
        if(d==1){
            Address=0x9;
            TxData1[2]=0x0A;
            TxData1[1]=0x09;
        }
        if(d==2){
            Address=0xB;
            TxData1[2]=0x0E;
            TxData1[1]=0x0D;
        }
    UCB0I2CSA = 0x44;
    for(j=0;j<2;j++){
    ByteCtr=2;
    while(ByteCtr!=0){
    while (UCB0CTL1 & UCTXSTP);             // Ensure stop condition got sent
    UCB0CTL1 |= UCTR + UCTXSTT;             // I2C TX, start condition
    UCB0TXBUF = TxData1[ByteCtr];
    while(!(IFG2 & UCB0TXIFG));
    UCB0CTL1 &=~UCTR;
    UCB0CTL1 |=UCTXSTT;
    while (UCB0CTL1 & UCTXSTT);
    while(!(IFG2 & UCB0RXIFG));
    UCB0CTL1 |= UCTXNACK; //generate a NACK
    UCB0CTL1 |= UCTXSTP;  //generate a stop condition
    RxData[i]=UCB0RXBUF;i++;ByteCtr--;
    }
    i=0;
    }
COLOR= (RxData[1]<<8) + (RxData[0]&0x00FF);
COLOR/=257;
return COLOR;
}
