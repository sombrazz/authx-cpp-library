#pragma once
// integrity_worker.cpp
// Compilar: cl /std:c++17 integrity_worker.cpp /link kernel32.lib

#include <windows.h>
#include <iostream>
#include <string>
#include <tuple>
#include <memory>
#include <atomic>

// -------- check_section_integrity (adaptada, sem depend�ncias externas) --------
static std::tuple<std::uintptr_t, HANDLE, HANDLE> map_file_for_module(HMODULE hmodule)
{
    wchar_t filename[MAX_PATH];
    DWORD size = MAX_PATH;
    if (!QueryFullProcessImageName(GetCurrentProcess(), 0, filename, &size)) {
        return { 0ull, nullptr, nullptr };
    }

    HANDLE file_handle = CreateFileW(filename, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (!file_handle || file_handle == INVALID_HANDLE_VALUE) {
        return { 0ull, nullptr, nullptr };
    }

    HANDLE file_mapping = CreateFileMappingW(file_handle, nullptr, PAGE_READONLY, 0, 0, nullptr);
    if (!file_mapping || file_mapping == INVALID_HANDLE_VALUE) {
        CloseHandle(file_handle);
        return { 0ull, nullptr, nullptr };
    }

    LPVOID view = MapViewOfFile(file_mapping, FILE_MAP_READ, 0, 0, 0);
    if (!view) {
        CloseHandle(file_mapping);
        CloseHandle(file_handle);
        return { 0ull, nullptr, nullptr };
    }

    return { reinterpret_cast<std::uintptr_t>(view), file_handle, file_mapping };
}

auto check_section_integrity(const char* section_name, bool fix = false) -> bool
{
    const auto hmodule = GetModuleHandle(nullptr);
    if (!hmodule) return true;

    const auto base_0 = reinterpret_cast<std::uintptr_t>(hmodule);
    if (!base_0) return true;

    const auto dos_0 = reinterpret_cast<IMAGE_DOS_HEADER*>(base_0);
    if (dos_0->e_magic != IMAGE_DOS_SIGNATURE) return true;

    const auto nt_0 = reinterpret_cast<IMAGE_NT_HEADERS*>(base_0 + dos_0->e_lfanew);
    if (nt_0->Signature != IMAGE_NT_SIGNATURE) return true;

    IMAGE_SECTION_HEADER* section_0 = IMAGE_FIRST_SECTION(nt_0);

    const auto [base_1, file_handle, file_mapping] = map_file_for_module(hmodule);
    if (!base_1 || !file_handle || !file_mapping) return true;

    const auto dos_1 = reinterpret_cast<IMAGE_DOS_HEADER*>(base_1);
    if (dos_1->e_magic != IMAGE_DOS_SIGNATURE) {
        UnmapViewOfFile(reinterpret_cast<void*>(base_1));
        CloseHandle(file_mapping);
        CloseHandle(file_handle);
        return true;
    }

    const auto nt_1 = reinterpret_cast<IMAGE_NT_HEADERS*>(base_1 + dos_1->e_lfanew);
    if (nt_1->Signature != IMAGE_NT_SIGNATURE ||
        nt_1->FileHeader.TimeDateStamp != nt_0->FileHeader.TimeDateStamp ||
        nt_1->FileHeader.NumberOfSections != nt_0->FileHeader.NumberOfSections)
    {
        UnmapViewOfFile(reinterpret_cast<void*>(base_1));
        CloseHandle(file_mapping);
        CloseHandle(file_handle);
        return true;
    }

    IMAGE_SECTION_HEADER* section_1 = IMAGE_FIRST_SECTION(nt_1);

    bool patched = false;
    for (auto i = 0; i < nt_1->FileHeader.NumberOfSections; ++i, ++section_0, ++section_1)
    {
        // comparar nomes (section_0->Name n�o � terminada com '\0' necessariamente)
        if (strncmp(reinterpret_cast<char*>(section_0->Name), section_name, IMAGE_SIZEOF_SHORT_NAME) != 0)
            continue;

        // s� checar se se��o execut�vel
        if (!(section_0->Characteristics & IMAGE_SCN_MEM_EXECUTE))
            continue;

        const auto rawSize = section_0->SizeOfRawData;
        const auto rawPtrFile = section_1->PointerToRawData;
        const auto virtualAddress = section_0->VirtualAddress;
        for (size_t j = 0; j < rawSize; ++j)
        {
            BYTE file_byte = *reinterpret_cast<BYTE*>(base_1 + rawPtrFile + j);
            BYTE mem_byte = *reinterpret_cast<BYTE*>(base_0 + virtualAddress + j);

            if (mem_byte == file_byte) continue;

            if (fix)
            {
                DWORD old_protect = 0;
                VirtualProtect(reinterpret_cast<LPVOID>(base_0 + virtualAddress + j), 1, PAGE_EXECUTE_READWRITE, &old_protect);
                *reinterpret_cast<BYTE*>(base_0 + virtualAddress + j) = file_byte;
                VirtualProtect(reinterpret_cast<LPVOID>(base_0 + virtualAddress + j), 1, old_protect, &old_protect);
            }

            patched = true;
        }

        break; // achou a section e processou � sai
    }

    UnmapViewOfFile(reinterpret_cast<void*>(base_1));
    CloseHandle(file_mapping);
    CloseHandle(file_handle);

    return patched;
}

// -------- Thread-pool based integrity worker ---------------------------------

struct IntegrityContext {
    std::string section;
    unsigned int interval_ms;
    std::atomic<bool> stop; // sinal para terminar
    IntegrityContext(const std::string& s, unsigned int interval) : section(s), interval_ms(interval), stop(false) {}
};

struct IntegrityWorker {
    PTP_WORK work;
    PTP_POOL pool;
    TP_CALLBACK_ENVIRON env;
    std::shared_ptr<IntegrityContext> ctx;
};

// callback que ser� executado pelo threadpool
VOID CALLBACK integrity_worker_callback(PTP_CALLBACK_INSTANCE /*inst*/, PVOID Context, PTP_WORK /*work*/)
{
    std::shared_ptr<IntegrityContext>* sptr = reinterpret_cast<std::shared_ptr<IntegrityContext>*>(Context);
    if (!sptr || !(*sptr)) return;
    std::shared_ptr<IntegrityContext> ctx = *sptr;

    // loop de checagem � o thread pool vai executar esta fun��o numa thread do pool.
    while (!ctx->stop.load(std::memory_order_relaxed))
    {
        bool tampered = check_section_integrity(ctx->section.c_str(), false);
        if (tampered)
        {
            // ADULTERAÇÃO DETECTADA!
            //OutputDebugStringA("[ANTI-TAMPERING] Section tampered! Terminating...\n");
            
            MessageBoxA(NULL, 
                skCrypt(".text section adultered"),
                skCrypt(".text section adultered"),
                MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);
            
            TerminateProcess(GetCurrentProcess(), 0xDEADC0DE);
        }

        Sleep(ctx->interval_ms);
    }
}

// inicia o worker e devolve ponteiro para IntegrityWorker (que tu deve liberar com stop_integrity_worker)
IntegrityWorker* start_integrity_worker(const std::string& section_name, unsigned int interval_ms = 1000)
{
    // criar pool e ambiente
    PTP_POOL pool = CreateThreadpool(nullptr);
    if (!pool) return nullptr;

    TP_CALLBACK_ENVIRON* env = new TP_CALLBACK_ENVIRON;
    InitializeThreadpoolEnvironment(env);
    // escolhe limites de thread adequados
    SetThreadpoolThreadMaximum(pool, 4);
    SetThreadpoolThreadMinimum(pool, 1);
    SetThreadpoolCallbackPool(env, pool);

    // criar contexto preservado em heap (armazenamos ponteiro para shared_ptr para passarmos ao callback)
    auto ctx = std::make_shared<IntegrityContext>(section_name, interval_ms);
    auto sptr = new std::shared_ptr<IntegrityContext>(ctx);

    // criar trabalho
    PTP_WORK work = CreateThreadpoolWork(integrity_worker_callback, sptr, env);
    if (!work) {
        delete sptr;
        DestroyThreadpoolEnvironment(env);
        delete env;
        CloseThreadpool(pool);
        return nullptr;
    }

    // preparar wrapper para retorno, contendo tudo necess�rio para cleanup
    IntegrityWorker* w = new IntegrityWorker();
    w->work = work;
    w->pool = pool;
    w->env = *env; // copy the environment structure (valid while env exists)
    w->ctx = ctx;

    // guardamos env pointer on heap to be freed at stop; but copied env already in w->env;
    delete env;

    // submeter trabalho (a callback far� um loop at� ctx->stop == true)
    SubmitThreadpoolWork(work);

    return w;
}

// para o worker e limpa recursos
void stop_integrity_worker(IntegrityWorker* w)
{
    if (!w) return;

    // sinaliza parada
    if (w->ctx) w->ctx->stop.store(true, std::memory_order_relaxed);

    // espera a callback terminar (se ela j� estiver rodando, aguarda)
    if (w->work) {
        WaitForThreadpoolWorkCallbacks(w->work, TRUE);
        CloseThreadpoolWork(w->work);
    }

    // fechar pool e ambiente
    // OBS: como copiamos env localmente em w->env, precisamos apenas destruir o pool.
    if (w->pool) CloseThreadpool(w->pool);

    // liberar wrapper
    delete w;
}