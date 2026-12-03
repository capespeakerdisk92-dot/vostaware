#define VGA_WIDTH 80
#define VGA_HEIGHT 25
volatile char *vga = (volatile char*)0xB8000;
char *scratch = (char*)0x90000;

#define COLOR_DESKTOP  0x30
#define COLOR_TITLEBAR 0x1F
#define COLOR_WINDOW   0x70
#define COLOR_MENUBAR  0x70
#define COLOR_TASKBAR  0x0F
#define COLOR_BTN_NUM  0x1F
#define COLOR_BTN_OP   0x4F
#define COLOR_DISPLAY  0x0A
#define COLOR_PAPER    0xF0
static inline unsigned char inb(unsigned short port);
void beep(unsigned int frequency, unsigned int duration);

static inline void outb(unsigned short port, unsigned char val) {
    asm volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

void beep(unsigned int frequency, unsigned int duration) {
    unsigned int divisor = 1193180 / frequency;

    outb(0x43, 0xB6);
    outb(0x42, divisor & 0xFF);
    outb(0x42, divisor >> 8);

    unsigned char tmp = inb(0x61);
    outb(0x61, tmp | 3);

    for (unsigned int i = 0; i < duration * 1000; i++) {
        asm volatile("nop");
    }

    tmp = inb(0x61);
    outb(0x61, tmp & 0xFC);
}
static inline void outw(unsigned short port, unsigned short val) {
    asm volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}

void power_off(void) {
    outw(0x604, 0x2000);
    outw(0xB004, 0x2000);

    for (;;) {
        asm volatile ("hlt");
    }
}

static inline unsigned char inb(unsigned short port) {
    unsigned char ret;
    asm volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

void mouse_wait(unsigned char type) {
    unsigned int timeout = 100000;
    if (type == 0) {
        while (timeout--) { if ((inb(0x64) & 1) == 1) return; }
    } else {
        while (timeout--) { if ((inb(0x64) & 2) == 0) return; }
    }
}

void mouse_write(unsigned char data) {
    mouse_wait(1);
    outb(0x64, 0xD4);
    mouse_wait(1);
    outb(0x60, data);
}

unsigned char mouse_read(void) {
    mouse_wait(0);
    return inb(0x60);
}

void mouse_init(void) {
    mouse_wait(1);
    outb(0x64, 0xA8);
    mouse_write(0xF4);
    mouse_read();
}

void put_char(int x, int y, unsigned char c, unsigned char color) {
    if (x < 0 || x >= VGA_WIDTH || y < 0 || y >= VGA_HEIGHT) return;
    int offset = (y * VGA_WIDTH + x) * 2;
    *(vga + offset) = c;
    *(vga + offset + 1) = color;
}

unsigned char get_color(int x, int y) {
    return *(vga + (y * VGA_WIDTH + x) * 2 + 1);
}

void set_color(int x, int y, unsigned char color) {
    *(vga + (y * VGA_WIDTH + x) * 2 + 1) = color;
}

void print_at(int x, int y, const char *str, unsigned char color) {
    for (int i = 0; *(str + i) != '\0'; i++) {
        put_char(x + i, y, *(str + i), color);
    }
}

void draw_rect(int x, int y, int w, int h, unsigned char color) {
    for (int row = y; row < y + h; row++) {
        for (int col = x; col < x + w; col++) {
            put_char(col, row, ' ', color);
        }
    }
}

void draw_window(int x, int y, int w, int h, const char *title) {
    draw_rect(x, y, w, h, COLOR_WINDOW);
    draw_rect(x, y, w, 1, COLOR_TITLEBAR);
    print_at(x + 1, y, "(X)", COLOR_TITLEBAR);

    int len = 0;
    while (*(title + len) != '\0') len++;
    print_at(x + (w - len) / 2, y, title, COLOR_TITLEBAR);

    for (int col = x + 1; col < x + w - 1; col++) {
        put_char(col, y + 1, 0xC4, COLOR_WINDOW);
        put_char(col, y + h - 1, 0xC4, COLOR_WINDOW);
    }
    for (int row = y + 2; row < y + h - 1; row++) {
        put_char(x, row, 0xB3, COLOR_WINDOW);
        put_char(x + w - 1, row, 0xB3, COLOR_WINDOW);
    }
    put_char(x, y + 1, 0xDA, COLOR_WINDOW);
    put_char(x + w - 1, y + 1, 0xBF, COLOR_WINDOW);
    put_char(x, y + h - 1, 0xC0, COLOR_WINDOW);
    put_char(x + w - 1, y + h - 1, 0xD9, COLOR_WINDOW);
}

void int_to_str(int num, char *buf) {
    int i = 0;
    int is_neg = 0;
    if (num == 0) {
        *(buf + 0) = '0';
        *(buf + 1) = '\0';
        return;
    }
    if (num < 0) {
        is_neg = 1;
        num = -num;
    }
    char *temp = scratch + 64;
    while (num > 0) {
        *(temp + i) = '0' + (num % 10);
        i++;
        num /= 10;
    }
    int pos = 0;
    if (is_neg) {
        *(buf + pos) = '-';
        pos++;
    }
    while (i > 0) {
        i--;
        *(buf + pos) = *(temp + i);
        pos++;
    }
    *(buf + pos) = '\0';
}

const char *kbd_lower =
    "\0\0" "1234567890-=" "\b\t"
    "qwertyuiop" "\0\0\n\0"
    "asdfghjkl;'`" "\0\\"
    "zxcvbnm,./" "\0*\0 ";

const char *kbd_upper =
    "\0\0" "!@#$%^&*()_+" "\b\t"
    "QWERTYUIOP" "\0\0\n\0"
    "ASDFGHJKL:\"~" "\0|"
    "ZXCVBNM<>?" "\0*\0 ";
void get_time(int *hour, int *minute, int *second);
void draw_boot_screen(void) {
    draw_rect(0, 0, 80, 25, 0x17);

    print_at(24, 5, "VOSTAKET SYSTEMS", 0x1F);

print_at(12, 8, "V   V  OOO  SSSS TTTTT AAAAA W   W AAAAA RRRR  EEEEE", 0x1F);
print_at(12, 9, "V   V O   O S       T  A   A W   W A   A R   R E", 0x1F);
print_at(12, 10, " V V  O   O  SSS    T  AAAAA W W W AAAAA RRRR  EEEE", 0x1F);
print_at(12, 11, "  V   O   O     S   T  A   A WW WW A   A R R   E", 0x1F);
print_at(12, 12, "  V    OOO  SSSS    T  A   A W   W A   A R  RR EEEEE", 0x1F);

    print_at(32, 15, "Vostaware 0.6", 0x1F);
    print_at(27, 18, "Starting Vostaware...", 0x1F);

    print_at(27, 17, "Welcome to your computer.", 0x1F);
    print_at(25, 18, "Click ACTIVATE to go to the shadow realm.", 0x1F);

    draw_rect(33, 20, 14, 3, 0x70);
    print_at(35, 21, "[ ACTIVATE ]", 0x70);

    print_at(23, 24, "Copyright Vostaket Systems", 0x1F);
}


void draw_desktop(void) {
    draw_rect(0, 0, VGA_WIDTH, VGA_HEIGHT, COLOR_DESKTOP);
    draw_rect(0, 0, VGA_WIDTH, 1, COLOR_MENUBAR);
    print_at(1, 0, "VOSTAWARE 1.0  |  File   Edit   View   Special", COLOR_MENUBAR);
    print_at(68, 0, "(Test 01)", 0x71);

    draw_window(4, 2, 72, 18, "Vostaware Executive");
    print_at(6, 4, "File   View   Special", COLOR_WINDOW);
    for (int i = 5; i < 75; i++) put_char(i, 5, 0xC4, COLOR_WINDOW);

    print_at(7, 7,  "A:\\> Vostaware Program Manager", COLOR_WINDOW);
    print_at(7, 9,  "Click an Application to Open:", 0x71);
    print_at(9, 11, "> CALC.EXE      - 4-Function Calculator", 0x74);
    print_at(9, 12, "> NOTEPAD.EXE   - Text Editor", 0x74);
    print_at(9, 13, "> CLOCK.EXE     - System Timer", 0x74);
    print_at(9, 14, "> MS DOS.EXE     - Command Prompt", 0x74);
    print_at(7, 17, "Gangsters Need To Feed", 0x78);

    draw_rect(0, 21, VGA_WIDTH, 4, COLOR_TASKBAR);
print_at(2, 22, "( VOSTAWARE )   ( CALC )   ( NOTEPAD )   ( SHELL )   ( POWER OFF )", 0x1F);
}
void draw_dos(void) {
    draw_window(15, 4, 50, 16, "MS-DOS.EXE");

    draw_rect(17, 6, 46, 12, 0x00);

    print_at(18, 7, "Vostaware MS-DOS Version 1.0", 0x0F);
    print_at(18, 8, "(C) Vostaware Corporation", 0x0F);
    print_at(18, 10, "Type HELP for available commands.", 0x0F);
    print_at(18, 12, "A:\\>", 0x0F);
}
const char *keypad_keys = "789/456*123-C0=+";

void draw_calculator(int display_val, int div_by_zero) {
    draw_window(24, 4, 32, 15, "CALC.EXE");

    draw_rect(27, 6, 26, 2, COLOR_DISPLAY);
    if (div_by_zero) {
        print_at(38, 6, "ERR: DIV BY 0", COLOR_DISPLAY);
    } else {
        char *num_buf = scratch;
        int_to_str(display_val, num_buf);
        int len = 0;
        while (*(num_buf + len) != '\0') len++;
        print_at(51 - len, 6, num_buf, COLOR_DISPLAY);
    }

    char *btn_str = scratch + 128;
    *(btn_str + 0) = '(';
    *(btn_str + 1) = ' ';
    *(btn_str + 3) = ' ';
    *(btn_str + 4) = ')';
    *(btn_str + 5) = '\0';

    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            int bx = 27 + c * 7;
            int by = 9 + r * 2;
            char k = *(keypad_keys + r * 4 + c);
            *(btn_str + 2) = k;
            unsigned char btn_color = (c == 3 || (r == 3 && (c == 0 || c == 2))) ? COLOR_BTN_OP : COLOR_BTN_NUM;
            print_at(bx, by, btn_str, btn_color);
        }
    }

    print_at(27, 17, "Click (X) top-left to exit", 0x78);
}

void draw_notepad(int note_cx, int note_cy, int clear_paper) {
    draw_window(12, 3, 56, 17, "NOTEPAD.EXE - Untitled");
    print_at(14, 5, "File   Edit   Search   Help      ( CLEAR )", COLOR_WINDOW);

    if (clear_paper) {
        draw_rect(14, 6, 52, 12, COLOR_PAPER);
    }

    put_char(14 + note_cx, 6 + note_cy, '_', 0xF4);
    print_at(14, 18, "Type on keyboard! Click (X) to exit.", 0x78);
}
unsigned char cmos_read(unsigned char reg) {
    outb(0x70, reg);
    return inb(0x71);
}

int bcd_to_int(unsigned char value) {
    return (value & 0x0F) + ((value / 16) * 10);
}

void get_time(int *hour, int *minute, int *second) {
    unsigned char status = cmos_read(0x0B);

    unsigned char h = cmos_read(0x04);
    unsigned char m = cmos_read(0x02);
    unsigned char s = cmos_read(0x00);

    int pm = h & 0x80;
    h &= 0x7F;

    if (!(status & 0x04)) {
        h = bcd_to_int(h);
        m = bcd_to_int(m);
        s = bcd_to_int(s);
    }

    if (!(status & 0x02)) {
        if (pm && h != 12) h += 12;
        if (!pm && h == 12) h = 0;
    }

    *hour = h;
    *minute = m;
    *second = s;
}

void draw_clock(int hour, int minute, int second) {
    draw_window(22, 7, 36, 9, "CLOCK.EXE");

    draw_rect(27, 10, 26, 3, COLOR_DISPLAY);

    char time_text[9];

    time_text[0] = '0' + hour / 10;
    time_text[1] = '0' + hour % 10;
    time_text[2] = ':';
    time_text[3] = '0' + minute / 10;
    time_text[4] = '0' + minute % 10;
    time_text[5] = ':';
    time_text[6] = '0' + second / 10;
    time_text[7] = '0' + second % 10;
    time_text[8] = '\0';

    print_at(36, 11, time_text, COLOR_DISPLAY);
    print_at(27, 14, "Hardware System Clock", COLOR_WINDOW);
    print_at(27, 15, "Click (X) to exit", COLOR_WINDOW);
}
int in_box(int px, int py, int x, int y, int w, int h) {
    return (px >= x && px < x + w && py >= y && py < y + h);
}

void kmain(void) {
        draw_boot_screen();
        beep(880, 150);
beep(1175, 150);
beep(1568, 250);
    int active_app = 5;
    int current_val = 0;
    int stored_val = 0;
    char pending_op = 0;
    int reset_next = 0;
    int div_error = 0;

    int note_cx = 0;
    int note_cy = 0;
    int dos_x = 0;
char dos_input[64] = "";
    int shift_held = 0;

    

    mouse_init();
    int raw_x = 40 * 4;
    int raw_y = 12 * 4;
    int cur_x = 40;
    int cur_y = 12;
unsigned char saved_color = get_color(cur_x, cur_y);
set_color(cur_x, cur_y, 0x4F);

    unsigned char pkt0 = 0, pkt1 = 0, pkt2 = 0;
    int cycle = 0;
    int prev_left_click = 0;
    int ignore_first_click = 1;
    int last_clock_second = -1;

    while (1) {
        if (active_app == 3) {
    int h, m, s;
    get_time(&h, &m, &s);

    if (s != last_clock_second) {
        draw_clock(h, m, s);
        last_clock_second = s;


    }
}
        unsigned char status = inb(0x64);
        if (status & 0x01) {
            unsigned char data = inb(0x60);

            if (!(status & 0x20)) {
                if (data == 0x2A || data == 0x36) { shift_held = 1; continue; }
                if (data == 0xAA || data == 0xB6) { shift_held = 0; continue; }
if (data < 0x80 && active_app == 4 && data < 58) {
    const char *table = shift_held ? kbd_upper : kbd_lower;
    char ch = *(table + data);

if (ch == '\n') {
    dos_input[dos_x] = '\0';

    if (dos_x == 4 &&
        dos_input[0] == 'H' &&
        dos_input[1] == 'E' &&
        dos_input[2] == 'L' &&
        dos_input[3] == 'P') {
        print_at(18, 14, "HELP - CLS - VER - TIME - EXIT", 0x0F);
    }
    else if (dos_x == 3 &&
        dos_input[0] == 'V' &&
        dos_input[1] == 'E' &&
        dos_input[2] == 'R') {
        print_at(18, 14, "Vostaware OS Version 1.0", 0x0F);
    }
    else if (dos_x == 4 &&
        dos_input[0] == 'T' &&
        dos_input[1] == 'I' &&
        dos_input[2] == 'M' &&
        dos_input[3] == 'E') {
        int h, m, s;
        get_time(&h, &m, &s);
        char t[9];
        t[0] = '0' + h / 10;
        t[1] = '0' + h % 10;
        t[2] = ':';
        t[3] = '0' + m / 10;
        t[4] = '0' + m % 10;
        t[5] = ':';
        t[6] = '0' + s / 10;
        t[7] = '0' + s % 10;
        t[8] = '\0';
        print_at(18, 14, t, 0x0F);
    }
    else if (dos_x == 3 &&
        dos_input[0] == 'C' &&
        dos_input[1] == 'L' &&
        dos_input[2] == 'S') {
        draw_rect(17, 6, 46, 12, 0x00);
    }
    else if (dos_x == 4 &&
        dos_input[0] == 'E' &&
        dos_input[1] == 'X' &&
        dos_input[2] == 'I' &&
        dos_input[3] == 'T') {
        active_app = 0;
        draw_desktop();
        continue;
    }
    else {
        print_at(18, 14, "Bad command.", 0x0F);
    }

    dos_x = 0;
    dos_input[0] = '\0';
    print_at(18, 12, "A:\\>", 0x0F);
}
    else if (ch == '\b') {
        if (dos_x > 0) {
            dos_x--;
            dos_input[dos_x] = '\0';
            put_char(22 + dos_x, 12, ' ', 0x0F);
        }
    }
    else if (ch >= 32 && ch <= 126 && dos_x < 40) {
        if (ch >= 'a' && ch <= 'z') ch -= 32;
        dos_input[dos_x] = ch;
        put_char(22 + dos_x, 12, ch, 0x0F);
        dos_x++;
    }
    continue;
}
                if (data < 0x80 && active_app == 2 && data < 58) {
                    const char *table = shift_held ? kbd_upper : kbd_lower;
                    char ch = *(table + data);

                    if (ch != '\0') {
                        put_char(14 + note_cx, 6 + note_cy, ' ', COLOR_PAPER);

                        if (ch == '\b') {
                            if (note_cx > 0) {
                                note_cx--;
                            } else if (note_cy > 0) {
                                note_cy--;
                                note_cx = 51;
                            }
                            put_char(14 + note_cx, 6 + note_cy, ' ', COLOR_PAPER);
                        } else if (ch == '\n') {
                            note_cx = 0;
                            if (note_cy < 11) note_cy++;
                        } else {
                            put_char(14 + note_cx, 6 + note_cy, ch, COLOR_PAPER);
                            note_cx++;
                            if (note_cx >= 52) {
                                note_cx = 0;
                                if (note_cy < 11) note_cy++;
                            }
                        }

                        put_char(14 + note_cx, 6 + note_cy, '_', 0xF4);

                    }
                }
                continue;
            }

            if (cycle == 0) { pkt0 = data; cycle = 1; }
            else if (cycle == 1) { pkt1 = data; cycle = 2; }
            else {
                pkt2 = data;
                cycle = 0;
                if (!(pkt0 & 0x08)) continue;

                int dx = (char)pkt1;
                int dy = (char)pkt2;
                int left_click = pkt0 & 0x01;



                raw_x += dx;
                raw_y -= dy;
                if (raw_x < 0) raw_x = 0;
                if (raw_x >= VGA_WIDTH * 4) raw_x = VGA_WIDTH * 4 - 1;
                if (raw_y < 0) raw_y = 0;
                if (raw_y >= VGA_HEIGHT * 4) raw_y = VGA_HEIGHT * 4 - 1;
set_color(cur_x, cur_y, saved_color);
                cur_x = raw_x / 4;
                cur_y = raw_y / 4;

                if (left_click && !prev_left_click && !ignore_first_click) {
                    int_to_str(cur_x, scratch);
print_at(0, 24, "X:", 0x0F);
print_at(2, 24, scratch, 0x0F);

int_to_str(cur_y, scratch);
print_at(6, 24, "Y:", 0x0F);
print_at(8, 24, scratch, 0x0F);
                    if (active_app == 5) {
    if (in_box(cur_x, cur_y, 33, 20, 14, 3)) {
        active_app = 0;
        draw_desktop();
    }
}
else if (active_app == 0) {
                        if (in_box(cur_x, cur_y, 9, 11, 20, 1) || in_box(cur_x, cur_y, 18, 22, 8, 1)) {
                            active_app = 1;
                            current_val = 0; stored_val = 0; pending_op = 0; reset_next = 0; div_error = 0;
                            draw_calculator(current_val, div_error);
}
else if (in_box(cur_x, cur_y, 9, 12, 20, 1) || in_box(cur_x, cur_y, 29, 22, 11, 1)) {
active_app = 2;
note_cx = 0;
note_cy = 0;
draw_notepad(note_cx, note_cy, 1);
}
else if (in_box(cur_x, cur_y, 9, 13, 20, 1)) {
    active_app = 3;
    int h, m, s;
    get_time(&h, &m, &s);
    draw_clock(h, m, s);
    last_clock_second = s;
}
else if (in_box(cur_x, cur_y, 9, 14, 20, 1)) {
    active_app = 4;
    draw_dos();
}
else if (in_box(cur_x, cur_y, 59, 22, 15, 1)) {
    power_off();
}
} else if (active_app == 1) {
if (in_box(cur_x, cur_y, 25, 4, 3, 1)) {
active_app = 0;
draw_desktop();
} else {
for (int r = 0; r < 4; r++) {
for (int c = 0; c < 4; c++) {
    int bx = 27 + c * 7;
int by = 9 + r * 2;
if (in_box(cur_x, cur_y, bx, by, 5, 1)) {
char key = *(keypad_keys + r * 4 + c);
if (key == 'C') {
current_val = 0; stored_val = 0; pending_op = 0; reset_next = 0; div_error = 0;
} else if (key >= '0' && key <= '9') {
if (reset_next || div_error) { current_val = 0; reset_next = 0; div_error = 0; }
if (current_val < 100000000) current_val = current_val * 10 + (key - '0');
} else if (key == '+' || key == '-' || key == '*' || key == '/') {
stored_val = current_val; pending_op = key; reset_next = 1;
} else if (key == '=') {
if (pending_op == '+') current_val = stored_val + current_val;
else if (pending_op == '-') current_val = stored_val - current_val;
else if (pending_op == '*') current_val = stored_val * current_val;
else if (pending_op == '/') {
if (current_val == 0) div_error = 1;
else current_val = stored_val / current_val;
}
pending_op = 0; reset_next = 1;
}
draw_calculator(current_val, div_error);
}
}
}
}
}

else if (active_app == 2) {
    if (in_box(cur_x, cur_y, 13, 3, 3, 1)) {
        active_app = 0;
        draw_desktop();
    }
    else if (in_box(cur_x, cur_y, 47, 5, 9, 1)) {
        note_cx = 0;
        note_cy = 0;
        draw_notepad(note_cx, note_cy, 1);
    }
}
else if (active_app == 3) {
    if (in_box(cur_x, cur_y, 23, 7, 3, 1)) {
        active_app = 0;
        draw_desktop();


    }
}
else if (active_app == 4) {
    if (in_box(cur_x, cur_y, 16, 4, 3, 1)) {
        active_app = 0;
        draw_desktop();
    }
}
}

prev_left_click = left_click;
ignore_first_click = 0;
saved_color = get_color(cur_x, cur_y);
set_color(cur_x, cur_y, left_click ? 0x2F : 0x4F);

}
}
}
}