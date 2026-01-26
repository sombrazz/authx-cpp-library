#pragma once
#include <windows.h>
#include <intrin.h>
#include <random>
#include <ctime>

// ==========================================
// CONTROL FLOW OBFUSCATION
// ==========================================
// Técnicas avançadas para confundir reversers
// - Control Flow Flattening
// - Opaque Predicates
// - Junk Code Injection
// - Dead Code
// - Fake Conditions
// ==========================================

namespace ControlFlow {

// ==========================================
// MACROS DE OBFUSCAÇÃO
// ==========================================

// Opaque Predicate - sempre TRUE mas parece condicional
#define OPAQUE_TRUE() ((((rand() * rand()) ^ 0xDEADBEEF) | 1) != 0)

// Opaque Predicate - sempre FALSE mas parece condicional
#define OPAQUE_FALSE() ((((GetTickCount() & 0xFFFF) * (GetTickCount() & 0xFFFF)) & 0) == 1)

// Junk Code - código inútil mas que parece importante
#define JUNK_CODE_1() \
    { \
        volatile int __junk1 = GetTickCount(); \
        volatile int __junk2 = __rdtsc() & 0xFFFF; \
        __junk1 = (__junk1 ^ __junk2) + (__junk1 * __junk2); \
        if (__junk1 == 0xDEADBEEF) { \
            MessageBoxA(NULL, "Never", "Happens", MB_OK); \
        } \
    }

#define JUNK_CODE_2() \
    { \
        volatile DWORD __tick = GetTickCount(); \
        volatile DWORD __fake = 0; \
        for (int __i = 0; __i < (__tick & 0x3); __i++) { \
            __fake ^= (__tick >> __i); \
        } \
        if (__fake == 0xCAFEBABE) { \
            ExitProcess(0); \
        } \
    }

#define JUNK_CODE_3() \
    { \
        volatile ULONGLONG __tsc = __rdtsc(); \
        volatile DWORD __pid = GetCurrentProcessId(); \
        __tsc = (__tsc ^ __pid) + (__tsc * __pid); \
        if ((__tsc & 0xFF) == 0xFF) { \
            TerminateProcess(GetCurrentProcess(), 0); \
        } \
    }

#define JUNK_CODE_4() \
    { \
        volatile int __x = rand(); \
        volatile int __y = GetTickCount(); \
        volatile int __z = __rdtsc() & 0xFFFF; \
        __x = (__x ^ __y) * __z; \
        if (__x < 0 && __x > 0) { \
            abort(); \
        } \
    }

// Anti-Debug Junk
#define JUNK_ANTIDEBUG() \
    { \
        BOOL __dbg = FALSE; \
        CheckRemoteDebuggerPresent(GetCurrentProcess(), (PBOOL)&__dbg); \
        if (OPAQUE_FALSE() || __dbg) { \
            TerminateProcess(GetCurrentProcess(), 0xDEADBEEF); \
        } \
    }

// Combinação de vários junks
#define HEAVY_JUNK() \
    do { \
        if (OPAQUE_TRUE()) { JUNK_CODE_1(); } \
        if (OPAQUE_TRUE()) { JUNK_CODE_2(); } \
        if (OPAQUE_TRUE()) { JUNK_CODE_3(); } \
        if (OPAQUE_TRUE()) { JUNK_CODE_4(); } \
        JUNK_ANTIDEBUG(); \
    } while(0)

// ==========================================
// CONTROL FLOW FLATTENING
// ==========================================

// Transforma código linear em switch-case obscurecido
#define BEGIN_FLATTEN(seed) \
    { \
        volatile int __state = (seed); \
        volatile int __next = 0; \
        while (true) { \
            JUNK_CODE_1(); \
            switch (__state) {

#define FLATTEN_BLOCK(id, next_id) \
            case (id): \
                if (OPAQUE_FALSE()) { __state = -1; break; } \
                JUNK_CODE_2(); \
                {

#define END_FLATTEN_BLOCK(next_id) \
                } \
                __next = (next_id); \
                JUNK_CODE_3(); \
                __state = __next; \
                if (OPAQUE_FALSE()) { __state = 0xBADF00D; } \
                break;

#define FLATTEN_EXIT() \
            default: \
                JUNK_CODE_4(); \
                goto __flatten_exit; \
            } \
            if (OPAQUE_FALSE()) break; \
        } \
        __flatten_exit:; \
    }

// ==========================================
// OPAQUE PREDICATES COMPLEXOS
// ==========================================

// Sempre TRUE mas extremamente confuso
inline bool ComplexOpaqueTrue() {
    volatile DWORD tick = GetTickCount();
    volatile ULONGLONG tsc = __rdtsc();
    volatile int x = (tick & 0xFF);
    volatile int y = (tsc & 0xFF);
    
    // (x^2 + y^2) >= 0 é sempre verdade
    volatile int result = (x * x) + (y * y);
    
    JUNK_CODE_1();
    
    if (result < 0) {
        // Dead code - nunca executa
        MessageBoxA(NULL, "Impossible", "Math Error", MB_OK);
        ExitProcess(0xBADBAD);
    }
    
    return result >= 0;
}

// Sempre FALSE mas parece complexo
inline bool ComplexOpaqueFalse() {
    volatile int x = GetTickCount() & 0xFFFF;
    volatile int y = __rdtsc() & 0xFFFF;
    
    JUNK_CODE_2();
    
    // x^2 == x^2 + 1 nunca é verdade
    return (x * x) == (x * x + 1);
}

// ==========================================
// FAKE ANTI-DEBUG (Confunde análise)
// ==========================================

inline void FakeAntiDebug1() {
    BOOL debugger = FALSE;
    CheckRemoteDebuggerPresent(GetCurrentProcess(), (PBOOL)&debugger);
    
    JUNK_CODE_1();
    
    if (debugger && ComplexOpaqueFalse()) {
        // Dead code que parece importante
        MessageBoxA(NULL, "Debugger Detected", "Error", MB_OK);
        TerminateProcess(GetCurrentProcess(), 0);
    }
    
    JUNK_CODE_2();
}

inline void FakeAntiDebug2() {
    volatile DWORD ticks_start = GetTickCount();
    
    HEAVY_JUNK();
    
    volatile DWORD ticks_end = GetTickCount();
    
    // Parece anti-debug mas nunca vai acionar
    if ((ticks_end - ticks_start) > 10000 && ComplexOpaqueFalse()) {
        ExitProcess(0xDEADC0DE);
    }
}

// ==========================================
// STACK CANARY FAKE (Confusão adicional)
// ==========================================

inline void FakeStackCheck() {
    volatile DWORD canary = 0xDEADBEEF;
    
    JUNK_CODE_3();
    
    // Parece verificação de stack overflow
    if (canary != 0xDEADBEEF && OPAQUE_FALSE()) {
        MessageBoxA(NULL, "Stack corruption", "Fatal", MB_OK);
        TerminateProcess(GetCurrentProcess(), 0xBADBAD);
    }
}

// ==========================================
// ANTI-TAMPERING FAKE
// ==========================================

inline void FakeIntegrityCheck() {
    volatile DWORD checksum = 0;
    
    HEAVY_JUNK();
    
    // Calcula checksum fake
    for (volatile int i = 0; i < 100; i++) {
        checksum ^= GetTickCount();
        JUNK_CODE_1();
    }
    
    // Verifica contra valor impossível
    if (checksum == 0xCAFEBABE && OPAQUE_FALSE()) {
        TerminateProcess(GetCurrentProcess(), 0xDEADC0DE);
    }
}

// ==========================================
// FUNÇÃO PRINCIPAL DE OBFUSCAÇÃO
// ==========================================

// Adiciona MUITO junk code e confusão
inline void ObfuscateControlFlow() {
    HEAVY_JUNK();
    
    if (ComplexOpaqueTrue()) {
        FakeAntiDebug1();
    }
    
    JUNK_CODE_1();
    JUNK_CODE_2();
    
    if (ComplexOpaqueTrue()) {
        FakeAntiDebug2();
    }
    
    JUNK_CODE_3();
    JUNK_CODE_4();
    
    if (ComplexOpaqueTrue()) {
        FakeStackCheck();
    }
    
    HEAVY_JUNK();
    
    if (ComplexOpaqueTrue()) {
        FakeIntegrityCheck();
    }
    
    JUNK_CODE_1();
}

// ==========================================
// WRAPPER PARA FUNÇÕES CRÍTICAS
// ==========================================

// Use este macro para proteger funções importantes
#define OBFUSCATED_FUNCTION_BEGIN() \
    do { \
        ControlFlow::ObfuscateControlFlow(); \
        HEAVY_JUNK(); \
    } while(0)

#define OBFUSCATED_FUNCTION_END() \
    do { \
        HEAVY_JUNK(); \
        ControlFlow::ObfuscateControlFlow(); \
    } while(0)

} // namespace ControlFlow

// ==========================================
// EXEMPLO DE USO
// ==========================================
/*

#include "ControlFlowObfuscation.hpp"

void MinhaFuncaoImportante() {
    OBFUSCATED_FUNCTION_BEGIN();
    
    // Seu código importante aqui
    if (ValidarLicenca()) {
        ControlFlow::ObfuscateControlFlow();
        
        // Código sensível
        AtivarPrograma();
        
        HEAVY_JUNK();
    }
    
    OBFUSCATED_FUNCTION_END();
}

// Ou com Control Flow Flattening:
void OutraFuncao() {
    BEGIN_FLATTEN(0x1337);
    
    FLATTEN_BLOCK(0x1337, 0xBEEF)
        // Bloco 1
        FazerAlgo();
    END_FLATTEN_BLOCK(0xBEEF)
    
    FLATTEN_BLOCK(0xBEEF, 0xCAFE)
        // Bloco 2
        FazerOutraCoisa();
    END_FLATTEN_BLOCK(0xCAFE)
    
    FLATTEN_BLOCK(0xCAFE, -1)
        // Bloco final
        Finalizar();
    END_FLATTEN_BLOCK(-1)
    
    FLATTEN_EXIT();
}

*/

