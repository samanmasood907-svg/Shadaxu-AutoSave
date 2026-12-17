#include <windows.h>
#include <fstream>

// بانگکردنی فەنکشنەکانی ScriptHookV.dll بە شێوەی ڕاستەوخۆ (بەبێ پێویستی بە SDK)
typedef void(*PresentCallback)(void*);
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

const char* POS_FILE = "shadaxu_pos.txt";
DWORD lastSaveTime = 0;
const DWORD SAVE_INTERVAL = 10000;
bool hasLoadedPosition = false;
bool wasDead = false;

void ShowNotification(const char* text) {
    _nativeInit(0x202709F4C58A0424); // _SET_NOTIFICATION_TEXT_ENTRY
    const char* strType = "STRING";
    _nativePush64((UINT64)strType);
    _nativeCall();

    _nativeInit(0x6C188BE134E074AA); // _ADD_TEXT_COMPONENT_STRING
    _nativePush64((UINT64)text);
    _nativeCall();

    _nativeInit(0x2ED7843F8F801023); // _DRAW_NOTIFICATION
    UINT64 b1 = 0, b2 = 1;
    _nativePush64(b1);
    _nativePush64(b2);
    _nativeCall();
}

void SavePlayerPosition(int playerPed) {
    Vector3 coords = Invoke<Vector3, int, bool>(0x3FEF770D40960D5A, playerPed, true); // GET_ENTITY_COORDS
    float heading = Invoke<float, int>(0xE83D4F9BA2A38914, playerPed); // GET_ENTITY_HEADING

    std::ofstream outFile(POS_FILE);
    if (outFile.is_open()) {
        outFile << coords.x << " " << coords.y << " " << coords.z << " " << heading;
        outFile.close();
    }
}

void LoadPlayerPosition(int playerPed) {
    std::ifstream inFile(POS_FILE);
    if (inFile.is_open()) {
        float x, y, z, heading;
        if (inFile >> x >> y >> z >> heading) {
            float zOffset = z + 0.5f;
            InvokeVoid(0x239A3351AC1DA385, playerPed, x, y, zOffset, false, false, true); // SET_ENTITY_COORDS_NO_OFFSET
            
            _nativeInit(0x8E2530AA8ADA980E); // SET_ENTITY_HEADING
            _nativePush64((UINT64)playerPed);
            _nativePush64(*(UINT64*)&heading);
            _nativeCall();

            ShowNotification("~g~[Shadaxu] ~w~Geraytewe bo dwayin shweni xot.");
        }
        inFile.close();
    }
}

void ScriptMain() {
    lastSaveTime = Invoke<DWORD>(0x9CD27B0045628463); // GET_GAME_TIMER

    while (true) {
        int playerPed = Invoke<int>(0xD80958FC74E988A6); // PLAYER_PED_ID
        int playerId = Invoke<int>(0x4F8644AF03D0E0D6);  // PLAYER_ID
        DWORD currentTime = Invoke<DWORD>(0x9CD27B0045628463); // GET_GAME_TIMER

        bool exists = Invoke<bool, int>(0x7239B21A38F536BA, playerPed); // DOES_ENTITY_EXIST
        bool isFadedOut = Invoke<bool>(0xB16FCE9DDC7BA182); // IS_SCREEN_FADED_OUT

        if (exists) {
            if (!hasLoadedPosition && !isFadedOut) {
                _scriptWait(2000);
                LoadPlayerPosition(playerPed);
                hasLoadedPosition = true;
                lastSaveTime = Invoke<DWORD>(0x9CD27B0045628463);
            }

            bool isDead = Invoke<bool, int>(0x5F9532F3B5CC2551, playerPed); // IS_ENTITY_DEAD
            bool isArrested = Invoke<bool, int, bool>(0x388A47C51ABDAC8E, playerId, true); // IS_PLAYER_BEING_ARRESTED

            if (isDead || isArrested) {
                wasDead = true;
            } else {
                if (wasDead && !isFadedOut) {
                    _scriptWait(1000);
                    SavePlayerPosition(playerPed);
                    wasDead = false;
                    lastSaveTime = Invoke<DWORD>(0x9CD27B0045628463);
                }

                if (hasLoadedPosition && (currentTime - lastSaveTime >= SAVE_INTERVAL)) {
                    SavePlayerPosition(playerPed);
                    lastSaveTime = currentTime;
                }
            }
        }

        _scriptWait(0);
    }
}

BOOL APIENTRY DllMain(HMODULE hInstance, DWORD reason, LPVOID lpReserved) {
    if (reason == DLL_PROCESS_ATTACH) {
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
