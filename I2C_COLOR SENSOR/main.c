#include <msp430.h>
int ByteCtr=0,TX=0,i=0;
char PRxData[36];
const unsigned char TxData[5]={0x00,0x00,0x3,0xD,0x1};
const unsigned char TxData1[7]={0x00,0x09,0x0A,0x0B,0x0C,0x0D,0x0E};
void init_I2C(void);
void Transmit(void);
void Receive(void);
void delayms();

int main(void)
{
  WDTCTL = WDTPW + WDTHOLD;                 // Stop WDT
  //BCSCTL1&=~XTS;
  //BCSCTL3|=LFXT1S_2;
  P2SEL=0x04;
  P2DIR=0x04;
  P1SEL  = BIT6 + BIT7;                     // Assign I2C pins to USCI_B0
  P1SEL2 = BIT6 + BIT7;                     // Assign I2C pins to USCI_B0
  init_I2C();
  while(1){
      Transmit();
     //delayms(1000);
      Receive();
      //delayms(1000);
  }
}

void delayms(int msec){
    TA0CTL|=TACLR;
    TA0CCTL0|=CCIE;
    TA0CCR0|=12*msec;            //Period: ~~~~1ms|1000Hz
    TA0CTL|=TASSEL_1+MC_1;
    __bis_SR_register(CPUOFF);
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
#pragma vector = USCIAB0TX_VECTOR
__interrupt void USCIAB0TX_ISR(void)
{
    if(TX==1){
        UCB0TXBUF = TxData[ByteCtr]  ;                // Load TX buffer
        ByteCtr--;
        UCB0TXBUF = TxData[ByteCtr]  ;                // Load TX buffer
        ByteCtr--;
          }
    else{
          UCB0TXBUF = TxData1[ByteCtr]  ;                // Load TX buffer
          UCB0CTL1 &=~UCTR;
          UCB0CTL1 |=UCTXSTT;
          PRxData[i]=UCB0RXBUF;
          i++;
          PRxData[i]=UCB0RXBUF;
          i++;
          PRxData[i]=UCB0RXBUF;
          i++;
          PRxData[i]=UCB0RXBUF;
          i++;
          UCB0CTL1 |= UCTXNACK;
        }
        IFG2 &= ~UCB0TXIFG;                     // Clear USCI_B0 TX int flag
        IFG2 &= ~UCB0RXIFG;                     // Clear USCI_B0 RX int flag
        UCB0CTL1 |= UCTXSTP;                    // I2C stop condition
        __bic_SR_register_on_exit(CPUOFF+GIE);
}
void init_I2C(void) {
      UCB0CTL1 |= UCSWRST;                      // Enable SW reset
      UCB0CTL0  = UCMST + UCMODE_3 + UCSYNC;     // I2C Master, synchronous mode
      UCB0CTL1  = UCSSEL_2 + UCSWRST;            // Use SMCLK, keep SW reset
      UCB0BR0 = 3;                             // fSCL = SMCLK/3 = ~400kHz
      UCB0BR1 = 0;
      UCB0I2CSA = 0x44;
      UCB0CTL1 &= ~UCSWRST;                     // Clear SW reset, resume operation
      UCB0I2CIE|=UCSTPIE + UCSTTIE + UCNACKIE;               // Enable interrupt;
      IE2 |= UCB0RXIE + UCB0TXIE;               //Enable RX and TX interrupt
}
void Transmit(void){
    TX=1;ByteCtr=4;
    while(ByteCtr!=0){
    while (UCB0CTL1 & UCTXSTP);             // Ensure stop condition got sent
    UCB0CTL1 |= UCTR + UCTXSTT;             // I2C TX, start condition
    if(ByteCtr==0){break;}
    __bis_SR_register(CPUOFF+GIE);        // Enter LPM0 w/ interrupts
    }
}
void Receive(void){
    TX=0;ByteCtr=6;
    while(ByteCtr!=0){
    while (UCB0CTL1 & UCTXSTP);             // Ensure stop condition got sent
    UCB0CTL1 |= UCTR + UCTXSTT;             // I2C TX, start condition
    if(ByteCtr==0){break;}
    __bis_SR_register(CPUOFF+GIE);        // Enter LPM0 w/ interrupts
    }
}
