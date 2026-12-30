/* Replaces the limiter loop's time check. Every volatile register is dead there; the frame is 16-aligned. */
    .text
    .globl loop_stub
loop_stub:
    subq $0x20,%rsp
    movq %rbx,%rcx
    movq %r13,%rdx
    movq %r15,%r8
    call gate
    addq $0x20,%rsp
    testl %eax,%eax
    jne 1f
    jmp *loop_exit(%rip)
1:  jmp *loop_body(%rip)
/* Replaces the rumble rate choice. rsi = the pad object; volatile registers are dead at the join. */
    .globl rumble_stub
rumble_stub:
    subq $0x20,%rsp
    movq %rsi,%rcx
    call rumble
    addq $0x20,%rsp
    jmp *rumble_done(%rip)
/* Replaces "mov ebx,3": DLSS mode 6 (DLAA) when the slider is at 100% (0x3f7eb852 = 0.995), else 3. rax is dead. */
    .globl dlaa_stub
dlaa_stub:
    movl $3,%ebx
    movq slider(%rip),%rax
    cmpl $0x3f7eb852,(%rax)
    jl 1f
    movl $6,%ebx
1:  jmp *dlaa_done(%rip)
