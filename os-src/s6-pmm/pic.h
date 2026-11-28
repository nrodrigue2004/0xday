#pragma once
void pic_init(void);          /* remap IRQs to vectors 32-47, mask everything */
void pic_eoi(int irq);        /* acknowledge; slave needs both chips */
void pic_mask(int irq);
void pic_unmask(int irq);
