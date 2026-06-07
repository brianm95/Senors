/*
ENG: BRIAN MCLEAN
Company: XELEUM LIGHTING
Product: PHAETON TESTER I2C TEST CODE
Microprocessor: MSP432P401R
DATE:Feb/2020
*/
#include <msp.h>
#include "stdio.h"
#include "string.h"
#include <inttypes.h>
#include <stdint.h>
char flag='0',flag1='0',flag2='0',flag3='0',flag4='0',flag5='0',flag6='0',flag7='0',flag8='0',flag9='0',flag10=0,TxData1[3],UARTrx='0', RF='0', UID='0',GetC='0',TX='0',RX='0';
uint8_t ByteCtr=0,j=0,k=0,y=0,d=0,g=0;
//k-servo tries, ,flag-uart start condition, flag1-over current, flag2-check amps not within range,
//flag3- dim too long, flag4 - no fixture connected, flag5 - start data collection, flag6 - loop exit
//flag8 - i2c communication error , flag9 - i2c busy error ,  flag10 - i2c restart failed
unsigned long int I2CDATA[8],RED[4],GREEN[4],BLUE[4],ADDRESS;
unsigned long int COLOR[4];
unsigned long int i=0,AMPS=0,LDR=0,VOLTS=0,h=0;//h-while tries
void init(void);
void delayms(int msec,char servo);
void GetColor();
void Servo(int msec);
void getanalogvalues();
void Destroy();
void DestroyColor();
void Cycle();
void CheckAmps();
void PRINTuart();
void Statuscolor(char col);
#define UART_PRINTF
#ifdef UART_PRINTF
int fputc(int _c, register FILE *_fp)
{
  while(!(UCA2IFG&UCTXIFG));
  UCA2TXBUF = (unsigned char) _c;
  return((unsigned char)_c);
}
int fputs(const char *_ptr, register FILE *_fp)
{
  unsigned int z, len;
  len = strlen(_ptr);
  for(z=0 ; z<len ; z++)
  {
    while(!(UCA2IFG&UCTXIFG));
    UCA2TXBUF = (unsigned char) _ptr[z];
  }
  return len;
}
#endif

void main()
{
    WDTCTL = WDTPW + WDTHOLD;
    init();
    P9OUT|=BIT2;
    P7OUT|=BIT0;
    while(1)
    {
        GetColor();
    }
}
////////////////////
//******FUNCTIONS
void init(void)
{
    //PORTS
    P1->OUT = 0x00; P1->DIR = 0xFF;
    P2->OUT = 0x00; P2->DIR = 0xFF;
    P3->OUT = 0x00; P3->DIR = 0xFF;
    P4->OUT = 0x00; P4->DIR = 0xFF;
    P5->OUT = 0x00; P5->DIR = 0xFF;
    P6->OUT = 0x00; P6->DIR = 0xFF;
    P7->OUT = 0x00; P7->DIR = 0xFF;
    P8->OUT = 0x00; P8->DIR = 0xFF;
    P9->OUT = 0x00; P9->DIR = 0xFF;
    P10->OUT= 0x00; P10->DIR = 0xFF;
    PJ->OUT = 0x00; PJ->DIR = 0xFF;
    P1->SEL0 = BIT6 | BIT7;   //Set pins for i2c B0
    P3->SEL0 = BIT2 | BIT3 | BIT6 | BIT7;   //Set pins for uart A0 & i2c B2
    P5->DIR &= ~(BIT3 | BIT4 | BIT5 | BIT6 | BIT7);
    P5->SEL0 = BIT3 | BIT4 | BIT5 | BIT6 | BIT7;
    P5->SEL1 = BIT3 | BIT4 | BIT5 | BIT6 | BIT7;  // Configure A0/1/2 for ADC, BIT6/7 VeREF+/-
    P6->SEL0 = BIT4 | BIT5 ;   //Set pins for i2c B1
    P7->SEL0 = BIT7;                 //TA1.1 OUTMOD
    P9->DS = BIT2;                //SSR
    P7->DS = BIT0 + BIT7;         //I2C RELAY + OUTMOD
    P2->DS = BIT0 + BIT1 + BIT2;  //RGB LED
    P10->SEL0 = BIT2 | BIT3;  //Set pins for i2c B3
    //CLOCK
    CS->KEY = CS_KEY_VAL;                                     // Unlock CS module for register access
    CS->CTL0 = 0;                                             // Reset tuning parameters
    CS->CTL0 = CS_CTL0_DCORSEL_0 + 0x2E7;                             //DCO nominal frequency 1.5MHz, Tune ~ 1MHz (Ntune=-281)
    CS->CTL1 = CS_CTL1_SELA_2|CS_CTL1_SELS_3|CS_CTL1_SELM_3;  // ACLK = REFOCLK ~32kHz// SMCLK = DCO// MCLK = DCO
    CS->KEY = 0;

    //UART A2
    EUSCI_A2->CTLW0 |= EUSCI_A_CTLW0_SWRST; // Put eUSCI in reset
    EUSCI_A2->CTLW0 = EUSCI_A_CTLW0_SWRST | EUSCI_B_CTLW0_SSEL__SMCLK; // Remain eUSCI in reset & Configure eUSCI clock source for SMCLK
    // Baud Rate calculation
        // 1000000/(16*9600) = 6.51
        // Fractional portion = 0.51
        // User's Guide Table 21-4: UCBRSx ~~ 0xAA
        // UCBRFx = int ( (6.51-6)*16) = 8
    EUSCI_A2->BRW = 6;
    EUSCI_A2->MCTLW = (8 << EUSCI_A_MCTLW_BRF_OFS) | EUSCI_A_MCTLW_OS16;   // Modulation, OS
    EUSCI_A2->CTLW0 &= ~EUSCI_A_CTLW0_SWRST; // Initialize eUSCI
    EUSCI_A2->IFG &= ~EUSCI_A_IFG_RXIFG;    // Clear eUSCI RX interrupt flag
    EUSCI_A2->IE |= EUSCI_A_IE_RXIE;        // Enable USCI_A0 RX interrupt

    //I2C
    EUSCI_B0->CTLW0 |= EUSCI_B_CTLW0_SWRST; // Software reset enabled
    EUSCI_B0->CTLW0 = EUSCI_B_CTLW0_SWRST | // Remain eUSCI in reset mode
                EUSCI_B_CTLW0_MODE_3 |      // I2C mode
                EUSCI_B_CTLW0_MST |         // Master mode
                EUSCI_B_CTLW0_SYNC |        // Sync mode
                EUSCI_B_CTLW0_SSEL__SMCLK;  // SMCLK
    EUSCI_B0->BRW =2;                    // baudrate = SMCLK / 2 ~~ 500kHz
    EUSCI_B0->CTLW0 &= ~EUSCI_B_CTLW0_SWRST;// Release eUSCI from reset
    EUSCI_B0->IE |= EUSCI_B_IE_NACKIE;      // Enable NACK interrupt
    EUSCI_B0->I2CSA = 0x44;

    EUSCI_B1->CTLW0 |= EUSCI_B_CTLW0_SWRST; // Software reset enabled
    EUSCI_B1->CTLW0 = EUSCI_B_CTLW0_SWRST | // Remain eUSCI in reset mode
                EUSCI_B_CTLW0_MODE_3 |      // I2C mode
                EUSCI_B_CTLW0_MST |         // Master mode
                EUSCI_B_CTLW0_SYNC |        // Sync mode
                EUSCI_B_CTLW0_SSEL__SMCLK;  // SMCLK
    EUSCI_B1->BRW =2;                    // baudrate = SMCLK / 2 ~~ 500kHz
    EUSCI_B1->CTLW0 &= ~EUSCI_B_CTLW0_SWRST;// Release eUSCI from reset
    EUSCI_B1->IE |= EUSCI_B_IE_NACKIE;      // Enable NACK interrupt
    EUSCI_B1->I2CSA = 0x44;

    EUSCI_B2->CTLW0 |= EUSCI_B_CTLW0_SWRST; // Software reset enabled
    EUSCI_B2->CTLW0 = EUSCI_B_CTLW0_SWRST | // Remain eUSCI in reset mode
                EUSCI_B_CTLW0_MODE_3 |      // I2C mode
                EUSCI_B_CTLW0_MST |         // Master mode
                EUSCI_B_CTLW0_SYNC |        // Sync mode
                EUSCI_B_CTLW0_SSEL__SMCLK;  // SMCLK
    EUSCI_B2->BRW =2;                       // baudrate = SMCLK / 2 ~~ 500kHz
    EUSCI_B2->CTLW0 &= ~EUSCI_B_CTLW0_SWRST;// Release eUSCI from reset
    EUSCI_B2->IE |= EUSCI_B_IE_NACKIE;      // Enable NACK interrupt
    EUSCI_B2->I2CSA = 0x44;

    EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_SWRST; // Software reset enabled
    EUSCI_B3->CTLW0 = EUSCI_B_CTLW0_SWRST | // Remain eUSCI in reset mode
                EUSCI_B_CTLW0_MODE_3 |      // I2C mode
                EUSCI_B_CTLW0_MST |         // Master mode
                EUSCI_B_CTLW0_SYNC |        // Sync mode
                EUSCI_B_CTLW0_SSEL__SMCLK;  // SMCLK
    EUSCI_B3->BRW =2;                    // baudrate = SMCLK / 2 ~~ 500kHz
    EUSCI_B3->CTLW0 &= ~EUSCI_B_CTLW0_SWRST;// Release eUSCI from reset
    EUSCI_B3->IE |= EUSCI_B_IE_NACKIE;      // Enable NACK interrupt
    EUSCI_B3->I2CSA = 0x44;
    P7OUT|=BIT0;                            // Turn on Relay for I2C
    //ADC14
    ADC14->CTL0 = ADC14_CTL0_SHT0_1 | ADC14_CTL0_SHP | ADC14_CTL0_CONSEQ_1 | ADC14_CTL0_MSC | ADC14_CTL0_ON;           // Sampling time, S&H=8, MULTIPLE CONVERSION,ADC14 on
    ADC14->CTL1 = ADC14_CTL1_RES_3;         // Use sampling timer, 14-bit conversion results
    ADC14->MCTL[0] = ADC14_MCTLN_INCH_0;   // A0
    ADC14->MCTL[1] = ADC14_MCTLN_INCH_1;   // A1
    ADC14->MCTL[2] = ADC14_MCTLN_INCH_2  | ADC14_MCTLN_VRSEL_14 | ADC14_MCTLN_EOS;   // A2, Vr+ = VeREF+ (ext) and Vr-=VeREF-,End of Sequence| ADC14_MCTLN_VRSEL_14
    ADC14->IER0 |= ADC14_IER0_IE2;          // Enable ADC conv complete interrupt

    //TIMER32_1 (delays)
    TIMER32_1->CONTROL = TIMER32_CONTROL_SIZE |TIMER32_CONTROL_ONESHOT;// Timer32 set up in one-shot, free run, 32-bit, no pre-scale//TIMER_A0/2

    //TIMERA0/1
    TA1CTL|=TACLR;        //Clear
    TA1CCR0=20000;         //Period: 20ms|50Hz TA1
    TA1CCTL1 =OUTMOD_7;   //PWM type 7  TA1.0
    TA1CCR1=5000;         //Duty cycle  TA1.0
    TA1CTL|=TASSEL_2;     //TA2 clock =1MCLK~1kHz

    //INTERRUPTS
    __enable_irq();
    NVIC->ISER[0] |= 1 << ((ADC14_IRQn) & 31);                 // Enable ADC interrupt in NVIC module
    NVIC->ISER[0] |= 1 << ((T32_INT1_IRQn) & 31);              // Enable the Timer32 interrupt in NVIC
    NVIC->ISER[0] |= 1 << ((EUSCIA2_IRQn) & 31);               // Enable eUSCIA2 interrupt in NVIC module
    NVIC->ISER[0] |= 1 << ((EUSCIB0_IRQn) & 31);               // Enable eUSCIB0 interrupt in NVIC module
    NVIC->ISER[0] |= 1 << ((EUSCIB1_IRQn) & 31);               // Enable eUSCIB1 interrupt in NVIC module
    NVIC->ISER[0] |= 1 << ((EUSCIB2_IRQn) & 31);               // Enable eUSCIB2 interrupt in NVIC module
    NVIC->ISER[0] |= 1 << ((EUSCIB3_IRQn) & 31);               // Enable eUSCIB3 interrupt in NVIC module
    SCB->SCR &= ~SCB_SCR_SLEEPONEXIT_Msk;                     // Disable sleep on exit from ISR
    __DSB();                                                  // Ensures SLEEPONEXIT takes effect immediately
}

void delayms(int msec,char servo) //MAX m's multiplier ~~4294967 ms @ MCLK=1MHz (1000*msec)/ 2863311 ms @ MCLK=1.5MHz (1500*msec) / 1431655ms @ MCLK=3MHz (3000*msec)
{
    TIMER32_1->LOAD = 1000*msec;// Load Timer32 Counter with initial value
    TIMER32_1->CONTROL |= TIMER32_CONTROL_ENABLE | TIMER32_CONTROL_IE;   // Start Timer32 and enable interrupt
    if(servo==1)
    {
        TA1CTL|=MC_1;     //Start timer count UP + OUTMOD
    }
    __sleep();
}

void getanalogvalues()
{
    AMPS=0;
    VOLTS=0;
    LDR=0;
    for(i=10000;i>0;i--)
    {
        ADC14->CTL0 &= ~ADC14_CTL0_ENC;
        while (ADC14->CTL0 & ADC14_CTL0_BUSY);
        ADC14->CTL0 |= ADC14_CTL0_ENC |ADC14_CTL0_SC;
        __sleep();
    }
    AMPS/=10000;
    VOLTS/=10000;
    LDR/=10000;
    if (AMPS>16383)// if Current > ~ 1A
    {
         if(VOLTS>11000)   // AC Voltage is Present
         {
             P9OUT&=~BIT2;                      //Turn off SSR
             Statuscolor(1);                    //Over 1A
             EUSCI_A2->IE &= ~EUSCI_A_IE_RXIE;  // Disable USCI_A0 RX interrupt
             flag1='1';                         //Current Spike
         }
    }
    else if(VOLTS<3000)    // if no AC Voltage
         {
             P9OUT&=~BIT2;
             flag1='2';
         }
    else if (AMPS<3600 && LDR<2)// if Current < 0.1 A and no LED output, No fixture connected
             {
                  P9OUT&=~BIT2;
                  flag4='1';
             }
}
void Destroy()
{
    if(flag1!='1')
    {
     flag1='0';
    }
    k='0';flag='0';flag2='0';flag3='0';flag4='0';flag5='0';flag6='0';
}

void DestroyColor()
{
    for(i=0;i<4;i++)
    {
        RED[i]=0;
        GREEN[i]=0;
        BLUE[i]=0;
    }
    I2CDATA[0]=0;
    I2CDATA[1]=0;
}

void Cycle()
{
    j=0;
    while(j<2)
    {
        P9OUT|=BIT2;
        delayms(2000,0);
        getanalogvalues();
        if(flag1=='0' && flag4=='0' && flag5=='0'){break;}
        if(flag1=='2' || flag4=='1'){P9OUT&=~BIT2;break;}
        else
        {
             P9OUT&=~BIT2;
             delayms(2000,0);
             flag4='0';
             j++;
             if(j=='2'){flag4='1';}
        }
    }
}

void CheckAmps()
{
    h=10; flag5='0';//MAX brighness timeout = 10sec, reset flag
    while(flag5=='0')
    {
     getanalogvalues();
     if(flag=='2'){P9OUT&=~BIT2;flag='0';break;}
     if(AMPS>6200 && AMPS<16000){flag5='1';break;}    //37~97Watt
     delayms(15,0);
     h--;
     if(h==0){flag2='1';break;}
    }
}

void PRINTuart()
{
    printf("%d\n",223);
    printf("%c\n",flag1);
    printf("%c\n",flag2);
    printf("%c\n",flag3);
    printf("%c\n",flag4);
    printf("%c\n",flag8);
    for(i=0;i<4;i++)
    {
    printf("%d\n",RED[i]);
    printf("%d\n",GREEN[i]);
    printf("%d\n",BLUE[i]);
    }
    printf("%d\n",LDR);
    printf("%c\n",k);
    printf("%d\n",VOLTS);
    printf("%d\n",AMPS);
}
void Statuscolor(char col)
{
    if(col!=0)
    {
        P2OUT &= ~(BIT0+BIT1+BIT2);
        P2OUT|=col;
    }
    else
    {
        for(i=0;i<8;i++)
        {
            P2OUT &= ~(BIT0+BIT1+BIT2);
            P2OUT|=i;
            delayms(400,0);
        }
    }
}

void GetColor()
{
    int c;
    for(d=0;d<3;d++)
    {
    /////////////////////////////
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
    //************WRITE DATA TO CONTROL REGISTER ISL29125
        if(flag9=='0')
        {
            c=0;
            while (EUSCI_B0->CTLW0 & EUSCI_B_CTLW0_TXSTP);
            EUSCI_B0->CTLW0 |= EUSCI_B_CTLW0_TR |EUSCI_B_CTLW0_TXSTT;
            EUSCI_B0->TXBUF = 0x01;
            while (EUSCI_B0->CTLW0 & EUSCI_B_CTLW0_TXSTT)
            {
                if(c==1000)
                {
                   flag9='1';
                   break;
                }
                c++;
            }
            if(flag9=='0')
            {
                EUSCI_B0->TXBUF = ADDRESS;
                while(!(EUSCI_B0->IFG & EUSCI_B_IFG_TXIFG0));
                EUSCI_B0->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  // I2C stop condition
                EUSCI_B0->IFG &=~EUSCI_B_IFG_TXIFG0;
            }
        }

        if(flag9=='0')
        {
            c=0;
            while (EUSCI_B1->CTLW0 & EUSCI_B_CTLW0_TXSTP);
            EUSCI_B1->CTLW0 |= EUSCI_B_CTLW0_TR |EUSCI_B_CTLW0_TXSTT;
            EUSCI_B1->TXBUF = 0x01;
            while (EUSCI_B1->CTLW0 & EUSCI_B_CTLW0_TXSTT)
            {
                if(c==1000)
                {
                   flag9='2';
                   break;
                }
                c++;
            }
            if(flag9=='0')
            {
                EUSCI_B1->TXBUF = ADDRESS;
                while(!(EUSCI_B1->IFG & EUSCI_B_IFG_TXIFG0));
                EUSCI_B1->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  // I2C stop condition
                EUSCI_B1->IFG &=~EUSCI_B_IFG_TXIFG0;
            }
        }

        if(flag9=='0')
        {
            c=0;
            while (EUSCI_B2->CTLW0 & EUSCI_B_CTLW0_TXSTP);
            EUSCI_B2->CTLW0 |= EUSCI_B_CTLW0_TR |EUSCI_B_CTLW0_TXSTT;
            EUSCI_B2->TXBUF = 0x01;
            while (EUSCI_B2->CTLW0 & EUSCI_B_CTLW0_TXSTT)
            {
                if(c==1000)
                {
                   flag9='3';
                   break;
                }
                c++;
            }
            if(flag9=='0')
            {
                EUSCI_B2->TXBUF = ADDRESS;
                while(!(EUSCI_B2->IFG & EUSCI_B_IFG_TXIFG0));
                EUSCI_B2->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  // I2C stop condition
                EUSCI_B2->IFG &=~EUSCI_B_IFG_TXIFG0;
            }
        }

        if(flag9=='0')
        {
            c=0;
            while (EUSCI_B3->CTLW0 & EUSCI_B_CTLW0_TXSTP);
            EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TR |EUSCI_B_CTLW0_TXSTT;
            EUSCI_B3->TXBUF = 0x01;
            while (EUSCI_B3->CTLW0 & EUSCI_B_CTLW0_TXSTT)
            {
                if(c==1000)
                {
                   flag9='4';
                   break;
                }
                c++;
            }
            if(flag9=='0')
            {
            EUSCI_B3->TXBUF = ADDRESS;
            while(!(EUSCI_B3->IFG & EUSCI_B_IFG_TXIFG0));
            EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  // I2C stop condition
            EUSCI_B3->IFG &=~EUSCI_B_IFG_TXIFG0;

            delayms(300,0);
            }
        }


    /////////////////////////////
    //RECIEVE DATA FROM ISL29125
        if(flag9=='0')
        {
            for(j=2;j>0;j--)
            {
                ByteCtr=2;i=0;
                while(ByteCtr!=0)
                {
                    //B0
                    if(flag9=='0')
                    {
                        c=0;
                        while (EUSCI_B0->CTLW0 & EUSCI_B_CTLW0_TXSTP);
                        EUSCI_B0->CTLW0 |= EUSCI_B_CTLW0_TR |EUSCI_B_CTLW0_TXSTT;
                        EUSCI_B0->TXBUF = TxData1[ByteCtr];
                        while (EUSCI_B0->CTLW0 & EUSCI_B_CTLW0_TXSTT)
                        {
                            if(c==1000)
                            {
                               flag9='1';
                               break;
                            }
                            c++;
                        }
                        if(flag9=='0')
                        {
                            c=0;
                            while(!(EUSCI_B0->IFG & EUSCI_B_IFG_TXIFG0));    //Continue if TXIFG==1
                            EUSCI_B0->CTLW0 &= ~EUSCI_B_CTLW0_TR;
                            EUSCI_B0->CTLW0 |= EUSCI_B_CTLW0_TXSTT;
                            while (EUSCI_B0->CTLW0 & EUSCI_B_CTLW0_TXSTT)
                            {
                                if(c==1000)
                                {
                                   flag9='1';
                                   break;
                                }
                                c++;
                            }
                            if(flag9=='0')
                            {
                                while(!(EUSCI_B0->IFG & EUSCI_B_IFG_RXIFG0));    //Continue if RXIFG==1
                                EUSCI_B0->CTLW0 |= EUSCI_B_CTLW0_TXNACK; //generate a NACK
                                EUSCI_B0->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  //generate a stop condition
                                I2CDATA[i]=EUSCI_B0->RXBUF;i++;
                            }
                        }
                    }

                    //B1
                    if(flag9=='0')
                    {
                        c=0;
                        while (EUSCI_B1->CTLW0 & EUSCI_B_CTLW0_TXSTP);
                        EUSCI_B1->CTLW0 |= EUSCI_B_CTLW0_TR |EUSCI_B_CTLW0_TXSTT;
                        EUSCI_B1->TXBUF = TxData1[ByteCtr];
                        while (EUSCI_B1->CTLW0 & EUSCI_B_CTLW0_TXSTT)
                        {
                            if(c==1000)
                            {
                               flag9='2';
                               break;
                            }
                            c++;
                        }
                        if(flag9=='0')
                        {
                            c=0;
                            while(!(EUSCI_B1->IFG & EUSCI_B_IFG_TXIFG0));    //Continue if TXIFG==1
                            EUSCI_B1->CTLW0 &= ~EUSCI_B_CTLW0_TR;
                            EUSCI_B1->CTLW0 |= EUSCI_B_CTLW0_TXSTT;
                            while (EUSCI_B1->CTLW0 & EUSCI_B_CTLW0_TXSTT)
                            {
                                if(c==1000)
                                {
                                   flag9='2';
                                   break;
                                }
                                c++;
                            }
                            if(flag9=='0')
                            {
                                while(!(EUSCI_B1->IFG & EUSCI_B_IFG_RXIFG0));    //Continue if RXIFG==1
                                EUSCI_B1->CTLW0 |= EUSCI_B_CTLW0_TXNACK; //generate a NACK
                                EUSCI_B1->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  //generate a stop condition
                                I2CDATA[i]=EUSCI_B1->RXBUF;i++;
                            }
                        }
                    }

                    //B2
                    if(flag9=='0')
                    {
                        c=0;
                        while (EUSCI_B2->CTLW0 & EUSCI_B_CTLW0_TXSTP);
                        EUSCI_B2->CTLW0 |= EUSCI_B_CTLW0_TR |EUSCI_B_CTLW0_TXSTT;
                        EUSCI_B2->TXBUF = TxData1[ByteCtr];
                        while (EUSCI_B2->CTLW0 & EUSCI_B_CTLW0_TXSTT)
                        {
                            if(c==1000)
                            {
                               flag9='3';
                               break;
                            }
                            c++;
                        }
                        if(flag9=='0')
                        {
                            c=0;
                            while(!(EUSCI_B2->IFG & EUSCI_B_IFG_TXIFG0));    //Continue if TXIFG==1
                            EUSCI_B2->CTLW0 &= ~EUSCI_B_CTLW0_TR;
                            EUSCI_B2->CTLW0 |= EUSCI_B_CTLW0_TXSTT;
                            while (EUSCI_B2->CTLW0 & EUSCI_B_CTLW0_TXSTT)
                            {
                                if(c==1000)
                                {
                                   flag9='3';
                                   break;
                                }
                                c++;
                            }
                            if(flag9=='0')
                            {
                                while(!(EUSCI_B2->IFG & EUSCI_B_IFG_RXIFG0));    //Continue if RXIFG==1
                                EUSCI_B2->CTLW0 |= EUSCI_B_CTLW0_TXNACK; //generate a NACK
                                EUSCI_B2->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  //generate a stop condition
                                I2CDATA[i]=EUSCI_B2->RXBUF;i++;
                            }
                        }
                    }

                    //B3
                    if(flag9=='0')
                    {
                        c=0;
                        while (EUSCI_B3->CTLW0 & EUSCI_B_CTLW0_TXSTP);
                        EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TR |EUSCI_B_CTLW0_TXSTT;
                        EUSCI_B3->TXBUF = TxData1[ByteCtr];
                        while (EUSCI_B3->CTLW0 & EUSCI_B_CTLW0_TXSTT)
                        {
                            if(c==1000)
                            {
                               flag9='4';
                               break;
                            }
                            c++;
                        }
                        if(flag9=='0')
                        {
                            c=0;
                            while(!(EUSCI_B3->IFG & EUSCI_B_IFG_TXIFG0));    //Continue if TXIFG==1
                            EUSCI_B3->CTLW0 &= ~EUSCI_B_CTLW0_TR;
                            EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TXSTT;
                            while (EUSCI_B3->CTLW0 & EUSCI_B_CTLW0_TXSTT)
                            {
                                if(c==1000)
                                {
                                   flag9='4';
                                   break;
                                }
                                c++;
                            }
                            if(flag9=='0')
                            {
                                while(!(EUSCI_B3->IFG & EUSCI_B_IFG_RXIFG0));    //Continue if RXIFG==1
                                EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TXNACK; //generate a NACK
                                EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  //generate a stop condition
                                I2CDATA[i]=EUSCI_B3->RXBUF;i++;
                            }
                        }
                    }
                    if(flag9!='0'){break;}
                    ByteCtr--;
                }
                if(flag9!='0'){break;}
            }
        }
        ////////////////////////////
        if(flag9=='0')
        {
            for(i=0;i<4;i++)
            {
                COLOR[i]=(I2CDATA[i+4]<<8) + (I2CDATA[i]&0x00FF);
                //COLOR[i]/=257;
                if(d==0){RED[i]=COLOR[i];}
                if(d==1){GREEN[i]=COLOR[i];}
                if(d==2){BLUE[i]=COLOR[i];}
                g=0;     //i2c communication error counter
            }
        }
        else
        {
            break;
        }
    }
        if(flag9!='0')
        {
            g++;
            flag9='0';
            EUSCI_B0->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  //generate a stop condition
            EUSCI_B1->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  //generate a stop condition
            EUSCI_B2->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  //generate a stop condition
            EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  //generate a stop condition
            P7OUT&=~BIT0;                            // Turn off Relay for I2C
            delayms(1,0);
            EUSCI_B0->CTLW0 |= EUSCI_B_CTLW0_SWRST;  // Software reset enabled
            EUSCI_B1->CTLW0 |= EUSCI_B_CTLW0_SWRST;  // Software reset enabled
            EUSCI_B2->CTLW0 |= EUSCI_B_CTLW0_SWRST;  // Software reset enabled
            EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_SWRST;  // Software reset enabled
            P7OUT|=BIT0;                             // Turn on Relay for I2C
            delayms(1000,0);
            EUSCI_B0->CTLW0 &= ~EUSCI_B_CTLW0_SWRST; // Software reset disabled
            EUSCI_B1->CTLW0 &= ~EUSCI_B_CTLW0_SWRST; // Software reset disabled
            EUSCI_B2->CTLW0 &= ~EUSCI_B_CTLW0_SWRST; // Software reset disabled
            EUSCI_B3->CTLW0 &= ~EUSCI_B_CTLW0_SWRST; // Software reset disabled
            EUSCI_B0->CTLW0 &= ~(BIT1+BIT2+BIT3);    // CLEAR TRANSMITS.
            EUSCI_B1->CTLW0 &= ~(BIT1+BIT2+BIT3);    // CLEAR TRANSMITS.
            EUSCI_B2->CTLW0 &= ~(BIT1+BIT2+BIT3);    // CLEAR TRANSMITS.
            EUSCI_B3->CTLW0 &= ~(BIT1+BIT2+BIT3);    // CLEAR TRANSMITS.
            if(g==4)
            {
                flag8='1';
                P9OUT&=~BIT2;  //TURN OFF SSR
                Statuscolor(7);                    //i2c comm failed
                EUSCI_A2->IE &= ~EUSCI_A_IE_RXIE;  // Disable USCI_A0 RX interrupt
            }
            GetColor();
        }
}
////////////////////
//******IRQ HANDLERS
void EUSCIA2_IRQHandler(void)
{
    UARTrx=UCA2RXBUF;
    EUSCI_A2->IFG &= ~EUSCI_A_IFG_RXIFG;    // Clear eUSCI RX interrupt flag
    UARTrx='0';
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

void EUSCIB0_IRQHandler(void)
{
    if (EUSCI_B0->IFG & EUSCI_B_IFG_NACKIFG)
    {
        EUSCI_B0->IFG &= ~EUSCI_B_IFG_NACKIFG;    //Clear nack flag
        EUSCI_B0->CTLW0 |= EUSCI_B_CTLW0_TXSTT;   // I2C start condition
    }
}

void EUSCIB1_IRQHandler(void)
{
    if (EUSCI_B1->IFG & EUSCI_B_IFG_NACKIFG)
    {
        EUSCI_B1->IFG &= ~EUSCI_B_IFG_NACKIFG;    //Clear nack flag
        EUSCI_B1->CTLW0 |= EUSCI_B_CTLW0_TXSTT;   // I2C start condition
    }
}

void EUSCIB2_IRQHandler(void)
{
    if (EUSCI_B2->IFG & EUSCI_B_IFG_NACKIFG)
    {
        EUSCI_B2->IFG &= ~EUSCI_B_IFG_NACKIFG;    //Clear nack flag
        EUSCI_B2->CTLW0 |= EUSCI_B_CTLW0_TXSTT;   // I2C start condition
    }
}

void EUSCIB3_IRQHandler(void)
{
    if (EUSCI_B3->IFG & EUSCI_B_IFG_NACKIFG)
    {
        EUSCI_B3->IFG &= ~EUSCI_B_IFG_NACKIFG;    //Clear nack flag
        EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TXSTT;   // I2C start condition
    }
}

void ADC14_IRQHandler(void)
{
    AMPS+= ADC14->MEM[2];
    VOLTS += ADC14->MEM[1];
    LDR+= ADC14->MEM[0];
}
