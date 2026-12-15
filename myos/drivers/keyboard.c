/* PS/2 Keyboard Driver */

#include <kernel.h>

#define KBD_DATA_PORT  0x60
#define KBD_CMD_PORT   0x64
#define KBD_STATUS_PORT 0x64

#define KBD_CMD_SET_LEDS 0xED
#define KBD_CMD_RESET    0xFF

static bool kbd_initialized = false;
static uint8_t kbd_scancode_set = 1;

/* Scancode to ASCII (US layout, set 1) */
static const char scancode_to_ascii[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static const char scancode_to_ascii_shift[128] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static bool shift_pressed = false;
static bool ctrl_pressed = false;
static bool alt_pressed = false;

void kbd_wait_input(void) {
    while (inb(KBD_STATUS_PORT) & 0x02);
}

void kbd_wait_output(void) {
    while (!(inb(KBD_STATUS_PORT) & 0x01));
}

void kbd_send_cmd(uint8_t cmd) {
    kbd_wait_input();
    outb(KBD_CMD_PORT, cmd);
}

void kbd_send_data(uint8_t data) {
    kbd_wait_input();
    outb(KBD_DATA_PORT, data);
}

uint8_t kbd_read_data(void) {
    kbd_wait_output();
    return inb(KBD_DATA_PORT);
}

void keyboard_handler(struct interrupt_frame* frame) {
    uint8_t scancode = inb(KBD_DATA_PORT);
    
    /* Handle extended scancodes (E0 prefix) */
    static bool extended = false;
    if (scancode == 0xE0) {
        extended = true;
        return;
    }
    
    bool release = scancode & 0x80;
    uint8_t code = scancode & 0x7F;
    
    if (extended) {
        extended = false;
        switch (code) {
            case 0x1D: ctrl_pressed = !release; break;   /* Right Ctrl */
            case 0x38: alt_pressed = !release; break;    /* Right Alt */
            case 0x5B: /* Left Win */ break;
            case 0x5C: /* Right Win */ break;
            case 0x5D: /* Menu */ break;
        }
        return;
    }
    
    /* Handle modifier keys */
    switch (code) {
        case 0x2A: case 0x36: shift_pressed = !release; return;  /* Shift */
        case 0x1D: ctrl_pressed = !release; return;              /* Left Ctrl */
        case 0x38: alt_pressed = !release; return;               /* Left Alt */
        case 0x3A: /* Caps Lock */ return;
        case 0x45: /* Num Lock */ return;
        case 0x46: /* Scroll Lock */ return;
    }
    
    if (release) return;
    
    /* Convert to ASCII */
    char c = shift_pressed ? scancode_to_ascii_shift[code] : scancode_to_ascii[code];
    
    if (c) {
        /* Put character in keyboard buffer */
        /* TODO: Implement keyboard buffer for userspace */
        serial_putc(c);
        vga_putc(c);
    }
}

void keyboard_init(void) {
    if (kbd_initialized) return;
    
    kinfo("Initializing PS/2 keyboard...");
    
    /* Disable keyboard */
    kbd_send_cmd(0xAD);
    
    /* Disable mouse */
    kbd_send_cmd(0xA7);
    
    /* Flush output buffer */
    inb(KBD_DATA_PORT);
    
    /* Set scancode set 1 */
    kbd_send_cmd(0xF0);
    kbd_send_data(0x01);
    kbd_read_data();  /* ACK */
    
    /* Enable keyboard */
    kbd_send_cmd(0xAE);
    
    /* Register IRQ1 handler */
    irq_register_handler(1, keyboard_handler);
    
    kbd_initialized = true;
    kinfo("PS/2 keyboard initialized");
}