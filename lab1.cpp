#include <windows.h>
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>

std::wstring GetTypeName(DWORD dwType) {
    switch (dwType) {
        case REG_SZ:        return L"REG_SZ";
        case REG_EXPAND_SZ: return L"REG_EXPAND_SZ";
        case REG_BINARY:    return L"REG_BINARY";
        case REG_DWORD:     return L"REG_DWORD";
        case REG_QWORD:     return L"REG_QWORD";
        case REG_MULTI_SZ:  return L"REG_MULTI_SZ";
        default:            return L"UNKNOWN";
    }
}

void PrintValue(DWORD dwType, const std::vector<BYTE>& data) {
    switch (dwType) {
        case REG_SZ:
        case REG_EXPAND_SZ: {
            std::wcout << L"\"" << reinterpret_cast<const wchar_t*>(data.data()) << L"\"";
            break;
        }
        case REG_DWORD: {
            DWORD val = *reinterpret_cast<const DWORD*>(data.data());
            std::wcout << val << L" (0x" << std::hex << std::uppercase << val << std::dec << L")";
            break;
        }
        case REG_QWORD: {
            ULONGLONG val = *reinterpret_cast<const ULONGLONG*>(data.data());
            std::wcout << val;
            break;
        }
        case REG_BINARY: {
            std::wcout << L"[ ";
            for (size_t i = 0; i < data.size(); i++) {
                std::wcout << std::hex << std::uppercase
                           << std::setw(2) << std::setfill(L'0')
                           << (int)data[i] << L" ";
            }
            std::wcout << std::dec << L"]";
            break;
        }
        case REG_MULTI_SZ: {
            const wchar_t* p = reinterpret_cast<const wchar_t*>(data.data());
            std::wcout << L"[ ";
            while (p && *p) {
                std::wcout << L"\"" << p << L"\" ";
                p += wcslen(p) + 1;
            }
            std::wcout << L"]";
            break;
        }
        default:
            std::wcout << L"(date binare, " << data.size() << L" bytes)";
            break;
    }
}

void ListRegistryValues(HKEY hRootKey, LPCWSTR subKeyPath) {
    HKEY hKey;

    LONG status = RegOpenKeyExW(hRootKey, subKeyPath, 0, KEY_READ, &hKey);
    if (status != ERROR_SUCCESS) {
        if (status == ERROR_ACCESS_DENIED)
            std::wcerr << L"[EROARE] Acces refuzat! Ruleaza ca Administrator.\n";
        else
            std::wcerr << L"[EROARE] Nu s-a putut deschide cheia. Cod: " << status << L"\n";
        return;
    }

    DWORD dwValCount      = 0;
    DWORD dwMaxNameLen    = 0;
    DWORD dwMaxDataLen    = 0;

    RegQueryInfoKeyW(hKey, NULL, NULL, NULL, NULL, NULL, NULL,
                     &dwValCount, &dwMaxNameLen, &dwMaxDataLen, NULL, NULL);

    std::wcout << L"\n";
    std::wcout << L"==========================================================\n";
    std::wcout << L"  Subcheie : " << subKeyPath << L"\n";
    std::wcout << L"  Valori   : " << dwValCount << L"\n";
    std::wcout << L"==========================================================\n";
    std::wcout << std::left
               << std::setw(4)  << L"Nr."
               << std::setw(35) << L"Nume"
               << std::setw(16) << L"Tip"
               << L"Date\n";
    std::wcout << L"----------------------------------------------------------\n";

    if (dwValCount == 0) {
        std::wcout << L"  (Nicio valoare gasita)\n";
        RegCloseKey(hKey);
        return;
    }

    dwMaxNameLen++;          // pentru null terminator
    dwMaxDataLen += 2;       // pentru null terminator wide string

    std::vector<wchar_t> nameBuf(dwMaxNameLen);
    std::vector<BYTE>    dataBuf(dwMaxDataLen);

    for (DWORD i = 0; i < dwValCount; i++) {
        DWORD nameLen = dwMaxNameLen;
        DWORD dataLen = dwMaxDataLen;
        DWORD type    = 0;

        LONG result = RegEnumValueW(
            hKey, i,
            nameBuf.data(), &nameLen,
            NULL, &type,
            dataBuf.data(), &dataLen
        );

        if (result == ERROR_NO_MORE_ITEMS) break;

        if (result != ERROR_SUCCESS) {
            std::wcerr << L"[EROARE] RegEnumValueW la index " << i
                       << L" (cod: " << result << L")\n";
            continue;
        }

        std::wstring name = (nameLen == 0) ? L"(Implicit)" : std::wstring(nameBuf.data(), nameLen);
        std::vector<BYTE> valueData(dataBuf.begin(), dataBuf.begin() + dataLen);

        std::wcout << std::left
                   << std::setw(4)  << (i + 1)
                   << std::setw(35) << name
                   << std::setw(16) << GetTypeName(type);
        PrintValue(type, valueData);
        std::wcout << L"\n";
    }

    std::wcout << L"==========================================================\n";
    RegCloseKey(hKey);
}

int main() {
    _wsetlocale(LC_ALL, L"Romanian");

    HKEY     hRootKey   = HKEY_LOCAL_MACHINE;
    LPCWSTR  subKeyPath = L"SYSTEM\\CurrentControlSet\\Control\\Session Manager";

    ListRegistryValues(hRootKey, subKeyPath);

    std::wcout << L"\nApasa Enter pentru a iesi...\n";
    std::wcin.get();
    return EXIT_SUCCESS;
}