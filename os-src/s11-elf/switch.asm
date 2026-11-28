; void switch_context(u32 *old_esp, u32 new_esp)
; Saves the callee-saved registers on the old stack, swaps stacks, restores the new task's.
; eax, ecx, edx are caller-saved so the C compiler already assumes they are clobbered.
section .text
global switch_context
switch_context:
    mov eax, [esp + 4]        ; where to store the old esp
    mov edx, [esp + 8]        ; the new esp
    push ebp
    push ebx
    push esi
    push edi
    mov [eax], esp            ; save
    mov esp, edx              ; <- the actual context switch
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret                       ; returns into whatever the NEW task last called (or task_start)
