#pragma once
#include <windows.h>
#include <intrin.h>
#include <vector>
#include <cstring>

// ==========================================
// RUNTIME CODE ENCRYPTION
// ==========================================
// Código que se modifica em memória
// Descriptografa apenas quando necessário
// MUITO difícil de debugar
// ==========================================

namespace RuntimeEncryption {

// ==========================================
// GERADOR DE NOMES OFUSCADOS
// ==========================================

// Macro para criar nomes de variáveis irreconhecíveis
#define OBFUSCATED_VAR_NAME(base) __obf_##base##_##__LINE__##_x

// Macros para tipos com nomes confusos
#define obf_int     volatile int
#define obf_uint    volatile unsigned int
#define obf_dword   volatile DWORD
#define obf_ptr     volatile void*
#define obf_bool    volatile BOOL

// ==========================================
// RUNTIME CODE ENCRYPTION
// ==========================================

// Estrutura para armazenar região de código criptografado
struct EncryptedCodeRegion {
    BYTE* address;
    size_t size;
    BYTE key;
    DWORD originalProtect;
    bool isEncrypted;
    
    EncryptedCodeRegion() : address(nullptr), size(0), key(0), originalProtect(0), isEncrypted(false) {}
};

// XOR cipher simples mas efetivo
inline void XorEncryptDecrypt(BYTE* data, size_t size, BYTE key) {
    for (size_t i = 0; i < size; i++) {
        data[i] ^= key ^ (BYTE)(i & 0xFF);
    }
}

// Criptografar região de código
inline bool EncryptCodeRegion(EncryptedCodeRegion* region, void* funcPtr, size_t funcSize, BYTE encryptionKey) {
    if (!region || !funcPtr || funcSize == 0) return false;
    
    region->address = (BYTE*)funcPtr;
    region->size = funcSize;
    region->key = encryptionKey;
    
    // Tornar a região gravável
    if (!VirtualProtect(region->address, region->size, PAGE_EXECUTE_READWRITE, &region->originalProtect)) {
        return false;
    }
    
    // Criptografar
    XorEncryptDecrypt(region->address, region->size, region->key);
    region->isEncrypted = true;
    
    // Restaurar proteção (mas mantém como executável)
    DWORD dummy;
    VirtualProtect(region->address, region->size, region->originalProtect, &dummy);
    
    return true;
}

// Descriptografar região de código
inline bool DecryptCodeRegion(EncryptedCodeRegion* region) {
    if (!region || !region->isEncrypted) return false;
    
    DWORD oldProtect;
    if (!VirtualProtect(region->address, region->size, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        return false;
    }
    
    // Descriptografar (XOR é reversível)
    XorEncryptDecrypt(region->address, region->size, region->key);
    region->isEncrypted = false;
    
    DWORD dummy;
    VirtualProtect(region->address, region->size, oldProtect, &dummy);
    
    return true;
}

// Re-criptografar região de código
inline bool ReEncryptCodeRegion(EncryptedCodeRegion* region) {
    if (!region || region->isEncrypted) return false;
    
    DWORD oldProtect;
    if (!VirtualProtect(region->address, region->size, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        return false;
    }
    
    // Criptografar novamente
    XorEncryptDecrypt(region->address, region->size, region->key);
    region->isEncrypted = true;
    
    DWORD dummy;
    VirtualProtect(region->address, region->size, oldProtect, &dummy);
    
    return true;
}

// ==========================================
// MACRO PARA EXECUTAR CÓDIGO CRIPTOGRAFADO
// ==========================================

// Wrapper automático: descriptografa, executa, recriptografa
template<typename Func, typename... Args>
inline auto ExecuteEncrypted(EncryptedCodeRegion* region, Func func, Args&&... args) -> decltype(func(args...)) {
    if (!region) return func(args...);
    
    // Descriptografar
    DecryptCodeRegion(region);
    
    // Executar
    auto result = func(std::forward<Args>(args)...);
    
    // Recriptografar IMEDIATAMENTE
    ReEncryptCodeRegion(region);
    
    return result;
}

// Versão para funções void
template<typename Func, typename... Args>
inline void ExecuteEncryptedVoid(EncryptedCodeRegion* region, Func func, Args&&... args) {
    if (!region) {
        func(args...);
        return;
    }
    
    // Descriptografar
    DecryptCodeRegion(region);
    
    // Executar
    func(std::forward<Args>(args)...);
    
    // Recriptografar IMEDIATAMENTE
    ReEncryptCodeRegion(region);
}

// ==========================================
// SELF-MODIFYING CODE
// ==========================================

// Modifica o próprio código em runtime
inline void SelfModifyCode(void* address, const BYTE* newCode, size_t size) {
    DWORD oldProtect;
    VirtualProtect(address, size, PAGE_EXECUTE_READWRITE, &oldProtect);
    
    // Copiar novo código
    memcpy(address, newCode, size);
    
    // Flush instruction cache (MUITO IMPORTANTE!)
    FlushInstructionCache(GetCurrentProcess(), address, size);
    
    DWORD dummy;
    VirtualProtect(address, size, oldProtect, &dummy);
}

// ==========================================
// EXEMPLO DE FUNÇÃO CRIPTOGRAFADA
// ==========================================
// 
// Crie suas próprias funções assim:
//
// __declspec(noinline) int MinhaFuncao(int a, int b) {
//     obf_int obf_var_1 = a * b;
//     return obf_var_1;
// }
// __declspec(noinline) void MinhaFuncao_END() {}
//
// Depois crie a região criptografada:
// CREATE_ENCRYPTED_REGION(minhaRegion, MinhaFuncao, 0xFF);
//
// E execute:
// int result = EXECUTE_ENCRYPTED(minhaRegion, MinhaFuncao, 10, 20);
//
// ==========================================

// ==========================================
// MACRO HELPERS
// ==========================================

// Calcular tamanho aproximado da função
// Use func_END() para marcar o fim da função
#define FUNC_SIZE(func) ((size_t)((BYTE*)func##_END - (BYTE*)func))

// Criar região criptografada para função
#define CREATE_ENCRYPTED_REGION(name, func, key) \
    RuntimeEncryption::EncryptedCodeRegion name; \
    RuntimeEncryption::EncryptCodeRegion(&name, (void*)func, FUNC_SIZE(func), key)

// Executar função criptografada
#define EXECUTE_ENCRYPTED(region, func, ...) \
    RuntimeEncryption::ExecuteEncrypted(&region, func, __VA_ARGS__)

#define EXECUTE_ENCRYPTED_VOID(region, func, ...) \
    RuntimeEncryption::ExecuteEncryptedVoid(&region, func, __VA_ARGS__)

// ==========================================
// PROTEÇÃO DE STRING EM RUNTIME
// ==========================================

// String criptografada que se descriptografa apenas quando acessada
template<size_t N>
class EncryptedString {
private:
    BYTE data[N];
    BYTE key;
    mutable bool isDecrypted;
    
    void decrypt() const {
        if (!isDecrypted) {
            for (size_t i = 0; i < N; i++) {
                const_cast<BYTE*>(data)[i] ^= key;
            }
            const_cast<bool&>(isDecrypted) = true;
        }
    }
    
    void encrypt() const {
        if (isDecrypted) {
            for (size_t i = 0; i < N; i++) {
                const_cast<BYTE*>(data)[i] ^= key;
            }
            const_cast<bool&>(isDecrypted) = false;
        }
    }
    
public:
    EncryptedString(const char* str, BYTE encKey) : key(encKey), isDecrypted(false) {
        for (size_t i = 0; i < N; i++) {
            data[i] = str[i] ^ key;
        }
    }
    
    const char* get() const {
        decrypt();
        return (const char*)data;
    }
    
    ~EncryptedString() {
        // Limpar da memória
        SecureZeroMemory((void*)data, N);
    }
};

// Macro para criar string criptografada
#define ENC_STRING(str) RuntimeEncryption::EncryptedString<sizeof(str)>(str, (BYTE)(__LINE__ & 0xFF))

// ==========================================
// ANTI-DUMP PROTECTION
// ==========================================

// Corrompe headers PE para impedir dump
inline void CorruptPEHeaders() {
    HMODULE hModule = GetModuleHandle(NULL);
    if (!hModule) return;
    
    PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)hModule;
    PIMAGE_NT_HEADERS ntHeaders = (PIMAGE_NT_HEADERS)((BYTE*)hModule + dosHeader->e_lfanew);
    
    DWORD oldProtect;
    VirtualProtect(dosHeader, sizeof(IMAGE_DOS_HEADER), PAGE_READWRITE, &oldProtect);
    
    // Corromper assinatura (o programa já está carregado, então funciona normalmente)
    dosHeader->e_magic = 0x0000;  // Não é mais "MZ"
    
    VirtualProtect(ntHeaders, sizeof(IMAGE_NT_HEADERS), PAGE_READWRITE, &oldProtect);
    ntHeaders->Signature = 0x00000000;  // Não é mais "PE"
    
    DWORD dummy;
    VirtualProtect(dosHeader, sizeof(IMAGE_DOS_HEADER), oldProtect, &dummy);
    VirtualProtect(ntHeaders, sizeof(IMAGE_NT_HEADERS), oldProtect, &dummy);
}

// Restaurar headers PE (se necessário)
inline void RestorePEHeaders() {
    HMODULE hModule = GetModuleHandle(NULL);
    if (!hModule) return;
    
    PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)hModule;
    PIMAGE_NT_HEADERS ntHeaders = (PIMAGE_NT_HEADERS)((BYTE*)hModule + dosHeader->e_lfanew);
    
    DWORD oldProtect;
    VirtualProtect(dosHeader, sizeof(IMAGE_DOS_HEADER), PAGE_READWRITE, &oldProtect);
    dosHeader->e_magic = IMAGE_DOS_SIGNATURE;  // "MZ"
    
    VirtualProtect(ntHeaders, sizeof(IMAGE_NT_HEADERS), PAGE_READWRITE, &oldProtect);
    ntHeaders->Signature = IMAGE_NT_SIGNATURE;  // "PE"
    
    DWORD dummy;
    VirtualProtect(dosHeader, sizeof(IMAGE_DOS_HEADER), oldProtect, &dummy);
    VirtualProtect(ntHeaders, sizeof(IMAGE_NT_HEADERS), oldProtect, &dummy);
}

// ==========================================
// CÓDIGO POLIMÓRFICO
// ==========================================

// Gera NOPs aleatórios para mudar o código em cada execução
inline void InsertPolymorphicNops(void* address, size_t count) {
    DWORD oldProtect;
    VirtualProtect(address, count, PAGE_EXECUTE_READWRITE, &oldProtect);
    
    BYTE* ptr = (BYTE*)address;
    for (size_t i = 0; i < count; i++) {
        // Diferentes tipos de NOP
        switch (GetTickCount() % 4) {
            case 0: ptr[i] = 0x90; break;  // NOP
            case 1: ptr[i] = 0x40; break;  // INC EAX (inofensivo em x64)
            case 2: ptr[i] = 0x48; break;  // DEC EAX (inofensivo em x64)
            case 3: ptr[i] = 0x90; break;  // NOP
        }
    }
    
    FlushInstructionCache(GetCurrentProcess(), address, count);
    
    DWORD dummy;
    VirtualProtect(address, count, oldProtect, &dummy);
}

} // namespace RuntimeEncryption

// ==========================================
// MACROS DE NOMES OFUSCADOS
// ==========================================

// Use estes para variáveis importantes
#define obf_var_1 __obf_x1a2b3c4d5e6f
#define obf_var_2 __obf_y7g8h9i0j1k2l
#define obf_var_3 __obf_z3m4n5o6p7q8r
#define obf_var_4 __obf_a9s0t1u2v3w4x
#define obf_var_5 __obf_b5y6z7a8b9c0d

#define obf_func_1 __obf_fn_x1y2z3a4b5c6
#define obf_func_2 __obf_fn_d7e8f9g0h1i2
#define obf_func_3 __obf_fn_j3k4l5m6n7o8
#define obf_func_4 __obf_fn_p9q0r1s2t3u4
#define obf_func_5 __obf_fn_v5w6x7y8z9a0

// ==========================================
// EXEMPLO DE USO
// ==========================================

/*

#include "RuntimeEncryption.hpp"

// Função que será criptografada
__declspec(noinline) bool ValidateLicense(const char* key) {
    // Código secreto
    return strcmp(key, "SECRET") == 0;
}
__declspec(noinline) void ValidateLicense_END() {}

void Example() {
    // 1. String criptografada
    auto secretStr = ENC_STRING("My Secret String");
    printf("%s\n", secretStr.get());  // Descriptografa apenas aqui
    
    // 2. Variáveis com nomes ofuscados
    obf_int obf_var_1 = 42;
    obf_bool obf_var_2 = TRUE;
    
    // 3. Criptografar função em memória
    CREATE_ENCRYPTED_REGION(validationRegion, ValidateLicense, 0xCC);
    
    // 4. Executar função criptografada
    bool result = EXECUTE_ENCRYPTED(validationRegion, ValidateLicense, "SECRET");
    
    // 5. Anti-dump
    RuntimeEncryption::CorruptPEHeaders();
}

*/


