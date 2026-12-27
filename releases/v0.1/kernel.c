typedef unsigned short uint16_t;

void kernel_main(void)
{
    volatile uint16_t *vga =
        (volatile uint16_t *)0xB8000;

    const char *message =
        "VOID OS v0.1 - System initialized.";

    for (int i = 0; i < 80 * 25; i++)
        vga[i] = 0x0720;

    for (int i = 0; message[i] != '\0'; i++)
        vga[i] = (uint16_t)message[i] | 0x0A00;

    vga[80] = '>' | 0x0A00;
    vga[81] = '_' | 0x0A00;

    while (1)
        __asm__ volatile ("hlt");
}
