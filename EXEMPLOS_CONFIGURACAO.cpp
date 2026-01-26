/*
==========================================
EXEMPLOS DE CONFIGURAÇÃO - AuthX
==========================================
Este arquivo contém exemplos práticos de como
configurar as proteções do AuthX em diferentes
cenários.
==========================================
*/

#include "AuthX/AuthXPublic.hpp"
#include <iostream>
#include <string>

// ==========================================
// EXEMPLO 1: Proteção Máxima (Produção)
// ==========================================
void exemplo_producao() {
    std::cout << "\n=== EXEMPLO 1: Proteção Máxima (Produção) ===\n";
    
    // Não precisa de configuração - usa padrão
    AuthX::AuthXClientMaxProtection client(
        "ax_app_xxxxx",
        "https://seu-servidor.com/api/v1/license/validate"
    );
    
    // OU explicitamente:
    // AuthX::ProtectionConfig config;  // Todas proteções ativas
    // AuthX::AuthXClientMaxProtection client("ax_app_xxxxx", "url", config);
    
    std::cout << "✅ Anti-Debug: ATIVO\n";
    std::cout << "✅ Integridade: ATIVO (500ms)\n";
    std::cout << "✅ Criptografia: ATIVO\n";
}

// ==========================================
// EXEMPLO 2: Debug (Sem Proteções)
// ==========================================
void exemplo_debug() {
    std::cout << "\n=== EXEMPLO 2: Debug (Sem Proteções) ===\n";
    
    // Desabilitar TODAS as proteções
    AuthX::ProtectionConfig config = AuthX::ProtectionConfig::NoProtection();
    
    AuthX::AuthXClientMaxProtection client(
        "ax_app_xxxxx",
        "https://seu-servidor.com/api/v1/license/validate",
        config
    );
    
    std::cout << "❌ Anti-Debug: DESATIVADO\n";
    std::cout << "❌ Integridade: DESATIVADO\n";
    std::cout << "❌ Criptografia: DESATIVADO\n";
    std::cout << "⚠️ USE APENAS PARA DEBUG!\n";
}

// ==========================================
// EXEMPLO 3: Proteção Mínima
// ==========================================
void exemplo_minimo() {
    std::cout << "\n=== EXEMPLO 3: Proteção Mínima ===\n";
    
    // Apenas criptografia de memória
    AuthX::ProtectionConfig config = AuthX::ProtectionConfig::MinimalProtection();
    
    AuthX::AuthXClientMaxProtection client(
        "ax_app_xxxxx",
        "https://seu-servidor.com/api/v1/license/validate",
        config
    );
    
    std::cout << "❌ Anti-Debug: DESATIVADO\n";
    std::cout << "❌ Integridade: DESATIVADO\n";
    std::cout << "✅ Criptografia: ATIVO\n";
    std::cout << "ℹ️ Útil para debug com proteção de memória\n";
}

// ==========================================
// EXEMPLO 4: Configuração Personalizada
// ==========================================
void exemplo_personalizado() {
    std::cout << "\n=== EXEMPLO 4: Configuração Personalizada ===\n";
    
    // Criar configuração customizada
    AuthX::ProtectionConfig config;
    config.enableAntiDebug = false;        // Desabilitar para permitir debugger
    config.enableIntegrityCheck = true;    // Manter verificação de integridade
    config.enableMemoryEncryption = true;  // Manter criptografia
    config.integrityCheckInterval = 1000;  // Verificar a cada 1 segundo (menos overhead)
    
    AuthX::AuthXClientMaxProtection client(
        "ax_app_xxxxx",
        "https://seu-servidor.com/api/v1/license/validate",
        config
    );
    
    std::cout << "❌ Anti-Debug: DESATIVADO\n";
    std::cout << "✅ Integridade: ATIVO (1000ms)\n";
    std::cout << "✅ Criptografia: ATIVO\n";
}

// ==========================================
// EXEMPLO 5: Build Condicional (Debug/Release)
// ==========================================
void exemplo_build_condicional() {
    std::cout << "\n=== EXEMPLO 5: Build Condicional ===\n";
    
    #ifdef _DEBUG
        // Build DEBUG - sem proteções
        std::cout << "[DEBUG BUILD] Proteções desabilitadas\n";
        AuthX::ProtectionConfig config = AuthX::ProtectionConfig::NoProtection();
    #else
        // Build RELEASE - proteção máxima
        std::cout << "[RELEASE BUILD] Proteção máxima\n";
        AuthX::ProtectionConfig config;
    #endif
    
    AuthX::AuthXClientMaxProtection client(
        "ax_app_xxxxx",
        "https://seu-servidor.com/api/v1/license/validate",
        config
    );
}

// ==========================================
// EXEMPLO 6: Com Variável de Ambiente
// ==========================================
void exemplo_variavel_ambiente() {
    std::cout << "\n=== EXEMPLO 6: Com Variável de Ambiente ===\n";
    
    AuthX::ProtectionConfig config;
    
    // Permitir desabilitar via variável de ambiente
    char* noProtect = std::getenv("AUTHX_NO_PROTECTION");
    if (noProtect && std::string(noProtect) == "1") {
        config = AuthX::ProtectionConfig::NoProtection();
        std::cout << "⚠️ Proteções desabilitadas via AUTHX_NO_PROTECTION\n";
    } else {
        std::cout << "✅ Proteção máxima ativa\n";
    }
    
    AuthX::AuthXClientMaxProtection client(
        "ax_app_xxxxx",
        "https://seu-servidor.com/api/v1/license/validate",
        config
    );
    
    std::cout << "\nPara desabilitar, execute:\n";
    std::cout << "PowerShell: $env:AUTHX_NO_PROTECTION = \"1\"\n";
    std::cout << "CMD: set AUTHX_NO_PROTECTION=1\n";
}

// ==========================================
// EXEMPLO 7: Integridade com Intervalo Personalizado
// ==========================================
void exemplo_integridade_customizada() {
    std::cout << "\n=== EXEMPLO 7: Integridade Customizada ===\n";
    
    AuthX::ProtectionConfig config;
    
    // Verificação mais rápida (250ms = 4x por segundo)
    config.integrityCheckInterval = 250;
    
    // OU verificação mais lenta (2000ms = 2x por minuto)
    // config.integrityCheckInterval = 2000;
    
    AuthX::AuthXClientMaxProtection client(
        "ax_app_xxxxx",
        "https://seu-servidor.com/api/v1/license/validate",
        config
    );
    
    std::cout << "✅ Verificação de integridade: " 
              << config.integrityCheckInterval << "ms\n";
    std::cout << "ℹ️ Quanto menor o intervalo, maior a segurança (mas mais overhead)\n";
}

// ==========================================
// EXEMPLO 8: Apenas Anti-Debug Desabilitado
// ==========================================
void exemplo_sem_antidebug() {
    std::cout << "\n=== EXEMPLO 8: Sem Anti-Debug ===\n";
    
    AuthX::ProtectionConfig config;
    config.enableAntiDebug = false;  // Apenas desabilitar anti-debug
    // enableIntegrityCheck e enableMemoryEncryption permanecem true
    
    AuthX::AuthXClientMaxProtection client(
        "ax_app_xxxxx",
        "https://seu-servidor.com/api/v1/license/validate",
        config
    );
    
    std::cout << "❌ Anti-Debug: DESATIVADO\n";
    std::cout << "✅ Integridade: ATIVO\n";
    std::cout << "✅ Criptografia: ATIVO\n";
    std::cout << "ℹ️ Útil para debugar enquanto mantém outras proteções\n";
}

// ==========================================
// EXEMPLO 9: Apenas Integridade Desabilitada
// ==========================================
void exemplo_sem_integridade() {
    std::cout << "\n=== EXEMPLO 9: Sem Integridade ===\n";
    
    AuthX::ProtectionConfig config;
    config.enableIntegrityCheck = false;  // Apenas desabilitar integridade
    // enableAntiDebug e enableMemoryEncryption permanecem true
    
    AuthX::AuthXClientMaxProtection client(
        "ax_app_xxxxx",
        "https://seu-servidor.com/api/v1/license/validate",
        config
    );
    
    std::cout << "✅ Anti-Debug: ATIVO\n";
    std::cout << "❌ Integridade: DESATIVADO\n";
    std::cout << "✅ Criptografia: ATIVO\n";
    std::cout << "ℹ️ Reduz overhead em ~50-100μs\n";
}

// ==========================================
// EXEMPLO 10: Uso Completo com Validação
// ==========================================
void exemplo_completo() {
    std::cout << "\n=== EXEMPLO 10: Uso Completo ===\n";
    
    try {
        // Configuração baseada em build
        #ifdef _DEBUG
            auto config = AuthX::ProtectionConfig::NoProtection();
            std::cout << "[DEBUG] Proteções desabilitadas\n";
        #else
            AuthX::ProtectionConfig config;
            config.integrityCheckInterval = 500;
            std::cout << "[RELEASE] Proteção máxima\n";
        #endif
        
        // Criar cliente
        AuthX::AuthXClientMaxProtection client(
            "ax_app_xxxxx",
            "https://seu-servidor.com/api/v1/license/validate",
            config
        );
        
        // Obter HWID
        std::string hwid = client.getHWID();
        std::cout << "HWID: " << hwid << "\n";
        
        // Validar licença
        std::string license = "XXXXX-XXXXX-XXXXX-XXXXX";
        
        if (client.validateLicense(license)) {
            std::cout << "✅ Licença válida!\n";
            std::cout << "Resposta: " << client.getLastResponse() << "\n";
            
            // Seu programa aqui...
            std::cout << "Programa iniciado com sucesso!\n";
            
        } else {
            std::cout << "❌ Licença inválida\n";
            std::cout << "Resposta: " << client.getLastResponse() << "\n";
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Erro: " << e.what() << "\n";
    }
}

// ==========================================
// MAIN - Demonstração
// ==========================================
int main() {
    std::cout << "==========================================\n";
    std::cout << "   EXEMPLOS DE CONFIGURAÇÃO - AuthX\n";
    std::cout << "==========================================\n";
    
    std::cout << "\nEscolha um exemplo:\n";
    std::cout << "1. Proteção Máxima (Produção)\n";
    std::cout << "2. Debug (Sem Proteções)\n";
    std::cout << "3. Proteção Mínima\n";
    std::cout << "4. Configuração Personalizada\n";
    std::cout << "5. Build Condicional\n";
    std::cout << "6. Com Variável de Ambiente\n";
    std::cout << "7. Integridade Customizada\n";
    std::cout << "8. Sem Anti-Debug\n";
    std::cout << "9. Sem Integridade\n";
    std::cout << "10. Uso Completo\n";
    std::cout << "0. Sair\n";
    std::cout << "\nOpção: ";
    
    int opcao;
    std::cin >> opcao;
    
    switch (opcao) {
        case 1: exemplo_producao(); break;
        case 2: exemplo_debug(); break;
        case 3: exemplo_minimo(); break;
        case 4: exemplo_personalizado(); break;
        case 5: exemplo_build_condicional(); break;
        case 6: exemplo_variavel_ambiente(); break;
        case 7: exemplo_integridade_customizada(); break;
        case 8: exemplo_sem_antidebug(); break;
        case 9: exemplo_sem_integridade(); break;
        case 10: exemplo_completo(); break;
        case 0: 
            std::cout << "Saindo...\n";
            return 0;
        default:
            std::cout << "Opção inválida!\n";
            return 1;
    }
    
    std::cout << "\n==========================================\n";
    std::cout << "Exemplo executado com sucesso!\n";
    std::cout << "==========================================\n";
    
    return 0;
}

/*
==========================================
COMPILAR:
==========================================

cl /EHsc /std:c++17 EXEMPLOS_CONFIGURACAO.cpp AuthX.lib

==========================================
NOTAS:
==========================================

- Todos os exemplos são funcionais
- Substitua "ax_app_xxxxx" pela sua app_key real
- Substitua a URL pela URL do seu servidor
- Em produção, SEMPRE use proteção máxima
- Use configurações personalizadas apenas quando necessário

==========================================
*/

