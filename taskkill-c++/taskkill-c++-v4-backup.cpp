#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <atomic>
#include <thread>
#include <vector>
#include <mutex>
#include <string>
#include <map>
#include <set>
#include <winsvc.h>
#include <psapi.h>
#include <shlobj.h>
#include <cstdlib>

#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "winmm.lib")

class OneClickTerminator
{
private:
    std::atomic<bool> m_bRunning;
    std::mutex m_coutMutex;

public:
    OneClickTerminator() : m_bRunning(true) {}

    BOOL EnableAllPrivileges()
    {
        HANDLE hToken;
        if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hToken))
            return FALSE;
        const char *privileges[] = {
            "SeDebugPrivilege", "SeTcbPrivilege", "SeSecurityPrivilege",
            "SeTakeOwnershipPrivilege", "SeLoadDriverPrivilege", "SeSystemEnvironmentPrivilege",
            "SeImpersonatePrivilege", "SeBackupPrivilege", "SeRestorePrivilege",
            "SeShutdownPrivilege", "SeAuditPrivilege", "SeChangeNotifyPrivilege",
            "SeIncreaseBasePriorityPrivilege", "SeAssignPrimaryTokenPrivilege",
            "SeSystemtimePrivilege", "SeCreatePermanentPrivilege", "SeCreateTokenPrivilege",
            "SeManageVolumePrivilege", "SeRemoteShutdownPrivilege", "SeUndockPrivilege",
            "SeSyncAgentPrivilege", "SeEnableDelegationPrivilege", "SeLockMemoryPrivilege",
            "SeInteractiveLogonRight"};

        for (const char *priv : privileges)
        {
            LUID luid;
            if (LookupPrivilegeValueA(NULL, priv, &luid))
            {
                TOKEN_PRIVILEGES tkp = {0};
                tkp.PrivilegeCount = 1;
                tkp.Privileges[0].Luid = luid;
                tkp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
                AdjustTokenPrivileges(hToken, FALSE, &tkp, sizeof(tkp), NULL, NULL);
            }
        }
        CloseHandle(hToken);
        return TRUE;
    }

    BOOL DisableRelatedServices(DWORD pid)
    {
        if (pid == 0 || pid == GetCurrentProcessId())
            return FALSE;

        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
        if (!hProcess)
            return FALSE;

        char szExePath[MAX_PATH] = {0};
        DWORD dwLen = sizeof(szExePath);
        QueryFullProcessImageNameA(hProcess, 0, szExePath, &dwLen);
        CloseHandle(hProcess);

        if (strlen(szExePath) == 0)
            return FALSE;

        SC_HANDLE hSCManager = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
        if (!hSCManager)
            return FALSE;

        BOOL bSuccess = FALSE;
        ENUM_SERVICE_STATUSA *pServices = NULL;
        DWORD cbBufSize = 0, cServices = 0, dwResumeHandle = 0;

        if (!EnumServicesStatusA(hSCManager, SERVICE_WIN32, SERVICE_STATE_ALL, NULL, 0, &cbBufSize, &cServices, &dwResumeHandle))
        {
            if (GetLastError() == ERROR_MORE_DATA)
            {
                pServices = (ENUM_SERVICE_STATUSA *)malloc(cbBufSize);
                dwResumeHandle = 0;
                if (EnumServicesStatusA(hSCManager, SERVICE_WIN32, SERVICE_STATE_ALL, pServices, cbBufSize, &cbBufSize, &cServices, &dwResumeHandle))
                {
                    for (DWORD i = 0; i < cServices; i++)
                    {
                        SC_HANDLE hService = OpenServiceA(hSCManager, pServices[i].lpServiceName, SERVICE_QUERY_STATUS | SERVICE_STOP);
                        if (hService)
                        {
                            SERVICE_STATUS ssStatus = {0};
                            if (QueryServiceStatus(hService, &ssStatus))
                            {
                                if (ssStatus.dwCurrentState == SERVICE_RUNNING)
                                {
                                    ControlService(hService, SERVICE_CONTROL_STOP, &ssStatus);
                                    bSuccess = TRUE;
                                }
                            }
                            CloseServiceHandle(hService);
                        }
                    }
                }
                free(pServices);
            }
        }
        CloseServiceHandle(hSCManager);
        return bSuccess;
    }

    BOOL Method_FileSystemIsolation(DWORD pid)
    {
        if (pid == 0 || pid == GetCurrentProcessId())
            return FALSE;

        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
        if (!hProcess)
            return FALSE;

        char szExePath[MAX_PATH] = {0};
        DWORD dwLen = sizeof(szExePath);
        if (!QueryFullProcessImageNameA(hProcess, 0, szExePath, &dwLen))
        {
            CloseHandle(hProcess);
            return FALSE;
        }
        CloseHandle(hProcess);

        if (SetFileAttributesA(szExePath, FILE_ATTRIBUTE_NORMAL))
        {
            if (DeleteFileA(szExePath))
                return TRUE;

            char szBackupPath[MAX_PATH];
            sprintf_s(szBackupPath, sizeof(szBackupPath), "%s.bak", szExePath);
            if (MoveFileExA(szExePath, szBackupPath, MOVEFILE_REPLACE_EXISTING))
                return TRUE;
        }
        return FALSE;
    }

    BOOL Method_StandardTerminate(DWORD pid)
    {
        if (pid == 0 || pid == GetCurrentProcessId())
            return FALSE;

        DWORD accessLevels[] = {PROCESS_TERMINATE, PROCESS_ALL_ACCESS, PROCESS_TERMINATE | PROCESS_SET_QUOTA};

        for (DWORD access : accessLevels)
        {
            HANDLE hProcess = OpenProcess(access, FALSE, pid);
            if (hProcess)
            {
                if (TerminateProcess(hProcess, 1))
                {
                    CloseHandle(hProcess);
                    return TRUE;
                }
                CloseHandle(hProcess);
            }
        }
        return FALSE;
    }

    BOOL Method_UndocumentedAPI(DWORD pid)
    {
        if (pid == 0 || pid == GetCurrentProcessId())
            return FALSE;

        typedef LONG(NTAPI * pNtTerminateProcess)(HANDLE ProcessHandle, LONG ExitStatus);

        HMODULE hNtdll = GetModuleHandleA("ntdll.dll");
        pNtTerminateProcess NtTerminateProcess = (pNtTerminateProcess)GetProcAddress(hNtdll, "NtTerminateProcess");

        if (!NtTerminateProcess)
            return FALSE;

        HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
        if (!hProcess)
            return FALSE;

        LONG status = NtTerminateProcess(hProcess, 0);
        CloseHandle(hProcess);

        return status >= 0;
    }

    BOOL Method_KillAllThreads(DWORD pid)
    {
        if (pid == 0 || pid == GetCurrentProcessId())
            return FALSE;

        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        BOOL success = FALSE;

        if (hSnapshot != INVALID_HANDLE_VALUE)
        {
            THREADENTRY32 te32;
            te32.dwSize = sizeof(THREADENTRY32);

            if (Thread32First(hSnapshot, &te32))
            {
                do
                {
                    if (te32.th32OwnerProcessID == pid)
                    {
                        HANDLE hThread = OpenThread(THREAD_TERMINATE | THREAD_ALL_ACCESS, FALSE, te32.th32ThreadID);
                        if (hThread)
                        {
                            TerminateThread(hThread, 1);
                            CloseHandle(hThread);
                            success = TRUE;
                        }
                    }
                } while (Thread32Next(hSnapshot, &te32));
            }
            CloseHandle(hSnapshot);
        }
        return success;
    }

    BOOL Method_WMIKill(DWORD pid)
    {
        if (pid == 0 || pid == GetCurrentProcessId())
            return FALSE;

        char cmdLine[512];
        sprintf_s(cmdLine, sizeof(cmdLine), "wmic process where processid=%lu delete /nointeractive", pid);
        int result = system(cmdLine);
        return result == 0;
    }

    DWORD GetActiveWindowProcessId()
    {
        HWND hForeground = GetForegroundWindow();
        if (!hForeground)
            return 0;
        DWORD pid = 0;
        GetWindowThreadProcessId(hForeground, &pid);
        return pid;
    }

    DWORD GetMouseWindowProcessId()
    {
        POINT pt;
        if (!GetCursorPos(&pt))
            return 0;
        HWND hWnd = WindowFromPoint(pt);
        if (!hWnd)
            return 0;
        hWnd = GetAncestor(hWnd, GA_ROOT);
        DWORD pid = 0;
        GetWindowThreadProcessId(hWnd, &pid);
        return pid;
    }

    // 快速杀死模式
    BOOL QuickKill(DWORD pid)
    {
        if (pid == 0 || pid == GetCurrentProcessId())
            return FALSE;

        std::cout << "\n[QUICK MODE] Terminating PID " << pid << "..." << std::endl;

        if (Method_StandardTerminate(pid))
        {
            std::cout << "[✓] Successfully terminated" << std::endl;
            return TRUE;
        }
        if (Method_UndocumentedAPI(pid))
        {
            std::cout << "[✓] Terminated via NT API" << std::endl;
            return TRUE;
        }
        if (Method_KillAllThreads(pid))
        {
            std::cout << "[✓] Terminated via thread kill" << std::endl;
            return TRUE;
        }

        std::cout << "[✗] Failed - try Full Attack mode" << std::endl;
        return FALSE;
    }

    // 完整攻击模式
    BOOL FullAttack(DWORD pid)
    {
        if (pid == 0 || pid == GetCurrentProcessId())
            return FALSE;

        std::cout << "\n================================" << std::endl;
        std::cout << "FULL ATTACK MODE - PID: " << pid << std::endl;
        std::cout << "================================\n"
                  << std::endl;

        std::cout << "[PHASE 0] Disabling services..." << std::endl;
        DisableRelatedServices(pid);
        Sleep(100);

        std::cout << "[PHASE 0] File system isolation..." << std::endl;
        Method_FileSystemIsolation(pid);
        Sleep(100);

        std::cout << "[PHASE 0] WMI kill..." << std::endl;
        Method_WMIKill(pid);
        Sleep(200);

        std::cout << "[MAIN] Aggressive termination starting...\n"
                  << std::endl;

        std::atomic<int> successCount{0};

        for (int round = 0; round < 3; round++)
        {
            std::cout << "--- Round " << (round + 1) << "/3 ---" << std::endl;

            if (Method_StandardTerminate(pid))
            {
                successCount++;
                std::cout << "[✓] Standard Terminate" << std::endl;
            }
            if (Method_UndocumentedAPI(pid))
            {
                successCount++;
                std::cout << "[✓] NT API Terminate" << std::endl;
            }
            if (Method_KillAllThreads(pid))
            {
                successCount++;
                std::cout << "[✓] Kill All Threads" << std::endl;
            }
            if (Method_WMIKill(pid))
            {
                successCount++;
                std::cout << "[✓] WMI Kill" << std::endl;
            }

            if (successCount > 1)
            {
                std::cout << "\n[SUCCESS] Process terminated!\n"
                          << std::endl;
                return TRUE;
            }

            Sleep(300);
        }

        std::cout << "\n[COMPLETE] Attack finished\n"
                  << std::endl;
        return FALSE;
    }

    void ShowMenu()
    {
        system("cls");
        std::cout << "\n╔═══════════════════════════════════════╗" << std::endl;
        std::cout << "║  ProcessTerminator v4.0 ENHANCED      ║" << std::endl;
        std::cout << "╚═══════════════════════════════════════╝\n"
                  << std::endl;

        std::cout << "[1] Hotkey Mode (F12/F11 - Recommended)" << std::endl;
        std::cout << "[2] Quick Kill Mode" << std::endl;
        std::cout << "[3] Full Attack Mode" << std::endl;
        std::cout << "[4] Direct PID Input" << std::endl;
        std::cout << "[5] List Processes" << std::endl;
        std::cout << "[0] Exit\n"
                  << std::endl;
    }

    void ListProcesses()
    {
        std::cout << "\n===== Running Processes =====\n"
                  << std::endl;

        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnapshot == INVALID_HANDLE_VALUE)
            return;

        PROCESSENTRY32 pe32 = {0};
        pe32.dwSize = sizeof(PROCESSENTRY32);

        std::cout << "PID\t| Process Name" << std::endl;
        std::cout << "--------+------------------------------" << std::endl;

        if (Process32First(hSnapshot, &pe32))
        {
            do
            {
                if (pe32.th32ProcessID > 100)
                {
                    printf("%lu\t| %s\n", pe32.th32ProcessID, pe32.szExeFile);
                }
            } while (Process32Next(hSnapshot, &pe32));
        }

        CloseHandle(hSnapshot);
        std::cout << "\n==============================\n"
                  << std::endl;
    }

    void HotkeyMode()
    {
        system("cls");
        std::cout << "\n========== HOTKEY MODE ACTIVE ==========" << std::endl;
        std::cout << "F12 - Quick kill active window" << std::endl;
        std::cout << "F11 - Quick kill under cursor" << std::endl;
        std::cout << "SHIFT+F12 - Full attack on active window" << std::endl;
        std::cout << "ESC - Exit to menu" << std::endl;
        std::cout << "========================================\n"
                  << std::endl;

        while (m_bRunning)
        {
            if (GetAsyncKeyState(VK_F12) & 0x8000)
            {
                if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
                {
                    DWORD pid = GetActiveWindowProcessId();
                    if (pid > 0)
                    {
                        std::cout << "\n[SHIFT+F12] Full attack on PID " << pid << std::endl;
                        FullAttack(pid);
                    }
                }
                else
                {
                    DWORD pid = GetActiveWindowProcessId();
                    if (pid > 0)
                    {
                        std::cout << "\n[F12] Quick kill PID " << pid << std::endl;
                        QuickKill(pid);
                    }
                }
                Sleep(800);
            }

            if (GetAsyncKeyState(VK_F11) & 0x8000)
            {
                DWORD pid = GetMouseWindowProcessId();
                if (pid > 0)
                {
                    std::cout << "\n[F11] Quick kill PID " << pid << std::endl;
                    QuickKill(pid);
                }
                Sleep(800);
            }

            if (GetAsyncKeyState(VK_ESCAPE) & 0x8000)
            {
                std::cout << "\n[ESC] Exiting hotkey mode...\n"
                          << std::endl;
                Sleep(500);
                return;
            }

            Sleep(50);
        }
    }

    void InteractiveMode()
    {
        while (m_bRunning)
        {
            ShowMenu();
            std::cout << "Choose [0-5]: ";

            int choice;
            std::cin >> choice;

            switch (choice)
            {
            case 1:
                HotkeyMode();
                break;
            case 2:
            {
                std::cout << "\nEnter PID (0=active window): ";
                DWORD pid;
                std::cin >> pid;
                if (pid == 0)
                    pid = GetActiveWindowProcessId();
                if (pid > 0)
                    QuickKill(pid);
                std::cout << "\nPress Enter...";
                std::cin.ignore();
                std::cin.get();
                break;
            }
            case 3:
            {
                std::cout << "\nEnter PID (0=active window): ";
                DWORD pid;
                std::cin >> pid;
                if (pid == 0)
                    pid = GetActiveWindowProcessId();
                if (pid > 0)
                    FullAttack(pid);
                std::cout << "\nPress Enter...";
                std::cin.ignore();
                std::cin.get();
                break;
            }
            case 4:
            {
                std::cout << "\nEnter target PID: ";
                DWORD pid;
                std::cin >> pid;
                std::cout << "[1] Quick Kill  [2] Full Attack: ";
                int m;
                std::cin >> m;
                if (m == 1)
                    QuickKill(pid);
                else
                    FullAttack(pid);
                std::cout << "\nPress Enter...";
                std::cin.ignore();
                std::cin.get();
                break;
            }
            case 5:
                ListProcesses();
                std::cout << "Press Enter...";
                std::cin.ignore();
                std::cin.get();
                break;
            case 0:
                return;
            default:
                std::cout << "Invalid!" << std::endl;
                Sleep(1000);
            }
        }
    }

    void Run(int cmdMode = 0, DWORD cmdPid = 0)
    {
        if (!EnableAllPrivileges())
            std::cout << "WARNING: Could not enable all privileges\n"
                      << std::endl;

        BOOL isAdmin = FALSE;
        HANDLE hToken = NULL;
        if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken))
        {
            TOKEN_ELEVATION elevation;
            DWORD dwSize;
            if (GetTokenInformation(hToken, TokenElevation, &elevation, sizeof(elevation), &dwSize))
                isAdmin = elevation.TokenIsElevated;
            CloseHandle(hToken);
        }

        if (!isAdmin)
        {
            std::cout << "⚠️  WARNING: Must run as Administrator!\n"
                      << std::endl;
            system("pause");
        }

        // 命令行模式
        if (cmdPid > 0)
        {
            if (cmdMode == 1)
            {
                std::cout << "Quick Kill Mode: PID " << cmdPid << std::endl;
                QuickKill(cmdPid);
            }
            else if (cmdMode == 2)
            {
                std::cout << "Full Attack Mode: PID " << cmdPid << std::endl;
                FullAttack(cmdPid);
            }
            else
            {
                std::cout << "Default: Quick Kill Mode: PID " << cmdPid << std::endl;
                QuickKill(cmdPid);
            }
        }
        else if (cmdMode == 3)
        {
            HotkeyMode();
        }
        else
        {
            // 交互模式
            InteractiveMode();
        }
    }
};

int main(int argc, char *argv[])
{
    try
    {
        OneClickTerminator terminator;

        if (argc > 1)
        {
            DWORD pid = atoi(argv[1]);
            int mode = 0;
            if (argc > 2)
                mode = atoi(argv[2]);

            terminator.Run(mode, pid);
        }
        else
        {
            terminator.Run();
        }
    }
    catch (const std::exception &e)
    {
        std::cerr << "Exception: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cerr << "Unknown error!" << std::endl;
    }
    return 0;
}
