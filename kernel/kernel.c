typedef unsigned char u8;
typedef unsigned short u16;

volatile u16 *vga = (u16 *)0xB8000;

int row = 0;
int col = 0;

char input[128];
char history[10][128];
int history_count = 0;
int history_pos = 0;
int input_pos = 0;
int input_length = 0;
int prompt_col = 0;
int displayed_length = 0;
void outb(u16 port, u8 value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

u8 inb(u16 port)
{
    u8 value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void clear_screen(void)
{
    for (int i = 0; i < 80 * 25; i++)
        vga[i] = 0x0A20;

    row = 0;
    col = 0;
}

void scroll(void)
{
    for (int i = 0; i < 80 * 24; i++)
        vga[i] = vga[i + 80];

    for (int i = 80 * 24; i < 80 * 25; i++)
        vga[i] = 0x0A20;

    row = 24;
}

void putchar(char c)
{
    if (c == '\n') {
        col = 0;
        row++;
    }
    else if (c == '\b') {
        if (col > 0) {
            col--;
            vga[row * 80 + col] = 0x0A20;
        }
    }
    else {
        vga[row * 80 + col] = 0x0A00 | (u8)c;
        col++;

        if (col >= 80) {
            col = 0;
            row++;
        }
    }

    if (row >= 25)
        scroll();
    unsigned short position = row * 80 + col;

    outb(0x3D4, 0x0F);
    outb(0x3D5, position & 0xFF);

    outb(0x3D4, 0x0E);
    outb(0x3D5, position >> 8);
}
void set_cursor(int position)
{
    col = position;
    unsigned short vga_position = row * 80 + position;

    outb(0x3D4, 0x0F);
    outb(0x3D5, vga_position & 0xFF);

    outb(0x3D4, 0x0E);
    outb(0x3D5, vga_position >> 8);
}
void print(const char *s)
{
    while (*s)
        putchar(*s++);
}

int equal(const char *a, const char *b)
{
    while (*a && *b) {
        if (*a != *b)
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}

void prompt(void)
{
    print("\nVOID:/> ");
    prompt_col = col;
    displayed_length = 0;
}
void redraw_input(void)
{
    int length = displayed_length;

    if (input_length > length)
        length = input_length;

    col = prompt_col;

    for (int i = 0; i < length; i++) {
        if (i < input_length)
            putchar(input[i]);
        else
            putchar(' ');
    }

    displayed_length = input_length;
    set_cursor(prompt_col + input_pos);
}
void save_history(void)
{
    if (input[0] == '\0')
        return;

    if (history_count < 10) {
        int i = history_count++;

        for (int j = 0; j < 128; j++)
            history[i][j] = input[j];
    }
    else {
        for (int i = 0; i < 9; i++)
            for (int j = 0; j < 128; j++)
                history[i][j] = history[i + 1][j];

        for (int j = 0; j < 128; j++)
            history[9][j] = input[j];
    }

    history_pos = history_count;
}
void execute(void)
{
    print("\n");
save_history();

    if (equal(input, "HELP")) {
        print("HELP  - COMMAND LIST\n");
        print("CLEAR - CLEAR SCREEN\n");
        print("INFO  - SYSTEM INFO\n");
        print("REBOOT- RESTART SYSTEM\n");
        print("ECHO  - PRINT TEXT\n");
    }
    else if (equal(input, "CLEAR")) {
        clear_screen();
    }
    else if (equal(input, "INFO")) {
        print("VOID OS v0.5.1\n");
        print("32-BIT KERNEL\n");
        print("RUNNING IN QEMU\n");
    }
    else if (equal(input, "REBOOT")) {
        print("REBOOTING...\n");

        while (inb(0x64) & 0x02) {
        }

        outb(0x64, 0xFE);

        for (;;) {
            __asm__ volatile ("hlt");
        }
    }
    else if (input[0] == 'E' &&
             input[1] == 'C' &&
             input[2] == 'H' &&
             input[3] == 'O' &&
             input[4] == ' ') {
        print(input + 5);
        print("\n");
    }
    else if (input[0] != '\0') {
        print("UNKNOWN COMMAND\n");
    }

input_pos = 0;
input_length = 0;
input[0] = '\0';
    prompt();
}

char keymap_lower[128] = {
    [0x02]='1', [0x03]='2', [0x04]='3',
    [0x05]='4', [0x06]='5', [0x07]='6',
    [0x08]='7', [0x09]='8', [0x0A]='9',
    [0x0B]='0', [0x0C]='-', [0x0D]='=',
    [0x10]='q', [0x11]='w', [0x12]='e',
    [0x13]='r', [0x14]='t', [0x15]='y',
    [0x16]='u', [0x17]='i', [0x18]='o',
    [0x19]='p',
    [0x1E]='a', [0x1F]='s', [0x20]='d',
    [0x21]='f', [0x22]='g', [0x23]='h',
    [0x24]='j', [0x25]='k', [0x26]='l',
    [0x2C]='z', [0x2D]='x', [0x2E]='c',
    [0x2F]='v', [0x30]='b', [0x31]='n',
    [0x32]='m',
    [0x39]=' '
};

char keymap_upper[128] = {
    [0x02]='!', [0x03]='@', [0x04]='#',
    [0x05]='$', [0x06]='%', [0x07]='^',
    [0x08]='&', [0x09]='*', [0x0A]='(',
    [0x0B]=')', [0x0C]='_', [0x0D]='+',
    [0x10]='Q', [0x11]='W', [0x12]='E',
    [0x13]='R', [0x14]='T', [0x15]='Y',
    [0x16]='U', [0x17]='I', [0x18]='O',
    [0x19]='P',
    [0x1E]='A', [0x1F]='S', [0x20]='D',
    [0x21]='F', [0x22]='G', [0x23]='H',
    [0x24]='J', [0x25]='K', [0x26]='L',
    [0x2C]='Z', [0x2D]='X', [0x2E]='C',
    [0x2F]='V', [0x30]='B', [0x31]='N',
    [0x32]='M',
    [0x39]=' '
};

int left_shift = 0;
int right_shift = 0;
int extended_key = 0;
void keyboard(void)
{
    if (!(inb(0x64) & 1))
        return;

    u8 code = inb(0x60);

    if (code == 0xE0) {
        extended_key = 1;
        return;
    }

    if (extended_key) {
        extended_key = 0;

        if (code & 0x80)
            return;
    if (code == 0x2A) {
        left_shift = 1;
        return;
    }

    if (code == 0x36) {
        right_shift = 1;
        return;
    }

    if (code == 0xAA) {
        left_shift = 0;
        return;
    }

    if (code == 0xB6) {
        right_shift = 0;
        return;
    }

        if (code == 0x4B && input_pos > 0) {
            input_pos--;
            set_cursor(prompt_col + input_pos);
        }
        else if (code == 0x4D && input_pos < input_length) {
            input_pos++;
            set_cursor(prompt_col + input_pos);
        }
        else if (code == 0x48 && history_pos > 0) {
            history_pos--;

            int i = 0;
            while (history[history_pos][i] && i < 127) {
                input[i] = history[history_pos][i];
                i++;
            }

            input_length = i;
            input_pos = i;
            input[i] = '\0';
            redraw_input();
        }
        else if (code == 0x50 && history_pos < history_count) {
            history_pos++;

            int i = 0;
            if (history_pos < history_count) {
                while (history[history_pos][i] && i < 127) {
                    input[i] = history[history_pos][i];
                    i++;
                }
            }

            input_length = i;
            input_pos = i;
            input[i] = '\0';
            redraw_input();
        }

        return;
    }

    if (code == 0x2A) {
        left_shift = 1;
        return;
    }

    if (code == 0x36) {
        right_shift = 1;
        return;
    }

    if (code == 0xAA) {
        left_shift = 0;
        return;
    }

    if (code == 0xB6) {
        right_shift = 0;
        return;
    }

    if (code & 0x80)
        return;

    if (code == 0x1C) {
        input[input_length] = '\0';
        execute();
    }
    else if (code == 0x0E) {
        if (input_pos > 0) {
            for (int i = input_pos - 1; i < input_length - 1; i++)
                input[i] = input[i + 1];

            input_length--;
            input_pos--;
            input[input_length] = '\0';
            redraw_input();
        }
    }
else if (code < 128 &&
         (left_shift || right_shift ? keymap_upper[code] : keymap_lower[code])) {
        if (input_length < 126) {
            for (int i = input_length; i > input_pos; i--)
                input[i] = input[i - 1];

input[input_pos] = left_shift || right_shift
                   ? keymap_upper[code]
                   : keymap_lower[code];
            input_length++;
            input_pos++;
            input[input_length] = '\0';
            redraw_input();
        }
    }
}
void kernel_main(void)
{
    clear_screen();

    print("VOID OS v0.5.1\n");
    print("------------------------------\n");
    print("System ready.\n");
    print("Type HELP for commands.\n");

    prompt();

    while (1)
        keyboard();
}
