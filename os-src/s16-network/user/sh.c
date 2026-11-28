#include "ulib.h"

/* sh: the shell. Reads a line, runs builtins itself, runs everything else as a new process.
 * Syntax (tokens separated by spaces):  cmd args | cmd | cmd  <  file  >  file  >>  file   */
#define MAXARGS 8
#define MAXSTAGE 4

struct stage { char *argv[MAXARGS + 1]; int argc; char *in, *out; int append; };

static int parse(char *line, struct stage *st)
{
    int ns = 0;
    st[0].argc = 0; st[0].in = st[0].out = 0; st[0].append = 0;
    char *p = line;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\n') *p++ = 0;
        if (!*p) break;
        char *tok = p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n') p++;
        if (*p) *p++ = 0;
        struct stage *s = &st[ns];
        if (!strcmp(tok, "|")) {
            if (!s->argc || ++ns >= MAXSTAGE) return -1;
            st[ns].argc = 0; st[ns].in = st[ns].out = 0; st[ns].append = 0;
        } else if (!strcmp(tok, "<") || !strcmp(tok, ">") || !strcmp(tok, ">>")) {
            char *name = p;
            while (*name == ' ') name++;
            char *e = name;
            while (*e && *e != ' ' && *e != '\n') e++;
            if (e == name) return -1;
            if (*e) *e++ = 0;
            p = e;
            if (tok[0] == '<') s->in = name; else { s->out = name; s->append = tok[1] == '>'; }
        } else {
            if (s->argc >= MAXARGS) return -1;
            s->argv[s->argc++] = tok;
        }
    }
    if (st[ns].argc == 0) return ns == 0 && !st[0].in && !st[0].out ? 0 : -1;
    for (int i = 0; i <= ns; i++) st[i].argv[st[i].argc] = 0;
    return ns + 1;
}

static void help(void)
{
    puts("builtins: cd [dir]  pwd  exit  halt  help\n"
         "programs: ls cat echo mkdir rm wc grep hello  (in /bin)\n"
         "syntax:   cmd arg ... | cmd    cmd > file    cmd >> file    cmd < file\n"
         "          (put spaces around | < > >>)\n");
}

static int run(struct stage *st, int n)
{
    int pids[MAXSTAGE], nfd_in[MAXSTAGE], nfd_out[MAXSTAGE], opened[2 * MAXSTAGE], no = 0;
    int pipefd[2], prev_read = -1, status = 0;

    for (int i = 0; i < n; i++) {
        nfd_in[i] = prev_read; nfd_out[i] = -1;
        prev_read = -1;
        if (i + 1 < n) {
            if (pipe(pipefd)) { puts("sh: pipe failed\n"); return 1; }
            nfd_out[i] = pipefd[1]; prev_read = pipefd[0];
            opened[no++] = pipefd[1];
        }
        if (nfd_in[i] >= 0) opened[no++] = nfd_in[i];
        if (st[i].in) {
            int fd = open(st[i].in, O_RDONLY);
            if (fd < 0) { puts("sh: cannot open "); puts(st[i].in); puts("\n"); return 1; }
            nfd_in[i] = fd; opened[no++] = fd;
        }
        if (st[i].out) {
            int fd = open(st[i].out, O_CREAT | O_WRONLY | (st[i].append ? O_APPEND : O_TRUNC));
            if (fd < 0) { puts("sh: cannot write "); puts(st[i].out); puts("\n"); return 1; }
            nfd_out[i] = fd; opened[no++] = fd;
        }
        char path[64];
        const char *cmd = st[i].argv[0];
        int has_slash = 0;
        for (const char *c = cmd; *c; c++) if (*c == '/') has_slash = 1;
        if (has_slash) { u32 l = strlen(cmd); if (l > 62) l = 62; for (u32 k = 0; k < l; k++) path[k] = cmd[k]; path[l] = 0; }
        else { const char *b = "/bin/"; u32 k = 0; for (; b[k]; k++) path[k] = b[k]; for (u32 j = 0; cmd[j] && k < 62; j++) path[k++] = cmd[j]; path[k] = 0; }
        pids[i] = spawn(path, st[i].argv, nfd_in[i], nfd_out[i]);
        if (pids[i] <= 0) { puts("sh: command not found: "); puts(cmd); puts("\n"); status = 127; }
    }
    for (int i = 0; i < no; i++) close(opened[i]);   /* drop OUR copies, or a reader never sees EOF */
    for (int i = 0; i < n; i++) if (pids[i] > 0) { int c = wait(pids[i]); if (i == n - 1) status = c; }
    return status;
}

int main(void)
{
    char line[256], cwd[128];
    struct stage st[MAXSTAGE];
    puts("0xday shell. type help.\n");
    for (;;) {
        getcwd(cwd, sizeof cwd);
        puts("0xday:"); puts(cwd); puts("# ");
        int n = read(0, line, sizeof line - 1);
        if (n <= 0) { puts("\n"); break; }                 /* Ctrl-D */
        line[n] = 0;
        int ns = parse(line, st);
        if (ns < 0) { puts("sh: syntax error\n"); continue; }
        if (ns == 0) continue;
        const char *c = st[0].argv[0];
        if (ns == 1 && !strcmp(c, "exit")) break;
        if (ns == 1 && !strcmp(c, "halt")) { poweroff(); }
        if (ns == 1 && !strcmp(c, "help")) { help(); continue; }
        if (ns == 1 && !strcmp(c, "pwd")) { puts(cwd); puts("\n"); continue; }
        if (ns == 1 && !strcmp(c, "cd")) { if (chdir(st[0].argc > 1 ? st[0].argv[1] : "/")) puts("cd: no such directory\n"); continue; }
        run(st, ns);
    }
    return 0;
}
