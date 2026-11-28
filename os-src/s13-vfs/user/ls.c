#include "ulib.h"

static void pad(u32 v, int w)
{
    int n = 1; for (u32 t = v; t >= 10; t /= 10) n++;
    for (; n < w; n++) puts(" ");
    putu(v);
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : "/";
    char name[28], path[128];
    int type, count = 0;
    for (u32 i = 0; (type = readdir(dir, i, name)) >= 0; i++) {
        u32 n = 0, d = strlen(dir);
        for (u32 k = 0; k < d && n < 100; k++) path[n++] = dir[k];
        if (n && path[n - 1] != '/') path[n++] = '/';
        for (u32 k = 0; name[k] && n < 126; k++) path[n++] = name[k];
        path[n] = 0;
        struct stat st; stat(path, &st);
        puts(type == 2 ? "d " : "- "); pad(st.size, 8); puts("  "); puts(name); puts(type == 2 ? "/\n" : "\n");
        count++;
    }
    if (!count && readdir(dir, 0, name) < 0) { struct stat s; if (stat(dir, &s)) { puts("ls: no such directory\n"); return 1; } }
    return 0;
}
