#include "msp430g2553.h"
#include "stdio.h"
#include "string.h"

#define UART_PRINTF

#ifdef UART_PRINTF
int fputc(int _c, register FILE *_fp);
int fputs(const char *_ptr, register FILE *_fp);
#endif

void main(void)
{
  unsigned int counter=0;
  WDTCTL = WDTPW + WDTHOLD;                 // Stop WDT
  DCOCTL  = 0x00;             //clear DCO register
   BCSCTL1 = CALBC1_1MHZ;   // Set range
   DCOCTL  = CALDCO_1MHZ;   // Set DCO step + modulation
   P1SEL  |=  BIT1 + BIT2;
   P1SEL2 |=  BIT1 + BIT2;
#ifdef UART_PRINTF
  // initialize USCI module
  UCA0CTL1 |=  UCSSEL_2 + UCSWRST;  // USCI Clock = SMCLK,USCI_A0 disabled
  UCA0BR0   =  104;                 // 104 From datasheet table-
  UCA0BR1   =  0;                   // -selects baudrate =9600,clk = SMCLK
  UCA0MCTL  =  UCBRS_1;             // Modulation value = 1
  UCA0CTL1 &= ~UCSWRST;             // Clear UCSWRST to enable USCI_A0
#endif

  while(1)
  {
    //__bis_SR_register(LPM3_bits+GIE);       // Enter LPM3, enable interrupts
    printf("Hello world %d!\r\n", counter++);
  }
}
#ifdef UART_PRINTF
int fputc(int _c, register FILE *_fp)
{
  while(!(IFG2&UCA0TXIFG));
  UCA0TXBUF = (unsigned char) _c;

  return((unsigned char)_c);
}

int fputs(const char *_ptr, register FILE *_fp)
{
  unsigned int i, len;

  len = strlen(_ptr);

  for(i=0 ; i<len ; i++)
  {
    while(!(IFG2&UCA0TXIFG));
    UCA0TXBUF = (unsigned char) _ptr[i];
  }

  return len;
}
#endif
