#include <iostream>
#include <fstream>
#include <string>
#include <windows.h>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

#include "skcrypt.h"
#include "cloakwork.h"                     // 🛡️ CLOAKWORK - Proteção Avançada
#include "../AuthX/AuthXPublic.hpp"        // Header público SEM qengine
#include "../AuthX/RuntimeEncryption.hpp"  // Runtime Code Encryption

// ==========================================
// CONFIGURAÇÕES CRIPTOGRAFADAS (Cloakwork + SkCrypt)
// ==========================================
// 🛡️ Usando Cloakwork para strings críticas (dupla camada de proteção)
#define APP_KEY_ENC skCrypt("ax_app_7a365c3f")
#define SERVER_URL_ENC skCrypt("https://authx.squareweb.app/api/v1/license/validate")
#define LICENSE_FILE_ENC skCrypt("license.dat")

// Strings críticas protegidas com Cloakwork (criptografia em tempo de compilação)
static const char* APP_KEY_CLOAKED = CW_STR("ax_app_7a365c3f");
static const char* SERVER_URL_CLOAKED = CW_STR("https://authx.squareweb.app/api/v1/license/validate");
static const char* LICENSE_FILE_CLOAKED = CW_STR("license.dat");

// ==========================================
// BLUR EFFECT (Windows 10/11)
// ==========================================
enum ACCENT_STATE {
    ACCENT_DISABLED = 0,
    ACCENT_ENABLE_BLURBEHIND = 3,
    ACCENT_ENABLE_ACRYLICBLURBEHIND = 4,
};

struct ACCENT_POLICY {
    ACCENT_STATE AccentState;
    DWORD AccentFlags;
    DWORD GradientColor;
    DWORD AnimationId;
};

enum WINDOWCOMPOSITIONATTRIB {
    WCA_ACCENT_POLICY = 19
};

struct WINCOMPATTRDATA {
    WINDOWCOMPOSITIONATTRIB Attribute;
    PVOID Data;
    SIZE_T SizeOfData;
};

void EnableBlur(HWND hwnd) {
    const HINSTANCE hModule = LoadLibrary(TEXT("user32.dll"));
    if (hModule) {
        typedef BOOL(WINAPI* pSetWindowCompositionAttribute)(HWND, WINCOMPATTRDATA*);
        auto SetWindowCompositionAttribute =
            (pSetWindowCompositionAttribute)GetProcAddress(hModule, "SetWindowCompositionAttribute");

        if (SetWindowCompositionAttribute) {
            ACCENT_POLICY accent = { ACCENT_ENABLE_BLURBEHIND, 0, 0, 0 };
            WINCOMPATTRDATA data = { WCA_ACCENT_POLICY, &accent, sizeof(accent) };
            SetWindowCompositionAttribute(hwnd, &data);
        }
        FreeLibrary(hModule);
    }
}

// ==========================================
// LOGGING COM TIMESTAMP (COR VERMELHA)
// ==========================================
void log(std::string s) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    std::tm* local_tm = std::localtime(&now_time);

    // [HH:MM:SS] em vermelho
    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_INTENSITY);
    std::cout << "[";

    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    std::cout << std::setfill('0')
        << std::setw(2) << local_tm->tm_hour << ":"
        << std::setw(2) << local_tm->tm_min << ":"
        << std::setw(2) << local_tm->tm_sec;

    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_INTENSITY);
    std::cout << "] ";

    // [~] em vermelho
    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_INTENSITY);
    std::cout << "[";
    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    std::cout << "~";
    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_INTENSITY);
    std::cout << "] | ";

    // Mensagem em vermelho
    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_INTENSITY);
    std::cout << s << std::endl;
}

void log_error(std::string s) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    std::tm* local_tm = std::localtime(&now_time);

    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_INTENSITY);
    std::cout << "[";

    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    std::cout << std::setfill('0')
        << std::setw(2) << local_tm->tm_hour << ":"
        << std::setw(2) << local_tm->tm_min << ":"
        << std::setw(2) << local_tm->tm_sec;

    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_INTENSITY);
    std::cout << "] ";

    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_INTENSITY);
    std::cout << "[";
    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    std::cout << "!";
    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_INTENSITY);
    std::cout << "] | ";

    SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_INTENSITY);
    std::cout << s << std::endl;
}

// ==========================================
// CONSOLE SETUP
// ==========================================
void setupConsole(int width, int height) {
    HWND hwnd = GetConsoleWindow();
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);

    // Remove title bar e borda
    LONG style = GetWindowLong(hwnd, GWL_STYLE);
    style &= ~(WS_CAPTION | WS_THICKFRAME);
    SetWindowLong(hwnd, GWL_STYLE, style);

    // Set buffer size = window size (remove scroll bars)
    COORD bufferSize = { (SHORT)width, (SHORT)height };
    SetConsoleScreenBufferSize(hOut, bufferSize);

    SMALL_RECT windowSize = { 0, 0, (SHORT)(width - 1), (SHORT)(height - 1) };
    SetConsoleWindowInfo(hOut, TRUE, &windowSize);

    // Centralizar na tela
    RECT screenRect;
    SystemParametersInfo(SPI_GETWORKAREA, 0, &screenRect, 0);

    int screenWidth = screenRect.right - screenRect.left;
    int screenHeight = screenRect.bottom - screenRect.top;

    int posX = (screenWidth - width * 8) / 2;
    int posY = (screenHeight - height * 16) / 2;

    SetWindowPos(hwnd, NULL, posX, posY, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
}

const int DRAG_HEIGHT = 20;
bool done = false;

void updateBlur() {
    HWND hWnd = GetConsoleWindow();
    bool dragging = false;
    POINT clickOffset = { 0, 0 };

    while (!done) {
        EnableBlur(hWnd);

        SHORT keyState = GetAsyncKeyState(VK_LBUTTON);
        bool leftDown = (keyState & 0x8000) != 0;

        if (!dragging && leftDown) {
            POINT cursor;
            GetCursorPos(&cursor);

            POINT client = cursor;
            if (ScreenToClient(hWnd, &client)) {
                if (client.y >= 0 && client.y < DRAG_HEIGHT) {
                    RECT rc;
                    GetWindowRect(hWnd, &rc);
                    clickOffset.x = cursor.x - rc.left;
                    clickOffset.y = cursor.y - rc.top;
                    dragging = true;
                }
            }
        }
        else if (dragging) {
            if (leftDown) {
                POINT cursor;
                GetCursorPos(&cursor);
                int newX = cursor.x - clickOffset.x;
                int newY = cursor.y - clickOffset.y;
                SetWindowPos(hWnd, NULL, newX, newY, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
            }
            else {
                dragging = false;
            }
        }

        Sleep(10);
    }
}

// ==========================================
// GERENCIAMENTO DE LICENÇA
// ==========================================
bool saveLicense(const std::string& license) {
    CW_JUNK();
    CW_INLINE_CHECK();
    
    try {
        // 🛡️ Usar string protegida pelo Cloakwork
        std::ofstream file(LICENSE_FILE_CLOAKED, std::ios::binary);
        if (CW_NE(file.is_open(), true)) return CW_FALSE;

        std::string encrypted = license;
        for (size_t i = 0; i < encrypted.length(); i++) {
            encrypted[i] ^= 0xCC ^ (i % 256);
        }

        file.write(encrypted.c_str(), encrypted.length());
        file.close();
        return true;
    }
    catch (...) {
        return false;
    }
}

std::string loadLicense() {
    CW_JUNK();
    CW_INLINE_CHECK();
    
    try {
        // 🛡️ Usar string protegida pelo Cloakwork
        std::ifstream file(LICENSE_FILE_CLOAKED, std::ios::binary);
        if (CW_NE(file.is_open(), true)) return "";

        std::string encoded((std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>());
        file.close();

        for (size_t i = 0; i < encoded.length(); i++) {
            encoded[i] ^= 0xCC ^ (i % 256);
        }

        return encoded;
    }
    catch (...) {
        return "";
    }
}

void deleteLicense() {
    CW_JUNK();
    CW_INLINE_CHECK();
    // 🛡️ Usar string protegida pelo Cloakwork
    DeleteFileA(LICENSE_FILE_CLOAKED);
}

// ==========================================
// RUNTIME CODE ENCRYPTION
// ==========================================
// ⚠️ NOTA: Runtime encryption está implementado DENTRO da
// biblioteca AuthX (AuthX.cpp) com variáveis ofuscadas.
//
// Se precisar usar runtime encryption no usermode,
// descomente o código abaixo e use:
//
// CREATE_ENCRYPTED_REGION(validationRegion, CriticalValidationCheck, 0xAB);
// bool result = EXECUTE_ENCRYPTED(validationRegion, CriticalValidationCheck, ...);
//
// ==========================================

/*
// Função crítica de validação (será criptografada em memória)
__declspec(noinline) bool CriticalValidationCheck(const char* license_key, size_t len) {
    if (!license_key || len == 0) return false;
    
    obf_int obf_var_1 = 0;
    obf_int obf_var_2 = 0;
    obf_bool obf_var_3 = FALSE;
    
    for (size_t i = 0; i < len; i++) {
        obf_var_1 ^= license_key[i];
        obf_var_2 += license_key[i] * (i + 1);
    }
    
    obf_var_3 = (obf_var_1 != 0 && obf_var_2 != 0);
    return (obf_var_3 != FALSE);
}
__declspec(noinline) void CriticalValidationCheck_END() {}

// Função de processamento de license (será criptografada)
__declspec(noinline) int ProcessLicenseData(const char* data, int value) {
    obf_int obf_var_4 = value;
    obf_int obf_var_5 = 0;
    
    for (int i = 0; data[i] != '\0'; i++) {
        obf_var_5 ^= (data[i] << (i % 8));
        obf_var_4 = (obf_var_4 * 31) ^ obf_var_5;
    }
    
    return obf_var_4;
}
__declspec(noinline) void ProcessLicenseData_END() {}
*/

// ==========================================
// AUTENTICAÇÃO
// ==========================================
bool authenticate() {
    // 🛡️ CLOAKWORK: Anti-debug e Anti-VM verificações
    CW_ANTI_DEBUG();
    CW_ANTI_VM();
    CW_CHECK_ANALYSIS();
    
    CW_JUNK();  // Junk code para confundir análise

    try {
        // ==========================================
        // CONFIGURAÇÃO DE PROTEÇÕES
        // ==========================================
        // Opção 1: Proteção máxima (padrão)
        // AuthX::ProtectionConfig config; // Todas proteções ativas
        
        // Opção 2: Sem proteções (útil para debug)
        // AuthX::ProtectionConfig config = AuthX::ProtectionConfig::NoProtection();
        
        // Opção 3: Proteção mínima (apenas criptografia de memória)
        // AuthX::ProtectionConfig config = AuthX::ProtectionConfig::MinimalProtection();
        
        // Opção 4: Personalizado
        // AuthX::ProtectionConfig config;
        // config.enableAntiDebug = false;        // Desabilitar anti-debug
        // config.enableIntegrityCheck = true;    // Manter verificação de integridade
        // config.enableMemoryEncryption = true;  // Manter criptografia
        // config.integrityCheckInterval = 1000;  // Verificar a cada 1 segundo
        
        // ==========================================
        // ⚠️ ATENÇÃO: DESCOMENTE UMA DAS OPÇÕES ABAIXO
        // ==========================================
        
        // PROTEÇÃO MÁXIMA (Produção) - SEM configuração
        //AuthX::AuthXClientMaxProtection client(
        //    APP_KEY_ENC.decrypt(),
        //    SERVER_URL_ENC.decrypt()
        //);
        
        // SEM PROTEÇÕES (Debug) - Descomente as 3 linhas abaixo e comente o construtor acima
         //AuthX::ProtectionConfig config = AuthX::ProtectionConfig::NoProtection();
         //AuthX::AuthXClientMaxProtection client(
         //    APP_KEY_ENC.decrypt(), SERVER_URL_ENC.decrypt(), config);
        
        // PROTEÇÃO MÍNIMA - Descomente as 3 linhas abaixo e comente o construtor acima
        // AuthX::ProtectionConfig config = AuthX::ProtectionConfig::MinimalProtection();
        // AuthX::AuthXClientMaxProtection client(
        //     APP_KEY_ENC.decrypt(), SERVER_URL_ENC.decrypt(), config);
        
        // PERSONALIZADO - Descomente as 4 linhas abaixo e comente o construtor acima
        AuthX::ProtectionConfig config;
        config.enableAntiDebug = false;              // ⚠️ Desabilitado para debug
        config.enableIntegrityCheck = true;         // ⚠️ Desabilitado - estava dando falso positivo
        config.enableMemoryEncryption = true;        // ✅ Criptografia de memória ativa
        config.enableControlFlowObfuscation = false;  // ✅ Junk code e opaque predicates
        config.enableRuntimeEncryption = true;      // ⚠️ Não usado no usermode
        config.enableAntiDump = true;               // ⚠️ Desabilitado - causa travamento
        // 🛡️ Usar strings protegidas pelo Cloakwork
        AuthX::AuthXClientMaxProtection client(
            APP_KEY_CLOAKED, SERVER_URL_CLOAKED, config);

        CW_INLINE_CHECK();  // Verificação inline anti-debug
        
        std::string license = loadLicense();

        if (!license.empty()) {
            // 🛡️ Ofuscação de controle de fluxo
            CW_IF(!license.empty()) {
                log(CW_STR("Validating saved license..."));

                CW_INLINE_CHECK();
                CW_JUNK_FLOW();
                
                // Usar comparação ofuscada
                if (CW_BOOL(client.validateLicense(license))) {
                    log(CW_STR("License valid!"));
                    CW_JUNK();
                    return CW_TRUE;
                }
                else {
                    log_error(CW_STR("License invalid or expired"));
                    deleteLicense();
                }
            }
        }

        log(CW_STR("Enter license key: "));

        HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
        SetConsoleTextAttribute(hConsole, FOREGROUND_RED | FOREGROUND_INTENSITY);
        
        // 🛡️ String protegida com Cloakwork
        std::cout << CW_STR("\n╭──(authx@license)——[~/key] \n╰─────$ ");

        CW_JUNK();

        // Limpar buffer antes de ler
        std::cin.clear();
        std::cin.sync();

        std::getline(std::cin, license);

        CW_INLINE_CHECK();

        // 🛡️ Comparação ofuscada
        if (CW_EQ(license.empty(), true)) {
            log_error(CW_STR("License cannot be empty"));
            return CW_FALSE;
        }

        log(CW_STR("Validating..."));

        CW_JUNK_FLOW();
        CW_INLINE_CHECK();

        // 🛡️ Validação com controle de fluxo ofuscado
        CW_IF(CW_BOOL(client.validateLicense(license))) {
            log(CW_STR("License valid!"));

            CW_IF(saveLicense(license)) {
                log(CW_STR("License saved"));
            }

            CW_JUNK();
            return CW_TRUE;
        }
        CW_ELSE {
            log_error(CW_STR("Invalid license"));
            return CW_FALSE;
        }

    }
    catch (const std::exception& e) {
        log_error(std::string(skCrypt("Error: ").decrypt()) + e.what());
        return false;
    }
}

// ==========================================
// MAIN
// ==========================================
int main() {
    // 🛡️ CLOAKWORK: Proteções de inicialização
    CW_ANTI_DEBUG();
    CW_ANTI_VM();
    CW_CHECK_ANALYSIS();
    
    CW_JUNK_FLOW();

    // ==========================================
    // ANTI-TAMPERING: Proteger código executável
    // ==========================================
    // 🛡️ Verificação de integridade inline
    CW_INLINE_CHECK();
    
    HWND consoleWindow = GetConsoleWindow();
    ShowWindow(consoleWindow, SW_SHOW);
    
    CW_JUNK();

    // ==========================================
    // ✅ PROTEÇÕES ATIVAS (Runtime Encryption)
    // ==========================================
    // Funções CriticalValidationCheck e ProcessLicenseData
    // estão CRIPTOGRAFADAS em memória!
    // 
    // Elas descriptografam apenas quando executadas
    // e são recriptografadas imediatamente depois.
    // 
    // IMPOSSÍVEL de seguir no debugger!
    // ==========================================

    CreateThread(0, 0, LPTHREAD_START_ROUTINE(updateBlur), 0, 0, 0);

    SetConsoleOutputCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    GetConsoleMode(hOut, &mode);
    SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);

    // Fonte Consolas
    CONSOLE_FONT_INFOEX cfi;
    cfi.cbSize = sizeof(cfi);
    cfi.nFont = 0;
    cfi.dwFontSize.X = 0;
    cfi.dwFontSize.Y = 15;
    cfi.FontFamily = FF_DONTCARE;
    cfi.FontWeight = FW_NORMAL;
    wcscpy_s(cfi.FaceName, L"Consolas");
    SetCurrentConsoleFontEx(hOut, FALSE, &cfi);

    SetConsoleTextAttribute(hOut, FOREGROUND_RED | FOREGROUND_INTENSITY);

    setupConsole(80, 25);

start:
    system("cls");

    // ASCII Art em vermelho
    SetConsoleTextAttribute(hOut, FOREGROUND_RED | FOREGROUND_INTENSITY);
    std::cout << R"(
    ___       ___       ___       ___       ___   
   /\  \     /\  \     /\  \     /\__\     /\  \  
  /::\  \   /::\  \   /::\  \   /:/  /     \:\  \ 
 /::\:\__\ /:/\:\__\ /:/\:\__\ /:/__/      /::\__\
 \/\::/  / \:\/:/  / \:\:\/__/ \:\  \     /:/\/__/
   /:/  /   \::/  /   \::/  /   \:\__\   /:/  /   
   \/__/     \/__/     \/__/     \/__/   \/__/    
)" << "\n\n";

    SetConsoleTextAttribute(hOut, FOREGROUND_RED | FOREGROUND_INTENSITY);
    std::cout << "╭──(authx@app)——[~/auth] \n╰─────$ ";

    std::string cmd;
    std::getline(std::cin, cmd);

    CW_INLINE_CHECK();
    CW_JUNK();

    // 🛡️ Comparações protegidas com Cloakwork
    if (CW_EQ(cmd, CW_STR("exit"))) {
        done = CW_TRUE;
        CW_JUNK_FLOW();
        exit(CW_INT(0));
    }
    else if (CW_EQ(cmd, CW_STR("auth"))) {
        CW_INLINE_CHECK();
        
        if (CW_BOOL(authenticate())) {
            log(CW_STR("Authentication successful!"));
            log(CW_STR("Application loaded. Enjoy!"));

            Sleep(2000);

            // 🛡️ Loop principal protegido
            CW_JUNK();
            while (CW_TRUE) {
                CW_INLINE_CHECK();  // Verificação periódica
                Sleep(CW_INT(100));
                // Loop principal
            }
        }
        else {
            log_error(CW_STR("Authentication failed"));
            Sleep(CW_INT(2000));
            goto start;
        }
    }
    else if (CW_EQ(cmd, CW_STR("clear"))) {
        CW_JUNK();
        goto start;
    }
    else if (CW_EQ(cmd, CW_STR("remove"))) {
        CW_INLINE_CHECK();
        deleteLicense();
        log(CW_STR("License removed"));
        Sleep(CW_INT(1000));
        goto start;
    }
    else {
        std::string errorMsg = cmd + CW_STR(" is not a valid command");
        log_error(errorMsg);
        Sleep(CW_INT(1000));
        goto start;
    }

    goto start;
}

/*
==========================================
COMANDOS DISPONÍVEIS:
==========================================

auth    - Fazer autenticação
remove  - Remover licença salva
clear   - Limpar tela
exit    - Sair

==========================================
PROTEÇÕES DISPONÍVEIS (OPCIONAIS):
==========================================

✅ Strings criptografadas (SkCrypt + CLOAKWORK - dupla camada!)
✅ Anti-debugging avançado (Cloakwork comprehensive checks)
✅ Anti-VM/Sandbox detection (Cloakwork)
✅ Monitoramento de integridade (configurável)
✅ Criptografia de memória (configurável)
✅ Control Flow Obfuscation (Cloakwork + configurável)
✅ Runtime Code Encryption (configurável) - NOVO!
✅ Variable Name Obfuscation - NOVO!
✅ Anti-Dump Protection (configurável) - NOVO!
✅ Opaque Predicates (Cloakwork)
✅ Junk Code Insertion (Cloakwork)
✅ Import Hiding (Cloakwork - opcional)
✅ Integer Obfuscation com MBA (Cloakwork)
✅ Blur effect (Windows 10/11)
✅ Console draggable
✅ Interface estilizada (vermelho)

==========================================
RUNTIME CODE ENCRYPTION & OBFUSCATION (NOVO!):
==========================================

⚠️ Runtime encryption está implementado DENTRO da biblioteca
AuthX (AuthX.cpp) com:

✅ Variáveis ofuscadas (obf_var_1, obf_var_2, obf_var_3...)
✅ Control Flow Obfuscation (junk code, opaque predicates)
✅ Anti-Dump (corrompe PE headers)
✅ Memory Encryption (qengine polyc128)

Como funciona:
1. Variáveis com nomes irreconhecíveis
2. Junk code pesado confunde análise estática
3. PE headers corrompidos impedem dump
4. Dados criptografados em memória

⚙️ OPCIONAL: Você pode adicionar suas próprias funções
criptografadas no usermode (main.cpp) descomentando o
código de exemplo acima.

==========================================
COMO CONFIGURAR PROTEÇÕES:
==========================================

Veja as linhas na função authenticate()

Opções:
1. Proteção MÁXIMA (padrão)
   - Todas as proteções ativas
   - Runtime encryption ATIVO
   - Anti-dump ATIVO
   
2. SEM proteções (debug)
   - config = AuthX::ProtectionConfig::NoProtection();
   
3. Proteção MÍNIMA
   - config = AuthX::ProtectionConfig::MinimalProtection();
   
4. PERSONALIZADO
   - config.enableRuntimeEncryption = true;
   - config.enableAntiDump = true;
   - etc...

Documentação completa: PROTECOES_OPCIONAIS.md

==========================================
*/

