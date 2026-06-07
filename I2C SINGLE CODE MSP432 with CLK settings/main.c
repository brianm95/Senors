///WORKS DO NOT EDIT
#include <msp.h>
#include "stdio.h"
#include "string.h"
#include <inttypes.h>
#include <stdint.h>
char flag='0',flag1='0',flag2='0',flag3='0',flag4='0',flag5='0',flag6='0',flag7='0',TxData1[3],UARTrx='0', RF='0', UID='0',GetC='0',TX='0',RX='0';
uint8_t ByteCtr=0,i=0,j=0,k=0,y=0,d=0;
//k-servo tries, ,flag-uart start condition, flag1-over current, flag2-time too long,
//flag3- dim too long, flag4 - no fixture connected, flag5 - start data collection, flag6 - loop exit
unsigned char I2CDATA[2],RED[4],GREEN[4],BLUE[4],ADDRESS;
unsigned short int COLOR=0, ADCReading[3],LDR=0,VOLTS=0,AMPS=0,LDR1=0,VOLTS1=0, AMPS1=0,h=0; //h-while tries,LDR-INSTANT LDR READING, LDR1- SAVED LDR READING FOR UARTrx
void init(void);
void delayms(int msec);
void GetColor(char p);

void main()
{
    WDT_A->CTL = WDT_A_CTL_PW |WDT_A_CTL_HOLD;
    init();
     while(1)
     {
         GetColor(0);//RGB
     }
}

void init(void) {
    //SHUT DOWN PORTS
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
    P1->SEL0 = BIT6 | BIT7; //Set pins for i2c B0
    P6->SEL0 = BIT4 | BIT5; //Set pins for i2c B1
    P3->SEL0 = BIT6 | BIT7; //Set pins for i2c B2
    P10->SEL0 = BIT2 | BIT3; //Set pins for i2c B3
  //P6->SEL1 = BIT6 | BIT7; //Set pins for i2c B3
    /*
    PJ->SEL0 |= BIT0 | BIT1;                                      //LFXT PINS
    P1->OUT &= ~BIT0;P1->DIR |= BIT0;                             //LFXTCLK ERROR HANDING
    PJ->SEL0 |= BIT2 | BIT3;PJ->SEL1 &= ~(BIT2 | BIT3);           //HFXT PINS

    P7->DIR |= BIT0 ;
    P4->DIR |= BIT2 | BIT3 | BIT4;
    P4->SEL0 |=BIT2 | BIT3 | BIT4;                 // Output ACLK,MCLK,HSMCLK
    P7->SEL0 |=BIT0;                               // Output SMCLK
    P4->SEL1 &= ~(BIT2 | BIT3 | BIT4);
 */

    //CLOCK

     CS->KEY = CS_KEY_VAL;                                     // Unlock CS module for register access
    CS->CTL0 = 0;                                             // Reset tuning parameters
    CS->CTL0 = CS_CTL0_DCORSEL_0 + 0x2E7;                     //DCO nominal frequency 1.5MHz, Tune ~ 1MHz (Ntune=-281)
    CS->CTL1 = CS_CTL1_SELA_2|CS_CTL1_SELS_3|CS_CTL1_SELM_3;  // ACLK = REFOCLK ~32kHz// SMCLK = DCO// MCLK = DCO
    CS->KEY = 0;
/*
    CS->KEY = CS_KEY_VAL;                                     // Unlock CS module for register access
    CS->CTL0 = 0;                                             // Reset tuning parameters
    CS->CTL0 = CS_CTL0_DCORSEL_2 + 0x8C;                     //DCO nominal frequency 6MHz, Tune ~ 8MHz (Ntune=140)
    CS->CTL1 = CS_CTL1_DIVS_3 | CS_CTL1_SELA_2 | CS_CTL1_SELS_3 | CS_CTL1_SELM_3;  // SMCLK DIV BY 4 //ACLK = REFOCLK ~32kHz// SMCLK & HSMCLK = DCO// MCLK = DCO
    CS->KEY = 0;*/
/*
    CS->KEY = CS_KEY_VAL;                                     // Unlock CS module for register access
    CS->CTL2 = CS_CTL2_HFXTFREQ_0;                            //HFXTCLK=1MHz
    //Continue if HFXT is ready
    while(CS->IFG & CS_IFG_HFXTIFG)
        CS->CLRIFG |= CS_CLRIFG_CLR_HFXTIFG;
    // Loop until XT1, XT2 & DCO fault flag is cleared
    do
    {// Clear XT2,XT1,DCO fault flags
       CS->CLRIFG |= CS_CLRIFG_CLR_DCOR_OPNIFG | CS_CLRIFG_CLR_HFXTIFG |
               CS_CLRIFG_CLR_LFXTIFG | CS_CLRIFG_CLR_FCNTLFIFG;
       SYSCTL->NMI_CTLSTAT &= ~ SYSCTL_NMI_CTLSTAT_CS_SRC;

    } while ((SYSCTL->NMI_CTLSTAT | SYSCTL_NMI_CTLSTAT_CS_FLG)
            && (CS->IFG & CS_IFG_LFXTIFG)); // Test oscillator fault flag
    CS->CTL1 = CS_CTL1_SELA_0|CS_CTL1_SELS_3|CS_CTL1_SELM_3;  // ACLK = LFXTCLK ~32kHz// SMCLK = HFXTCLK// MCLK = HFXTCLK
    CS->IE |= CS_IE_LFXTIE;
    CS->KEY = 0;
     */
    //INTERRUPTS
    __enable_irq();
    NVIC->ISER[0] = 1 << ((T32_INT1_IRQn) & 31);              // Enalbe the Timer32 interrupt in NVIC
    SCB->SCR &= ~SCB_SCR_SLEEPONEXIT_Msk;                      // Disable sleep on exit from ISR
    __DSB();                                                  // Ensures SLEEPONEXIT takes effect immediately

    //I2C Sensor
    EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_SWRST; // Software reset enabled
    EUSCI_B3->CTLW0 = EUSCI_B_CTLW0_SWRST | // Remain eUSCI in reset mode
                EUSCI_B_CTLW0_MODE_3 |      // I2C mode
                EUSCI_B_CTLW0_MST |         // Master mode
                EUSCI_B_CTLW0_SYNC |        // Sync mode
                EUSCI_B_CTLW0_SSEL_3;  // SMCLK
    EUSCI_B3->BRW = 2;                    // baudrate = SMCLK / 2 ~~ 500kHz
    EUSCI_B3->CTLW0 &= ~EUSCI_B_CTLW0_SWRST;// Release eUSCI from reset
    EUSCI_B3->IE |= EUSCI_B_IE_NACKIE;      // Enable NACK interrupt
    EUSCI_B3->I2CSA = 0x44;

    //TIMER32_1
    TIMER32_1->CONTROL = TIMER32_CONTROL_SIZE |TIMER32_CONTROL_ONESHOT;// Timer32 set up in one-shot, free run, 32-bit, no pre-scale

}
void delayms(int msec) //MAX m's multiplier ~~4294967 ms @ MCLK=1MHz (1000*msec)/ 2863311 ms @ MCLK=1.5MHz (1500*msec) / 1431655ms @ MCLK=3MHz (3000*msec)
{
    TIMER32_1->LOAD= 1000*msec;// Load Timer32 Counter with initial value
    TIMER32_1->CONTROL |= TIMER32_CONTROL_ENABLE | TIMER32_CONTROL_IE;   // Start Timer32 and enable interrupt
    __sleep();
}

void GetColor(char p)   //char p selects channel
{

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

        while (EUSCI_B3->CTLW0 & EUSCI_B_CTLW0_TXSTP);
        EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TR |EUSCI_B_CTLW0_TXSTT;
        EUSCI_B3->TXBUF = 0x01;
        while (EUSCI_B3->CTLW0 & EUSCI_B_CTLW0_TXSTT);
        EUSCI_B3->TXBUF = ADDRESS;
        while(!(EUSCI_B3->IFG & EUSCI_B_IFG_TXIFG0));
        EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  // I2C stop condition
        EUSCI_B3->IFG &=~EUSCI_B_IFG_TXIFG0;
        delayms(600);
    /////////////////////////////
    //RECIEVE DATA FROM ISL29125
        for(j=2;j>0;j--)
        {
            ByteCtr=2;i=0;
            while(ByteCtr!=0)
            {
                while (EUSCI_B3->CTLW0 & EUSCI_B_CTLW0_TXSTP);
                EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TR |EUSCI_B_CTLW0_TXSTT;
                EUSCI_B3->TXBUF = TxData1[ByteCtr];
                while (EUSCI_B3->CTLW0 & EUSCI_B_CTLW0_TXSTT);
                while(!(EUSCI_B3->IFG & EUSCI_B_IFG_TXIFG0));    //Continue if TXIFG==1
                EUSCI_B3->CTLW0 &= ~EUSCI_B_CTLW0_TR;
                EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TXSTT;
                while (EUSCI_B3->CTLW0 & EUSCI_B_CTLW0_TXSTT);
                while(!(EUSCI_B3->IFG & EUSCI_B_IFG_RXIFG0));    //Continue if RXIFG==1
                EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TXNACK; //generate a NACK
                EUSCI_B3->CTLW0 |= EUSCI_B_CTLW0_TXSTP;  //generate a stop condition
                I2CDATA[i]=EUSCI_B3->RXBUF;
                i++;ByteCtr--;
                //EUSCI_B3->IFG &=~EUSCI_B_IFG_TXIFG0;
            }
        }
        ////////////////////////////
        COLOR=(I2CDATA[1]<<8) + (I2CDATA[0]&0x00FF);
        COLOR/=257;
        if(d==0){RED[p]=COLOR;}
        if(d==1){GREEN[p]=COLOR;}
        if(d==2){BLUE[p]=COLOR;}
    }
}

////////////////////
//******IRQ HANDLERS
void T32_INT1_IRQHandler(void)
{
    TIMER32_1->INTCLR |= BIT0;              // Clear Timer32 interrupt flag
    TIMER32_1->CONTROL &= ~(TIMER32_CONTROL_ENABLE |TIMER32_CONTROL_IE);// Disable the timer and interrupt
}
void EUSCIB0_IRQHandler(void)
{
}
void CS_IRQHandler(void)
{
    volatile uint32_t i;

    CS->KEY = CS_KEY_VAL ;                  // Unlock CS module for register access

    // Loop until XT1, XT2 & DCO fault flag is cleared
    do
    {
       // Clear XT2,XT1,DCO fault flags
       CS->CLRIFG |= CS_CLRIFG_CLR_DCOR_OPNIFG | CS_CLRIFG_CLR_HFXTIFG |
               CS_CLRIFG_CLR_LFXTIFG | CS_CLRIFG_CLR_FCNTLFIFG;

       SYSCTL->NMI_CTLSTAT &= ~ SYSCTL_NMI_CTLSTAT_CS_SRC;

       // Blink the LED at a faster rate to indicate the application
       // is handling the lfxt fault condition
       P1->OUT ^= BIT0;                    // Toggle LED

       // Wait 40,000 CPU Cycles
       for(i=0; i<40000; i++);

    } while ((SYSCTL->NMI_CTLSTAT | SYSCTL_NMI_CTLSTAT_CS_FLG)
            && (CS->IFG & CS_IFG_LFXTIFG)); // Test oscillator fault flag

    CS->KEY = 0;                            // Lock CS module from unintended accesses
}

