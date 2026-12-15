/* Linker script for MyOS kernel - x86_64 */

ENTRY(_start)

SECTIONS
{
    /* Kernel loaded at 1MiB + 2MiB (higher half) */
    . = 0xFFFF800000200000;

    .text ALIGN(0x1000) :
    {
        *(.text._start)
        *(.text)
        *(.text.*)
        *(.rodata)
        *(.rodata.*)
    }

    .data ALIGN(0x1000) :
    {
        *(.data)
        *(.data.*)
        *(.bss)
        *(.bss.*)
        *(COMMON)
    }

    /* Kernel stack */
    . = ALIGN(0x1000);
    kernel_stack_top = .;
    . += 0x10000;  /* 64 KiB stack */
    kernel_stack_bottom = .;

    /* Limine boot info */
    .limine_requests ALIGN(8) :
    {
        *(.limine_requests)
    }

    .limine_requests_start = .;
    .limine_requests_end = .;

    /* End of kernel */
    . = ALIGN(0x1000);
    kernel_end = .;

    /* Discard sections */
    /DISCARD/ :
    {
        *(.eh_frame)
        *(.eh_frame_hdr)
        *(.comment)
        *(.note.GNU-stack)
    }
}