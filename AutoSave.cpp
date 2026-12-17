#include <windows.h>
#include <cstdio>
#include <cstring>

typedef void(__cdecl* scriptRegister_t)(HMODULE, void(*)());
typedef void(__cdecl* scriptUnregister_t)(HMODULE);
typedef void(__cdecl* scriptWait_t)(DWORD);
typedef void(__cdecl* nativeInit_t)(UINT64);
typedef void(__cdecl* nativePush64_t)(UINT64);
typedef PUINT64(__cdecl* nativeCall_t)();

scriptRegister_t _scriptRegister = nullptr;
scriptUnregister_t _scriptUnregister = nullptr;
scriptWait_t _scriptWait = nullptr;
nativeInit_t _nativeInit = nullptr;
nativePush64_t _nativePush64 = nullptr;
nativeCall_t _nativeCall = nullptr;

char g_SaveFilePath[MAX_PATH] = { 0 };
DWORD lastSaveTime = 0;
const DWORD SAVE_INTERVAL = 10000; // 10 چرکە
bool hasLoadedPosition = false;
bool wasDead = false;

template <typename T>
T Invoke(UINT64 hash) {
    _nativeInit(hash);
    return *reinterpret_cast<T*>(_nativeCall());
}

template <typename T, typename A1>
T Invoke(UINT64 hash, A1 a1) {
    _nativeInit(hash);
    _nativePush64(*(UINT64*)&a1);
    return *reinterpret_cast<T*>(_nativeCall());
}

template <typename T, typename A1, typename A2>
T Invoke(UINT64 hash, A1 a1, A2 a2) {
    _nativeInit(hash);
    _nativePush64(*(UINT64*)&a1);
    _nativePush64(*(UINT64*)&a2);
    return *reinterpret_cast<T*>(_nativeCall());
}

template <typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
void InvokeVoid(UINT64 hash, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7) {
    _nativeInit(hash);
    _nativePush64(*(UINT64*)&a1);
    _nativePush64(*(UINT64*)&a2);
    _nativePush64(*(UINT64*)&a3);
    _nativePush64(*(UINT64*)&a4);
    _nativePush64(*(UINT64*)&a5);
    _nativePush64(*(UINT64*)&a6);
    _nativePush64(*(UINT64*)&a7);
    _nativeCall();
}

struct Vector3 {
    float x;
    DWORD _padX;
    float y;
    DWORD _padY;
    float z;
    DWORD _padZ;
};

void ShowNotification(const char* text) {
    _nativeInit(0x202709F4C58A0424);
    const char* strType = "STRING";
    _nativePush64((UINT64)strType);
    _nativeCall();

    _nativeInit(0x6C188BE134E074AA);
    _nativePush64((UINT64)text);
    _nativeCall();

    _nativeInit(0x2ED7843F8F801023);
    UINT64 b1 = 0, b2 = 1;
    _nativePush64(b1);
    _nativePush64(b2);
    _nativeCall();
}

void SavePlayerPosition(int playerPed) {
    Vector3 coords = Invoke<Vector3, int, bool>(0x3FEF770D40960D5A, playerPed, true);
    float heading = Invoke<float, int>(0xE83D4F9BA2A38914, playerPed);

    // بەکارهێنانی فەنکشنی ڕاستەوخۆی ویندۆز بۆ دڵنیابوون لە دروستبوونی فایل
    HANDLE hFile = CreateFileA(g_SaveFilePath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile != INVALID_HANDLE_VALUE) {
        char buffer[128];
        int len = sprintf_s(buffer, "%.4f %.4f %.4f %.4f", coords.x, coords.y, coords.z, heading);
        DWORD written = 0;
        WriteFile(hFile, buffer, len, &written, NULL);
        CloseHandle(hFile);
    }
}

void LoadPlayerPosition(int playerPed) {
    HANDLE hFile = CreateFileA(g_SaveFilePath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile != INVALID_HANDLE_VALUE) {
        char buffer[128] = { 0 };
        DWORD bytesRead = 0;
        if (ReadFile(hFile, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
            float x = 0, y = 0, z = 0, heading = 0;
            if (sscanf_s(buffer, "%f %f %f %f", &x, &y, &z, &heading) == 4) {
                float zOffset = z + 0.5f;
                // گواستنەوەی یاریزانەکە و جێگیرکردنی بۆ ئەوەی سکریپتەکانی تر تێکی نەدەن
                for (int i = 0; i < 5; i++) {
                    int currentPed = Invoke<int>(0xD80958FC74E988A6);
                    InvokeVoid(0x239A3351AC1DA385, currentPed, x, y, zOffset, false, false, true);
                    
                    _nativeInit(0x8E2530AA8ADA980E);
                    _nativePush64((UINT64)currentPed);
                    _nativePush64(*(UINT64*)&heading);
                    _nativeCall();
                    
                    _scriptWait(200);
                }
                ShowNotification("~g~[AutoSave] ~w~Geraytewe bo dwayin shweni xot.");
            }
        }
        CloseHandle(hFile);
    }
}

void ScriptMain() {
    _scriptWait(1000);
    ShowNotification("~y~[AutoSave] ~w~Script chawarey load bwni yariyakaya...");
    lastSaveTime = Invoke<DWORD>(0x9CD27B0045628463);

    while (true) {
        int playerPed = Invoke<int>(0xD80958FC74E988A6);
        int playerId = Invoke<int>(0x4F8644AF03D0E0D6);
        DWORD currentTime = Invoke<DWORD>(0x9CD27B0045628463);

        bool exists = Invoke<bool, int>(0x7239B21A38F536BA, playerPed);
        bool isFadedOut = Invoke<bool>(0xB16FCE9DDC7BA182);

        if (exists && !isFadedOut) {
            if (!hasLoadedPosition) {
                _scriptWait(4000); // چاوەڕێکردنی 4 چرکە تا سکریپتی ڕۆڵپلەی کارەکتەرەکە دادەنێت
                LoadPlayerPosition(playerPed);
                hasLoadedPosition = true;
                lastSaveTime = Invoke<DWORD>(0x9CD27B0045628463);
            }

            bool isDead = Invoke<bool, int>(0x5F9532F3B5CC2551, playerPed);
            bool isArrested = Invoke<bool, int, bool>(0x388A47C51ABDAC8E, playerId, true);

            if (isDead || isArrested) {
                wasDead = true;
            } else {
                if (wasDead) {
                    _scriptWait(1500);
                    SavePlayerPosition(playerPed);
                    ShowNotification("~g~[AutoSave] ~w~Shweni spawn save kra.");
                    wasDead = false;
                    lastSaveTime = Invoke<DWORD>(0x9CD27B0045628463);
                }

                if (hasLoadedPosition && (currentTime - lastSaveTime >= SAVE_INTERVAL)) {
                    SavePlayerPosition(playerPed);
                    lastSaveTime = currentTime;
                }
            }
        }

        _scriptWait(100);
    }
}

BOOL APIENTRY DllMain(HMODULE hInstance, DWORD reason, LPVOID lpReserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        // دۆزینەوەی ڕێڕەوی ڕاستەوخۆی فۆڵدەری سکریپتەکە بۆ دروستکردنی فایلەکە لە تەنیشت خۆی
        GetModuleFileNameA(hInstance, g_SaveFilePath, MAX_PATH);
        char* lastSlash = strrchr(g_SaveFilePath, '\\');
        if (lastSlash) {
            *(lastSlash + 1) = '\0';
            strcat_s(g_SaveFilePath, "shadaxu_pos.txt");
        } else {
            strcpy_s(g_SaveFilePath, "shadaxu_pos.txt");
        }

        HMODULE hSHV = GetModuleHandleA("ScriptHookV.dll");
        if (hSHV) {
            _scriptRegister = (scriptRegister_t)GetProcAddress(hSHV, "scriptRegister");
            _scriptUnregister = (scriptUnregister_t)GetProcAddress(hSHV, "scriptUnregister");
            _scriptWait = (scriptWait_t)GetProcAddress(hSHV, "scriptWait");
            _nativeInit = (nativeInit_t)GetProcAddress(hSHV, "nativeInit");
            _nativePush64 = (nativePush64_t)GetProcAddress(hSHV, "nativePush64");
            _nativeCall = (nativeCall_t)GetProcAddress(hSHV, "nativeCall");

            if (_scriptRegister) {
                _scriptRegister(hInstance, ScriptMain);
            }
        }
    } else if (reason == DLL_PROCESS_DETACH) {
        if (_scriptUnregister) {
            _scriptUnregister(hInstance);
        }
    }
    return TRUE;
}
