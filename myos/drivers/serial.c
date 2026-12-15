/* Serial driver (COM1) */

#include <kernel.h>

#define COM1_PORT 0x3F8

/* Serial registers */
#define SERIAL_DATA        0
#define SERIAL_INT_ENABLE  1
#define SERIAL_FIFO_CTRL   2
#define SERIAL_LINE_CTRL   3
#define SERIAL_MODEM_CTRL  4
#define SERIAL_LINE_STATUS 5
#define SERIAL_MODEM_STATUS 6
#define SERIAL_SCRATCH     7

/* Line status bits */
#define SERIAL_LS_DR   0x01  /* Data Ready */
#define SERIAL_LS_OE   0x02  /* Overrun Error */
#define SERIAL_LS_PE   0x04  /* Parity Error */
#define SERIAL_LS_FE   0x08  /* Framing Error */
#define SERIAL_LS_BI   0x10  /* Break Interrupt */
#define SERIAL_LS_THRE 0x20  /* Transmitter Holding Register Empty */
#define SERIAL_LS_TEMT 0x40  /* Transmitter Empty */

void serial_init(void) {
    /* Disable interrupts */
    outb(COM1_PORT + SERIAL_INT_ENABLE, 0x00);
    
    /* Set DLAB (Divisor Latch Access Bit) */
    outb(COM1_PORT + SERIAL_LINE_CTRL, 0x80);
    
    /* Set baud rate to 115200 (divisor = 1) */
    outb(COM1_PORT + SERIAL_DATA, 0x01);
    outb(COM1_PORT + SERIAL_INT_ENABLE, 0x00);
    
    /* 8 bits, no parity, 1 stop bit */
    outb(COM1_PORT + SERIAL_LINE_CTRL, 0x03);
    
    /* Enable FIFO, clear them, 14-byte threshold */
    outb(COM1_PORT + SERIAL_FIFO_CTRL, 0xC7);
    
    /* Enable interrupts, RTS/DSR set */
    outb(COM1_PORT + SERIAL_MODEM_CTRL, 0x0B);
    
    /* Test if serial port exists */
    outb(COM1_PORT + SERIAL_MODEM_CTRL, 0x1B);
    if (inb(COM1_PORT + SERIAL_MODEM_STATUS) != 0xF0) {
        /* Port not present */
        return;
    }
    
    /* Normal operation mode */
    outb(COM1_PORT + SERIAL_MODEM_CTRL, 0x0B);
}

void serial_putc(char c) {
    /* Wait for transmitter to be ready */
    while ((inb(COM1_PORT + SERIAL_LINE_STATUS) & SERIAL_LS_THRE) == 0);
    
    /* Send character */
    outb(COM1_PORT + SERIAL_DATA, c);
}

void serial_puts(const char* s) {
    while (*s) {
        if (*s == '\n') serial_putc('\r');
        serial_putc(*s++);
    }
}

char serial_getc(void) {
    /* Wait for data */
    while ((inb(COM1_PORT + SERIAL_LINE_STATUS) & SERIAL_LS_DR) == 0);
    
    return inb(COM1_PORT + SERIAL_DATA);
}

bool serial_has_data(void) {
    return inb(COM1_PORT + SERIAL_LINE_STATUS) & SERIAL_LS_DR;
}