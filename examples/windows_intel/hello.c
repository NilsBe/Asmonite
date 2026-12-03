// Hello, world! in C. Asmonite translates it with cBelle and runs it (F9); a step (F8) goes from line to line.
// expect-output: Hello, world!

unsigned GetStdHandle(int n);
int WriteFile(unsigned h, char *buf, unsigned n, char *written, unsigned ov);

char written[4];           // WriteFile puts the number of bytes written here

int main() {
    char *s = "Hello, world!\n";
    int n = 0;
    while (s[n] != 0) n++;
    WriteFile(GetStdHandle(-11), s, (unsigned)n, written, 0);     // -11: the console
    return 0;
}
