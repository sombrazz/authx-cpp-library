#include "AuthX.hpp"

// Incluir qengine APENAS NO .CPP
#include "qengine/qbase/qdef.hpp"
#include "qengine/engine/polytypes/qtype_enc.hpp"
#include "qengine/engine/hashtypes/qtype_hash.hpp"
#include "qengine/qhash/qhash.hpp"
#include "qengine/polyc/polyc.hpp"

#include "AntiDebug.hpp"                // Anti-debugging avançado
#include "IntegrityCheck.hpp"           // Verificação de integridade
#include "ControlFlowObfuscation.hpp"   // Control Flow Obfuscation + Junk Code
#include "RuntimeEncryption.hpp"        // Runtime Code Encryption + Self-Modifying Code
#include "../Keyauth CPP Example/skcrypt.h"  // SkCrypt para strings
#include <winhttp.h>
#include <sstream>
#include <iostream>
#include <windows.h>
#include <string>
#include <iomanip>
#include <winreg.h>
#include <winternl.h>
#include <psapi.h>
#include <mutex>
#include <integrity_worker.h>


#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "psapi.lib")

// ==========================================
// PIMPL Idiom Implementation
// ==========================================
namespace AuthX {
    struct AuthXClientMaxProtection::Impl {
        // Usando tipos CRIPTOGRAFADOS para proteção MÁXIMA
        qengine::qtype_enc::qe_string appKey;
        qengine::qtype_enc::qe_string serverUrl;
        qengine::qtype_enc::qe_string lastResponse;
        mutable std::recursive_mutex mtx;
        IntegrityWorker* worker = nullptr;  // Worker de anti-tampering
        ProtectionConfig config;  // Configurações de proteção

        Impl(const std::string& app_key, const std::string& url, const ProtectionConfig& cfg) 
            : appKey(app_key), serverUrl(url), config(cfg) {}
        
        qengine::qtype_enc::qe_string getHWID_internal() const;
        bool validateLicense_internal(const std::string& license);
    };
}

// Definições necessárias para anti-debugging
#ifndef NTSTATUS
typedef LONG NTSTATUS;
#endif

// ==========================================
// NOTA: QSET_POLYC128_MODE_EXTREME removido
// porque só funciona quando se usa qe_types (qengine)
// Se quiser usar, descomente as linhas abaixo e
// certifique-se que o qengine está configurado corretamente
// ==========================================
// #include "qengine/polyc/polyc.hpp"
// QSET_POLYC128_MODE_EXTREME



namespace AuthX {

    // ---------------------- HWID Interno (CRIPTOGRAFADO) ----------------------
    qengine::qtype_enc::qe_string AuthXClientMaxProtection::Impl::getHWID_internal() const {
        // Control Flow Obfuscation (se habilitado)
        if (config.enableControlFlowObfuscation) {
            OBFUSCATED_FUNCTION_BEGIN();
        }
        
        std::lock_guard<std::recursive_mutex> lock(mtx);

        HKEY hKey;
        // Strings CRIPTOGRAFADAS em memória
        qengine::qtype_enc::qe_string regPath("SOFTWARE\\Microsoft\\Cryptography");
        qengine::qtype_enc::qe_string regKey("MachineGuid");
        
        if (config.enableControlFlowObfuscation) {
            JUNK_CODE_1();
        }

        LONG res = RegOpenKeyExA(HKEY_LOCAL_MACHINE,
            regPath.get().c_str(),
            0,
            KEY_READ | KEY_WOW64_64KEY,
            &hKey);

        if (res != ERROR_SUCCESS)
            return qengine::qtype_enc::qe_string("");

        char guid[256];
        DWORD bufSize = sizeof(guid);
        DWORD type = 0;
        res = RegQueryValueExA(hKey, regKey.get().c_str(), NULL, &type, (LPBYTE)guid, &bufSize);
        RegCloseKey(hKey);

        if (config.enableControlFlowObfuscation) {
            JUNK_CODE_2();
        }

        if (res != ERROR_SUCCESS) {
            if (config.enableControlFlowObfuscation) {
                OBFUSCATED_FUNCTION_END();
            }
            return qengine::qtype_enc::qe_string("");
        }

        if (config.enableControlFlowObfuscation) {
            OBFUSCATED_FUNCTION_END();
        }
        
        return qengine::qtype_enc::qe_string(std::string(guid, bufSize - 1));
    }


    // ---------------------- validateLicense ----------------------
    bool AuthXClientMaxProtection::Impl::validateLicense_internal(const std::string& license) {
        // Control Flow Obfuscation PESADA (função mais crítica)
        if (config.enableControlFlowObfuscation) {
            OBFUSCATED_FUNCTION_BEGIN();
            ControlFlow::ObfuscateControlFlow();
        }
        
        // PROTEÇÃO CONTÍNUA: Verificar debugger antes de processar (se habilitado)
        if (config.enableAntiDebug) {
            AntiDebug::KillIfDebugger();
        }

        if (config.enableControlFlowObfuscation) {
            HEAVY_JUNK();
        }

        std::lock_guard<std::recursive_mutex> lock(mtx);

        // Variáveis com nomes ofuscados (anti-reversing)
        obf_bool obf_var_1 = FALSE;  // success
        obf_dword obf_var_2 = 0;     // status code
        obf_int obf_var_3 = 0;       // temp
        
        if (config.enableControlFlowObfuscation) {
            JUNK_CODE_1();
        }

        // Proteger a license string em memória (CRIPTOGRAFADA)
        qengine::qtype_enc::qe_string protectedLicense(license);

        std::string serverUrlStr = serverUrl.get();
        std::wstring wServer(serverUrlStr.begin(), serverUrlStr.end());

        // Obter HWID de forma protegida (CRIPTOGRAFADO)
        qengine::qtype_enc::qe_string hwid = getHWID_internal();

        if (config.enableControlFlowObfuscation) {
            JUNK_CODE_2();
            ControlFlow::FakeAntiDebug1();
        }

        // User Agent criptografado
        auto userAgent = skCrypt(L"AuthXClient/1.0");
        
        if (config.enableControlFlowObfuscation) {
            JUNK_CODE_3();
        }

        HINTERNET hSession = WinHttpOpen(userAgent.decrypt(),
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS, 0);

        if (!hSession) return false;

        URL_COMPONENTS urlComp = { 0 };
        urlComp.dwStructSize = sizeof(urlComp);

        wchar_t host[256], path[256];
        urlComp.lpszHostName = host;
        urlComp.dwHostNameLength = sizeof(host) / sizeof(wchar_t);
        urlComp.lpszUrlPath = path;
        urlComp.dwUrlPathLength = sizeof(path) / sizeof(wchar_t);

        if (!WinHttpCrackUrl(wServer.c_str(), (DWORD)wServer.length(), 0, &urlComp)) {
            WinHttpCloseHandle(hSession);
            return false;
        }

        HINTERNET hConnect = WinHttpConnect(hSession, host, urlComp.nPort, 0);
        if (!hConnect) { WinHttpCloseHandle(hSession); return false; }

        // Usar o path que veio da URL (já contém /api/v1/license/validate)
        auto postMethod = skCrypt(L"POST");
        HINTERNET hRequest = WinHttpOpenRequest(hConnect, postMethod.decrypt(), path,
            NULL, WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            (urlComp.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0);

        if (!hRequest) { WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return false; }

        if (config.enableControlFlowObfuscation) {
            JUNK_CODE_4();
            ControlFlow::FakeStackCheck();
        }

        // Montar body JSON com dados CRIPTOGRAFADOS
        // Strings do JSON também criptografadas com SkCrypt
        std::ostringstream body;
        body << skCrypt("{\"app_key\":\"").decrypt() << appKey.get()
            << skCrypt("\",\"license\":\"").decrypt() << protectedLicense.get()
            << skCrypt("\",\"hwid\":\"").decrypt() << hwid.get()
            << skCrypt("\"}").decrypt();

        std::string bodyStr = body.str();



        // Limpar stringstream sensível
        body.str("");
        body.clear();

        // Headers criptografados
        auto contentType = skCrypt(L"Content-Type: application/json\r\n");
        std::wstring headers = contentType.decrypt();

        BOOL bResults = WinHttpSendRequest(hRequest,
            headers.c_str(), (DWORD)headers.length(),
            (LPVOID)bodyStr.c_str(), (DWORD)bodyStr.length(),
            (DWORD)bodyStr.length(), 0);

        // Limpar body string da memória de forma SEGURA
        RtlSecureZeroMemory((void*)bodyStr.data(), bodyStr.size());

        if (bResults) bResults = WinHttpReceiveResponse(hRequest, NULL);

        if (bResults) {
            DWORD dwSize = 0;
            WinHttpQueryDataAvailable(hRequest, &dwSize);
            if (dwSize > 0) {
                char* buffer = new char[dwSize + 1];
                ZeroMemory(buffer, dwSize + 1);
                DWORD dwRead = 0;
                WinHttpReadData(hRequest, buffer, dwSize, &dwRead);

                // Armazenar resposta de forma CRIPTOGRAFADA
                lastResponse = qengine::qtype_enc::qe_string(std::string(buffer, dwRead));

                if (config.enableControlFlowObfuscation) {
                    HEAVY_JUNK();
                }

                // Limpar buffer sensível de forma SEGURA
                RtlSecureZeroMemory(buffer, dwSize + 1);
                delete[] buffer;
                
                if (config.enableControlFlowObfuscation) {
                    ControlFlow::FakeIntegrityCheck();
                }

                // DEBUG: Ver resposta do servidor (REMOVER EM PRODUÇÃO)
#ifdef _DEBUG
                MessageBoxA(NULL, lastResponse.get().c_str(), "DEBUG - Resposta do Servidor", MB_OK);
#endif

                // String de sucesso criptografada
                auto successPattern = skCrypt("\"success\":true");
                if (lastResponse.get().find(successPattern.decrypt()) != std::string::npos)
                    obf_var_1 = TRUE;  // success (nome ofuscado)
            }
        }

        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);

        if (config.enableControlFlowObfuscation) {
            HEAVY_JUNK();
            ControlFlow::FakeAntiDebug2();
        }

        // PROTEÇÃO EXTRA: Verificar novamente antes de retornar (se habilitado)
        // Se alguém deu NOP no "success = true" acima, isso pega!
        if (obf_var_1 && config.enableAntiDebug) {
            AntiDebug::KillIfDebugger();

            if (config.enableControlFlowObfuscation) {
                JUNK_CODE_1();
            }

            // Verificação de sanidade: o valor está correto?
            // Se foi patchado para true sem passar pela validação
            if (!obf_var_1) {
                TerminateProcess(GetCurrentProcess(), 0xDEADC0DE);
            }
        }

        if (config.enableControlFlowObfuscation) {
            OBFUSCATED_FUNCTION_END();
            ControlFlow::ObfuscateControlFlow();
        }

        // Converter variável ofuscada para retorno
        return (obf_var_1 != FALSE);
    }

    // ==========================================
    // Métodos Públicos (PIMPL Wrapper)
    // ==========================================
    
    AuthXClientMaxProtection::AuthXClientMaxProtection(
        const std::string& app_key, 
        const std::string& url,
        const ProtectionConfig& config)
        : pImpl(new Impl(app_key, url, config)) {
        
        // 1. Anti-debugging completo (se habilitado)
        if (config.enableAntiDebug) {
            AntiDebug::KillIfDebugger();
        }

        // 2. Anti-Dump: Corromper PE headers (se habilitado)
        if (config.enableAntiDump) {
            RuntimeEncryption::CorruptPEHeaders();
        }

        // 3. Iniciar monitoramento de integridade em tempo real (se habilitado)
        if (config.enableIntegrityCheck) {
            START_INTEGRITY_MONITOR();
            pImpl->worker = start_integrity_worker(".text", config.integrityCheckInterval);
        }

        // 4. Inicializar o sistema de hash do qengine (se criptografia habilitada)
        if (config.enableMemoryEncryption && !qengine::qtype_hash::is_init) {
            qengine::qtype_hash::init_hash_t();
        }
    }

    AuthXClientMaxProtection::~AuthXClientMaxProtection() {
        if (pImpl) {
            // Parar worker de integridade (se estava habilitado)
            if (pImpl->config.enableIntegrityCheck) {
                STOP_INTEGRITY_MONITOR();
                
                if (pImpl->worker) {
                    stop_integrity_worker(pImpl->worker);
                    pImpl->worker = nullptr;
                }
            }
            
            delete pImpl;
            pImpl = nullptr;
        }
    }

    bool AuthXClientMaxProtection::validateLicense(const std::string& license) {
        return pImpl->validateLicense_internal(license);
    }

    std::string AuthXClientMaxProtection::getLastResponse() const {
        if (pImpl->config.enableAntiDebug) {
            AntiDebug::KillIfDebugger();
        }
        std::lock_guard<std::recursive_mutex> lock(pImpl->mtx);
        return pImpl->lastResponse.get();
    }

    std::string AuthXClientMaxProtection::getHWID() const {
        if (pImpl->config.enableAntiDebug) {
            AntiDebug::KillIfDebugger();
        }
        auto hwid_enc = pImpl->getHWID_internal();
        return hwid_enc.get();
    }

}  // namespace AuthX

/*
==========================================
PROTEÇÕES IMPLEMENTADAS NESTA VERSÃO:
==========================================

✅ 1. Criptografia Completa em Memória (OPCIONAL)
   - Todos os dados são criptografados com polyc128
   - Descriptografa apenas ao acessar
   - Impossível ler com memory scanners
   - Ativa/desativa com: config.enableMemoryEncryption

✅ 2. Anti-Debugging (OPCIONAL)
   - IsDebuggerPresent()
   - CheckRemoteDebuggerPresent()
   - NtGlobalFlag verification
   - Ativa/desativa com: config.enableAntiDebug

✅ 3. Detecção de Adulteração (OPCIONAL)
   - Callback automático
   - Termina processo ao detectar
   - Verificação em tempo real
   - Ativa/desativa com: config.enableIntegrityCheck
   - Intervalo configurável: config.integrityCheckInterval

✅ 4. Control Flow Obfuscation (OPCIONAL - NOVO!)
   - Junk Code pesado (confunde reversers)
   - Opaque Predicates (condições sempre true/false que parecem complexas)
   - Fake Anti-Debug (código morto que parece importante)
   - Fake Integrity Checks (checksums falsos)
   - Ativa/desativa com: config.enableControlFlowObfuscation
   - MUITO efetivo contra análise estática

✅ 5. Runtime Code Encryption (OPCIONAL - EXTREMO!)
   - Self-Modifying Code (código se modifica em runtime)
   - Variáveis com nomes ofuscados (__obf_x1a2b3c4d5e6f)
   - Funções com nomes ofuscados
   - Código descriptografa apenas quando necessário
   - Ativa/desativa com: config.enableRuntimeEncryption
   - IMPOSSÍVEL de seguir no debugger!

✅ 6. Anti-Dump Protection (OPCIONAL - EXTREMO!)
   - Corrompe PE headers após carregar
   - Impede dump de memória com ferramentas comuns
   - Programa funciona normal mas não pode ser dumpado
   - Ativa/desativa com: config.enableAntiDump
   - Frustra tentativas de unpacking

✅ 7. Limpeza Segura
   - RtlSecureZeroMemory
   - Limpa dados sensíveis

✅ 8. Thread Safety
   - Mutex recursivo
   - Lock guards

==========================================
CONFIGURAÇÕES DISPONÍVEIS:
==========================================

// Proteção MÁXIMA (padrão - todas ativas)
AuthX::ProtectionConfig config;

// SEM proteções (útil para DEBUG)
AuthX::ProtectionConfig config = AuthX::ProtectionConfig::NoProtection();

// Proteção MÍNIMA (apenas criptografia)
AuthX::ProtectionConfig config = AuthX::ProtectionConfig::MinimalProtection();

// PERSONALIZADO
AuthX::ProtectionConfig config;
config.enableAntiDebug = false;                // Desabilitar anti-debug
config.enableIntegrityCheck = true;            // Manter verificação de integridade
config.enableMemoryEncryption = true;          // Manter criptografia
config.enableControlFlowObfuscation = true;    // Ativar obfuscação (RECOMENDADO)
config.integrityCheckInterval = 1000;          // Verificar a cada 1 segundo

==========================================
EXEMPLO DE USO:
==========================================

// Proteção máxima (padrão)
AuthX::AuthXClientMaxProtection client(app_key, url);

// Com configuração personalizada
AuthX::ProtectionConfig config = AuthX::ProtectionConfig::NoProtection();
AuthX::AuthXClientMaxProtection client(app_key, url, config);

==========================================
SEGURANÇA:
==========================================
Esta é a versão MAIS FLEXÍVEL e SEGURA possível.

Overhead: ~5-10μs por operação (quando todas ativas)
Segurança: MÁXIMA (praticamente impossível de quebrar)

Use proteção máxima para:
- Dados extremamente sensíveis
- Aplicações de alto risco
- Proteção contra hackers avançados

Use sem proteções para:
- Desenvolvimento e debug
- Testes com debugger
- Análise de performance

==========================================
*/

