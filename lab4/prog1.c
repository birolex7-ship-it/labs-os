#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include "contracts.h"

#define BUF_SIZE 256

void int_to_str(int num, char *buf) {
    char tmp[16];
    int i = 0;
    int j = 0;

    if (num < 0) {
        buf[j++] = '-';
        num = -num;
    }
    if (num == 0) {
        buf[j++] = '0';
        buf[j] = '\0';
        return;
    }
    while (num > 0) {
        tmp[i++] = (char)('0' + (num % 10));
        num /= 10;
    }
    while (i > 0) {
        buf[j++] = tmp[--i];
    }
    buf[j] = '\0';
}

void print_answer(float val) {
    char out[64];
    int pos = 0;
    const char prefix[] = "answer: ";

    for (size_t k = 0; k < sizeof(prefix) - 1; k++) {
        out[pos++] = prefix[k];
    }

    if (val < 0.0f) {
        out[pos++] = '-';
        val = -val;
    }

    int whole = (int)val;
    float frac = val - (float)whole;
    int scale = 1000000;
    int frac_part = (int)(frac * (float)scale + 0.5f);

    if (frac_part >= scale) {
        whole += 1;
        frac_part -= scale;
    }

    char wbuf[16];
    int_to_str(whole, wbuf);
    for (int k = 0; wbuf[k] != '\0'; k++) {
        out[pos++] = wbuf[k];
    }

    out[pos++] = '.';

    char fbuf[6];
    int tmp_f = frac_part;
    for (int k = 0; k < 6; k++) {
        fbuf[5 - k] = (char)('0' + (tmp_f % 10));
        tmp_f /= 10;
    }
    for (int k = 0; k < 6; k++) {
        out[pos++] = fbuf[k];
    }

    out[pos++] = '\n';
    write(STDOUT_FILENO, out, (size_t)pos);
}

int main(void) {
    char buf[BUF_SIZE];
    ssize_t n;

    const char info[] = "Use '1 a b e' for sin_integral or '2 x' for e\n";
    write(STDOUT_FILENO, info, sizeof(info) - 1);

    while ((n = read(STDIN_FILENO, buf, sizeof(buf) - 1)) > 0) {
        buf[n] = '\0';

        char *cmd = strtok(buf, " \t\r\n");
        if (cmd == NULL) {
            continue;
        }

        if (strcmp(cmd, "1") == 0) {
            char *s_a = strtok(NULL, " \t\r\n");
            char *s_b = strtok(NULL, " \t\r\n");
            char *s_e = strtok(NULL, " \t\r\n");

            if (s_a == NULL || s_b == NULL || s_e == NULL) {
                const char msg[] = "error: need 3 numbers: 1 a b e\n";
                write(STDERR_FILENO, msg, sizeof(msg) - 1);
                continue;
            }

            float a = strtof(s_a, NULL);
            float b = strtof(s_b, NULL);
            float eps = strtof(s_e, NULL);

            float res = sin_integral(a, b, eps);
            print_answer(res);
        } else if (strcmp(cmd, "2") == 0) {
            char *s_x = strtok(NULL, " \t\r\n");

            if (s_x == NULL) {
                const char msg[] = "error: need 1 number: 2 x\n";
                write(STDERR_FILENO, msg, sizeof(msg) - 1);
                continue;
            }

            int x = atoi(s_x);
            if (x < 0) {
                const char msg[] = "error: x must be non-negative\n";
                write(STDERR_FILENO, msg, sizeof(msg) - 1);
                continue;
            }

            float res = e(x);
            print_answer(res);
        } else {
            const char msg[] = "error: unknown command\n";
            write(STDERR_FILENO, msg, sizeof(msg) - 1);
        }
    }

    if (n < 0) {
        const char msg[] = "error: failed to read input\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        exit(EXIT_FAILURE);
    }

    return 0;
}
