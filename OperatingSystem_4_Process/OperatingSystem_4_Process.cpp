// ЛАБОРАТОРНАЯ РАБОТА № 4
// Тема: Процессы
// Цель: Получение практических навыков при использовании Win32 API для исследования процессов

#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <iomanip>
#include <string>

using namespace std;

void GetModuleInfo(HMODULE hModule, const char* szModuleName,
    char* outFullPath, HMODULE* outHandle)
{
    if (hModule != NULL)
    {
        GetModuleFileNameA(hModule, outFullPath, MAX_PATH);
        cout << "По дескриптору " << hModule << " получено имя: " << outFullPath << endl;
    }

    if (szModuleName != NULL && strlen(szModuleName) > 0)
    {
        *outHandle = GetModuleHandleA(szModuleName);
        if (*outHandle != NULL)
        {
            GetModuleFileNameA(*outHandle, outFullPath, MAX_PATH);
            cout << "По имени " << szModuleName << " получен дескриптор: " << *outHandle
                << ", полный путь: " << outFullPath << endl;
        }
        else
        {
            cout << "Модуль " << szModuleName << " не найден" << endl;
        }
    }
}

void PrintProcessInfo(const PROCESSENTRY32& pe)
{
    cout << "  [ПРОЦЕСС]" << endl;
    cout << "    Имя: " << pe.szExeFile << endl;
    cout << "    ID процесса: " << pe.th32ProcessID << endl;
    cout << "    ID родителя: " << pe.th32ParentProcessID << endl;
    cout << "    Приоритет: " << pe.pcPriClassBase << endl;
    cout << "    Кол-во потоков: " << pe.cntThreads << endl;
}

void PrintThreadInfo(const THREADENTRY32& te)
{
    cout << "[поток]" 
        << " ID потока: " << te.th32ThreadID 
        << "; Приоритет: " << te.tpBasePri << endl;
}

void PrintModuleInfo(const MODULEENTRY32& me)
{
    cout << "   [модуль]"  
        << " Имя: " << me.szModule
        << "; Путь: " << me.szExePath 
        << "; Базовый адрес: 0x" << hex << (DWORD_PTR)me.modBaseAddr << dec  
        << "; Размер: " << me.modBaseSize << " байт" << endl;
}
void EnumerateAllProcessesThreadsModules()
{

    cout << "Перечисление потоков модулей и процессов" << endl;
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE)
    {
        cout << "Ошибка создания снимка процессов: " << GetLastError() << endl;
        return;
    }

    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(PROCESSENTRY32);
    if (!Process32First(hSnapshot, &pe))
    {
        cout << "Ошибка получения первого процесса" << endl;
        CloseHandle(hSnapshot);
        return;
    }
    do
    {
        PrintProcessInfo(pe);
        HANDLE hThreadSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, pe.th32ProcessID);
        if (hThreadSnapshot != INVALID_HANDLE_VALUE)
        {
            THREADENTRY32 te;
            te.dwSize = sizeof(THREADENTRY32);

            if (Thread32First(hThreadSnapshot, &te))
            {
                do
                {
                    if (te.th32OwnerProcessID == pe.th32ProcessID)
                    {
                        PrintThreadInfo(te);
                    }
                } while (Thread32Next(hThreadSnapshot, &te));
            }
            CloseHandle(hThreadSnapshot);
        }

        HANDLE hModuleSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, pe.th32ProcessID);
        if (hModuleSnapshot != INVALID_HANDLE_VALUE)
        {
            MODULEENTRY32 me;
            me.dwSize = sizeof(MODULEENTRY32);

            if (Module32First(hModuleSnapshot, &me))
            {
                do
                {
                    PrintModuleInfo(me);
                } while (Module32Next(hModuleSnapshot, &me));
            }
            CloseHandle(hModuleSnapshot);
        }

        cout << "  " << string(50, '-') << endl;

    } while (Process32Next(hSnapshot, &pe));

    CloseHandle(hSnapshot);
}

int main()
{
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);


    DWORD dwProcessId = GetCurrentProcessId();
    cout << "1. Идентификатор текущего процесса (GetCurrentProcessId): " << dwProcessId << endl;

    HANDLE hPseudoHandle = GetCurrentProcess();
    cout << "2. Псевдодескриптор текущего процесса (GetCurrentProcess): " << hPseudoHandle << endl;

    HANDLE hRealHandle = NULL;
    BOOL bSuccess = DuplicateHandle(
        GetCurrentProcess(),     // исходный процесс
        hPseudoHandle,           // исходный дескриптор (псевдодескриптор)
        GetCurrentProcess(),     // целевой процесс (текущий)
        &hRealHandle,            // результирующий дескриптор
        0,                       // права доступа (0 - использовать стандартные)
        FALSE,                   // наследование запрещено
        DUPLICATE_SAME_ACCESS    // те же права доступа
    );

    if (bSuccess)
        cout << "3. Настоящий дескриптор через DuplicateHandle: " << hRealHandle << endl;
    else
        cout << "3. Ошибка DuplicateHandle: " << GetLastError() << endl;

    HANDLE hOpenHandle = OpenProcess(PROCESS_ALL_ACCESS, FALSE, dwProcessId);
    if (hOpenHandle != NULL)
        cout << "4. Дескриптор через OpenProcess: " << hOpenHandle << endl;
    else
        cout << "4. Ошибка OpenProcess: " << GetLastError() << endl;

    if (hRealHandle != NULL)
    {
        CloseHandle(hRealHandle);
        cout << "5. Дескриптор от DuplicateHandle закрыт" << endl;
    }

    if (hOpenHandle != NULL)
    {
        CloseHandle(hOpenHandle);
        cout << "6. Дескриптор от OpenProcess закрыт" << endl;
    }



    char fullPath[MAX_PATH];
    HMODULE hMyModule = GetModuleHandleA(NULL);     
    cout << "\nДля текущей программы:" << endl;
    GetModuleInfo(hMyModule, NULL, fullPath, NULL);

    //  kernel32.dll
    HMODULE hKernel32 = NULL;
    cout << "\nДля библиотеки kernel32.dll:" << endl;
    GetModuleInfo(NULL, "kernel32.dll", fullPath, &hKernel32);

    EnumerateAllProcessesThreadsModules();

    return 0;
}
