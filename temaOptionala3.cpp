#include <windows.h>
#include <fstream>

#pragma comment(lib, "advapi32.lib")

namespace HelloService {

    constexpr LPCWSTR SERVICE_NAME = L"HelloWorldService";

    SERVICE_STATUS          g_Status{};
    SERVICE_STATUS_HANDLE   g_StatusHandle = nullptr;
    HANDLE                  g_StopEvent = nullptr;

    // -------------------------------------------------------
    // Scrie in Event Viewer
    // -------------------------------------------------------
    void WriteEventLog(LPCWSTR message) {
        HANDLE h = RegisterEventSourceW(nullptr, SERVICE_NAME);
        if (!h) return;

        LPCWSTR msgs[] = { message };
        ReportEventW(h, EVENTLOG_INFORMATION_TYPE, 0, 1,
                     nullptr, 1, 0, msgs, nullptr);
        DeregisterEventSource(h);
    }

    // -------------------------------------------------------
    // Scrie in fisier (backup vizual, util pentru demonstratie)
    // -------------------------------------------------------
    void WriteFileLog(const char* message) {
        std::ofstream log("C:\\hello_service.txt", std::ios_base::app);
        if (log.is_open())
            log << message << std::endl;
    }

    // -------------------------------------------------------
    // Helper pentru a seta starea serviciului
    // -------------------------------------------------------
    void SetStatus(DWORD state, DWORD error = NO_ERROR, DWORD hint = 0) {
        g_Status.dwCurrentState    = state;
        g_Status.dwWin32ExitCode   = error;
        g_Status.dwWaitHint        = hint;
        g_Status.dwControlsAccepted =
            (state == SERVICE_RUNNING) ? SERVICE_ACCEPT_STOP : 0;
        SetServiceStatus(g_StatusHandle, &g_Status);
    }

    // -------------------------------------------------------
    // Elibereaza resursele
    // -------------------------------------------------------
    void Cleanup() {
        if (g_StopEvent != nullptr) {
            CloseHandle(g_StopEvent);
            g_StopEvent = nullptr;
        }
    }

    // -------------------------------------------------------
    // Handler pentru comenzi (ex: sc stop)
    // -------------------------------------------------------
    void WINAPI ControlHandler(DWORD code) {
        if (code != SERVICE_CONTROL_STOP) return;
        if (g_Status.dwCurrentState != SERVICE_RUNNING) return;

        SetStatus(SERVICE_STOP_PENDING, NO_ERROR, 3000);
        WriteEventLog(L"HelloWorldService se opreste...");
        WriteFileLog("HelloWorldService se opreste...");

        if (g_StopEvent != nullptr)
            SetEvent(g_StopEvent);
    }

    // -------------------------------------------------------
    // Punctul de intrare al serviciului
    // -------------------------------------------------------
    void WINAPI ServiceMain(DWORD argc, LPWSTR* argv) {
        g_StatusHandle = RegisterServiceCtrlHandlerW(SERVICE_NAME, ControlHandler);
        if (!g_StatusHandle) return;

        g_Status.dwServiceType             = SERVICE_WIN32_OWN_PROCESS;
        g_Status.dwServiceSpecificExitCode = 0;
        g_Status.dwCheckPoint              = 0;

        // Anuntam ca serviciul porneste
        SetStatus(SERVICE_START_PENDING, NO_ERROR, 3000);

        // Cream evenimentul de stop
        g_StopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!g_StopEvent) {
            SetStatus(SERVICE_STOPPED, GetLastError());
            return;
        }

        // *** HELLO WORLD la initializare ***
        WriteEventLog(L"Hello World!");
        WriteFileLog("Hello World! Serviciul a fost initializat.");

        // Anuntam ca serviciul ruleaza
        SetStatus(SERVICE_RUNNING);

        // Asteptam comanda de stop
        WaitForSingleObject(g_StopEvent, INFINITE);

        Cleanup();
        SetStatus(SERVICE_STOPPED);
    }

} // namespace HelloService

// -------------------------------------------------------
// Entry point
// -------------------------------------------------------
int wmain() {
    SERVICE_TABLE_ENTRYW table[] = {
        { const_cast<LPWSTR>(HelloService::SERVICE_NAME), HelloService::ServiceMain },
        { nullptr, nullptr }
    };

    if (!StartServiceCtrlDispatcherW(table)) {
        HelloService::WriteFileLog("Eroare: Programul trebuie pornit ca serviciu.");
    }

    return 0;
}