/*
This Code Works. Do Not Edit!!!!!
DATE:10/29/2019
*/
#include <msp430.h>
#include <stdint.h>
uint8_t ByteCtr=0,i=0,j=0,k=0,y=0,d=0;
unsigned char I2CDATA[2],RED[4],GREEN[4],BLUE[4],TxData1[3],I2CNACK;
volatile unsigned char ADDRESS;
unsigned short int COLOR=0;
void init_I2C(void);
void delayms();
void GetColor();
int main(void){
  WDTCTL = WDTPW + WDTHOLD;                 // Stop WDT
  DCOCTL  = 0x00;
  BCSCTL1 = CALBC1_1MHZ;
  DCOCTL  = CALDCO_1MHZ;
  BCSCTL1&=~XTS;
  BCSCTL3|=LFXT1S_2;
  P1SEL  = BIT6 + BIT7;                     // Assign I2C pins to USCI_B0
  P1SEL2 = BIT6 + BIT7;                     // Assign I2C pins to USCI_B0
  P2DIR |=BIT0;
  P2OUT|=BIT0;
  __enable_interrupt();
  init_I2C();
  while(1)
  {
      GetColor();
  }
}
void delayms(int msec){
    TA0CTL|=TACLR;
    TA0CCTL0|=CCIE;
    TA0CCR0|=12*msec;            //Period: ~~~~1ms|1000Hz
    TA0CTL|=TASSEL_1+MC_1;
    __bis_SR_register(CPUOFF+GIE);
}

void init_I2C(void) {
      UCB0CTL1 |= UCSWRST;                      // Enable SW reset
      UCB0CTL0  = UCMST + UCMODE_3 + UCSYNC;     // I2C Master, synchronous mode
      UCB0CTL1  = UCSSEL_2 + UCSWRST;            // Use SMCLK, keep SW reset
      UCB0BR0 = 3;                             // fSCL = SMCLK/30 = ~400kHz
      UCB0BR1 = 0;
      UCB0CTL1 &= ~UCSWRST;                     // Clear SW reset, resume operation
      UCB0I2CIE|=UCNACKIE;               // Enable interrupt;
}
void GetColor()
{
    //STEP 1 -- SETUP
    //******SELECT CHANNEL ON PCA9546A
    for(d=0;d<3;d++)
    {
        for(y=0;y<4;y++)
        {
            UCB0I2CSA = 0x70;
            if (y==0){ADDRESS=0x04;}
            if (y==1){ADDRESS=0x05;}
            if (y==2){ADDRESS=0x06;}
            if (y==3){ADDRESS=0x07;}
            while (UCB0CTL1 & UCTXSTP);             // Ensure stop condition got sent
            UCB0CTL1 |= UCTR + UCTXSTT;             // I2C TX, start condition
            UCB0TXBUF = ADDRESS;
            while (UCB0CTL1 & UCTXSTT);             // wait for ACK
            while (!(IFG2 & UCB0TXIFG));
            UCB0CTL1 |= UCTXSTP;
            //////WRITE DATA TO CONTROL REGISTER ISL29125
            //**********REGISTERS TO RECIEVE DATA
            if(d==0)
                {
                    ADDRESS=0xA;
                    TxData1[2]=0x0C; //RED HIGH BYTE
                    TxData1[1]=0x0B; //RED LOW BYTE
                }
            if(d==1)
                {
                    ADDRESS=0x9;
                    TxData1[2]=0x0A; //GREEN HIGH BYTE
                    TxData1[1]=0x09; //GREEN LOW BYTE
                }
            if(d==2)
                {
                    ADDRESS=0xB;
                    TxData1[2]=0x0E; //BLUE HIGH BYTE
                    TxData1[1]=0x0D; //BLUE LOW BYTE
                }

            UCB0I2CSA = 0x44;
            while (UCB0CTL1 & UCTXSTP);             // Ensure stop condition got sent
            UCB0CTL1 |= UCTR + UCTXSTT;
            UCB0TXBUF = 0x01;
            while (UCB0CTL1 & UCTXSTT);
            UCB0TXBUF = ADDRESS;
            while (!(IFG2 & UCB0TXIFG));
            UCB0CTL1 |= UCTXSTP;
            IFG2 &= ~UCB0TXIFG;
        }
            delayms(600);

        //STEP 2 -- READ
        /////////////////////////////
        //******SELECT CHANNEL ON PCA9546A
        for(y=0;y<4;y++)
        {
            UCB0I2CSA = 0x70;
            if (y==0){ADDRESS=0x04;}
            if (y==1){ADDRESS=0x05;}
            if (y==2){ADDRESS=0x06;}
            if (y==3){ADDRESS=0x07;}
            while (UCB0CTL1 & UCTXSTP);             // Ensure stop condition got sent
            UCB0CTL1 |= UCTR + UCTXSTT;             // I2C TX, start condition
            UCB0TXBUF = ADDRESS;
            while (UCB0CTL1 & UCTXSTT);             // wait for ACK
            while (!(IFG2 & UCB0TXIFG));
            UCB0CTL1 |= UCTXSTP;
            IFG2 &= ~UCB0TXIFG;
            /////////////////////////////
            //RECIEVE DATA FROM ISL29125
            UCB0I2CSA = 0x44;
            for(j=2;j>0;j--)
            {
                ByteCtr=2;i=0;
                while(ByteCtr>0)
                {
                    while (UCB0CTL1 & UCTXSTP);             // Ensure stop condition got sent
                    UCB0CTL1 |= UCTR + UCTXSTT;             // I2C TX, start condition
                    UCB0TXBUF =TxData1[ByteCtr];
                    while (UCB0CTL1 & UCTXSTT);
                    while(!(IFG2 & UCB0TXIFG));
                    UCB0CTL1 &=~UCTR;
                    UCB0CTL1 |=UCTXSTT;
                    while (UCB0CTL1 & UCTXSTT);
                    while(!(IFG2 & UCB0RXIFG));
                    UCB0CTL1 |= UCTXNACK; //generate a NACK
                    UCB0CTL1 |= UCTXSTP;  //generate a stop condition
                    I2CDATA[i]=UCB0RXBUF;i++;ByteCtr--;
                }
            }
            COLOR=(I2CDATA[1]<<8) + (I2CDATA[0]&0x00FF);
            COLOR/=257;
            if(d==0){RED[y]=COLOR;}
            if(d==1){GREEN[y]=COLOR;}
            if(d==2){BLUE[y]=COLOR;}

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
        __bic_SR_register_on_exit(CPUOFF);
}
#pragma vector = USCIAB0RX_VECTOR
  __interrupt void ReceiveInterrupt(void)
{
   if(UCB0STAT & UCNACKIFG)  //I2C nack handler
   {
    UCB0STAT &=~UCNACKIFG;
    UCB0CTL1 |=UCTXSTT;
    if(UCB0STAT & UCNACKIFG)
    {
        UCB0STAT &=~UCNACKIFG;
        UCB0CTL1 |=UCTXSTP;
        I2CNACK='1';
    }
   }
}
