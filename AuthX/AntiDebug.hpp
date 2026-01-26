#pragma once
#include <windows.h>
#include <winternl.h>
#include <tchar.h>
#include <stdio.h>
#include <shellapi.h>

#pragma comment(lib, "shell32.lib")

// ==========================================
// ANTI-DEBUGGING AVANÇADO
// Detecta: x64dbg, OllyDbg, WinDbg, etc
// ==========================================

#define DBG_DEBUGACTIVEPROCESS 0x1337

namespace AntiDebug {

    // ==========================================
    // TÉCNICA MAIS EFETIVA - DebugActiveProcess
    // ==========================================
    // Cria processo filho que tenta anexar ao pai
    // Se conseguir anexar = Sem debugger
    // Se falhar = Debugger presente
    // ==========================================
    
    inline bool CheckDebugActiveProcess() {
        // ⚠️ PROTEÇÃO CONTRA LOOP INFINITO
        // Verificar se já somos um processo filho
        static bool alreadyChecked = false;
        if (alreadyChecked) return false;
        
        // Verificar se temos argumento de linha de comando (somos filho)
        int argc = 0;
        LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        
        if (argc >= 2) {
            // Somos processo FILHO - fazer verificação e sair
            DWORD parentPid = (DWORD)_wtoi(argv[1]);
            LocalFree(argv);
            
            if (parentPid > 0) {
                if (DebugActiveProcess(parentPid)) {
                    // Conseguimos anexar = SEM debugger
                    DebugActiveProcessStop(parentPid);
                    exit(0);
                } else {
                    // NÃO conseguimos anexar = Debugger presente!
                    exit(555);
                }
            }
            exit(0);
        }
        LocalFree(argv);
        
        // Marcar que já verificamos
        alreadyChecked = true;
        
        // Processo PAI - criar filho para verificar
        BOOL found = FALSE;
        STARTUPINFOW si = { 0 };
        PROCESS_INFORMATION pi = { 0 };
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;  // Esconder janela do processo filho
        
        WCHAR szPath[MAX_PATH];
        DWORD pid = GetCurrentProcessId();
        GetModuleFileNameW(NULL, szPath, MAX_PATH);

        WCHAR cmdline[MAX_PATH + 20];
        swprintf_s(cmdline, MAX_PATH + 20, L"\"%s\" %u", szPath, pid);

        // Criar processo filho
        BOOL success = CreateProcessW(
            NULL,       // Usar cmdline
            cmdline,    // Command line com PID
            NULL,       // Process handle não herdável
            NULL,       // Thread handle não herdável
            FALSE,      // Não herdar handles
            CREATE_NO_WINDOW,  // Sem janela
            NULL,       // Mesmo environment
            NULL,       // Mesmo diretório
            &si,
            &pi
        );
        
        if (!success) {
            alreadyChecked = false;
            return false;
        }

        // Esperar processo filho terminar (timeout de 1 segundo)
        DWORD waitResult = WaitForSingleObject(pi.hProcess, 1000);
        
        DWORD exitCode = 0;
        if (waitResult == WAIT_TIMEOUT) {
            // Timeout - matar processo filho e assumir sem debugger
            TerminateProcess(pi.hProcess, 0);
            found = FALSE;
        } else {
            // Verificar código de saída
            GetExitCodeProcess(pi.hProcess, &exitCode);
            if (exitCode == 555) {
                found = TRUE;
            }
        }

        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);

        return found;
    }

    // 1. Detectar debugger básico
    inline bool IsDebuggerPresentCheck() {
        return IsDebuggerPresent();
    }

    // 2. Detectar remote debugger
    inline bool CheckRemoteDebugger() {
        BOOL isRemoteDebuggerPresent = FALSE;
        CheckRemoteDebuggerPresent(GetCurrentProcess(), &isRemoteDebuggerPresent);
        return isRemoteDebuggerPresent != FALSE;
    }

    // 3. Verificar NtQueryInformationProcess
    inline bool CheckDebugPort() {
        typedef NTSTATUS(NTAPI* pNtQueryInformationProcess)(
            HANDLE ProcessHandle,
            DWORD ProcessInformationClass,
            PVOID ProcessInformation,
            DWORD ProcessInformationLength,
            PDWORD ReturnLength
        );

        HMODULE hNtdll = GetModuleHandleA("ntdll.dll");
        if (hNtdll) {
            pNtQueryInformationProcess NtQueryInformationProcess =
                (pNtQueryInformationProcess)GetProcAddress(hNtdll, "NtQueryInformationProcess");

            if (NtQueryInformationProcess) {
                DWORD debugPort = 0;
                NTSTATUS status = NtQueryInformationProcess(
                    GetCurrentProcess(),
                    7, // ProcessDebugPort
                    &debugPort,
                    sizeof(debugPort),
                    NULL
                );

                if (status == 0 && debugPort != 0) {
                    return true;
                }
            }
        }
        return false;
    }

    // 4. Verificar parent process (detecta x64dbg)
    inline bool CheckParentProcess() {
        typedef NTSTATUS(NTAPI* pNtQueryInformationProcess)(
            HANDLE ProcessHandle,
            DWORD ProcessInformationClass,
            PVOID ProcessInformation,
            DWORD ProcessInformationLength,
            PDWORD ReturnLength
        );

        // Estrutura customizada para evitar problemas de compatibilidade
        struct PROCESS_BASIC_INFO {
            PVOID Reserved1;
            PVOID PebBaseAddress;
            PVOID Reserved2[2];
            ULONG_PTR UniqueProcessId;
            ULONG_PTR ParentProcessId;
        };

        HMODULE hNtdll = GetModuleHandleA("ntdll.dll");
        if (!hNtdll) return false;

        pNtQueryInformationProcess NtQueryInformationProcess =
            (pNtQueryInformationProcess)GetProcAddress(hNtdll, "NtQueryInformationProcess");

        if (NtQueryInformationProcess) {
            PROCESS_BASIC_INFO pbi = { 0 };
            NTSTATUS status = NtQueryInformationProcess(
                GetCurrentProcess(),
                0, // ProcessBasicInformation
                &pbi,
                sizeof(pbi),
                NULL
            );

            if (status == 0 && pbi.ParentProcessId != 0) {
                // Verificar nome do processo pai
                HANDLE hParent = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, (DWORD)pbi.ParentProcessId);
                if (hParent) {
                    char parentName[MAX_PATH] = { 0 };
                    DWORD size = MAX_PATH;
                    
                    // Usar QueryFullProcessImageNameA (mais compatível)
                    if (QueryFullProcessImageNameA(hParent, 0, parentName, &size)) {
                        // Converter para lowercase
                        for (DWORD i = 0; i < size && parentName[i]; i++) {
                            parentName[i] = (char)tolower((unsigned char)parentName[i]);
                        }
                        
                        // Verificar debuggers conhecidos
                        if (strstr(parentName, "x64dbg") || 
                            strstr(parentName, "x32dbg") ||
                            strstr(parentName, "ollydbg") ||
                            strstr(parentName, "windbg") ||
                            strstr(parentName, "ida") ||
                            strstr(parentName, "devenv")) {
                            CloseHandle(hParent);
                            return true;
                        }
                    }
                    CloseHandle(hParent);
                }
            }
        }
        return false;
    }

    // 5. Verificar DbgBreakPoint (usando intrinsic portável)
    inline bool CheckDebugBreakpoint() {
        __try {
            // Usar __debugbreak() ao invés de __asm (compatível com x64)
            __debugbreak();
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false; // Não há debugger
        }
        return true; // Debugger presente
    }

    // 6. Verificar timing (debuggers são mais lentos)
    inline bool CheckTiming() {
        DWORD start = GetTickCount();
        Sleep(100);
        DWORD end = GetTickCount();
        
        // Se demorou muito mais que 100ms, pode ser debugger
        return (end - start) > 200;
    }

    // 7. Verificar hardware breakpoints
    inline bool CheckHardwareBreakpoints() {
        CONTEXT ctx = { 0 };
        ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
        
        if (GetThreadContext(GetCurrentThread(), &ctx)) {
            if (ctx.Dr0 != 0 || ctx.Dr1 != 0 || ctx.Dr2 != 0 || ctx.Dr3 != 0) {
                return true; // Hardware breakpoint detectado
            }
        }
        return false;
    }

    // 8. Detectar janelas de debugger
    inline bool CheckDebugWindows() {
        HWND hWnd = NULL;
        
        // Lista de janelas de debuggers
        const char* debuggerWindows[] = {
            "OLLYDBG",
            "x64dbg",
            "x32dbg", 
            "WinDbgFrameClass",
            "ID",
            "Immunity Debugger",
            "Rock Debugger",
            "SunnyDbg"
        };

        for (int i = 0; i < sizeof(debuggerWindows) / sizeof(debuggerWindows[0]); i++) {
            hWnd = FindWindowA(debuggerWindows[i], NULL);
            if (hWnd != NULL) {
                return true;
            }
        }
        return false;
    }

    // VERIFICAÇÃO COMPLETA
    inline bool IsDebuggerDetected() {
        // ⚠️ CheckDebugActiveProcess desabilitado temporariamente
        // Causa loop infinito quando chamado múltiplas vezes
        // Use KillIfDebugger_Fast() manualmente se precisar
        
        // if (CheckDebugActiveProcess()) return true;
        
        // Outras verificações (rápidas e sem loop)
        if (IsDebuggerPresentCheck()) return true;
        if (CheckRemoteDebugger()) return true;
        if (CheckDebugPort()) return true;
        if (CheckParentProcess()) return true;
        if (CheckDebugWindows()) return true;
        if (CheckHardwareBreakpoints()) return true;
        // CheckDebugBreakpoint() pode crashar em alguns casos, use com cuidado
        // if (CheckDebugBreakpoint()) return true;
        // CheckTiming() pode dar falso positivo, use com cuidado
        // if (CheckTiming()) return true;
        
        return false;
    }

    // TERMINAR SE DEBUGGER DETECTADO
    inline void KillIfDebugger() {
        if (IsDebuggerDetected()) {
            // Limpar memória antes de sair
            TerminateProcess(GetCurrentProcess(), 0xDEADBEEF);
        }
    }
    
    // VERSÃO STANDALONE - Apenas DebugActiveProcess (MAIS RÁPIDA)
    inline void KillIfDebugger_Fast() {
        if (CheckDebugActiveProcess()) {
            TerminateProcess(GetCurrentProcess(), DBG_DEBUGACTIVEPROCESS);
        }
    }
}

// ==========================================
// NOTAS DE USO:
// ==========================================
// 
// KillIfDebugger() - Verificação COMPLETA (SEM DebugActiveProcess)
//   - IsDebuggerPresent
//   - CheckRemoteDebugger
//   - CheckDebugPort
//   - CheckParentProcess
//   - CheckDebugWindows
//   - CheckHardwareBreakpoints
//   ⚠️ CheckDebugActiveProcess DESABILITADO para evitar loop
//
// KillIfDebugger_Fast() - Apenas DebugActiveProcess
//   - Mais efetiva mas pode causar loop se chamada múltiplas vezes
//   - USE APENAS UMA VEZ no início do programa!
//   - Exemplo: int main() { AntiDebug::KillIfDebugger_Fast(); ... }
//
// ⚠️ IMPORTANTE:
//   - KillIfDebugger_Fast() só deve ser chamada UMA VEZ
//   - Use KillIfDebugger() para verificações frequentes
//   - DebugActiveProcess é MUITO efetivo mas cria processos filhos
//
// ==========================================


