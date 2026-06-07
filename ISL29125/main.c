#include <msp430.h>
char DATA[];
int i=0,x=0;
void I2Csetup(void);
void GetData();
int main(void)
{
  WDTCTL = WDTPW + WDTHOLD;                 // Stop WDT
  __bis_SR_register(GIE);
  P1OUT=0x00;
  P1DIR=0x00;
  P1SEL |= BIT6 + BIT7;                     // Assign I2C pins to USCI_B0
  P1SEL2|= BIT6 + BIT7;                     // Assign I2C pins to USCI_B0
  I2Csetup();
  GetData();
  x=0;
}
void I2Csetup(void){
     UCB0CTL1 |= UCSWRST;                      // Enable SW reset
     UCB0CTL0 = UCMST + UCMODE_3 + UCSYNC;     // I2C Master, synchronous mode, SPI mode
     UCB0CTL1 = UCSSEL_3 + UCSWRST;          // Use SMCLK
     UCB0BR0 = 3;                              // fSCL = SMCLK/3 = under 400kHz
     UCB0CTL1 |= UCTR;
     UCB0I2CSA = 0x44;                   // Set address to write
     UCB0CTL1 &= ~UCSWRST;               // Clear SW reset, resume operation
     UCB0I2CIE = UCNACKIE;               // Enable NACK interrupt
     UCB0I2CIE|=UCSTPIE + UCSTTIE;
     IE2 |= UCB0RXIE + UCB0TXIE;               //Enable RX and TX interrupt
     while (UCB0CTL1 & UCTXSTP);
     UCB0CTL1|=UCTXSTT;                  // send start
     while (UCB0CTL1 & UCTXSTT);         // Start bit clears after ACK recieved
     UCB0TXBUF = 0x01;                   //register 1
     while (UCB0CTL1 & UCTXSTT);
     UCB0TXBUF =0xD;                     //Configure Register 1
     //while (UCB0CTL1 & UCTXSTT);
     UCB0TXBUF =0x3;                     //register 3
     //while (UCB0CTL1 & UCTXSTT);
     UCB0TXBUF =0x0;                     //Configure Register 3
     UCB0CTL1 |= UCTXSTP;                //generate stop
     IFG2 &= ~UCB0TXIFG;
}
void GetData(){
    while (UCB0CTL1 & UCTXSTP);
    UCB0CTL1|=UCTXSTT;                  // send start
    //while (UCB0CTL1 & UCTXSTT);         //continue after acknowledge received
    UCB0TXBUF = 0x0E;
    //while (UCB0CTL1 & UCTXSTT);
    UCB0CTL1 &=~UCTR;
    UCB0CTL1|=UCTXSTT;
    //while (UCB0CTL1 & UCTXSTT);
    UCB0RXBUF = DATA[0] ;
    //while (UCB0CTL1 & UCTXSTT);
    UCB0RXBUF = DATA[1] ;
    //while (UCB0CTL1 & UCTXSTT);
    UCB0RXBUF = DATA[2] ;
    //while (UCB0CTL1 & UCTXSTT);
    UCB0CTL1 |= UCTXSTP;                //generate stop
    IFG2 &= ~UCB0TXIFG;
 }

