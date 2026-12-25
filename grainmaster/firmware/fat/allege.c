// Le programme doit tenir dans 128 ko. libDaisy y met toujours des morceaux qui ne servent pas ici :
// ports serie, cles USB branchees sur la Daisy, messages de debogage. Definis vides ici, ils ne sont plus ajoutes.
#include "stm32h7xx_hal.h"
HCD_HandleTypeDef hhcd_USB_OTG_HS;
void HAL_HCD_IRQHandler(HCD_HandleTypeDef *h) { (void)h; }
void dsy_uart_global_init(void) {}
int  printf(const char *f, ...) { (void)f; return 0; }
int  puts(const char *s) { (void)s; return 0; }
int  putchar(int c) { return c; }
