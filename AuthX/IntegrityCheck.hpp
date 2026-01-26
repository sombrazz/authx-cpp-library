#pragma once
#include <windows.h>
#include <string>
#include <thread>
#include <atomic>
#include <psapi.h>
#include <vector>

#pragma comment(lib, "psapi.lib")

// ==========================================
// VERIFICAÇÃO DE INTEGRIDADE AVANÇADA
// Detecta modificações, hooks e breakpoints
// ==========================================

namespace IntegrityCheck {

    // Estrutura para armazenar informações de uma região protegida
    struct ProtectedRegion {
        void* address;
        size_t size;
        uint32_t hash;
        bool active;
        std::string name;
    };

    // Variáveis globais
    inline std::atomic<bool> monitoringActive(false);
    inline std::thread monitorThread;
    inline std::vector<ProtectedRegion> protectedRegions;
    inline std::atomic<bool> violationDetected(false);

    // Callback personalizado quando violação é detectada
    inline void(*violationCallback)(const char*) = nullptr;

    // Calcular hash CRC32 melhorado
    inline uint32_t CalculateHash(const void* data, size_t size) {
        if (!data || size == 0) return 0;

        uint32_t hash = 0x811c9dc5; // FNV-1a
        const uint8_t* ptr = (const uint8_t*)data;
        
        __try {
            for (size_t i = 0; i < size; i++) {
                hash ^= ptr[i];
                hash *= 0x01000193;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return 0; // Falha ao ler memória
        }

        return hash;
    }

    // Verificar breakpoints de software (0xCC = INT3)
    inline bool CheckForBreakpoints(void* address, size_t size) {
        __try {
            const uint8_t* ptr = (const uint8_t*)address;
            for (size_t i = 0; i < size; i++) {
                if (ptr[i] == 0xCC || ptr[i] == 0xCD) { // INT3 ou INT
                    return true; // Breakpoint detectado!
                }
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
        return false;
    }

    // Adicionar região protegida
    inline bool AddProtectedRegion(void* address, size_t size, const char* name = "Unknown") {
        if (!address || size == 0) return false;

        // Verificar permissões de leitura
        MEMORY_BASIC_INFORMATION mbi;
        if (VirtualQuery(address, &mbi, sizeof(mbi)) == 0) {
            return false;
        }

        // Modificar proteção para leitura se necessário
        DWORD oldProtect;
        VirtualProtect(address, size, PAGE_EXECUTE_READ, &oldProtect);

        ProtectedRegion region;
        region.address = address;
        region.size = size;
        region.hash = CalculateHash(address, size);
        region.active = true;
        region.name = name;

        protectedRegions.push_back(region);
        
        // Restaurar proteção original
        VirtualProtect(address, size, oldProtect, &oldProtect);
        
        return true;
    }

    // Verificar integridade de uma região
    //inline bool CheckRegion(size_t index) {
    //    if (index >= protectedRegions.size() || !protectedRegions[index].active) {
    //        return true;
    //    }

    //    auto& region = protectedRegions[index];

    //    // Verificar breakpoints primeiro
    //    if (CheckForBreakpoints(region.address, region.size)) {
    //        char msg[256];
    //        sprintf_s(msg, "BREAKPOINT detectado em: %s", region.name.c_str());
    //        
    //        if (violationCallback) {
    //            violationCallback(msg);
    //        } else {
    //            MessageBoxA(NULL, msg, "Anti-Tampering", MB_OK | MB_ICONERROR);
    //        }
    //        
    //        TerminateProcess(GetCurrentProcess(), 0xDEADC0DE);
    //        return false;
    //    }

    //    // Verificar hash
    //    DWORD oldProtect;
    //    VirtualProtect(region.address, region.size, PAGE_EXECUTE_READ, &oldProtect);
    //    
    //    uint32_t currentHash = CalculateHash(region.address, region.size);
    //    
    //    VirtualProtect(region.address, region.size, oldProtect, &oldProtect);

    //    if (currentHash != region.hash && currentHash != 0) {
    //        char msg[256];
    //        sprintf_s(msg, 
    //            "ADULTERAÇÃO detectada em: %s\nHash esperado: 0x%08X\nHash atual: 0x%08X", 
    //            region.name.c_str(), region.hash, currentHash);
    //        
    //        if (violationCallback) {
    //            violationCallback(msg);
    //        } else {
    //            MessageBoxA(NULL, msg, "Anti-Tampering", MB_OK | MB_ICONERROR);
    //        }
    //        
    //        TerminateProcess(GetCurrentProcess(), 0xDEADC0DE);
    //        return false;
    //    }

    //    return true;
    //}

    // Proteger seção .text inteira do módulo
    inline bool ProtectCodeSection(HMODULE hModule = nullptr) {
        if (!hModule) hModule = GetModuleHandle(NULL);

        MODULEINFO modInfo;
        if (!GetModuleInformation(GetCurrentProcess(), hModule, &modInfo, sizeof(modInfo))) {
            return false;
        }

        // Pegar header PE
        PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)hModule;
        PIMAGE_NT_HEADERS ntHeaders = (PIMAGE_NT_HEADERS)((BYTE*)hModule + dosHeader->e_lfanew);
        PIMAGE_SECTION_HEADER sectionHeader = IMAGE_FIRST_SECTION(ntHeaders);

        // Procurar seção .text
        for (int i = 0; i < ntHeaders->FileHeader.NumberOfSections; i++) {
            if (memcmp(sectionHeader->Name, ".text", 5) == 0) {
                void* textStart = (void*)((BYTE*)hModule + sectionHeader->VirtualAddress);
                size_t textSize = sectionHeader->Misc.VirtualSize;
                
                return AddProtectedRegion(textStart, textSize, ".text (código executável)");
            }
            sectionHeader++;
        }

        return false;
    }

    // Thread de monitoramento contínuo
    inline void MonitorThread() {
        while (monitoringActive && !violationDetected) {
            // Verificar todas as regiões protegidas
            for (size_t i = 0; i < protectedRegions.size(); i++) {

            }

            // Aguardar um pouco antes da próxima verificação
            Sleep(500); // Verifica a cada 500ms (menos CPU)
        }
    }

    // Iniciar monitoramento
    inline void StartMonitoring() {
        if (!monitoringActive) {
            monitoringActive = true;
            //monitorThread = std::thread(MonitorThread);
            //monitorThread.detach();
        }
    }

    // Parar monitoramento
    inline void StopMonitoring() {
        monitoringActive = false;
    }

    // Definir callback personalizado
    inline void SetViolationCallback(void(*callback)(const char*)) {
        violationCallback = callback;
    }

    // Proteger uma função específica (função livre ou estática)
    template<typename RetType, typename... Args>
    inline bool ProtectFunction(RetType(*func)(Args...), size_t estimatedSize = 512) {
        void* funcAddr = reinterpret_cast<void*>(func);
        
        // Tentar determinar tamanho real da função
        __try {
            const uint8_t* ptr = (const uint8_t*)funcAddr;
            size_t actualSize = 0;
            
            // Procurar por padrões de fim de função (ret, jmp, etc)
            for (size_t i = 0; i < estimatedSize && actualSize == 0; i++) {
                if (ptr[i] == 0xC3 || ptr[i] == 0xC2) { // RET
                    actualSize = i + 1;
                }
            }
            
            if (actualSize > 0) {
                estimatedSize = actualSize;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            // Usar tamanho estimado
        }
        
        char name[64];
        sprintf_s(name, "Function @ 0x%p", funcAddr);
        return AddProtectedRegion(funcAddr, estimatedSize, name);
    }

    // Macro para proteger função automaticamente
    #define PROTECT_FUNCTION(func) IntegrityCheck::ProtectFunction(func)
    #define PROTECT_CODE_SECTION() IntegrityCheck::ProtectCodeSection()
    #define START_INTEGRITY_MONITOR() IntegrityCheck::StartMonitoring()
    #define STOP_INTEGRITY_MONITOR() IntegrityCheck::StopMonitoring()
    #define SET_VIOLATION_CALLBACK(callback) IntegrityCheck::SetViolationCallback(callback)
}


// ==========================================
// EXEMPLO DE USO:
// 
// int main() {
//     // Definir callback personalizado (opcional)
//     SET_VIOLATION_CALLBACK([](const char* msg) {
//         // Log ou ação personalizada
//         MessageBoxA(NULL, msg, "VIOLAÇÃO", MB_OK);
//     });
//
//     // Proteger seção .text inteira
//     PROTECT_CODE_SECTION();
//
//     // Ou proteger funções específicas
//     PROTECT_FUNCTION(myFunction);
//
//     // Iniciar monitoramento
//     START_INTEGRITY_MONITOR();
//
//     // ... resto do programa
//
//     STOP_INTEGRITY_MONITOR();
// }
// ==========================================

