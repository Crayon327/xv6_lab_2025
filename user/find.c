#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

static int my_strlen(char *s)
{
    int len = 0;
    while(s[len] != '\0')
        len++;
    return len;
}

static int my_strcmp(char *a, char *b)
{
    while(*a != '\0' && *b != '\0' && *a == *b){
        a++;
        b++;
    }
    return *a - *b;
}

static void my_strcpy(char *dst, char *src)
{
    while(*src != '\0'){
        *dst = *src;
        dst++;
        src++;
    }
    *dst = '\0';
}

static void my_strcat(char *dst, char *src)
{
    while(*dst != '\0')
        dst++;
    while(*src != '\0'){
        *dst = *src;
        dst++;
        src++;
    }
    *dst = '\0';
}

#define MAX_EXEC_ARGV 16
char *exec_template[MAX_EXEC_ARGV];
int exec_enable = 0;

void run_exec(char *path)
{
    int plen = my_strlen(path);
    char *heap_path = malloc(plen + 1);
    my_strcpy(heap_path, path);

    int pid = fork();
    if(pid < 0){
        free(heap_path);
        return;
    }
    if(pid == 0){
        char *argv_local[MAX_EXEC_ARGV];
        int i;
        int has_placeholder = 0;
        for(i = 0; exec_template[i] != 0 && i < MAX_EXEC_ARGV; i++){
            argv_local[i] = exec_template[i];
            if(my_strcmp(argv_local[i], "{}") == 0){
                argv_local[i] = heap_path;
                has_placeholder = 1;
            }
            if(my_strcmp(argv_local[i], ";") == 0){
                argv_local[i] = 0;
                break;
            }
        }
        if(!has_placeholder && i < MAX_EXEC_ARGV - 1){
            argv_local[i] = heap_path;
            argv_local[i+1] = 0;
        }
        exec(argv_local[0], argv_local);
        exit(1);
    }
    wait(0);
    free(heap_path);
}

void find(char *path, char *target)
{
    int fd;
    struct dirent de;
    struct stat st;

    if((fd = open(path, 0)) < 0){
        fprintf(2, "find: cannot open %s\n", path);
        return;
    }
    if(fstat(fd, &st) < 0){
        fprintf(2, "find: cannot stat %s\n", path);
        close(fd);
        return;
    }

    switch(st.type){
    case T_FILE:
    {
        char *p;
        int path_len = my_strlen(path);
        for(p = path + path_len; p >= path && *p != '/'; p--);
        p++;
        if(my_strcmp(p, target) == 0){
            printf("%s\n", path);
            if(exec_enable){
                run_exec(path);
            }
        }
        break;
    }
    case T_DIR:
        while(read(fd, &de, sizeof(de)) == sizeof(de)){
            if(de.inum == 0)
                continue;
            if(my_strcmp(de.name, ".") == 0 || my_strcmp(de.name, "..") == 0)
                continue;
            char buf[512];
            my_strcpy(buf, path);
            my_strcat(buf, "/");
            my_strcat(buf, de.name);
            find(buf, target);
        }
        break;
    }
    close(fd);
}

int main(int argc, char *argv[])
{
    if(argc < 3){
        fprintf(2, "Usage: find <dir> <filename> [-exec cmd {} args ... ;]\n");
        exit(1);
    }
    exec_enable = 0;
    for(int i = 3; i < argc; i++){
        if(my_strcmp(argv[i], "-exec") == 0){
            exec_enable = 1;
            int j = 0;
            i++;
            for(; i < argc && j < MAX_EXEC_ARGV; i++, j++){
                int len = my_strlen(argv[i]);
                exec_template[j] = malloc(len + 1);
                my_strcpy(exec_template[j], argv[i]);
                if(my_strcmp(argv[i], ";") == 0){
                    j++;
                    break;
                }
            }
            exec_template[j] = 0;
            break;
        }
    }
    find(argv[1], argv[2]);
    exit(0);
}
