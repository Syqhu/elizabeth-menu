// AutoResolve.h - automatic money-address resolution with candidate selection.
#pragma once
#include <cstdint>

enum class ResolveState { Idle, Scanning, WaitingHit, HaveCandidates, Done, Failed };

struct MoneyCandidate {
    uintptr_t insn;      // instruction that produced this base
    uintptr_t addr;      // base + 0x1498
    int       value;     // current value at addr
    const char* reg;     // "rbx" / "rsi"
};

void          AutoResolve_Begin();
ResolveState  AutoResolve_Poll();

int           AutoResolve_CandidateCount();
MoneyCandidate AutoResolve_Candidate(int i);   // refreshes value on read
void          AutoResolve_Choose(int i);       // pick candidate i -> Done

uintptr_t     AutoResolve_MoneyAddr();
const char*   AutoResolve_Status();
