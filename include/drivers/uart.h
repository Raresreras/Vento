#ifndef UART_H
#define UART_H

#include <stdint.h>
#include "platform.h"   // this board's one: platform/<platform>/platform.h

//
// OS Specific functions
//
void uart_init_irq(void);
void uart_handle_irq(void);

//
// General functions
//

void uart_init();

void uart_putc(char c);

void uart_puts(const char *s);

void uart_puthex(uint64_t l);

void uart_getc(uint8_t *c);

// TODO! Implement this, currently just a header
// Non-blocking
// 0 - got a byte
// -1 - didn't get a byte
int uart_try_getc(uint8_t *c);

#endif
