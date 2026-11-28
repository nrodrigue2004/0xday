/* Stage 2: the first C code. Write straight into VGA text memory at 0xB8000.
 * Each cell is 2 bytes: character, then attribute (low nibble fg, high nibble bg). */
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

#define VGA ((volatile u16 *)0xB8000)

void kmain(u32 magic, u32 mbi)
{
    (void)mbi;
    for (int i = 0; i < 80 * 25; i++)
        VGA[i] = (0x07 << 8) | ' ';              /* clear: grey on black */

    const char *s = "0xday os: stage 2 kernel running in C";
    for (int i = 0; s[i]; i++)
        VGA[i] = (0x0A << 8) | (u8)s[i];         /* light green on black */

    if (magic != 0x2BADB002) {                   /* did a Multiboot loader start us? */
        const char *e = "bad multiboot magic";
        for (int i = 0; e[i]; i++)
            VGA[80 + i] = (0x0C << 8) | (u8)e[i];
    }
}
