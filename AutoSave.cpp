#include <windows.h>
#include <fstream>
#include "script.h"

const char* POS_FILE = "shadaxu_pos.txt";

DWORD lastSaveTime = 0;
const DWORD SAVE_INTERVAL = 10000;
bool hasLoadedPosition = false;
bool wasDead = false;

void ShowNotification(const char* text) {
    UI::_SET_NOTIFICATION_TEXT_ENTRY("STRING");
    UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
    UI::_DRAW_NOTIFICATION(false, true);
}

void SavePlayerPosition(Ped playerPed) {
    Vector3 coords = ENTITY::GET_ENTITY_COORDS(playerPed, true);
    float heading = ENTITY::GET_ENTITY_HEADING(playerPed);

    std::ofstream outFile(POS_FILE);
    if (outFile.is_open()) {
        outFile << coords.x << " " << coords.y << " " << coords.z << " " << heading;
        outFile.close();
    }
}

void LoadPlayerPosition(Ped playerPed) {
    std::ifstream inFile(POS_FILE);
    if (inFile.is_open()) {
        float x, y, z, heading;
        if (inFile >> x >> y >> z >> heading) {
            ENTITY::SET_ENTITY_COORDS_NO_OFFSET(playerPed, x, y, z + 0.5f, false, false, true);
            ENTITY::SET_ENTITY_HEADING(playerPed, heading);
            ShowNotification("~g~[Shadaxu] ~w~Geraytewe bo dwayin shweni xot.");
        }
        inFile.close();
    }
}

void ScriptMain() {
    lastSaveTime = GAMEPLAY::GET_GAME_TIMER();

    while (true) {
        Ped playerPed = PLAYER::PLAYER_PED_ID();
        DWORD currentTime = GAMEPLAY::GET_GAME_TIMER();

        if (ENTITY::DOES_ENTITY_EXIST(playerPed)) {
            if (!hasLoadedPosition && !CAM::IS_SCREEN_FADED_OUT()) {
                WAIT(2000);
                LoadPlayerPosition(playerPed);
                hasLoadedPosition = true;
                lastSaveTime = GAMEPLAY::GET_GAME_TIMER();
            }

            if (ENTITY::IS_ENTITY_DEAD(playerPed) || PLAYER::IS_PLAYER_BEING_ARRESTED(PLAYER::PLAYER_ID(), true)) {
                wasDead = true;
            } else {
                if (wasDead && !CAM::IS_SCREEN_FADED_OUT()) {
                    WAIT(1000);
                    SavePlayerPosition(playerPed);
                    wasDead = false;
                    lastSaveTime = GAMEPLAY::GET_GAME_TIMER();
                }

                if (hasLoadedPosition && (currentTime - lastSaveTime >= SAVE_INTERVAL)) {
                    SavePlayerPosition(playerPed);
                    lastSaveTime = currentTime;
                }
            }
        }

        WAIT(0);
    }
}

BOOL APIENTRY DllMain(HMODULE hInstance, DWORD reason, LPVOID lpReserved) {
    switch (reason) {
        case DLL_PROCESS_ATTACH:
            scriptRegister(hInstance, ScriptMain);
            break;
        case DLL_PROCESS_DETACH:
            scriptUnregister(hInstance);
            break;
    }
    return TRUE;
}
