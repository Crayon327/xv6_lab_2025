#include "kernel/types.h"
#include "user/user.h"

int is_delimiter(char c) {
    char *delimiters = " -\r\t\n./,";
    return strchr(delimiters, c) != 0;
}

void process_number(char *num_str, int len) {
    int num = 0;
    for (int i = 0; i < len; i++) {
        num = num * 10 + (num_str[i] - '0');
    }
    if (num % 5 == 0 || num % 6 == 0) {
        printf("%d\n", num);
    }
}

void process_file(int fd) {
    char buf[512];
    char num_str[64];
    int num_len = 0;
    int n;

    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        for (int i = 0; i < n; i++) {
            char c = buf[i];
            if (c >= '0' && c <= '9') {
                if (num_len < 63) {
                    num_str[num_len++] = c;
                }
            } else if (is_delimiter(c)) {
                if (num_len > 0) {
                    num_str[num_len] = '\0';
                    process_number(num_str, num_len);
                    num_len = 0;
                }
            }
        }
    }
    if (num_len > 0) {
        num_str[num_len] = '\0';
        process_number(num_str, num_len);
    }
}

int main(int argc, char *argv[]) {
    int fd;

    if (argc < 2) {
        process_file(0);
    } else {
        for (int i = 1; i < argc; i++) {
            fd = open(argv[i], 0);
            if (fd < 0) {
                fprintf(2, "sixfive: cannot open %s\n", argv[i]);
                exit(1);
            }
            process_file(fd);
            close(fd);
        }
    }
    exit(0);
}