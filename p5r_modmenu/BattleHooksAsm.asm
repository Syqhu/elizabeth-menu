; =============================================================================
;  BattleHooksAsm.asm  -  EXP倍率フックのアセンブリスタブ (MASM / x64)
; -----------------------------------------------------------------------------
;  Joker / Party の EXP 倍率フック。いずれもトランポリン経由で注入
;  (BattleHooks.cpp が注入点近傍に中継地点を確保する)。
; =============================================================================

EXTERN g_jokerXpMul:DWORD
EXTERN g_jokerXpReturn:QWORD
EXTERN g_partyXpMul:DWORD
EXTERN g_partyXpReturn:QWORD
EXTERN g_moneyMul:DWORD
EXTERN g_moneyReturn:QWORD
EXTERN g_pPersonaXpMul:DWORD
EXTERN g_pPersonaXpReturn:QWORD
EXTERN g_infBulletsOn:DWORD
EXTERN g_infBulletsReturn:QWORD
EXTERN g_enemyHpMode:DWORD
EXTERN g_enemySpZero:DWORD
EXTERN g_allyInfHp:DWORD
EXTERN g_enemyHpReturn:QWORD

.CODE

; -----------------------------------------------------------------------------
;  Joker EXP 倍率
;  注入点 P5R.exe+B4BBDE から 6 バイト (mov rsi,rdx / add ebx,[rcx+04]) を奪う。
;  [rcx+04] の獲得EXPに倍率を掛けてから奪った2命令を実行し、注入点+6 へ戻る。
; -----------------------------------------------------------------------------
JokerXpStub PROC
    push    rax
    push    rcx
    push    rdx

    mov     eax, dword ptr [rcx+4]
    imul    eax, dword ptr [g_jokerXpMul]
    cdq
    mov     ecx, 100
    idiv    ecx
    mov     rcx, qword ptr [rsp+8]
    mov     dword ptr [rcx+4], eax

    pop     rdx
    pop     rcx
    pop     rax

    mov     rsi, rdx
    add     ebx, dword ptr [rcx+4]

    jmp     qword ptr [g_jokerXpReturn]
JokerXpStub ENDP

; -----------------------------------------------------------------------------
;  Party EXP 倍率
;  注入点 P5R.exe+B4BDDC: 46 01 54 02 4C (add [rdx+r8+4C], r10d) を奪う(5バイト)。
;  r10d = 仲間の獲得EXP。倍率を掛けてから元の加算を実行し、注入点+5 へ戻る。
; -----------------------------------------------------------------------------
PartyXpStub PROC
    push    rax
    push    rdx
    mov     eax, r10d
    imul    eax, dword ptr [g_partyXpMul]
    cdq
    push    rcx
    mov     ecx, 100
    idiv    ecx
    pop     rcx
    mov     r10d, eax
    pop     rdx
    pop     rax

    add     dword ptr [rdx+r8+4Ch], r10d

    jmp     qword ptr [g_partyXpReturn]
PartyXpStub ENDP

; -----------------------------------------------------------------------------
;  Money multiplier
;  inject B4BC95: 8B 46 10 (mov eax,[rsi+10]) 03 46 08 (add eax,[rsi+08]) steal 6
;  Battle money at [rsi+08]. Multiply it, then re-run stolen 2 instrs.
; -----------------------------------------------------------------------------
MoneyStub PROC
    push    rax
    push    rdx
    push    rcx
    mov     eax, dword ptr [rsi+8]
    imul    eax, dword ptr [g_moneyMul]
    cdq
    mov     ecx, 100
    idiv    ecx
    mov     dword ptr [rsi+8], eax
    pop     rcx
    pop     rdx
    pop     rax
    ; stolen: mov eax,[rsi+10] ; add eax,[rsi+08]
    mov     eax, dword ptr [rsi+10h]
    add     eax, dword ptr [rsi+8]
    jmp     qword ptr [g_moneyReturn]
MoneyStub ENDP

; -----------------------------------------------------------------------------
;  Joker equipped Persona EXP multiplier
;  inject B4BD70: 49 0F 45 C8 (cmovne rcx,r8) 44 01 51 08 (add [rcx+08],r10d) steal 8
;  r10d = persona EXP. Multiply r10d, then re-run stolen 2 instrs.
; -----------------------------------------------------------------------------
PersonaXpStub PROC
    push    rax
    push    rdx
    push    rcx
    mov     eax, r10d
    imul    eax, dword ptr [g_pPersonaXpMul]
    cdq
    mov     ecx, 100
    idiv    ecx
    mov     r10d, eax
    pop     rcx
    pop     rdx
    pop     rax
    ; stolen: cmovne rcx,r8 ; add [rcx+08],r10d
    cmovne  rcx, r8
    add     dword ptr [rcx+8], r10d
    jmp     qword ptr [g_pPersonaXpReturn]
PersonaXpStub ENDP

; -----------------------------------------------------------------------------
;  Infinite bullets
;  inject A49377: 0F B7 B8 94 02 00 00 (movzx edi,word ptr [rax+294]) steal 7
;  Keep ammo >= 16 (10h), then re-run stolen instr.
; -----------------------------------------------------------------------------
InfBulletsStub PROC
    cmp     dword ptr [g_infBulletsOn], 1
    jne     ib_skip
    cmp     word ptr [rax+294h], 10h
    jae     ib_skip
    mov     word ptr [rax+294h], 10h
ib_skip:
    ; stolen: movzx edi,word ptr [rax+294]
    movzx   edi, word ptr [rax+294h]
    jmp     qword ptr [g_infBulletsReturn]
InfBulletsStub ENDP

; -----------------------------------------------------------------------------
;  Enemy HP option (1-hit-kill / set HP) + ally infinite HP + enemy SP 0
;  inject P5R.exe+8FF6E5: 41 83 79 0C 00 (cmp dword ptr [r9+0C],00) steal 5
;  [r9+04]=type (1=ally,2=enemy), [r9+0C]=HP, [r9+10]=SP(word)
;  g_enemyHpMode: 0=off, 1=HP->1 (1HK), 2=HP->9999
;  g_enemySpZero: 1=set enemy SP to 0
;  g_allyInfHp:   1=ally HP kept >= 125
; -----------------------------------------------------------------------------
EnemyHpStub PROC
    push    rax

    ; --- ally infinite HP ---
    cmp     dword ptr [g_allyInfHp], 1
    jne     eh_to_enemy
    mov     eax, dword ptr [r9+4]
    cmp     eax, 1                      ; type==ally?
    jne     eh_to_enemy
    mov     eax, dword ptr [r9+0Ch]
    cmp     eax, 7Dh                    ; HP >= 125?
    jge     eh_endp
    mov     eax, 7Dh
    mov     dword ptr [r9+0Ch], eax
    jmp     eh_endp

eh_to_enemy:
    mov     eax, dword ptr [r9+4]
    cmp     eax, 2                      ; type==enemy?
    jne     eh_endp

    cmp     dword ptr [g_enemyHpMode], 1
    jne     eh_mode2
    ; mode1: HP -> 1
    mov     eax, dword ptr [r9+0Ch]
    cmp     eax, 1
    jle     eh_sp
    mov     eax, 1
    mov     dword ptr [r9+0Ch], eax
    jmp     eh_sp

eh_mode2:
    cmp     dword ptr [g_enemyHpMode], 2
    jne     eh_sp
    ; mode2: HP -> 9999 (0x270F)
    mov     eax, 270Fh
    mov     dword ptr [r9+0Ch], eax

eh_sp:
    cmp     dword ptr [g_enemySpZero], 1
    jne     eh_endp
    xor     eax, eax
    mov     word ptr [r9+10h], ax

eh_endp:
    pop     rax
    ; stolen original: cmp dword ptr [r9+0C],00
    cmp     dword ptr [r9+0Ch], 0
    jmp     qword ptr [g_enemyHpReturn]
EnemyHpStub ENDP

END
