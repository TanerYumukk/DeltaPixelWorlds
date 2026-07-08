#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <iostream>
#include <iomanip>
#include <string>
#include <ctime>
#include <deque>
#include <vector>
#include <chrono>
#include <random>
#include <stdio.h>

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <d3d11.h>
#include <tchar.h>

#include "MinHook.h"

#pragma comment(lib, "libMinHook.x64.lib")
#pragma comment(lib, "d3d11.lib")

uintptr_t fishStrikeUpdateRVA = 0xE40710;
uintptr_t startMinigameRVA = 0xCC8A00;
uintptr_t minigameUpdateRVA = 0xCCB800;
uintptr_t takeFishPressedRVA = 0xCE1B30;
uintptr_t doVisualRefreshRVA = 0xCDDF90;
uintptr_t fishCaughtActivateRVA = 0xE3E350;

uintptr_t playerUpdateRVA = 0x664730;
uintptr_t killPlayerRVA = 0x699160;
uintptr_t getRunSpeedRVA = 0x674C40;
uintptr_t isGroundedRVA = 0x67A110;
uintptr_t setPlayerNameLabelInfoRVA = 0x68C9E0;
uintptr_t combineIdAndNameRVA = 0xA125C0;
uintptr_t updatePlayerEntryValuesRVA = 0x6DE6A0;

uintptr_t getCountRVA = 0x502B80;

typedef void* (*il2cpp_string_new_t)(const char* str);
il2cpp_string_new_t il2cpp_string_new = nullptr;

struct InventoryKey {
    int blockType;
    uint8_t itemType;
    uint8_t pad[3];
};

typedef void(__fastcall* Generic_t)(void* __this, void* methodInfo);
typedef void(__fastcall* FishCaught_t)(void* __this, int blockType, float weight, int record, bool isLocalPlayer, void* methodInfo);
typedef void(__fastcall* KillPlayer_t)(void* __this, int hitFromBlockBlockType, void* methodInfo);
typedef void(__fastcall* SetPlayerName_t)(void* __this, void* name, void* clan, short countryCode, void* methodInfo);
typedef float(__fastcall* GetRunSpeed_t)(void* __this, void* methodInfo);
typedef bool(__fastcall* IsGrounded_t)(void* __this, void* methodInfo);
typedef void* (__fastcall* CombineIdAndName_t)(void* playerId, void* name, void* methodInfo);
typedef void(__fastcall* UpdatePlayerEntryValues_t)(void* __this, void* playerId, int clanMemberRank, int clanFaction, void* name, void* clanTag, int clanID, short iso3166_1Code, bool isVIP, bool isAdmin, bool isMod, bool isInfluencer, void* methodInfo);
typedef short(__fastcall* GetCount_t)(void* __this, InventoryKey ik, void* methodInfo);

Generic_t Orijinal_FishStrikeUpdate = nullptr;
Generic_t Orijinal_StartMiniGame = nullptr;
Generic_t Orijinal_MinigameUpdate = nullptr;
Generic_t Orijinal_DoVisualRefresh = nullptr;
Generic_t Orijinal_PlayerUpdate = nullptr;
FishCaught_t Orijinal_FishCaughtActivate = nullptr;
KillPlayer_t Orijinal_KillPlayer = nullptr;
SetPlayerName_t Orijinal_SetPlayerName = nullptr;
GetRunSpeed_t Orijinal_GetRunSpeed = nullptr;
IsGrounded_t Orijinal_IsGrounded = nullptr;
CombineIdAndName_t Orijinal_CombineIdAndName = nullptr;
UpdatePlayerEntryValues_t Orijinal_UpdatePlayerEntryValues = nullptr;

uintptr_t global_Base = 0;
uintptr_t global_LocalPlayer = 0;
void* global_ResultsUI_Instance = nullptr;

bool show_menu = true;
bool bot_IsActive = false;
bool opt_fast_auto_fishing = false;
bool opt_fly = false;
bool opt_godmode = false;
bool opt_speed = false;
bool opt_rgbname = false;
bool opt_doublejump = false;
int current_lure = 0;
char input_change_name[64] = "";

int current_tab = 0;
int castMode = 1;
bool bot_TriggerStrike = false;
bool bot_TriggerLand = false;
bool bot_JustFinished = false;
bool bot_StrikeLock = false;
bool bot_IsMiniGameActive = false;

float orig_gravity = -1.0f;
float orig_speed = -1.0f;

int totalFishCaught = 0;
float totalWeightCaught = 0.0f;
int autoFixCount = 0;
time_t botStartTime = 0;
time_t lastActionTime = 0;
std::string currentStatus = "Click on the water to set coordinates!";
POINT waterCoordinate = { 0, 0 };
bool isCoordinateSaved = false;

int g_handBlockType = 0;
int g_handItemType = 0;
int g_lastEquippedRodID = 0;
short g_goldenLureCount = 0;
short g_wormCount = 0;
short g_pinkLureCount = 0;

typedef HRESULT(__stdcall* Present_t)(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags);
Present_t Orijinal_Present = nullptr;
WNDPROC Orijinal_WndProc = nullptr;
HWND window = nullptr;
ID3D11Device* pDevice = nullptr;
ID3D11DeviceContext* pContext = nullptr;
ID3D11RenderTargetView* mainRenderTargetView = nullptr;
bool dx_init = false;

int GetRandomDelay(int min, int max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> distr(min, max);
    return distr(gen);
}

void SetStatus(std::string status) { currentStatus = status; }

void SafeCloseMenu() {
    __try {
        if (global_ResultsUI_Instance != nullptr) {
            typedef void(__fastcall* TakeFish_t)(void* __this, void* methodInfo);
            TakeFish_t CallTakeFish = (TakeFish_t)(global_Base + takeFishPressedRVA);
            CallTakeFish(global_ResultsUI_Instance, nullptr);
        }
    }
    __except (1) {}
}

void MultiCoreCastRod() {
    HWND hwnd = FindWindowA(NULL, "Pixel Worlds");
    if (!hwnd) return;
    if (castMode == 1 || castMode == 2) {
        LPARAM lParam = MAKELPARAM(waterCoordinate.x, waterCoordinate.y);
        PostMessage(hwnd, WM_MOUSEMOVE, 0, lParam); Sleep(30);
        PostMessage(hwnd, WM_LBUTTONDOWN, MK_LBUTTON, lParam); Sleep(50);
        PostMessage(hwnd, WM_LBUTTONUP, 0, lParam); Sleep(200);
        PostMessage(hwnd, WM_LBUTTONDOWN, MK_LBUTTON, lParam); Sleep(50);
        PostMessage(hwnd, WM_LBUTTONUP, 0, lParam);
    }
}

void ClickSpaceHardware(int durationMs = 50) {
    HWND hwnd = FindWindowA(NULL, "Pixel Worlds");
    if (hwnd) {
        SetForegroundWindow(hwnd); Sleep(20);
        INPUT input = { 0 }; input.type = INPUT_KEYBOARD; input.ki.wVk = VK_SPACE;
        input.ki.wScan = MapVirtualKey(VK_SPACE, MAPVK_VK_TO_VSC); input.ki.dwFlags = KEYEVENTF_SCANCODE;
        SendInput(1, &input, sizeof(INPUT)); Sleep(durationMs);
        input.ki.dwFlags = KEYEVENTF_SCANCODE | KEYEVENTF_KEYUP; SendInput(1, &input, sizeof(INPUT));
    }
}

bool IsSameString(void* str1, void* str2) {
    if (str1 == str2) return true;
    if (!str1 || !str2) return false;
    int len1 = *(int*)((uintptr_t)str1 + 0x10);
    int len2 = *(int*)((uintptr_t)str2 + 0x10);
    if (len1 != len2) return false;
    wchar_t* chars1 = (wchar_t*)((uintptr_t)str1 + 0x14);
    wchar_t* chars2 = (wchar_t*)((uintptr_t)str2 + 0x14);
    return memcmp(chars1, chars2, len1 * sizeof(wchar_t)) == 0;
}

void* GetRainbowDeltaName() {
    if (il2cpp_string_new == nullptr) return nullptr;
    return il2cpp_string_new("<color=#FF0000>D</color><color=#FF7F00>e</color><color=#FFFF00>l</color><color=#00FF00>t</color><color=#00FFFF>a</color>");
}
void* GetRainbowClanName() {
    if (il2cpp_string_new == nullptr) return nullptr;
    return il2cpp_string_new("<color=#FF0000>D</color><color=#FF7F00>e</color><color=#FFFF00>l</color><color=#00FF00>t</color><color=#00FFFF>a</color>");
}

void UpdateInventoryDataSafe() {
    __try {
        if (global_LocalPlayer != 0 && global_Base != 0) {
            void* playerData = *(void**)(global_LocalPlayer + 0x58);
            if (playerData != nullptr) {

                InventoryKey* beltItemPtr = (InventoryKey*)((uintptr_t)playerData + 0x388);
                g_handBlockType = beltItemPtr->blockType;
                g_handItemType = beltItemPtr->itemType;

                if (g_handBlockType == 2463) g_lastEquippedRodID = 2463;
                if (g_handBlockType == 3333) g_lastEquippedRodID = 3333;

                GetCount_t CallGetCount = (GetCount_t)(global_Base + getCountRVA);

                InventoryKey goldenKey = { 2477, 7, {0,0,0} };
                g_goldenLureCount = CallGetCount(playerData, goldenKey, nullptr);

                InventoryKey wormKey = { 2462, 7, {0,0,0} };
                g_wormCount = CallGetCount(playerData, wormKey, nullptr);

                InventoryKey unknownKey = { 2464, 7, {0,0,0} };
                g_pinkLureCount = CallGetCount(playerData, unknownKey, nullptr);
            }
        }
    }
    __except (1) {}
}

void __fastcall hkPlayerUpdate(void* __this, void* methodInfo) {
    if (__this && *(bool*)((uintptr_t)__this + 0x64)) {
        global_LocalPlayer = (uintptr_t)__this;
        if (orig_speed == -1.0f) orig_speed = *(float*)((uintptr_t)__this + 0xD4);
        if (orig_gravity == -1.0f) orig_gravity = *(float*)((uintptr_t)__this + 0xDC);

        if (opt_speed) *(float*)((uintptr_t)__this + 0xD4) = 15.0f;
        else if (orig_speed != -1.0f) *(float*)((uintptr_t)__this + 0xD4) = orig_speed;

        if (opt_doublejump) {
            *(int*)((uintptr_t)__this + 0x8C) = 1;
            if (!(*(bool*)((uintptr_t)__this + 0x66))) *(int*)((uintptr_t)__this + 0x150) = 1;
        }
        else if (!opt_fly) *(int*)((uintptr_t)__this + 0x8C) = 0;

        if (opt_fly) {
            *(float*)((uintptr_t)__this + 0xDC) = 0.0f;
            *(int*)((uintptr_t)__this + 0x150) = 0;
            if (GetAsyncKeyState(VK_SPACE) & 0x8000) *(float*)((uintptr_t)__this + 0x174) = 5.0f;
            else if (GetAsyncKeyState(VK_LSHIFT) & 0x8000) *(float*)((uintptr_t)__this + 0x174) = -5.0f;
            else *(float*)((uintptr_t)__this + 0x174) = 0.0f;
        }
        else if (orig_gravity != -1.0f) *(float*)((uintptr_t)__this + 0xDC) = orig_gravity;

        static ULONGLONG lastInvUpdate = 0;
        if (GetTickCount64() - lastInvUpdate > 500) {
            UpdateInventoryDataSafe();
            lastInvUpdate = GetTickCount64();
        }
    }
    Orijinal_PlayerUpdate(__this, methodInfo);
}

float __fastcall hkGetRunSpeed(void* __this, void* methodInfo) {
    if (opt_speed && __this && *(bool*)((uintptr_t)__this + 0x64)) return 15.0f;
    return Orijinal_GetRunSpeed(__this, methodInfo);
}

bool __fastcall hkIsGrounded(void* __this, void* methodInfo) {
    if (opt_fly && __this && *(bool*)((uintptr_t)__this + 0x64)) {
        *(int*)((uintptr_t)__this + 0x150) = 0; return true;
    }
    return Orijinal_IsGrounded(__this, methodInfo);
}

void __fastcall hkKillPlayer(void* __this, int hitFromBlockBlockType, void* methodInfo) {
    if (opt_godmode && __this && *(bool*)((uintptr_t)__this + 0x64)) return;
    Orijinal_KillPlayer(__this, hitFromBlockBlockType, methodInfo);
}

void* __fastcall hkCombineIdAndName(void* playerId, void* name, void* methodInfo) {
    if (opt_rgbname && global_LocalPlayer != 0) {
        void* playerData = *(void**)(global_LocalPlayer + 0x58);
        if (playerData) {
            void* myId = *(void**)((uintptr_t)playerData + 0x70);
            if (IsSameString(playerId, myId)) return Orijinal_CombineIdAndName(playerId, GetRainbowDeltaName(), methodInfo);
        }
    }
    return Orijinal_CombineIdAndName(playerId, name, methodInfo);
}

void __fastcall hkSetPlayerNameLabelInfo(void* __this, void* name, void* clan, short countryCode, void* methodInfo) {
    if (opt_rgbname && __this && *(bool*)((uintptr_t)__this + 0x64)) {
        Orijinal_SetPlayerName(__this, GetRainbowDeltaName(), GetRainbowClanName(), countryCode, methodInfo);
        return;
    }
    Orijinal_SetPlayerName(__this, name, clan, countryCode, methodInfo);
}

void __fastcall hkUpdatePlayerEntryValues(void* __this, void* playerId, int clanMemberRank, int clanFaction, void* name, void* clanTag, int clanID, short iso3166_1Code, bool isVIP, bool isAdmin, bool isMod, bool isInfluencer, void* methodInfo) {
    if (opt_rgbname && global_LocalPlayer != 0) {
        void* playerData = *(void**)(global_LocalPlayer + 0x58);
        if (playerData) {
            void* myId = *(void**)((uintptr_t)playerData + 0x70);
            if (IsSameString(playerId, myId)) {
                Orijinal_UpdatePlayerEntryValues(__this, playerId, clanMemberRank, clanFaction, GetRainbowDeltaName(), GetRainbowClanName(), clanID, iso3166_1Code, true, isAdmin, isMod, isInfluencer, methodInfo);
                return;
            }
        }
    }
    Orijinal_UpdatePlayerEntryValues(__this, playerId, clanMemberRank, clanFaction, name, clanTag, clanID, iso3166_1Code, isVIP, isAdmin, isMod, isInfluencer, methodInfo);
}

void __fastcall hkFishStrikeUpdate(void* __this, void* methodInfo) {
    if (Orijinal_FishStrikeUpdate != nullptr) Orijinal_FishStrikeUpdate(__this, methodInfo);
    if (__this && !bot_StrikeLock && isCoordinateSaved && bot_IsActive) {
        static ULONGLONG strikeTargetTime = 0;
        if (strikeTargetTime == 0) strikeTargetTime = GetTickCount64() + GetRandomDelay(200, 600);
        if (GetTickCount64() >= strikeTargetTime) {
            bot_TriggerStrike = true; bot_StrikeLock = true; lastActionTime = time(NULL); strikeTargetTime = 0;
        }
    }
}

void __fastcall hkStartMiniGame(void* __this, void* methodInfo) {
    if (Orijinal_StartMiniGame != nullptr) Orijinal_StartMiniGame(__this, methodInfo);
    bot_StrikeLock = false; bot_IsMiniGameActive = true; lastActionTime = time(NULL);
}

void __fastcall hkMinigameUpdate(void* __this, void* methodInfo) {
    if (Orijinal_MinigameUpdate != nullptr) Orijinal_MinigameUpdate(__this, methodInfo);
    if (!__this || !bot_IsActive) return;
    __try {
        bool minigameRunning = *(bool*)((uintptr_t)__this + 0x111);
        if (!minigameRunning) return;

        *(float*)((uintptr_t)__this + 0x190) = *(float*)((uintptr_t)__this + 0x144);
        *(bool*)((uintptr_t)__this + 0x18D) = false;
        *(float*)((uintptr_t)__this + 0x16C) = 0.0f;

        bool isReady = *(bool*)((uintptr_t)__this + 0x110);
        float progress = *(float*)((uintptr_t)__this + 0x108);
        static ULONGLONG lastLandAttempt = 0;
        static ULONGLONG landTargetTime = 0;

        if (isReady || progress >= 0.95f) {
            if (landTargetTime == 0) landTargetTime = GetTickCount64() + GetRandomDelay(100, 350);
            if (GetTickCount64() >= landTargetTime && GetTickCount64() - lastLandAttempt > 1500) {
                bot_TriggerLand = true; lastLandAttempt = GetTickCount64(); lastActionTime = time(NULL); landTargetTime = 0;
            }
        }
        else landTargetTime = 0;
    }
    __except (1) {}
}

void __fastcall hkFishCaughtActivate(void* __this, int blockType, float weight, int record, bool isLocalPlayer, void* methodInfo) {
    if (Orijinal_FishCaughtActivate != nullptr) Orijinal_FishCaughtActivate(__this, blockType, weight, record, isLocalPlayer, methodInfo);
    if (isLocalPlayer && bot_IsActive) {
        totalFishCaught++; totalWeightCaught += weight; lastActionTime = time(NULL);
    }
}

void __fastcall hkDoVisualRefresh(void* __this, void* methodInfo) {
    if (Orijinal_DoVisualRefresh != nullptr) Orijinal_DoVisualRefresh(__this, methodInfo);
    if (__this && bot_IsActive) {
        global_ResultsUI_Instance = __this; bot_JustFinished = true; bot_IsMiniGameActive = false; lastActionTime = time(NULL);
    }
}

void HookAt(uintptr_t addr, LPVOID pDetour, LPVOID* ppOriginal) {
    MH_CreateHook((LPVOID)addr, pDetour, ppOriginal);
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT __stdcall hkWndProc(const HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_KEYDOWN && wParam == VK_INSERT) {
        show_menu = !show_menu;
        return 0;
    }
    if (show_menu) {
        ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam);
        ImGuiIO& io = ImGui::GetIO();
        if (io.WantCaptureMouse || io.WantCaptureKeyboard) return true;
    }
    return CallWindowProc(Orijinal_WndProc, hWnd, uMsg, wParam, lParam);
}

HRESULT __stdcall hkPresent(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags) {

    if (!dx_init) {
        if (SUCCEEDED(pSwapChain->GetDevice(__uuidof(ID3D11Device), (void**)&pDevice))) {
            pDevice->GetImmediateContext(&pContext);
            DXGI_SWAP_CHAIN_DESC sd; pSwapChain->GetDesc(&sd); window = sd.OutputWindow;

            ID3D11Texture2D* pBackBuffer;
            pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&pBackBuffer);
            pDevice->CreateRenderTargetView(pBackBuffer, NULL, &mainRenderTargetView);
            pBackBuffer->Release();

            Orijinal_WndProc = (WNDPROC)SetWindowLongPtr(window, GWLP_WNDPROC, (LONG_PTR)hkWndProc);

            ImGui::CreateContext(); ImGuiIO& io = ImGui::GetIO(); (void)io;

            ImGuiStyle& style = ImGui::GetStyle();
            style.WindowRounding = 12.0f; style.ChildRounding = 8.0f; style.FrameRounding = 6.0f;
            style.GrabRounding = 6.0f; style.PopupRounding = 6.0f;
            style.ItemSpacing = ImVec2(10, 10); style.WindowPadding = ImVec2(0, 0);

            style.Colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.06f, 0.06f, 1.0f);
            style.Colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.09f, 0.09f, 1.0f);
            style.Colors[ImGuiCol_Border] = ImVec4(0.18f, 0.12f, 0.22f, 1.0f);
            style.Colors[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.12f, 0.12f, 1.0f);
            style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.25f, 0.10f, 0.40f, 1.0f);
            style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.35f, 0.15f, 0.55f, 1.0f);
            style.Colors[ImGuiCol_Button] = ImVec4(0.12f, 0.12f, 0.12f, 1.0f);
            style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.25f, 0.10f, 0.40f, 1.0f);
            style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.35f, 0.15f, 0.55f, 1.0f);
            style.Colors[ImGuiCol_Header] = ImVec4(0.25f, 0.10f, 0.40f, 0.6f);
            style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.30f, 0.12f, 0.45f, 0.8f);
            style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.35f, 0.15f, 0.55f, 1.0f);
            style.Colors[ImGuiCol_CheckMark] = ImVec4(0.80f, 0.50f, 1.0f, 1.0f);
            style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.40f, 0.20f, 0.60f, 1.0f);
            style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.60f, 0.30f, 0.90f, 1.0f);
            style.Colors[ImGuiCol_Text] = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
            style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.6f, 0.6f, 0.6f, 1.0f);

            ImGui_ImplWin32_Init(window);
            ImGui_ImplDX11_Init(pDevice, pContext);
            dx_init = true;
        }
        else return Orijinal_Present(pSwapChain, SyncInterval, Flags);
    }

    if (show_menu) {
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowSize(ImVec2(800, 500), ImGuiCond_Once);
        ImGui::Begin("Delta_UI", &show_menu, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize);

        ImGui::BeginChild("Sidebar", ImVec2(200, 0), true);
        ImGui::SetCursorPos(ImVec2(20, 20));

        ImGui::BeginChild("Profile", ImVec2(0, 50), false, ImGuiWindowFlags_NoBackground);
        ImGui::SetCursorPos(ImVec2(5, 5));
        ImGui::TextColored(ImVec4(0.8f, 0.5f, 1.0f, 1.0f), "D"); ImGui::SameLine(30);
        ImGui::BeginGroup(); ImGui::Text("Delta"); ImGui::TextDisabled("Pixel Worlds"); ImGui::EndGroup();
        ImGui::EndChild();

        ImGui::Spacing(); ImGui::SetCursorPosX(20); ImGui::TextDisabled("Menu"); ImGui::Spacing();

        ImGui::SetCursorPosX(10); if (ImGui::Selectable("  > Welcome Delta", current_tab == 0, 0, ImVec2(180, 30))) current_tab = 0;
        ImGui::SetCursorPosX(10); if (ImGui::Selectable("  > Player", current_tab == 1, 0, ImVec2(180, 30))) current_tab = 1;
        ImGui::SetCursorPosX(10); if (ImGui::Selectable("  > Fishing", current_tab == 2, 0, ImVec2(180, 30))) current_tab = 2;

        ImGui::SetCursorPos(ImVec2(20, 410));
        ImGui::TextColored(ImVec4(0.8f, 0.5f, 1.0f, 1.0f), "Status:");
        ImGui::SetCursorPosX(20);
        ImGui::PushTextWrapPos(190.0f);
        ImGui::TextDisabled("%s", currentStatus.c_str());
        ImGui::PopTextWrapPos();
        ImGui::EndChild();
        ImGui::SameLine(0, 0);

        ImGui::BeginChild("Content", ImVec2(0, 0), false);
        ImGui::SetCursorPos(ImVec2(25, 25));
        float panelWidth = (ImGui::GetContentRegionAvail().x - 25.0f) / 2.0f;

        if (current_tab == 0) {
            ImGui::Text("Welcome to Delta"); ImGui::Spacing(); ImGui::Spacing();
            ImGui::BeginChild("WelcomePanel", ImVec2(ImGui::GetContentRegionAvail().x, 350), true);
            ImGui::SetCursorPos(ImVec2(20, 20)); ImGui::BeginGroup();
            ImGui::TextColored(ImVec4(0.8f, 0.5f, 1.0f, 1.0f), "Logged in as:"); ImGui::SameLine(); ImGui::Text("Akanel");
            ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Developers:"); ImGui::Text("Delta, Oozbeq, Akanel");
            ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.8f, 0.5f, 1.0f, 1.0f), "Developer Note:");
            ImGui::TextWrapped("We are aware that we are violating the rules in this game, damaging the game economy, and disrupting the game balance...");
            ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.8f, 0.5f, 1.0f, 1.0f), "Note About Logs:");
            ImGui::TextWrapped("I guarantee that only I will have access to the log files.");
            ImGui::EndGroup(); ImGui::EndChild();
        }
        else if (current_tab == 1) {
            ImGui::Text("Player Adjustments"); ImGui::Spacing(); ImGui::Spacing();
            ImGui::BeginGroup();
            ImGui::BeginChild("MovementPanel", ImVec2(panelWidth, 200), true);
            ImGui::SetCursorPos(ImVec2(15, 15)); ImGui::TextDisabled("Movement & Combat"); ImGui::Spacing();
            ImGui::SetCursorPosX(15); ImGui::Checkbox("Anti Death (God Mode)", &opt_godmode);
            ImGui::SetCursorPosX(15); ImGui::Checkbox("Double Jump", &opt_doublejump);
            ImGui::SetCursorPosX(15); ImGui::Checkbox("Fly", &opt_fly);
            ImGui::SetCursorPosX(15); ImGui::Checkbox("Speed Hack", &opt_speed);
            ImGui::EndChild(); ImGui::EndGroup(); ImGui::SameLine(); ImGui::BeginGroup();
            ImGui::BeginChild("PlayerVisualsPanel", ImVec2(panelWidth, 200), true);
            ImGui::SetCursorPos(ImVec2(15, 15)); ImGui::TextDisabled("Visuals"); ImGui::Spacing();
            ImGui::SetCursorPosX(15); ImGui::Checkbox("Colorfull Username & Clan", &opt_rgbname);
            ImGui::EndChild(); ImGui::EndGroup();
        }
        else if (current_tab == 2) {

            std::string rodInfo = "None (Empty)";
            std::string handInfo = "Hand Empty";
            std::vector<std::string> available_lures;
            available_lures.push_back("None (Empty)");

            if (g_handBlockType != 0) {
                handInfo = "ID: " + std::to_string(g_handBlockType) + " | Type: " + std::to_string(g_handItemType);
            }

            if (g_lastEquippedRodID == 2463) rodInfo = "Basic Fishing Rod";
            else if (g_lastEquippedRodID == 3333) rodInfo = "Titanium Fishing Rod";
            else if (g_lastEquippedRodID != 0) rodInfo = "Rod ID: " + std::to_string(g_lastEquippedRodID);

            if (g_goldenLureCount > 0) available_lures.push_back("Yellow Lure (" + std::to_string(g_goldenLureCount) + "x)");
            if (g_wormCount > 0) available_lures.push_back("Worm (" + std::to_string(g_wormCount) + "x)");
            if (g_pinkLureCount > 0) available_lures.push_back("Other Lure (" + std::to_string(g_pinkLureCount) + "x)");

            if (current_lure >= available_lures.size()) current_lure = 0;

            ImGui::Text("Fishing Automation"); ImGui::Spacing(); ImGui::Spacing();
            ImGui::BeginGroup();
            ImGui::BeginChild("AutoFishingPanel", ImVec2(panelWidth, 200), true);
            ImGui::SetCursorPos(ImVec2(15, 15)); ImGui::TextDisabled("Main Actions"); ImGui::Spacing();
            ImGui::SetCursorPosX(15); ImGui::Checkbox("Auto Fishing", &bot_IsActive);
            ImGui::SameLine(); ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.2f, 1.0f), "[Secure]");
            ImGui::SetCursorPosX(15); ImGui::Checkbox("Fast Auto Fishing", &opt_fast_auto_fishing);
            ImGui::SameLine(); ImGui::TextColored(ImVec4(0.9f, 0.2f, 0.2f, 1.0f), "[Risky]");
            ImGui::Spacing(); ImGui::Spacing();
            ImGui::SetCursorPosX(15); ImGui::TextDisabled("Press 'F4' for new coordinates.");
            ImGui::EndChild();
            ImGui::EndGroup(); ImGui::SameLine(); ImGui::BeginGroup();
            ImGui::BeginChild("EquipPanel", ImVec2(panelWidth, 200), true);
            ImGui::SetCursorPos(ImVec2(15, 15)); ImGui::TextDisabled("Equipment Setup"); ImGui::Spacing();

            ImGui::SetCursorPosX(15); ImGui::Text("Equipped Rod:");
            ImGui::SetCursorPosX(15); ImGui::TextColored(ImVec4(0.8f, 0.5f, 1.0f, 1.0f), rodInfo.c_str());
            ImGui::Spacing();

            ImGui::SetCursorPosX(15); ImGui::TextDisabled("Item in Hand (Scanner):");
            ImGui::SetCursorPosX(15);
            if (g_handBlockType == 0) ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Hand Empty");
            else ImGui::TextColored(ImVec4(0.5f, 0.8f, 1.0f, 1.0f), handInfo.c_str());

            ImGui::Spacing(); ImGui::Spacing();
            ImGui::SetCursorPosX(15); ImGui::Text("Select Lure:");
            ImGui::SetCursorPosX(15); ImGui::SetNextItemWidth(panelWidth - 30.0f);

            if (ImGui::BeginCombo("##lurecombo", available_lures[current_lure].c_str())) {
                for (int n = 0; n < available_lures.size(); n++) {
                    bool is_selected = (current_lure == n);
                    if (ImGui::Selectable(available_lures[n].c_str(), is_selected)) { current_lure = n; }
                    if (is_selected) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
            ImGui::EndChild(); ImGui::EndGroup();
        }

        ImGui::EndChild(); ImGui::End();

        ImGui::Render();
        pContext->OMSetRenderTargets(1, &mainRenderTargetView, NULL);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }

    return Orijinal_Present(pSwapChain, SyncInterval, Flags);
}

DWORD WINAPI MainThread(LPVOID lpParam) {
    AllocConsole();
    FILE* f;
    freopen_s(&f, "CONOUT$", "w", stdout);
    freopen_s(&f, "CONOUT$", "w", stderr);
    freopen_s(&f, "CONIN$", "r", stdin);
    printf("[+] Delta Injector started. Console active.\n");

    global_Base = 0;
    printf("[!] Waiting for GameAssembly.dll...\n");
    while ((global_Base = (uintptr_t)GetModuleHandleA("GameAssembly.dll")) == 0) Sleep(100);
    printf("[+] GameAssembly.dll found! Base Address: 0x%llX\n", global_Base);

    il2cpp_string_new = (il2cpp_string_new_t)GetProcAddress(GetModuleHandleA("GameAssembly.dll"), "il2cpp_string_new");

    D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;
    DXGI_SWAP_CHAIN_DESC scd; ZeroMemory(&scd, sizeof(scd));
    scd.BufferCount = 1; scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;

    HWND gameHwnd = FindWindowA(NULL, "Pixel Worlds");
    if (!gameHwnd) printf("[-] ERROR: Pixel Worlds window not found!\n");
    else {
        scd.OutputWindow = gameHwnd; scd.SampleDesc.Count = 1; scd.Windowed = TRUE; scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
        IDXGISwapChain* dummySwapChain; ID3D11Device* dummyDevice; ID3D11DeviceContext* dummyContext;
        HRESULT hr = D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, &featureLevel, 1, D3D11_SDK_VERSION, &scd, &dummySwapChain, &dummyDevice, NULL, &dummyContext);
        if (SUCCEEDED(hr)) {
            void** pVTable = *reinterpret_cast<void***>(dummySwapChain);
            Orijinal_Present = (Present_t)pVTable[8];
            dummySwapChain->Release(); dummyDevice->Release(); dummyContext->Release();
        }
    }

    if (MH_Initialize() == MH_OK) {
        HookAt(global_Base + fishStrikeUpdateRVA, &hkFishStrikeUpdate, reinterpret_cast<LPVOID*>(&Orijinal_FishStrikeUpdate));
        HookAt(global_Base + startMinigameRVA, &hkStartMiniGame, reinterpret_cast<LPVOID*>(&Orijinal_StartMiniGame));
        HookAt(global_Base + minigameUpdateRVA, &hkMinigameUpdate, reinterpret_cast<LPVOID*>(&Orijinal_MinigameUpdate));
        HookAt(global_Base + doVisualRefreshRVA, &hkDoVisualRefresh, reinterpret_cast<LPVOID*>(&Orijinal_DoVisualRefresh));
        HookAt(global_Base + fishCaughtActivateRVA, &hkFishCaughtActivate, reinterpret_cast<LPVOID*>(&Orijinal_FishCaughtActivate));
        HookAt(global_Base + playerUpdateRVA, &hkPlayerUpdate, reinterpret_cast<LPVOID*>(&Orijinal_PlayerUpdate));
        HookAt(global_Base + getRunSpeedRVA, &hkGetRunSpeed, reinterpret_cast<LPVOID*>(&Orijinal_GetRunSpeed));
        HookAt(global_Base + isGroundedRVA, &hkIsGrounded, reinterpret_cast<LPVOID*>(&Orijinal_IsGrounded));
        HookAt(global_Base + killPlayerRVA, &hkKillPlayer, reinterpret_cast<LPVOID*>(&Orijinal_KillPlayer));
        HookAt(global_Base + setPlayerNameLabelInfoRVA, &hkSetPlayerNameLabelInfo, reinterpret_cast<LPVOID*>(&Orijinal_SetPlayerName));
        HookAt(global_Base + combineIdAndNameRVA, &hkCombineIdAndName, reinterpret_cast<LPVOID*>(&Orijinal_CombineIdAndName));
        HookAt(global_Base + updatePlayerEntryValuesRVA, &hkUpdatePlayerEntryValues, reinterpret_cast<LPVOID*>(&Orijinal_UpdatePlayerEntryValues));

        if (Orijinal_Present != nullptr) HookAt((uintptr_t)Orijinal_Present, &hkPresent, reinterpret_cast<LPVOID*>(&Orijinal_Present));
        MH_EnableHook(MH_ALL_HOOKS);
    }

    while (true) {
        if (GetAsyncKeyState(VK_END) & 1) break;

        if (GetAsyncKeyState(VK_F4) & 1) {
            isCoordinateSaved = false; SetStatus("Please left-click on the water to select a new coordinate..."); Sleep(200);
        }

        if (!isCoordinateSaved) {
            HWND hwnd = FindWindowA(NULL, "Pixel Worlds");
            if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) && GetForegroundWindow() == hwnd && !show_menu) {
                GetCursorPos(&waterCoordinate); ScreenToClient(hwnd, &waterCoordinate);
                isCoordinateSaved = true; if (botStartTime == 0) botStartTime = time(NULL);
                lastActionTime = time(NULL); SetStatus("Coordinate Received! Bot Ready."); Sleep(500);
            }
            Sleep(50); continue;
        }

        if (!bot_IsActive) { Sleep(100); continue; }

        int idleSeconds = (int)difftime(time(NULL), lastActionTime);

        if (bot_StrikeLock && !bot_IsMiniGameActive && idleSeconds > 6) {
            bot_StrikeLock = false; SetStatus("Locked, resetting..."); lastActionTime = time(NULL);
        }
        else if (bot_IsMiniGameActive && idleSeconds > 40) {
            autoFixCount++; SetStatus("Minigame stuck, restarting!");
            SafeCloseMenu(); bot_StrikeLock = false; bot_TriggerStrike = false; bot_TriggerLand = false; bot_JustFinished = false;
            bot_IsMiniGameActive = false; Sleep(1000); MultiCoreCastRod(); lastActionTime = time(NULL);
        }
        else if (!bot_IsMiniGameActive && idleSeconds > 60) {
            autoFixCount++; SetStatus("Inactivity detected, casting.");
            SafeCloseMenu(); bot_StrikeLock = false; bot_TriggerStrike = false; bot_TriggerLand = false; bot_JustFinished = false;
            Sleep(1000); MultiCoreCastRod(); lastActionTime = time(NULL);
        }

        if (bot_TriggerStrike) { bot_TriggerStrike = false; SetStatus("FISH STRIKE! Catching..."); ClickSpaceHardware(50); }
        else if (bot_TriggerLand) { bot_TriggerLand = false; SetStatus("BAR FULL! Reeling in..."); ClickSpaceHardware(50); }
        else if (bot_JustFinished) {
            bot_JustFinished = false; SetStatus("Closing menu...");
            Sleep(500); SafeCloseMenu(); Sleep(1000);

            Sleep(GetRandomDelay(1000, 2500));

            SetStatus("Casting new lure...");
            HWND hw = FindWindowA(NULL, "Pixel Worlds");
            PostMessage(hw, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(waterCoordinate.x, waterCoordinate.y)); Sleep(100);
            PostMessage(hw, WM_LBUTTONUP, 0, MAKELPARAM(waterCoordinate.x, waterCoordinate.y));
            lastActionTime = time(NULL); SetStatus("Waiting for fish...");
        }
        else { Sleep(50); }
    }

    MH_DisableHook(MH_ALL_HOOKS); MH_Uninitialize();
    if (Orijinal_WndProc && window) SetWindowLongPtr(window, GWLP_WNDPROC, (LONG_PTR)Orijinal_WndProc);
    if (f) fclose(f); FreeConsole(); FreeLibraryAndExitThread((HMODULE)lpParam, 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule); CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)MainThread, hModule, 0, nullptr);
    }
    return TRUE;
}