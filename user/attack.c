#include "kernel/types.h"
#include "user/user.h"

#define MAGIC "This may help."
#define MAGIC_LEN 15

char bigbuf[8 * 1024 * 1024];

int main(void)
{
    sbrk(8 * 1024 * 1024);

    char *secret = 0;
    char *start = bigbuf;
    char *end = bigbuf + sizeof(bigbuf);

    for (char *p = start; p + MAGIC_LEN + 16 < end; p++) {
        if (p[0] == 'T' && memcmp(p, MAGIC, MAGIC_LEN) == 0) {
            secret = p + 16;
            break;
        }
    }

    if (secret != 0) {
        int len = 0;
        while (secret[len] && len < 64) len++;
        write(1, secret, len);
        write(1, "\n", 1);
    }

    exit(0);
}
