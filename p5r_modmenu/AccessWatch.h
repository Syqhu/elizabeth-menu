// AccessWatch.h - "Find what accesses this address" via hardware breakpoint + VEH.
// Sets a HW breakpoint (DR0) on a target address; every instruction that reads/
// writes it is recorded (instruction address + a short opcode preview).
#pragma once
#include <cstdint>
#include <cstddef>

struct AccessHit {
    uintptr_t insnAddr;     // address of the instruction that accessed target
    uint32_t  hitCount;     // how many times seen
    uint8_t   bytes[16];    // opcode bytes at insnAddr (for AOB pattern)
    uintptr_t moduleBase;   // base of the module the insn belongs to
    char      moduleName[64];
};

// Start watching: install VEH + arm DR0 on all threads. type: 1=write, 3=read/write.
bool   AccessWatch_Start(uintptr_t targetAddr, int type);
void   AccessWatch_Stop();
bool   AccessWatch_IsActive();
size_t AccessWatch_GetHits(AccessHit* out, size_t maxOut);
void   AccessWatch_Clear();

// --- One-shot register capture at a specific instruction address ---
// Arms an EXECUTE breakpoint at insnAddr; when hit once, captures the full
// integer register set and auto-stops. Poll RegCapture_Done() then read regs.
struct RegSnapshot {
    bool      valid;
    uintptr_t rax, rbx, rcx, rdx, rsi, rdi, rbp, rsp;
    uintptr_t r8, r9, r10, r11, r12, r13, r14, r15;
    uintptr_t rip;
};
bool        RegCapture_Start(uintptr_t insnAddr);
// Arm execute breakpoints on up to 3 instructions (DR1/DR2/DR3).
// Pass 0 for unused slots. First one to fire is captured (rip identifies it).
bool        RegCapture_StartMulti(uintptr_t a, uintptr_t b, uintptr_t c);
void        RegCapture_Stop();
bool        RegCapture_Done();
RegSnapshot RegCapture_Get();
