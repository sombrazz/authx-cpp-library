#pragma once
#include <string>

namespace AuthX {

    // ==========================================
    // API PÚBLICA - USE ESTE HEADER NO SEU EXE
    // ==========================================
    // Este header NÃO inclui qengine
    // Apenas declara a interface pública
    // ==========================================

    // Configurações de proteção opcionais
    struct ProtectionConfig {
        bool enableAntiDebug = false;           // Anti-debugging (IsDebuggerPresent, etc)
        bool enableIntegrityCheck = true;      // Verificação de integridade de código
        bool enableMemoryEncryption = true;    // Criptografia de dados em memória

        // Configurações de integridade (se habilitado)
        unsigned int integrityCheckInterval = 500;  // Intervalo em ms (padrão: 500ms)

        // Construtor padrão - TODAS as proteções ativadas
        ProtectionConfig() = default;

        // Construtor para desabilitar tudo (útil para debug)
        static ProtectionConfig NoProtection() {
            ProtectionConfig cfg;
            cfg.enableAntiDebug = false;
            cfg.enableIntegrityCheck = false;
            cfg.enableMemoryEncryption = false;
            return cfg;
        }

        // Construtor para proteção mínima (apenas memória)
        static ProtectionConfig MinimalProtection() {
            ProtectionConfig cfg;
            cfg.enableAntiDebug = false;
            cfg.enableIntegrityCheck = false;
            cfg.enableMemoryEncryption = true;
            return cfg;
        }
    };

    class AuthXClientMaxProtection {
    public:
        // Construtor COM configuração de proteção
        AuthXClientMaxProtection(
            const std::string& app_key,
            const std::string& url = "http://localhost:3000",
            const ProtectionConfig& config = ProtectionConfig()
        );

        ~AuthXClientMaxProtection();

        // Valida license e faz bind HWID automaticamente
        bool validateLicense(const std::string& license);

        // Retorna última resposta do servidor
        std::string getLastResponse() const;

        // Retorna HWID da máquina
        std::string getHWID() const;

    private:
        struct Impl;
        Impl* pImpl;

        // Proibir cópia
        AuthXClientMaxProtection(const AuthXClientMaxProtection&) = delete;
        AuthXClientMaxProtection& operator=(const AuthXClientMaxProtection&) = delete;
    };

}



