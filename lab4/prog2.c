#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>

#define BUF_SIZE 256

typedef float (*sin_integral_t)(float, float, float);
typedef float (*e_t)(int);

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

int load_lib(int impl_num, void **old_handle,
             sin_integral_t *f1, e_t *f2) {
    const char *path;
    if (impl_num == 1) {
        path = "./libimpl1.so";
    } else {
        path = "./libimpl2.so";
    }

    void *h = dlopen(path, RTLD_LAZY);
    if (h == NULL) {
        const char msg[] = "error: cannot open library\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        return -1;
    }

    sin_integral_t p1 = (sin_integral_t)dlsym(h, "sin_integral");
    if (p1 == NULL) {
        const char msg[] = "error: cannot find sin_integral\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        dlclose(h);
        return -1;
    }

    e_t p2 = (e_t)dlsym(h, "e");
    if (p2 == NULL) {
        const char msg[] = "error: cannot find e\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        dlclose(h);
        return -1;
    }

    if (*old_handle != NULL) {
        dlclose(*old_handle);
    }

    *old_handle = h;
    *f1 = p1;
    *f2 = p2;
    return 0;
}

int main(void) {
    int cur_impl = 1;
    void *handle = NULL;
    sin_integral_t calc_integral = NULL;
    e_t calc_e = NULL;

    if (load_lib(cur_impl, &handle, &calc_integral, &calc_e) != 0) {
        exit(EXIT_FAILURE);
    }

    const char info[] =
        "Library 1 loaded. Commands: '0' (switch), '1 a b e', '2 x'\n";
    write(STDOUT_FILENO, info, sizeof(info) - 1);

    char buf[BUF_SIZE];
    ssize_t n;

    while ((n = read(STDIN_FILENO, buf, sizeof(buf) - 1)) > 0) {
        buf[n] = '\0';

        char *cmd = strtok(buf, " \t\r\n");
        if (cmd == NULL) {
            continue;
        }

        if (strcmp(cmd, "0") == 0) {
            int next_impl = (cur_impl == 1) ? 2 : 1;
            if (load_lib(next_impl, &handle,
                         &calc_integral, &calc_e) == 0) {
                cur_impl = next_impl;

                char out[64] = "Now using library ";
                char numbuf[16];
                int_to_str(cur_impl, numbuf);
                strcat(out, numbuf);
                strcat(out, "\n");
                write(STDOUT_FILENO, out, strlen(out));
            }
        } else if (strcmp(cmd, "1") == 0) {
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

            float res = calc_integral(a, b, eps);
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

            float res = calc_e(x);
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

    if (handle != NULL) {
        dlclose(handle);
    }

    return 0;
}
