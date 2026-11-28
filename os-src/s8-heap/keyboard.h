#pragma once
void keyboard_init(void);
int  kb_getc(void);        /* next character, or -1 if none (non-blocking) */
char kb_getc_wait(void);   /* blocks, halting the CPU while idle */
