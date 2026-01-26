# 🛡️ Como Ativar/Desativar Proteções no Exemplo

Este guia mostra **exatamente** como modificar o `main.cpp` para escolher as proteções.

---

## 📍 Onde Modificar

Abra o arquivo: `Keyauth CPP Example/main.cpp`

Vá até a função `authenticate()` (linha ~258-285)

---

## 🎯 OPÇÃO 1: Proteção MÁXIMA (Padrão - Recomendado)

**USE ISTO EM PRODUÇÃO!**

```cpp
bool authenticate() {
    AntiDebug::KillIfDebugger();

    try {
        // SEM configuração = proteção máxima
        AuthX::AuthXClientMaxProtection client(
            APP_KEY_ENC.decrypt(),
            SERVER_URL_ENC.decrypt()
        );
        
        // resto do código...
```

**O que está ativo:**
- ✅ Anti-Debug
- ✅ Verificação de Integridade (500ms)
- ✅ Criptografia de Memória

---

## 🔧 OPÇÃO 2: SEM Proteções (Para Debug)

**USE ISTO PARA DEBUGAR COM x64dbg, Visual Studio, etc**

```cpp
bool authenticate() {
    AntiDebug::KillIfDebugger();  // ⚠️ Comente esta linha também!

    try {
        // Desabilitar TODAS as proteções
        ´r
        
        AuthX::AuthXClientMaxProtection client(
            APP_KEY_ENC.decrypt(),
            SERVER_URL_ENC.decrypt(),
            config  // ← Passar a config aqui
        );
        
        // resto do código...
```

**⚠️ IMPORTANTE:** Comente também a linha `AntiDebug::KillIfDebugger();` no início da função!

```cpp
bool authenticate() {
    // AntiDebug::KillIfDebugger();  // ← Comentado para debug
```

**O que está ativo:**
- ❌ Anti-Debug
- ❌ Verificação de Integridade
- ❌ Criptografia de Memória

---

## 🔒 OPÇÃO 3: Proteção MÍNIMA

**USE ISTO para debugar MAS manter dados protegidos**

```cpp
bool authenticate() {
    // AntiDebug::KillIfDebugger();  // ← Comentar para permitir debugger

    try {
        // Apenas criptografia de memória
        AuthX::ProtectionConfig config = AuthX::ProtectionConfig::MinimalProtection();
        
        AuthX::AuthXClientMaxProtection client(
            APP_KEY_ENC.decrypt(),
            SERVER_URL_ENC.decrypt(),
            config
        );
        
        // resto do código...
```

**O que está ativo:**
- ❌ Anti-Debug
- ❌ Verificação de Integridade
- ✅ Criptografia de Memória

---

## ⚙️ OPÇÃO 4: Personalizado (Escolha o que quer)

**Exemplo: Desabilitar apenas Anti-Debug**

```cpp
bool authenticate() {
    // AntiDebug::KillIfDebugger();  // ← Comentar

    try {
        AuthX::ProtectionConfig config;
        config.enableAntiDebug = false;        // ← Desabilitar anti-debug
        config.enableIntegrityCheck = true;    // ← Manter integridade
        config.enableMemoryEncryption = true;  // ← Manter criptografia
        
        AuthX::AuthXClientMaxProtection client(
            APP_KEY_ENC.decrypt(),
            SERVER_URL_ENC.decrypt(),
            config
        );
        
        // resto do código...
```

**O que está ativo:**
- ❌ Anti-Debug (desabilitado)
- ✅ Verificação de Integridade
- ✅ Criptografia de Memória

---

**Exemplo: Mudar intervalo de verificação de integridade**

```cpp
bool authenticate() {
    AntiDebug::KillIfDebugger();

    try {
        AuthX::ProtectionConfig config;
        config.integrityCheckInterval = 1000;  // ← 1 segundo (padrão é 500ms)
        
        AuthX::AuthXClientMaxProtection client(
            APP_KEY_ENC.decrypt(),
            SERVER_URL_ENC.decrypt(),
            config
        );
        
        // resto do código...
```

**O que mudou:**
- ✅ Anti-Debug
- ✅ Verificação de Integridade (agora a cada 1000ms em vez de 500ms)
- ✅ Criptografia de Memória

---

## 🔄 OPÇÃO 5: Automático (Debug/Release)

**Proteção automática baseada no tipo de build**

```cpp
bool authenticate() {
    #ifndef _DEBUG
        AntiDebug::KillIfDebugger();  // Só no Release
    #endif

    try {
        #ifdef _DEBUG
            // Build DEBUG = sem proteções
            AuthX::ProtectionConfig config = AuthX::ProtectionConfig::NoProtection();
        #else
            // Build RELEASE = proteção máxima
            AuthX::ProtectionConfig config;
        #endif
        
        AuthX::AuthXClientMaxProtection client(
            APP_KEY_ENC.decrypt(),
            SERVER_URL_ENC.decrypt(),
            config
        );
        
        // resto do código...
```

**Vantagem:** Muda automaticamente quando você compila em Debug ou Release!

---

## 📋 Tabela de Referência Rápida

| Situação | Código |
|----------|--------|
| **Produção** | Não passar config (usa padrão) |
| **Debug com x64dbg** | `config = ProtectionConfig::NoProtection()` |
| **Debug mas proteger memória** | `config = ProtectionConfig::MinimalProtection()` |
| **Sem anti-debug** | `config.enableAntiDebug = false` |
| **Sem integridade** | `config.enableIntegrityCheck = false` |
| **Verificação mais lenta** | `config.integrityCheckInterval = 1000` |

---

## ⚠️ Pontos de Atenção

### 1. **Comentar AntiDebug::KillIfDebugger()**

Se você desabilitar `enableAntiDebug` no config, **TAMBÉM precisa comentar** as chamadas manuais:

```cpp
bool authenticate() {
    // AntiDebug::KillIfDebugger();  // ← COMENTAR ESTA LINHA
    
    try {
        AuthX::ProtectionConfig config = AuthX::ProtectionConfig::NoProtection();
```

E no `main()` também:

```cpp
int main() {
    // AntiDebug::KillIfDebugger();  // ← COMENTAR ESTA LINHA (linha ~326)
```

### 2. **Sempre testar antes de Release**

Antes de lançar seu programa:
1. Compile em **Release**
2. Use **proteção máxima**
3. Teste se funciona corretamente

### 3. **Não commitar versão sem proteção**

Se usar Git, certifique-se de que a versão commitada usa proteção máxima!

---

## 💡 Exemplo Completo

Aqui está um exemplo completo da função `authenticate()` com **proteção máxima**:

```cpp
bool authenticate() {
    AntiDebug::KillIfDebugger();

    try {
        // Proteção máxima (não precisa de config)
        AuthX::AuthXClientMaxProtection client(
            APP_KEY_ENC.decrypt(),
            SERVER_URL_ENC.decrypt()
        );

        std::string license = loadLicense();

        if (!license.empty()) {
            log(skCrypt("Validating saved license...").decrypt());

            if (client.validateLicense(license)) {
                log(skCrypt("License valid!").decrypt());
                return true;
            }
            else {
                log_error(skCrypt("License invalid or expired").decrypt());
                deleteLicense();
            }
        }

        log(skCrypt("Enter license key: ").decrypt());

        HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
        SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_INTENSITY);
        std::cout << "\n╭──(authx@license)——[~/key] \n╰─────$ ";

        std::cin.clear();
        std::cin.sync();

        std::getline(std::cin, license);

        if (license.empty()) {
            log_error(skCrypt("License cannot be empty").decrypt());
            return false;
        }

        log(skCrypt("Validating...").decrypt());

        if (client.validateLicense(license)) {
            log(skCrypt("License valid!").decrypt());

            if (saveLicense(license)) {
                log(skCrypt("License saved").decrypt());
            }

            return true;
        }
        else {
            log_error(skCrypt("Invalid license").decrypt());
            return false;
        }

    }
    catch (const std::exception& e) {
        log_error(std::string(skCrypt("Error: ").decrypt()) + e.what());
        return false;
    }
}
```

---

## 🚀 Como Compilar

Depois de fazer suas modificações, compile normalmente:

```powershell
# No Visual Studio
F7 (ou Build > Build Solution)

# Ou via linha de comando
msbuild example.sln /p:Configuration=Release
```

---

## 🆘 Problemas Comuns

### Problema: "Programa fecha sozinho ao debugar"
**Solução:** Use `NoProtection()` ou desabilite `enableAntiDebug`

### Problema: "Verificação de integridade dando falso positivo"
**Solução:** Aumente `integrityCheckInterval` ou desabilite temporariamente

### Problema: "Quero usar debugger mas manter proteções"
**Solução:** Use configuração personalizada desabilitando apenas anti-debug:
```cpp
config.enableAntiDebug = false;
```

---

**✅ Pronto! Agora você sabe como configurar todas as proteções!**

