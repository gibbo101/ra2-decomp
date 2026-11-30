; Logging stubs for an instrumented copy of VC6 SP3's C2.DLL (image base 0x10700000).
; Assembled with nasm -f bin and written into the slack after .text by mkpatch.py.
; Log file: %C2LOG_FILE%; when %C2LOG_ONLY% is set, only functions whose decorated
; name contains it are logged.
bits 32
org 0x10798200

FSLOT    equ 0x107ab800     ; FILE*
ENABLED  equ 0x107ab804     ; logging the current function
INITED   equ 0x107ab808
ONLY     equ 0x107ab80c     ; char* filter or 0
IAT_getenv   equ 0x107a007c
IAT_fopen    equ 0x107a0058
IAT_vfprintf equ 0x107a00c4
IAT_fflush   equ 0x107a0094
SCORES   equ 0x1079d868
HASH     equ 0x1079d88c

; logf(fmt, ...): cdecl; clobbers eax, ecx, edx
logf:
    mov eax,[FSLOT]
    test eax,eax
    jz .out
    lea ecx,[esp+8]
    push ecx
    push dword [esp+8]
    push eax
    call [IAT_vfprintf]
    add esp,12
.out:
    ret

flush:
    mov eax,[FSLOT]
    test eax,eax
    jz .out
    push eax
    call [IAT_fflush]
    add esp,4
.out:
    ret

; ---------------------------------------------------------------- function entry
; 0x1072d3ef, colour driver entry: ecx = function, name = [[ecx]+0x18]
hook_fn:
    pushad
    cmp dword [INITED],0
    jne .ready
    mov dword [INITED],1
    push envfile
    call [IAT_getenv]
    add esp,4
    test eax,eax
    jz .ready
    push modew
    push eax
    call [IAT_fopen]
    add esp,8
    mov [FSLOT],eax
    push envonly
    call [IAT_getenv]
    add esp,4
    test eax,eax
    jz .noonly
    cmp byte [eax],0
    jne .setonly
.noonly:
    xor eax,eax
.setonly:
    mov [ONLY],eax
.ready:
    mov dword [ENABLED],0
    cmp dword [FSLOT],0
    je .done
    mov ecx,[esp+24]
    mov ebx,[ecx]
    test ebx,ebx
    jz .done
    mov esi,[ebx+0x18]
    test esi,esi
    jz .done
    mov edi,[ONLY]
    test edi,edi
    jz .on
.outer:                         ; substring search of edi in esi
    xor ecx,ecx
.inner:
    mov al,[edi+ecx]
    test al,al
    jz .on
    mov dl,[esi+ecx]
    test dl,dl
    jz .done
    cmp al,dl
    jne .next
    inc ecx
    jmp .inner
.next:
    inc esi
    jmp .outer
.on:
    mov dword [ENABLED],1
    mov ebx,[esp+24]
    mov ebx,[ebx]
    push dword [ebx+0x18]
    push fmtFN
    call logf
    add esp,8
.done:
    popad
    mov eax,[0x1079d854]
    jmp 0x1072d3f4

; ---------------------------------------------------------------- priority pass
; 0x10722463, priority pass entry: edx = register class
hook_pass:
    cmp dword [ENABLED],0
    je .orig
    pushad
    push edx
    push fmtPASS
    call logf
    add esp,8
    popad
.orig:
    sub esp,0x2c
    push ebx
    push ebp
    jmp 0x10722468

; 0x107225ab, end of a block: esi = n_B, [esp+0x24] = w_B, edi = ended list,
; ecx = live list, ebp = block (depth byte +0x6e); lists link through +0x14
hook_blk:
    cmp dword [ENABLED],0
    je .orig
    pushad
    push dword [esp+0x20+0x24]
    push esi
    movzx eax,byte [ebp+0x6e]
    push eax
    push ebp
    push fmtB
    call logf
    add esp,20
    mov ebx,[esp+0]             ; saved edi
.e: test ebx,ebx
    jz .e9
    xor eax,eax
    cmp dword [ebx+0x10],0
    setne al
    push eax
    push dword [ebx+0x18]
    push dword [ebx+0x1c]
    push fmtE
    call logf
    add esp,16
    mov ebx,[ebx+0x14]
    jmp .e
.e9:
    mov ebx,[esp+24]            ; saved ecx
.l: test ebx,ebx
    jz .l9
    push dword [ebx+0x18]
    movzx eax,byte [ebx+6]
    shr eax,4
    and eax,1
    push eax
    push dword [ebx+0x1c]
    push fmtL
    call logf
    add esp,16
    mov ebx,[ebx+0x14]
    jmp .l
.l9:
    push fmtNL
    call logf
    add esp,4
    popad
.orig:
    imul esi,[esp+0x24]
    jmp 0x107225b0

; reference costs: esi = node, tuple at [esp+0x14] (op +4, line delta word +0x10)
; %1 = tag char, %2 = offset of the cost register in the pushad frame
%macro REFLOG 2
    cmp dword [ENABLED],0
    je %%skip
    pushad
    mov eax,[esp+0x20+0x14]
    movzx ecx,word [eax+0x10]
    push ecx
    push dword [esp+4+%2]
    push dword [eax+4]
    push dword [esi+0x1c]
    push %1
    push fmtR
    call logf
    add esp,24
    popad
%%skip:
%endmacro

hook_use:                       ; 0x10722c19, use: cost in edi
    REFLOG 'U', 0
    mov eax,edi
    mov ebx,[esi+0x3c]
    jmp 0x10722c1e
hook_def:                       ; 0x107229b0, def: cost in eax
    REFLOG 'D', 28
    mov edx,eax
    mov ebx,[esi+0x3c]
    jmp 0x107229b5
hook_u164:                      ; 0x107226cc, use by the exit store (op 0x164)
    REFLOG 'X', 28
    imul eax,[esp+0x24]
    jmp 0x107226d1
hook_d163:                      ; 0x1072285b, def by the entry load (op 0x163)
    REFLOG 'L', 28
    imul eax,[esp+0x24]
    jmp 0x10722860

; ---------------------------------------------------------------- ranking and colouring
; one node's fields: pushes id pri refs benefit tie flags avail sym
%macro PUSHNODE 1
    push dword [%1]             ; sym
    mov eax,[%1+0x20]
    xor edx,edx
    test eax,eax
    jz %%na
    mov eax,[eax]
    test eax,eax
    jz %%na
    cmp dword [eax],0
    jne %%na
    mov edx,[eax+8]
%%na:
    push edx                    ; avail bits (register ids)
    push dword [%1+4]           ; flags
    push dword [%1+0x40]        ; tie key
    push dword [%1+0x3c]        ; benefit
    push dword [%1+0x24]        ; refs
    push dword [%1+0xc]         ; priority
    push dword [%1+0x1c]        ; id
%endmacro

;; what node esi holds: VC id value (a constant), VN id kind name (a local or parameter),
;; VK id kind (anything else); uses eax, ebx, ecx, edx
%macro NODEDESC 0
    mov ebx,[esi]
    test ebx,ebx
    jz %%none
    movzx eax,byte [ebx+4]
    cmp eax,0x0d
    jne %%var
    mov ecx,[ebx+0x28]
    xor eax,eax
    test ecx,ecx
    jz %%cv
    mov eax,[ecx+0xc]
%%cv:
    push eax
    push dword [esi+0x1c]
    push fmtVC
    call logf
    add esp,12
    jmp %%done
%%var:
    cmp eax,4                   ; a local
    je %%named
    cmp eax,5                   ; a parameter
    jne %%kind
%%named:
    mov ecx,[ebx]
    test ecx,ecx
    jz %%kind
    mov ecx,[ecx+0x18]
    test ecx,ecx
    jz %%kind
    push ecx
    push eax
    push dword [esi+0x1c]
    push fmtVN
    call logf
    add esp,16
    jmp %%done
%%kind:
    push eax
    push dword [esi+0x1c]
    push fmtVK
    call logf
    add esp,12
    jmp %%done
%%none:
    push dword -1
    push dword [esi+0x1c]
    push fmtVK
    call logf
    add esp,12
%%done:
%endmacro

hook_insert:                    ; 0x107245a7, sorted-list insertion: esi = node
    cmp dword [ENABLED],0
    je .orig
    pushad
    PUSHNODE esi
    push fmtN
    call logf
    add esp,36
    NODEDESC
    popad
.orig:
    mov edx,ebp
    mov ecx,esi
    mov eax,0x1072371a
    call eax
    jmp 0x107245b0

hook_pop:                       ; 0x1072d681, colour driver pops ecx
    cmp dword [ENABLED],0
    je .orig
    pushad
    mov esi,ecx
    PUSHNODE esi
    push fmtP
    call logf
    add esp,36
    NODEDESC
    popad
.orig:
    mov eax,[ecx+0x14]
    mov esi,ecx
    jmp 0x1072d686

hook_split:                     ; 0x1072d5c5, a split rewrote the IL
    cmp dword [ENABLED],0
    je .orig
    pushad
    push fmtSP
    call logf
    add esp,4
    popad
.orig:
    mov eax,0x1073e8bc
    call eax
    jmp 0x1072d5ca

; 0x10724748, chooser done: edi = register (0 = none), ebx = node. Both exits of the
; chooser meet here; the empty-class exit jumps past 0x10724744.
hook_choose:
    cmp dword [ENABLED],0
    je .orig
    pushad
    mov ecx,8
.l: push dword [SCORES+ecx*4]
    dec ecx
    jnz .l
    push edi
    PUSHNODE ebx
    push fmtC
    call logf
    add esp,4*18
    popad
.orig:
    lea eax,[edi*8+0]
    jmp 0x1072474f

; 0x1072d52b, end of colouring one class: edi = class; walk the node hash table
hook_end:
    cmp dword [ENABLED],0
    je .orig
    pushad
    push edi
    push fmtEND
    call logf
    add esp,8
    mov edi,HASH
.b: mov esi,[edi]
.n: test esi,esi
    jz .nb
    mov eax,[esi+0x38]          ; last def tuple
    xor ecx,ecx
    test eax,eax
    jz .nd
    movzx ecx,word [eax+0x10]
.nd:
    push ecx
    mov eax,[esi+0x10]
    mov edx,-1
    test eax,eax
    jz .nr
    mov edx,[eax+0x1c]
.nr:
    push edx
    PUSHNODE esi
    push fmtF
    call logf
    add esp,44
    NODEDESC
    mov esi,[esi+0x2c]
    jmp .n
.nb: add edi,4
    cmp edi,HASH+0x1000
    jl .b
    call flush
    popad
.orig:
    mov ecx,[esp+0x14]
    mov eax,0x1070247f
    call eax
    jmp 0x1072d534

envfile db 'C2LOG_FILE',0
envonly db 'C2LOG_ONLY',0
modew db 'w',0
fmtFN db 'FN %s',10,0
fmtPASS db 'PASS %d',10,0
fmtB db 'B %x %d %d %d',0
fmtE db ' e%d:%d:%d',0
fmtL db ' l%d:%d:%d',0
fmtNL db 10,0
fmtR db 'R %c %d %x %d %d',10,0
fmtN db 'N %d %d %d %d %d %x %x %x',10,0
fmtP db 'P %d %d %d %d %d %x %x %x',10,0
fmtC db 'C %d %d %d %d %d %x %x %x %d %d %d %d %d %d %d %d %d',10,0
fmtSP db 'SPLIT',10,0
fmtEND db 'END %d',10,0
fmtF db 'F %d %d %d %d %d %x %x %x %d %d',10,0
fmtVC db 'VC %d %d',10,0
fmtVN db 'VN %d %x %.80s',10,0
fmtVK db 'VK %d %x',10,0
