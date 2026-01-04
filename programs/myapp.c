static unsigned short *vga = (unsigned short*)0xB8000;

static void print(int pos, const char *s, unsigned char color) {
    while (*s) {
        vga[pos++] = (unsigned short)*s++ | ((unsigned short)color << 8);
    }
}

int main(int argc, char **argv) {
    print(0, "My first OS32 app!", 0x0E);   // жёлтый
    print(80, "It works!", 0x0A);            // зелёный (вторая строка)
    
    return 0;
}
