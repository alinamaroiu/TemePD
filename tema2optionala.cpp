#include <windows.h>
#include <initguid.h>
#include <devpkey.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <iostream>
#include <vector>
#include <string>

#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "cfgmgr32.lib")

void DisplayProperty(HDEVINFO set, PSP_DEVINFO_DATA data, const DEVPROPKEY* key, const wchar_t* label) {
    DEVPROPTYPE type;
    DWORD size = 0;

    SetupDiGetDevicePropertyW(set, data, key, &type, nullptr, 0, &size, 0);
    if (size > 0) {
        std::vector<BYTE> buffer(size);
        if (SetupDiGetDevicePropertyW(set, data, key, &type, buffer.data(), size, nullptr, 0)) {
            if (type == DEVPROP_TYPE_STRING) {
                std::wcout << label << L": " << reinterpret_cast<wchar_t*>(buffer.data()) << std::endl;
            }
            else if (type == DEVPROP_TYPE_STRING_LIST) {
                std::wcout << label << L":" << std::endl;
                wchar_t* p = reinterpret_cast<wchar_t*>(buffer.data());
                while (*p != L'\0') {
                    std::wcout << L"   - " << p << std::endl;
                    p += wcslen(p) + 1;
                }
            }
        }
    }
}

int main() {
    HDEVINFO hDevInfo = SetupDiGetClassDevsW(NULL, NULL, NULL, DIGCF_ALLCLASSES | DIGCF_PRESENT);
    if (hDevInfo == INVALID_HANDLE_VALUE) return 1;

    SP_DEVINFO_DATA devData;
    devData.cbSize = sizeof(SP_DEVINFO_DATA);
    DWORD index = 0;
    DWORD count = 0;

    std::wcout << L"=== Listare Metaparametri Dispozitive Conectate ===\n\n";

    while (SetupDiEnumDeviceInfo(hDevInfo, index++, &devData)) {
        UINT32 caps = 0;
        DEVPROPTYPE propType;
        DWORD reqSize = 0;

        
        if (SetupDiGetDevicePropertyW(hDevInfo, &devData, &DEVPKEY_Device_Capabilities, &propType, (PBYTE)&caps, sizeof(caps), &reqSize, 0)) {
            if (!(caps & CM_DEVCAP_REMOVABLE)) continue;
        } else {
            continue;
        }

        wchar_t enumName[MAX_PATH] = L"Unknown";
        SetupDiGetDevicePropertyW(hDevInfo, &devData, &DEVPKEY_Device_EnumeratorName, &propType, (PBYTE)enumName, sizeof(enumName), &reqSize, 0);

        if (wcscmp(enumName, L"SWD") == 0 || wcscmp(enumName, L"ROOT") == 0) continue;

        count++;
        std::wcout << L"Dispozitiv #" << count << L" [Bus: " << enumName << L"]" << std::endl;

        DisplayProperty(hDevInfo, &devData, &DEVPKEY_Device_DeviceDesc, L" Descriere");
        DisplayProperty(hDevInfo, &devData, &DEVPKEY_Device_Manufacturer, L" Producator");
        DisplayProperty(hDevInfo, &devData, &DEVPKEY_Device_HardwareIds, L" Hardware IDs");
        DisplayProperty(hDevInfo, &devData, &DEVPKEY_Device_InstanceId, L" Instance ID");

        ULONG status, problem;
        if (CM_Get_DevNode_Status(&status, &problem, devData.DevInst, 0) == CR_SUCCESS) {
            std::wcout << L" Status Flags: " << std::hex << status << L" | Problem Code: " << std::dec << problem << std::endl;
        }

        std::wcout << L"---------------------------------------------------\n";
    }

    SetupDiDestroyDeviceInfoList(hDevInfo);
    std::wcout << L"\nTotal periferice detectate: " << count << std::endl;

    return 0;
}