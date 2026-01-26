# 🛡️ Proteções Opcionais - AuthX

Esta versão do **AuthX** permite que você controle quais proteções serão ativadas no seu programa executável. Isso é extremamente útil para:

- ✅ **Desenvolvimento e Debug**: Desabilitar proteções enquanto desenvolve
- ✅ **Testes**: Testar com debugger sem que o programa seja terminado
- ✅ **Produção**: Ativar proteção máxima para o produto final
- ✅ **Flexibilidade**: Escolher quais proteções usar em cada situação

---

## 📋 Proteções Disponíveis

### 1. **Anti-Debugging** (`enableAntiDebug`)
Detecta e termina o programa se houver um debugger anexado.

**O que protege:**
- x64dbg, OllyDbg, WinDbg
- IsDebuggerPresent
- CheckRemoteDebuggerPresent
- NtGlobalFlag verification

**Quando desabilitar:**
- Durante desenvolvimento
- Ao usar debugger para testes
- Análise de performance

---

### 2. **Verificação de Integridade** (`enableIntegrityCheck`)
Monitora o código executável em tempo real para detectar alterações (patches, hooks, etc).

**O que protege:**
- Patches de memória
- Hooks em funções
- Modificações no código .text

**Configurações:**
- `integrityCheckInterval`: Intervalo de verificação em milissegundos (padrão: 500ms)

**Quando desabilitar:**
- Durante testes que modificam memória
- Para reduzir overhead em ambientes confiáveis

---

### 3. **Criptografia de Memória** (`enableMemoryEncryption`)
Criptografa todos os dados sensíveis em memória usando qengine polyc128.

**O que protege:**
- Memory scanners (Cheat Engine, etc)
- Dump de memória
- Strings sensíveis (app_key, license, HWID)

**Quando desabilitar:**
- Nunca recomendado desabilitar em produção
- Pode desabilitar apenas para benchmark de performance

---

## 🎯 Exemplos de Uso

### ✅ **Proteção Máxima (Padrão - Recomendado para Produção)**
```cpp
#include "../AuthX/AuthXPublic.hpp"

// Todas as proteções ativadas
AuthX::AuthXClientMaxProtection client(
    "ax_app_xxxxx",
    "https://seu-servidor.com/api/v1/license/validate"
);
```

---

### 🚫 **Sem Proteções (Debug)**
```cpp
#include "../AuthX/AuthXPublic.hpp"

// Desabilitar TODAS as proteções para debug
AuthX::ProtectionConfig config = AuthX::ProtectionConfig::NoProtection();

AuthX::AuthXClientMaxProtection client(
    "ax_app_xxxxx",
    "https://seu-servidor.com/api/v1/license/validate",
    config
);
```

---

### 🔒 **Proteção Mínima (Apenas Criptografia)**
```cpp
#include "../AuthX/AuthXPublic.hpp"

// Apenas criptografia de memória ativa
AuthX::ProtectionConfig config = AuthX::ProtectionConfig::MinimalProtection();

AuthX::AuthXClientMaxProtection client(
    "ax_app_xxxxx",
    "https://seu-servidor.com/api/v1/license/validate",
    config
);
```

---

### ⚙️ **Configuração Personalizada**
```cpp
#include "../AuthX/AuthXPublic.hpp"

// Criar configuração personalizada
AuthX::ProtectionConfig config;
config.enableAntiDebug = false;        // Desabilitar anti-debug (para debug)
config.enableIntegrityCheck = true;    // Manter verificação de integridade
config.enableMemoryEncryption = true;  // Manter criptografia
config.integrityCheckInterval = 1000;  // Verificar a cada 1 segundo

AuthX::AuthXClientMaxProtection client(
    "ax_app_xxxxx",
    "https://seu-servidor.com/api/v1/license/validate",
    config
);
```

---

## 📊 Comparação de Configurações

| Configuração | Anti-Debug | Integridade | Criptografia | Uso Recomendado |
|--------------|------------|-------------|--------------|-----------------|
| **Padrão** | ✅ | ✅ | ✅ | Produção (máxima segurança) |
| **NoProtection()** | ❌ | ❌ | ❌ | Desenvolvimento/Debug |
| **MinimalProtection()** | ❌ | ❌ | ✅ | Testes com debugger |
| **Personalizado** | ⚙️ | ⚙️ | ⚙️ | Necessidades específicas |

---

## 🔧 Integração com Build

### Debug Build (Visual Studio)
```cpp
#ifdef _DEBUG
    // Desabilitar proteções em build debug
    AuthX::ProtectionConfig config = AuthX::ProtectionConfig::NoProtection();
#else
    // Proteção máxima em release
    AuthX::ProtectionConfig config;
#endif

AuthX::AuthXClientMaxProtection client(app_key, url, config);
```

---

### Com Variável de Ambiente
```cpp
// Permitir desabilitar proteções via variável de ambiente
AuthX::ProtectionConfig config;

char* noProtect = std::getenv("AUTHX_NO_PROTECTION");
if (noProtect && std::string(noProtect) == "1") {
    config = AuthX::ProtectionConfig::NoProtection();
    std::cout << "[WARNING] Proteções desabilitadas via AUTHX_NO_PROTECTION\n";
}

AuthX::AuthXClientMaxProtection client(app_key, url, config);
```

**Uso:**
```powershell
# Windows
$env:AUTHX_NO_PROTECTION = "1"
.\exemplo.exe

# Remover
Remove-Item Env:\AUTHX_NO_PROTECTION
```

---

## ⚠️ Avisos Importantes

### 🔴 **NUNCA desabilite proteções em produção**
- Proteções existem para impedir ataques
- Use configurações personalizadas apenas em desenvolvimento
- Sempre teste com proteção máxima antes do release final

### 🟡 **Anti-Debug durante desenvolvimento**
- Se precisar debugar com Visual Studio, use `NoProtection()` ou desabilite apenas `enableAntiDebug`
- Lembre-se de reativar antes do build final

### 🟢 **Verificação de Integridade**
- O intervalo padrão é 500ms (2x por segundo)
- Intervalos muito baixos podem causar overhead
- Intervalos muito altos podem não detectar ataques rápidos
- Recomendado: 250ms - 1000ms

---

## 📝 Exemplo Completo

```cpp
#include <iostream>
#include "../AuthX/AuthXPublic.hpp"

int main() {
    try {
        // Configuração baseada no build
        #ifdef _DEBUG
            std::cout << "[DEBUG MODE] Proteções desabilitadas\n";
            auto config = AuthX::ProtectionConfig::NoProtection();
        #else
            std::cout << "[RELEASE MODE] Proteção máxima ativa\n";
            AuthX::ProtectionConfig config;
            config.integrityCheckInterval = 500; // Verificar 2x por segundo
        #endif

        AuthX::AuthXClientMaxProtection client(
            "ax_app_xxxxx",
            "https://seu-servidor.com/api/v1/license/validate",
            config
        );

        // Validar licença
        std::string license;
        std::cout << "Digite sua licença: ";
        std::cin >> license;

        if (client.validateLicense(license)) {
            std::cout << "✅ Licença válida!\n";
            std::cout << "HWID: " << client.getHWID() << "\n";
            
            // Seu programa aqui...
            
            return 0;
        } else {
            std::cout << "❌ Licença inválida\n";
            return 1;
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Erro: " << e.what() << "\n";
        return 1;
    }
}
```

---

## 🚀 Performance

| Proteção | Overhead | Impacto |
|----------|----------|---------|
| Criptografia de Memória | ~5-10μs por acesso | Mínimo |
| Anti-Debug | ~1-2μs por verificação | Insignificante |
| Verificação de Integridade | ~50-100μs por check | Baixo (executa em thread separada) |

**Total (todas ativas):** Imperceptível para o usuário final

---

## 📖 API de Configuração

```cpp
struct ProtectionConfig {
    // Flags de proteção
    bool enableAntiDebug = true;
    bool enableIntegrityCheck = true;
    bool enableMemoryEncryption = true;
    
    // Configurações
    unsigned int integrityCheckInterval = 500; // ms
    
    // Métodos auxiliares
    static ProtectionConfig NoProtection();       // Todas desabilitadas
    static ProtectionConfig MinimalProtection();  // Apenas criptografia
};
```

---

## 💡 Dicas

1. **Durante desenvolvimento**: Use `NoProtection()` ou desabilite apenas `enableAntiDebug`
2. **Testes finais**: Sempre teste com proteção máxima antes do release
3. **CI/CD**: Configure builds separados para Debug (sem proteção) e Release (proteção máxima)
4. **Logging**: Em debug, você pode adicionar logs para ver quando proteções seriam acionadas

---

## 🆘 Troubleshooting

### Problema: "Programa trava ao debugar"
**Solução:** Desabilite `enableAntiDebug` durante desenvolvimento

### Problema: "Verificação de integridade falsa positiva"
**Solução:** Aumente `integrityCheckInterval` ou desabilite temporariamente

### Problema: "Performance ruim em máquinas antigas"
**Solução:** Use `MinimalProtection()` ou aumente `integrityCheckInterval` para 1000ms

---

## 📞 Suporte

Para dúvidas ou problemas:
- Verifique a documentação no código fonte
- Consulte os exemplos em `main.cpp`
- Analise os comentários em `AuthX.cpp`

**Versão:** 2.0 (com proteções opcionais)
**Data:** 2025

---

**⚡ AuthX - Proteção Máxima, Flexibilidade Total**

