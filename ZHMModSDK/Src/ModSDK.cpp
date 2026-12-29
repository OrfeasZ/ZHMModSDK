#include "ModSDK.h"

#include <msgpack.hpp>
#include <zstd.h>
#include <nlohmann/json.hpp>

#include "Functions.h"
#include "ModLoader.h"
#include "Globals.h"
#include "HookImpl.h"
#include "Hooks.h"
#include "Events.h"
#include "ini.h"
#include "Logging.h"
#include "IPluginInterface.h"
#include "PinRegistry.h"
#include "Util/ProcessUtils.h"
#include "Util/StringUtils.h"
#include "Util/HttpUtils.h"

#include "Rendering/Renderers/DirectXTKRenderer.h"
#include "Rendering/Renderers/ImGuiRenderer.h"

#include "Rendering/D3D12Hooks.h"
#include "Rendering/D3D12SwapChain.h"

#include "UI/Console.h"
#include "UI/MainMenu.h"
#include "UI/ModSelector.h"

#include "Glacier/ZComponent.h"
#include "Glacier/ZModule.h"
#include "Glacier/ZScene.h"
#include "Glacier/ZGameUIManager.h"
#include "Glacier/ZSpatialEntity.h"
#include "Glacier/ZActor.h"
#include "D3DUtils.h"
#include "Glacier/ZRender.h"

#include "Glacier/ZLobby.h"
#include "Glacier/ZRakNet.h"
#include "Multiplayer/Lobby.h"

#include <winhttp.h>
#include <Shlobj.h>
#include <Shlwapi.h>
#include <format>
#include <shellapi.h>
#include <simdjson.h>
#include <semver.hpp>
#include <limits.h>

#include <sentry.h>

#include "zhmmodsdk_rs.h"
#include "Glacier/ZPlayerRegistry.h"
#include "Glacier/ZServerProxyRoute.h"

// Needed for TaskDialogIndirect
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define G2_EXCEPTION_HANDLER_EXPORT "?G2DefaultRetailExceptionHandler@@YAJPEAU_EXCEPTION_POINTERS@@@Z"

typedef long(*G2DefaultRetailExceptionHandler_t)(EXCEPTION_POINTERS* ExceptionInfo);

G2DefaultRetailExceptionHandler_t GetG2ExceptionHandler() {
    HMODULE s_Module = GetModuleHandleA(nullptr);
    if (!s_Module) return nullptr;
    return (G2DefaultRetailExceptionHandler_t)GetProcAddress(s_Module, G2_EXCEPTION_HANDLER_EXPORT);
}

#if _DEBUG

#include "DebugConsole.h"

#endif

extern void SetupLogging(spdlog::level::level_enum p_LogLevel);

extern void FlushLoggers();

static std::string DescribeCodeAddress(uint64_t p_Address) {
    HMODULE s_Module = nullptr;

    if (!GetModuleHandleExA(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCSTR>(p_Address),
        &s_Module
    )) {
        return fmt::format("0x{:X}", p_Address);
    }

    char s_ModulePath[MAX_PATH] {};
    GetModuleFileNameA(s_Module, s_ModulePath, MAX_PATH);

    return fmt::format(
        "{}+0x{:X} (0x{:X})",
        PathFindFileNameA(s_ModulePath),
        p_Address - reinterpret_cast<uint64_t>(s_Module),
        p_Address
    );
}

static void LogCrashStack(const EXCEPTION_POINTERS* p_ExceptionInfo) {
    const auto s_Record = p_ExceptionInfo->ExceptionRecord;
    CONTEXT s_Context = *p_ExceptionInfo->ContextRecord;

    Logger::Error(
        "Unhandled exception 0x{:08X} at {}.",
        s_Record->ExceptionCode,
        DescribeCodeAddress(reinterpret_cast<uint64_t>(s_Record->ExceptionAddress))
    );

    if (s_Record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && s_Record->NumberParameters >= 2) {
        Logger::Error(
            "Access violation: {} 0x{:X}.",
            s_Record->ExceptionInformation[0] == 0 ? "read" : s_Record->ExceptionInformation[0] == 1 ? "write" : "execute",
            s_Record->ExceptionInformation[1]
        );
    }

    Logger::Error(
        "rax={:016X} rbx={:016X} rcx={:016X} rdx={:016X} rsi={:016X} rdi={:016X} rsp={:016X} rbp={:016X}",
        s_Context.Rax, s_Context.Rbx, s_Context.Rcx, s_Context.Rdx,
        s_Context.Rsi, s_Context.Rdi, s_Context.Rsp, s_Context.Rbp
    );

    Logger::Error(
        "r8={:016X} r9={:016X} r10={:016X} r11={:016X} r12={:016X} r13={:016X} r14={:016X} r15={:016X}",
        s_Context.R8, s_Context.R9, s_Context.R10, s_Context.R11,
        s_Context.R12, s_Context.R13, s_Context.R14, s_Context.R15
    );

    for (int i = 0; i < 64 && s_Context.Rip != 0; ++i) {
        Logger::Error("  [{}] {}", i, DescribeCodeAddress(s_Context.Rip));

        DWORD64 s_ImageBase = 0;
        const auto s_Function = RtlLookupFunctionEntry(s_Context.Rip, &s_ImageBase, nullptr);

        if (!s_Function) {
            // Leaf function or no unwind data, so the return address is on top of the stack.
            s_Context.Rip = *reinterpret_cast<DWORD64*>(s_Context.Rsp);
            s_Context.Rsp += 8;
            continue;
        }

        void* s_HandlerData = nullptr;
        DWORD64 s_EstablisherFrame = 0;

        RtlVirtualUnwind(
            UNW_FLAG_NHANDLER,
            s_ImageBase,
            s_Context.Rip,
            s_Function,
            &s_Context,
            &s_HandlerData,
            &s_EstablisherFrame,
            nullptr
        );
    }

    FlushLoggers();
}

static long LogCrashAndCallG2ExceptionHandler(EXCEPTION_POINTERS* p_ExceptionInfo) {
    LogCrashStack(p_ExceptionInfo);
    return GetG2ExceptionHandler()(p_ExceptionInfo);
}

extern void ClearLoggers();

ZHMSDK_API IModSDK* SDK() {
    return ModSDK::GetInstance();
}

extern "C" ZHMSDK_API const char* SDKVersion() {
    return ZHMMODSDK_VER;
}

ModSDK* ModSDK::g_Instance = nullptr;

ModSDK* ModSDK::GetInstance() {
    if (g_Instance == nullptr)
        g_Instance = new ModSDK();

    return g_Instance;
}

void ModSDK::DestroyInstance() {
    if (g_Instance == nullptr)
        return;

    // We request to pause the game as that increases our chances of succeeding at unloading
    // all our hooks, since less of them will be called.
    //if (Globals::GameUIManager->m_pGameUIManagerEntity.m_pInterfaceRef)
    //    Hooks::ZGameUIManagerEntity_TryOpenMenu->Call(
    //        Globals::GameUIManager->m_pGameUIManagerEntity.m_pInterfaceRef,
    //        EGameUIMenu::eUIMenu_PauseMenu,
    //        true
    //    );

    // We do this in a different thread so the game has time to pause.
    auto* s_ExitThread = CreateThread(
        nullptr,
        0,
        [](LPVOID) -> DWORD {
            Sleep(1000);
            delete g_Instance;
            g_Instance = nullptr;
            return 0;
    },
        nullptr,
        0,
        nullptr
    );

    WaitForSingleObject(s_ExitThread, INFINITE);
}

ModSDK::ModSDK() {
    g_Instance = this;

    LoadConfiguration();

#if _DEBUG
    m_DebugConsole = std::make_shared<DebugConsole>();
    SetupLogging(spdlog::level::trace);
#else
    SetupLogging(spdlog::level::info);
#endif

    m_ModLoader = std::make_shared<ModLoader>();

    m_UIConsole = std::make_shared<UI::Console>();
    m_UIMainMenu = std::make_shared<UI::MainMenu>();
    m_UIModSelector = std::make_shared<UI::ModSelector>();

    m_DirectXTKRenderer = std::make_shared<Rendering::Renderers::DirectXTKRenderer>();
    m_ImguiRenderer = std::make_shared<Rendering::Renderers::ImGuiRenderer>();
    m_D3D12Hooks = std::make_shared<Rendering::D3D12Hooks>();

    HMODULE s_Module = GetModuleHandleA(nullptr);

    m_ModuleBase = reinterpret_cast<uintptr_t>(s_Module) + Util::ProcessUtils::GetBaseOfCode(s_Module);
    m_SizeOfCode = Util::ProcessUtils::GetSizeOfCode(s_Module);
    m_ImageSize = Util::ProcessUtils::GetSizeOfImage(s_Module);

    // Check the exception handler can be resolved so we can notify the user if not.
    if (!GetG2ExceptionHandler())
        Logger::Warn("Failed to resolve G2DefaultRetailExceptionHandler export. The engine will not generate crash metrics!");
}

ModSDK::~ModSDK() {
    m_ModLoader.reset();

    HookRegistry::ClearDetoursWithContext(this);

    m_D3D12Hooks.reset();
    m_ImguiRenderer.reset();
    m_DirectXTKRenderer.reset();

    HookRegistry::DestroyHooks();
    Trampolines::ClearTrampolines();

#if _DEBUG
    FlushLoggers();
    ClearLoggers();

    m_DebugConsole.reset();
#endif

    if (m_EnableSentry.value_or(false)) {
        sentry_close();
    }
}

bool ModSDK::PatchCode(
    const char* p_Pattern,
    const char* p_Mask,
    void* p_NewCode,
    size_t p_CodeSize,
    ptrdiff_t p_Offset
) {
    return PatchCodeInternal(p_Pattern, p_Mask, p_NewCode, p_CodeSize, p_Offset, nullptr);
}

bool ModSDK::PatchCodeStoreOriginal(
    const char* p_Pattern,
    const char* p_Mask,
    void* p_NewCode,
    size_t p_CodeSize,
    ptrdiff_t p_Offset,
    void* p_OriginalCode
) {
    return PatchCodeInternal(p_Pattern, p_Mask, p_NewCode, p_CodeSize, p_Offset, p_OriginalCode);
}

bool ModSDK::PatchCodeInternal(
    const char* p_Pattern,
    const char* p_Mask,
    void* p_NewCode,
    size_t p_CodeSize,
    ptrdiff_t p_Offset,
    void* p_OriginalCode
) {
    if (!p_Pattern || !p_Mask || !p_NewCode || p_CodeSize == 0) {
        Logger::Error("Invalid parameters provided to PatchCode call.");
        return false;
    }

    const auto* s_Pattern = reinterpret_cast<const uint8_t*>(p_Pattern);
    const auto s_Target = Util::ProcessUtils::SearchPattern(
        ModSDK::GetInstance()->GetModuleBase(),
        ModSDK::GetInstance()->GetSizeOfCode(),
        s_Pattern,
        p_Mask
    );

    if (s_Target == 0) {
        Logger::Error("Could not find pattern in call to PatchCode. Game might have been updated.");
        return false;
    }

    auto* s_TargetPtr = reinterpret_cast<void*>(s_Target + p_Offset);

    if (p_OriginalCode != nullptr) memcpy(p_OriginalCode, s_TargetPtr, p_CodeSize);

    Logger::Debug(
        "Patching {} bytes of code at {} with new code from {}.",
        p_CodeSize,
        fmt::ptr(s_TargetPtr),
        p_NewCode
    );

    DWORD s_OldProtect;
    VirtualProtect(s_TargetPtr, p_CodeSize, PAGE_EXECUTE_READWRITE, &s_OldProtect);

    memcpy(s_TargetPtr, p_NewCode, p_CodeSize);

    VirtualProtect(s_TargetPtr, p_CodeSize, s_OldProtect, nullptr);

    return true;
}


void ModSDK::LoadConfiguration() {
    char s_ExePathStr[MAX_PATH];
    auto s_PathSize = GetModuleFileNameA(nullptr, s_ExePathStr, MAX_PATH);

    if (s_PathSize == 0)
        return;

    std::filesystem::path s_ExePath(s_ExePathStr);
    auto s_ExeDir = s_ExePath.parent_path();

    const auto s_IniPath = absolute(s_ExeDir / "mods.ini");

    mINI::INIFile s_File(s_IniPath.string());
    mINI::INIStructure s_Ini;

    // now we can read the file
    s_File.read(s_Ini);

    for (auto& s_Mod : s_Ini) {
        // We are looking for the sdk entry.
        if (Util::StringUtils::ToLowerCase(s_Mod.first) != "sdk")
            continue;

        if (s_Mod.second.has("noui") && s_Mod.second.get("noui") == "true") {
            m_UIEnabled = false;
            MessageBoxA(
                nullptr,
                "WARNING: The mod SDK UI is currently disabled!\n\nIf you want to re-enable it, remove the 'noui = true' line from Retail/mods.ini and restart your game.",
                "Mod SDK Warning",
                MB_OK | MB_ICONWARNING
            );
        }

        if (s_Mod.second.has("console_key") && !s_Mod.second.get("console_key").empty()) {
            // Try to parse its value as a uint8_t.
            try {
                m_ConsoleScanCode = std::stoul(s_Mod.second.get("console_key"), nullptr, 0);
            }
            catch (const std::exception&) {
                Logger::Error("Could not parse console key value from mod.ini. Using default value.");
            }
        }

        if (s_Mod.second.has("ui_toggle_key") && !s_Mod.second.get("ui_toggle_key").empty()) {
            // Try to parse its value as a uint8_t.
            try {
                m_UIToggleScanCode = std::stoul(s_Mod.second.get("ui_toggle_key"), nullptr, 0);
            }
            catch (const std::exception&) {
                Logger::Error("Could not parse ui_toggle_key value from mod.ini. Using default value.");
            }
        }

        if (s_Mod.second.has("ignore_version")) {
            m_IgnoredVersion = s_Mod.second.get("ignore_version");
        }

        if (s_Mod.second.has("disable_update_check")) {
            m_DisableUpdateCheck = true;
        }

        if (s_Mod.second.has("shown_ui_toggle_warning")) {
            m_HasShownUIToggleWarning = true;
        }

        if (s_Mod.second.has("force_load")) {
            m_ForceLoad = true;
        }

        if (s_Mod.second.has("crash_reporting")) {
            const auto s_Value = s_Mod.second.get("crash_reporting");
            m_EnableSentry = s_Value == "true" || s_Value == "1";
        }

        if (s_Mod.second.has("auto_load_scene")) {
            const auto s_Value = s_Mod.second.get("auto_load_scene");
            m_AutoLoadScene = s_Value;
        }

        if (s_Mod.second.has("game_state_logging")) {
            const auto s_Value = s_Mod.second.get("game_state_logging");
            m_IsGameStateLoggingEnabled = s_Value == "true" || s_Value == "1";
        }

        if (s_Mod.second.has("scene_loading_logging")) {
            const auto s_Value = s_Mod.second.get("scene_loading_logging");
            m_IsSceneLoadingLoggingEnabled = s_Value == "true" || s_Value == "1";
        }

        if (s_Mod.second.has("scaleform_logging")) {
            const auto s_Value = s_Mod.second.get("scaleform_logging");
            m_IsScaleformLoggingEnabled = s_Value == "true" || s_Value == "1";
        }

        if (s_Mod.second.has("use_game_cursor")) {
            const auto s_Value = s_Mod.second.get("use_game_cursor");
            m_UseGameCursor = s_Value == "true" || s_Value == "1";
        }
    }
}

void ModSDK::SetHasShownUIToggleWarning() {
    m_HasShownUIToggleWarning.store(true, std::memory_order_release);

    UpdateSDKIni(
        [&](auto& s_SdkMap) {
            s_SdkMap.set("shown_ui_toggle_warning", "true");
    }
    );
}

std::pair<uint32_t, std::string> ModSDK::RequestLatestVersion() {
    // Initialize WinHTTP session
    HINTERNET s_Session = WinHttpOpen(
        L"ZHMModSDK/1.0",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );

    if (!s_Session) {
        throw std::runtime_error("WinHttpOpen failed");
    }

    // Smart pointer for automatic cleanup
    std::unique_ptr<void, decltype(&WinHttpCloseHandle)> s_SessionHandle(s_Session, &WinHttpCloseHandle);

    HINTERNET s_Connect = WinHttpConnect(s_SessionHandle.get(), L"api.github.com", 443, 0);

    if (!s_Connect) {
        throw std::runtime_error("WinHttpConnect failed");
    }

    std::unique_ptr<void, decltype(&WinHttpCloseHandle)> s_ConnectHandle(s_Connect, &WinHttpCloseHandle);

    // Create an HTTP request handle
    HINTERNET s_Request = WinHttpOpenRequest(
        s_ConnectHandle.get(),
        L"GET",
        L"/repos/OrfeasZ/ZHMModSDK/releases",
        nullptr,
        WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        WINHTTP_FLAG_SECURE
    );

    if (!s_Request) {
        throw std::runtime_error("WinHttpOpenRequest failed");
    }

    std::unique_ptr<void, decltype(&WinHttpCloseHandle)> s_RequestHandle(s_Request, &WinHttpCloseHandle);

    // Send a request
    if (!WinHttpSendRequest(
        s_RequestHandle.get(),
        WINHTTP_NO_ADDITIONAL_HEADERS,
        0,
        WINHTTP_NO_REQUEST_DATA,
        0,
        0,
        0
    )) {
        throw std::runtime_error("WinHttpSendRequest failed");
    }

    // End the request
    if (!WinHttpReceiveResponse(s_RequestHandle.get(), nullptr)) {
        throw std::runtime_error("WinHttpReceiveResponse failed");
    }

    // Get status code
    DWORD s_StatusCode = 0;
    DWORD s_StatusCodeSize = sizeof(s_StatusCode);
    WinHttpQueryHeaders(
        s_RequestHandle.get(),
        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,
        &s_StatusCode,
        &s_StatusCodeSize,
        WINHTTP_NO_HEADER_INDEX
    );

    // Read response data
    DWORD s_ResponseSize = 0;
    std::string s_Response;

    do {
        if (!WinHttpQueryDataAvailable(s_RequestHandle.get(), &s_ResponseSize)) {
            throw std::runtime_error("WinHttpQueryDataAvailable failed");
        }

        if (s_ResponseSize > 0) {
            // Read up to 128kb at a time.
            const auto s_SizeToRead = std::min<size_t>(s_ResponseSize, 128 * 1024);
            std::unique_ptr<char[]> s_Buffer(new char[s_SizeToRead]);

            DWORD s_BytesRead;
            if (WinHttpReadData(s_RequestHandle.get(), s_Buffer.get(), s_SizeToRead, &s_BytesRead)) {
                s_Response.append(s_Buffer.get(), s_BytesRead);
            }
        }
    }
    while (s_ResponseSize > 0);

    return { s_StatusCode, s_Response };
}

void ModSDK::ShowVersionNotice(const std::string& p_Version) {
    const auto s_ContentStr = std::format(
        "A new version of the Mod SDK ({}) is available.\nYou can update by downloading it and replacing "
        "the current version.\n\nKeep in mind you might also have to update any additional mods you have "
        "installed.",
        p_Version
    );

    // Convert to wide string.
    const auto s_ContentSize = MultiByteToWideChar(CP_UTF8, 0, s_ContentStr.c_str(), -1, nullptr, 0);
    std::wstring s_WideContent(s_ContentSize, 0);
    MultiByteToWideChar(CP_UTF8, 0, s_ContentStr.c_str(), -1, s_WideContent.data(), s_ContentSize);

    TASKDIALOGCONFIG s_Config = { 0 };
    s_Config.cbSize = sizeof(s_Config);
    s_Config.hInstance = GetModuleHandle(nullptr);
    s_Config.dwFlags = TDF_ENABLE_HYPERLINKS | TDF_USE_COMMAND_LINKS;
    s_Config.dwCommonButtons = TDCBF_CLOSE_BUTTON;
    s_Config.pszMainIcon = TD_INFORMATION_ICON;
    s_Config.pszWindowTitle = L"ZHM Mod SDK - Update Available";
    s_Config.pszMainInstruction = L"A new SDK update is available!";
    s_Config.pszContent = s_WideContent.c_str();

    TASKDIALOG_BUTTON s_Buttons[] = {
        {1337, L"Download update\nUpdate must be manually applied after being downloaded."},
        {1338, L"View update notes\nOpen a page with the update notes for the new version."},
        {1339, L"Ignore this version\nSkip this update and further update notifications for this version."},
    };

    s_Config.pButtons = s_Buttons;
    s_Config.cButtons = 3;

    struct TaskDialogCallbackData {
        std::string Version;
    };

    auto* s_CallbackData = new TaskDialogCallbackData();
    s_CallbackData->Version = p_Version;

    s_Config.lpCallbackData = reinterpret_cast<LONG_PTR>(s_CallbackData);
    s_Config.pfCallback = [](HWND hWnd, UINT type, WPARAM wParam, LPARAM lParam, LONG_PTR data) -> HRESULT {
        auto* s_CallbackData = reinterpret_cast<TaskDialogCallbackData*>(data);

        if (type == TDN_DESTROYED) {
            delete s_CallbackData;
            return S_OK;
        }
        else if (type == TDN_BUTTON_CLICKED) {
            if (wParam == 1337) {
                const auto s_DownloadURL = std::format(
                    "https://github.com/OrfeasZ/ZHMModSDK/releases/download/{}/ZHMModSDK-Release.zip",
                    s_CallbackData->Version
                );

                ShellExecuteA(nullptr, "open", s_DownloadURL.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
            else if (wParam == 1338) {
                const auto s_ReleaseURL = std::format(
                    "https://github.com/OrfeasZ/ZHMModSDK/releases/tag/{}",
                    s_CallbackData->Version
                );

                ShellExecuteA(nullptr, "open", s_ReleaseURL.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
            else if (wParam == 1339) {
                // Ignore this version.
                ModSDK::GetInstance()->SkipVersionUpdate(s_CallbackData->Version);
            }
        }

        return S_OK;
        };

    TaskDialogIndirect(&s_Config, nullptr, nullptr, nullptr);
}

// Write the version to skip update notifications for to the mods.ini file.
void ModSDK::SkipVersionUpdate(const std::string& p_Version) {
    UpdateSDKIni(
        [&](auto& s_SdkMap) {
            s_SdkMap.set("ignore_version", p_Version);
    }
    );
}

bool ModSDK::CheckForUpdates() const {
    if (m_DisableUpdateCheck) {
        Logger::Debug("Update check disabled. Skipping.");
        return false;
    }

    // Try to get latest version from GitHub.
    std::pair<uint32_t, std::string> s_VersionCheckResult;

    try {
        Logger::Info("Checking for updates...");
        s_VersionCheckResult = RequestLatestVersion();
    }
    catch (const std::exception& e) {
        Logger::Error("Could not check for updates: {}", e.what());
        return false;
    }

    if (s_VersionCheckResult.first != 200) {
        Logger::Error("Could not check for updates: HTTP status code {}", s_VersionCheckResult.first);
        return false;
    }

    // Parse the JSON response with simdjson.
    try {
        simdjson::ondemand::parser s_Parser;
        const auto s_Json = simdjson::padded_string(s_VersionCheckResult.second);
        simdjson::ondemand::document s_JsonMsg = s_Parser.iterate(s_Json);

        // Get tag name of the latest release (top of the list).
        std::string_view s_LatestVersion = s_JsonMsg.get_array().at(0)["tag_name"].get_string();

        // Check if we should ignore this version.
        if (m_IgnoredVersion == s_LatestVersion) {
            Logger::Info("Ignoring update notification for version {}.", s_LatestVersion);
            return false;
        }

        // Strip v prefix.
        const std::string s_LatestVersionStr(s_LatestVersion.substr(1));

        // Compare the latest version with the current version.
        const auto s_CurrentVersion = semver::from_string(SDKVersion());
        const auto s_LatestSemver = semver::from_string(s_LatestVersionStr);

        if (s_LatestSemver > s_CurrentVersion) {
            Logger::Info("A new version of the Mod SDK is available: {}.", s_LatestVersion);
            ShowVersionNotice(std::string(s_LatestVersion));
            return true;
        }
        else {
            Logger::Info("Mod SDK is up to date.");
            return false;
        }
    }
    catch (const simdjson::simdjson_error& e) {
        Logger::Error("Could not parse JSON response: {}", e.what());
    }
    catch (const std::exception& e) {
        Logger::Error("An error occurred while checking for updates: {}", e.what());
    }

    return false;
}

// Built-in console commands
void ModSDK::OnConsoleCommand(void* p_Context, TArray<ZString>& p_Args) {
    if (p_Args.size() == 1) {
        if (p_Args[0] == "unloadall") {
            ModSDK::GetInstance()->GetModLoader()->UnloadAllMods();
        }
        else if (p_Args[0] == "reloadall") {
            ModSDK::GetInstance()->GetModLoader()->ReloadAllMods();
        }
    }

    if (p_Args.size() == 2) {
        if (p_Args[0] == "load") {
            ModSDK::GetInstance()->GetModLoader()->LoadMod(p_Args[1].c_str(), true);
        }
        else if (p_Args[0] == "unload") {
            ModSDK::GetInstance()->GetModLoader()->UnloadMod(p_Args[1].c_str());
        }
        else if (p_Args[0] == "reload") {
            ModSDK::GetInstance()->GetModLoader()->ReloadMod(p_Args[1].c_str());
        }
        else if (p_Args[0] == "config") {
            ZConfigCommand* s_ConfigCommand = ZConfigCommand::Get(p_Args[1]);

            if (!s_ConfigCommand) {
                Logger::Error("[ZConfigCommand] Invalid command.");
                return;
            }

            switch (s_ConfigCommand->GetType()) {
                case ZConfigCommand::ECLASSTYPE::ECLASS_FLOAT:
                    Logger::Info(
                        "[ZConfigCommand] {} - float - {}",
                        p_Args[1],
                        s_ConfigCommand->As<ZConfigFloat>()->GetValue()
                    );
                    return;
                case ZConfigCommand::ECLASSTYPE::ECLASS_INT:
                    Logger::Info(
                        "[ZConfigCommand] {} - int - {}",
                        p_Args[1],
                        s_ConfigCommand->As<ZConfigInt>()->GetValue()
                    );
                    return;
                case ZConfigCommand::ECLASSTYPE::ECLASS_STRING:
                    Logger::Info(
                        "[ZConfigCommand] {} - string - \"{}\"",
                        p_Args[1],
                        s_ConfigCommand->As<ZConfigString>()->GetValue()
                    );
                    return;
                case ZConfigCommand::ECLASSTYPE::ECLASS_UNKNOWN:
                    Logger::Error("[ZConfigCommand] Unsupported command type (ECLASS_UNKNOWN).");
                    return;
            }
        }
    }

    if (p_Args.size() == 3) {
        if (p_Args[0] == "config") {
            ZConfigCommand* s_ConfigCommand = ZConfigCommand::Get(p_Args[1]);

            if (!s_ConfigCommand) {
                Logger::Info("[ZConfigCommand] Invalid command.");
                return;
            }

            // Now we validate the input, we technically don't need to do this as it'll be done by the engine function
            // we call. But we do this to provide output to the user.
            switch (s_ConfigCommand->GetType()) {
                case ZConfigCommand::ECLASSTYPE::ECLASS_FLOAT: {
                    try {
                        size_t s_ParsedLength;
                        static_cast<void>(std::stof(p_Args[2].c_str(), &s_ParsedLength));

                        if (s_ParsedLength != p_Args[2].size()) {
                            Logger::Error(
                                "[ZConfigCommand] Invalid input (float), not all characters provided were processed."
                            );
                            return;
                        }
                    }
                    catch (const std::invalid_argument&) {
                        Logger::Error(
                            "[ZConfigCommand] Invalid input (float), input does not represent a float."
                        );
                        return;
                    }
                    catch (const std::out_of_range&) {
                        Logger::Error("[ZConfigCommand] Invalid input (float), float is out of range.");
                        return;
                    }
                    break;
                }
                case ZConfigCommand::ECLASSTYPE::ECLASS_INT: {
                    try {
                        size_t s_ParsedLength;
                        unsigned long s_Value = std::stoul(p_Args[2].c_str(), &s_ParsedLength);

                        if (s_ParsedLength != p_Args[2].size()) {
                            Logger::Error(
                                "[ZConfigCommand] Invalid input (integer), not all characters provided were processed."
                            );
                            return;
                        }

                        if (s_Value > (std::numeric_limits<unsigned int>::max)()) {
                            Logger::Error("[ZConfigCommand] Invalid input (integer), out of u32 range.");
                            return;
                        }
                    }
                    catch (const std::invalid_argument&) {
                        Logger::Error(
                            "[ZConfigCommand] Invalid input (integer), input does not represent a integer."
                        );
                        return;
                    }
                    catch (const std::out_of_range&) {
                        Logger::Error("[ZConfigCommand] Invalid input (integer), integer is out of range.");
                        return;
                    }

                    break;
                }
                case ZConfigCommand::ECLASSTYPE::ECLASS_STRING: {
                    if (p_Args[2].size() >= 256) {
                        Logger::Error(
                            "[ZConfigCommand] Invalid input (string), maximum length of 255 exceeded."
                        );
                        return;
                    }

                    break;
                }
                case ZConfigCommand::ECLASSTYPE::ECLASS_UNKNOWN:
                    Logger::Error("[ZConfigCommand] Unsupported command type (ECLASS_UNKNOWN).");
                    return;
            }

            Functions::ZConfigCommand_ExecuteCommand->Call(p_Args[1].c_str(), p_Args[2].c_str());

            Logger::Info(R"([ZConfigCommand] Set "{}" to "{}")", p_Args[1], p_Args[2]);
        }
    }
}

bool ModSDK::Startup() {
#if _DEBUG
    m_DebugConsole->StartRedirecting();
#endif

    // If there's at least 3 failures, we probably have a problem.
    // Unless the bypass flag is set, show a message and exit.
    if (g_Failures >= 3 && !m_ForceLoad) {
        Logger::Error("Too many errors occurred ({}). Unloading SDK.", g_Failures);

        // Remove detours.
        HookRegistry::ClearDetoursWithContext(this);
        m_D3D12Hooks.reset();
        HookRegistry::DestroyHooks();
        Trampolines::ClearTrampolines();

        std::thread s_VersionCheckThread(
            [] {
                if (!GetInstance()->CheckForUpdates()) {
                    MessageBoxA(
                        nullptr,
                        "The Mod SDK has encountered too many errors and will now unload itself. This can usually happen after a game update, "
                        "but no new version of the SDK is available yet (or you've disabled update checks).\n"
                        "\n"
                        "You can check for updates manually by going to:\n"
                        "https://github.com/OrfeasZ/ZHMModSDK",
                        "Mod SDK Error",
                        MB_OK | MB_ICONERROR
                    );
                }
        }
        );

        s_VersionCheckThread.detach();

        // Not returning false here for a full unload because of deadlocks.
        return true;
    }

    ResolveSmfDeploymentPath();

    UpdateResourceIDsDownload();
    UpdateLocalizationKeysDownload();

    m_ModLoader->Startup();

    // Notify all loaded mods that the engine has initialized once it has.
    Hooks::Engine_Init->AddDetour(this, &ModSDK::Engine_Init);
    Hooks::EOS_Platform_Create->AddDetour(this, &ModSDK::EOS_Platform_Create);
    Hooks::DrawScaleform->AddDetour(this, &ModSDK::DrawScaleform);
    Hooks::ZEntitySceneContext_LoadScene->AddDetour(this, &ModSDK::OnLoadScene);
    Hooks::ZEntitySceneContext_ClearScene->AddDetour(this, &ModSDK::OnClearScene);

    Hooks::ZUserChannelContractsProxyBase_GetForPlay2->AddDetour(
        this,
        &ModSDK::ZUserChannelContractsProxyBase_GetForPlay2
    );

    Hooks::ZLevelManager_SetGameState->AddDetour(this, &ModSDK::ZLevelManager_SetGameState);
    Hooks::ZEntitySceneContext_SetLoadingStage->AddDetour(this, &ModSDK::ZEntitySceneContext_SetLoadingStage);

    Hooks::Scaleform_GFx_AS3_MovieRoot_Output->AddDetour(this, &ModSDK::Scaleform_GFx_AS3_MovieRoot_Output);

    m_D3D12Hooks->Startup();

    // Patch mutex creation to allow multiple instances.
    uint8_t s_NopBytes[84] = { 0x90 };
    memset(s_NopBytes, 0x90, 84);
    if (!PatchCode(
        "\x4C\x8D\x05\x00\x00\x00\x00\xBA\x00\x00\x00\x00\x33\xC9\xFF\x15",
        "xxx????x????xxxx",
        s_NopBytes,
        84,
        0
    )) {
        Logger::Warn(
            "Could not patch multi-instance detection. You will not be able to launch the game more than once."
        );
    }

    // Patch call to SetUnhandledExceptionFilter to nop it out.
    if (!PatchCode(
        "\xFF\x15\x00\x00\x00\x00\x48\x8D\x8D\xE0\x01\x00\x00",
        "xx????xxxxxxx",
        s_NopBytes,
        6,
        0
    )) {
        Logger::Warn("Could not patch SetUnhandledExceptionFilter. Crash reporting will not work.");
    }

    PatchResourcePackageLimit();

    UnlockLaunchParams();

    // Setup custom multiplayer code.
    //Multiplayer::Lobby::Setup();

    if (!m_DisableUpdateCheck) {
        std::thread s_VersionCheckThread(
            [&]() {
                CheckForUpdates();
        }
        );

        s_VersionCheckThread.detach();
    }

    // Register built-in console commands
    Events::OnConsoleCommand->AddListener(this, &OnConsoleCommand);

    return true;
}

void ModSDK::UnlockLaunchParams() {
    // These jumps skip the allowlist lookup and land on the code that applies an allowed parameter.
    uint8_t s_ApplyApplicationOption[] = { 0xEB, 0x66, 0x90, 0x90, 0x90, 0x90 };
    uint8_t s_ApplyConsoleCommand[] = { 0xEB, 0x72, 0x90, 0x90, 0x90, 0x90 };

    if (!PatchCode(
        "\x48\x89\x5C\x24\x08\x48\x89\x6C\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xEC\x30\x49\x8B\xF0\x48\x8B\xEA"
        "\x48\x8B\xF9\xE8\x00\x00\x00\x00\x48\x8D\x54\x24\x20\x48\x8B\xCD\xE8\x00\x00\x00\x00\x4C\x8B\x1D\x00\x00"
        "\x00\x00\x48\x8B\x5C\x24\x28\x4D\x8B\x4B\x18\x4D\x85\xC9\x0F\x84\xA1\x00\x00\x00",
        "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx????xxxxxxxxx????xxx????xxxxxxxxxxxxxxxxxx",
        s_ApplyApplicationOption,
        sizeof(s_ApplyApplicationOption),
        0x42
    )) {
        Logger::Warn("Could not patch the launch option allowlist. Only the game's allowed -ao options will work.");
    }

    if (!PatchCode(
        "\x48\x89\x5C\x24\x08\x48\x89\x74\x24\x10\x48\x89\x7C\x24\x18\x4C\x89\x74\x24\x20\x55\x48\x8D\x6C\x24\xA9"
        "\x48\x81\xEC\xE0\x00\x00\x00\x4D\x8B\xF0\x48\x8B\xF2\x48\x8B\xF9\xE8\x00\x00\x00\x00\x48\x8D\x55\xC7\x48"
        "\x8B\xCE\xE8\x00\x00\x00\x00\x4C\x8B\x1D\x00\x00\x00\x00\x48\x8B\x5D\xCF\x4D\x8B\x4B\x18\x4D\x85\xC9\x0F"
        "\x84\x17\x02\x00\x00",
        "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx????xxxxxxxx????xxx????xxxxxxxxxxxxxxxxx",
        s_ApplyConsoleCommand,
        sizeof(s_ApplyConsoleCommand),
        0x4D
    )) {
        Logger::Warn(
            "Could not patch the launch console command allowlist. Only the game's allowed ConsoleCmd parameters will work."
        );
    }
}

// Pass the exception information to the engine so it can generate its own crash metrics.
sentry_value_t ModSDK_OnCrashCallback(const sentry_ucontext_t* uctx, sentry_value_t event, void* closure) {
    LogCrashStack(&uctx->exception_ptrs);

    G2DefaultRetailExceptionHandler_t G2DefaultRetailExceptionHandler = GetG2ExceptionHandler();
    if (!G2DefaultRetailExceptionHandler)
    {
        Logger::Warn("ModSDK_OnCrashCallback - Could not get G2DefaultRetailExceptionHandler");
        return event;
    }

    G2DefaultRetailExceptionHandler(const_cast<EXCEPTION_POINTERS*>(&uctx->exception_ptrs));

    return event;
}

void ModSDK::ThreadedStartup() {
    if (m_EnableSentry.value_or(false)) {
        sentry_options_t* options = sentry_options_new();

        sentry_options_set_dsn(
            options,
            "https://10110a45be28f09d9727f423ac6abc07@o4510104306909184.ingest.de.sentry.io/4510104308154448"
        );

        // Set db path to %LocalAppData%/ZHMModSDK/
        PWSTR s_LocalAppDataPath;
        if (SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &s_LocalAppDataPath) == S_OK) {
            const std::wstring s_DbPath = std::wstring(s_LocalAppDataPath) + L"\\ZHMModSDK";
            sentry_options_set_database_pathw(options, s_DbPath.c_str());
        }

        sentry_options_set_release(options, "ZHMModSDK@" ZHMMODSDK_VER);
        sentry_options_set_debug(options, 0);
        sentry_options_set_on_crash(options, ModSDK_OnCrashCallback, NULL);
        sentry_init(options);
    }
    else if (GetG2ExceptionHandler()) {
        // If sentry is not enabled, default to the engine's exception handler.
        SetUnhandledExceptionFilter(LogCrashAndCallG2ExceptionHandler);
    }

    // If the engine is already initialized, inform the mods.
    if (Globals::Hitman5Module->IsEngineInitialized())
        OnEngineInit();
}

void ModSDK::OnDrawMenu() const {
    m_ModLoader->LockRead();

    for (auto& s_Mod : m_ModLoader->GetLoadedMods()) {
        s_Mod->OnDrawMenu();
    }

    m_ModLoader->UnlockRead();
}

void ModSDK::OnDrawUI(bool p_HasFocus) {
    m_UIConsole->Draw(p_HasFocus);
    m_UIMainMenu->Draw(p_HasFocus);
    m_UIModSelector->Draw(p_HasFocus);

    // If crash reporting is not configured, ask the user if they want to enable it.
    if (!m_EnableSentry.has_value()) {
        if (!p_HasFocus) {
            SDK()->RequestUIFocus();
        }

        // Show window in the middle of the screen.
        ImGui::SetNextWindowPos(
            ImGui::GetMainViewport()->GetCenter(),
            ImGuiCond_Always,
            ImVec2(0.5f, 0.5f)
        );

        ImGui::PushFont(SDK()->GetImGuiBlackFont());
        ImGui::Begin(
            "Enable Crash Reporting?",
            nullptr,
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse
        );
        ImGui::PushFont(SDK()->GetImGuiRegularFont());

        ImGui::Text(
            "Do you want to send crash information to the developers, which can be used to debug and fix issues?"
        );

        ImGui::Text(
            "Crash reports will be kept for 30 days and may include sensitive information, such as your Windows username."
        );

        ImGui::Text("You can always change this setting later by modifying the 'crash_reporting' setting in mods.ini.");

        ImGui::NewLine();

        auto& s_Style = ImGui::GetStyle();

        ImVec2 s_ButtonSize(100.f, 0.f);
        float s_WidthNeeded = s_ButtonSize.x + s_Style.ItemSpacing.x + s_ButtonSize.x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - s_WidthNeeded);

        if (ImGui::Button("Disable", s_ButtonSize)) {
            m_EnableSentry = false;
            UpdateSDKIni(
                [&](auto& s_SdkMap) {
                    s_SdkMap.set("crash_reporting", "false");
            }
            );
        }

        ImGui::SameLine();

        if (ImGui::Button("Enable", s_ButtonSize)) {
            m_EnableSentry = true;
            UpdateSDKIni(
                [&](auto& s_SdkMap) {
                    s_SdkMap.set("crash_reporting", "true");
            }
            );
        }

        ImGui::PopFont();
        ImGui::End();
        ImGui::PopFont();
    }

    m_ModLoader->LockRead();

    for (auto& s_Mod : m_ModLoader->GetLoadedMods())
        s_Mod->OnDrawUI(p_HasFocus);

    m_ModLoader->UnlockRead();
}

void ModSDK::OnDraw3D() const {
    m_ModLoader->LockRead();

    const bool s_IsFrustumCullingEnabled = m_DirectXTKRenderer->IsFrustumCullingEnabled();
    const bool s_IsDistanceCullingEnabled = m_DirectXTKRenderer->IsDistanceCullingEnabled();
    const float s_MaxDrawDistance = m_DirectXTKRenderer->GetMaxDrawDistance();

    for (auto& s_Mod : m_ModLoader->GetLoadedMods()) {
        s_Mod->OnDraw3D(m_DirectXTKRenderer.get());

        m_DirectXTKRenderer->SetFrustumCullingEnabled(s_IsFrustumCullingEnabled);
        m_DirectXTKRenderer->SetDistanceCullingEnabled(s_IsDistanceCullingEnabled);
        m_DirectXTKRenderer->SetMaxDrawDistance(s_MaxDrawDistance);
    }

    m_ModLoader->UnlockRead();
}

void ModSDK::OnDepthDraw3D() const {
    m_ModLoader->LockRead();

    const bool s_IsFrustumCullingEnabled = m_DirectXTKRenderer->IsFrustumCullingEnabled();
    const bool s_IsDistanceCullingEnabled = m_DirectXTKRenderer->IsDistanceCullingEnabled();
    const float s_MaxDrawDistance = m_DirectXTKRenderer->GetMaxDrawDistance();

    for (auto& s_Mod : m_ModLoader->GetLoadedMods()) {
        s_Mod->OnDepthDraw3D(m_DirectXTKRenderer.get());

        m_DirectXTKRenderer->SetFrustumCullingEnabled(s_IsFrustumCullingEnabled);
        m_DirectXTKRenderer->SetDistanceCullingEnabled(s_IsDistanceCullingEnabled);
        m_DirectXTKRenderer->SetMaxDrawDistance(s_MaxDrawDistance);
    }

    m_ModLoader->UnlockRead();
}

void ModSDK::OnModLoaded(const std::string& p_Name, IPluginInterface* p_Mod, bool p_LiveLoad) {
    p_Mod->SetupUI();
    p_Mod->Init();

    if (p_LiveLoad && Globals::Hitman5Module->IsEngineInitialized())
        p_Mod->OnEngineInitialized();

    Logger::Info("Mod {} successfully loaded.", p_Name);
}

void ModSDK::OnModUnloading(const std::string& p_Name, IPluginInterface* p_Mod) {
    p_Mod->CleanupUI();
}

void ModSDK::OnModUnloaded(const std::string& p_Name) {}

void ModSDK::OnEngineInit() {
    Logger::Debug("Engine was initialized.");

    if (m_EnableSentry.value_or(false)) {
        // Re-install here to overwrite any exception handlers the game might have set.
        sentry_reinstall_backend();
    }

    if (m_UIEnabled) {
        m_DirectXTKRenderer->OnEngineInitialized();
        m_ImguiRenderer->OnEngineInitialized();
    }

    /*if (Globals::ZProfileServerPageProxyBase_m_aRouteMap) {
        for (auto s_Pair : *Globals::ZProfileServerPageProxyBase_m_aRouteMap) {
            Logger::Debug("Route map: {} -> {}", s_Pair->first.c_str(), s_Pair->second->m_sUrl);

            if (s_Pair->first == "hub") {
                const auto s_OriginalFn = s_Pair->second->m_fnExecute;

                s_Pair->second->m_fnExecute = [=](
                    const ZDynamicObject& p_Request,
                    std::function<void(const ZDynamicObject&)> p_OkCb,
                    std::function<void(int)> p_ErrorCb,
                    ZAsyncContext* p_AsyncContext,
                    const SHttpRequestBehavior& p_Behavior
                ) {
                            const auto s_NewOkCb = [=](const ZDynamicObject& p_Response) {
                                ZDynamicObject s_NewResponse = p_Response;

                                // Insert custom tile to dashboard.
                                auto s_NewDestination = ZDynamicObject::Object();
                                s_NewDestination["Location"] = ZDynamicObject::Object();
                                s_NewDestination["Location"]["Id"] = "CUSTOM_MISSIONS"_zs;
                                s_NewDestination["Location"]["Guid"] = "a8b5e0a0-e7d7-4c0f-a5a1-b2d5c1e5d1d2"_zs;
                                s_NewDestination["Location"]["Type"] = "location"_zs;
                                s_NewDestination["Location"]["Subtype"] = "location"_zs;
                                s_NewDestination["Location"]["RMTPrice"] = -1.0f;
                                s_NewDestination["Location"]["GamePrice"] = -1.0f;
                                s_NewDestination["Location"]["IsPurchasable"] = false;
                                s_NewDestination["Location"]["IsPublished"] = true;
                                s_NewDestination["Location"]["IsDroppable"] = false;
                                s_NewDestination["Location"]["Capabilities"] = ZDynamicObject::Array();
                                s_NewDestination["Location"]["Qualities"] = ZDynamicObject::Object();
                                s_NewDestination["Location"]["Properties"] = ZDynamicObject::Object();
                                s_NewDestination["Location"]["Properties"]["Quality"] = ""_zs;

                                s_NewDestination["Location"]["Properties"]["Icon"] =
                                        "images/locations/LOCATION_siberia/tile.jpg"_zs;

                                s_NewDestination["Location"]["Properties"]["Background"] =
                                        "images/locations/LOCATION_siberia/background.jpg"_zs;

                                s_NewDestination["Location"]["Properties"]["DlcImage"] =
                                        "images/livetile/dlc/tile_hitman3.jpg"_zs;

                                s_NewDestination["Location"]["Properties"]["DlcName"] =
                                        "GAME_STORE_METADATA_S3_GAME_TITLE"_zs;

                                s_NewDestination["Location"]["Properties"]["Season"] = 1.0f;
                                s_NewDestination["Location"]["Properties"]["Order"] = 10.0f;

                                s_NewDestination["Location"]["Properties"]["ProgressionKey"] =
                                        "LOCATION_ICA_FACILITY"_zs;

                                s_NewDestination["Location"]["Properties"]["HideProgression"] = true;
                                s_NewDestination["Location"]["Properties"]["RequiredResources"] =
                                        ZDynamicObject::Array();


                                s_NewResponse["data"]["DestinationsData"].Insert(0, s_NewDestination);

                                // Print the response.
                                ZString s_SerializedResponse;
                                Functions::ZDynamicObject_ToString->Call(
                                    &s_NewResponse, &s_SerializedResponse
                                );

                                Logger::Debug(
                                    "[{}] response: {}", s_Pair->first.c_str(), s_SerializedResponse.c_str()
                                );

                                p_OkCb(s_NewResponse);
                            };

                            s_OriginalFn(
                                p_Request,
                                s_NewOkCb,
                                p_ErrorCb,
                                p_AsyncContext,
                                p_Behavior
                            );
                        };
            }

            if (s_Pair->first == "destination") {
                const auto s_OriginalFn = s_Pair->second->m_fnExecute;
                s_Pair->second->m_fnExecute = [=](
                    const ZDynamicObject& p_Request,
                    std::function<void(const ZDynamicObject&)> p_OkCb,
                    std::function<void(int)> p_ErrorCb,
                    ZAsyncContext* p_AsyncContext,
                    const SHttpRequestBehavior& p_Behavior
                ) {
                            ZString s_SerializedRequest;
                            Functions::ZDynamicObject_ToString->Call(
                                const_cast<ZDynamicObject*>(&p_Request), &s_SerializedRequest
                            );

                            Logger::Debug(
                                "[{}] request: {}", s_Pair->first.c_str(), s_SerializedRequest.c_str()
                            );

                            ZString s_LocationId;
                            if (p_Request.Get("locationId", s_LocationId)) {
                                Logger::Debug("Location ID: {}", s_LocationId.c_str());
                            }
                            else {
                                Logger::Debug("No location ID");
                            }

                            const auto s_NewOkCb = [=](const ZDynamicObject& p_Response) {
                                ZDynamicObject s_NewResponse = p_Response;

                                for (auto& s_MissionsData : s_NewResponse["data"]["MissionData"][
                                         "SubLocationMissionsData"]) {
                                    for (auto& s_Mission : s_MissionsData["Missions"]) {
                                        s_Mission["UserCentricContract"]["Contract"]["Metadata"]["Title"] =
                                                "El em ay oh"_zs;
                                    }
                                }

                                Logger::Debug("Serializing response");

                                ZString s_SerializedResponse;
                                Functions::ZDynamicObject_ToString->Call(
                                    &s_NewResponse, &s_SerializedResponse
                                );

                                Logger::Debug(
                                    "[{}] response: {}", s_Pair->first.c_str(), s_SerializedResponse.c_str()
                                );

                                p_OkCb(s_NewResponse);
                            };

                            const auto s_NewErrorCb = [=](int p_ResponseCode) {
                                Logger::Debug("[{}] error code: {}", s_Pair->first.c_str(), p_ResponseCode);

                                p_ErrorCb(p_ResponseCode);
                            };

                            s_OriginalFn(
                                p_Request,
                                s_NewOkCb,
                                s_NewErrorCb,
                                p_AsyncContext,
                                p_Behavior
                            );
                        };
            }
        }
    }*/

    m_ModLoader->LockRead();

    for (auto& s_Mod : m_ModLoader->GetLoadedMods())
        s_Mod->OnEngineInitialized();

    m_ModLoader->UnlockRead();
}

void ModSDK::SetSwapChain(IDXGISwapChain3* p_SwapChain) {
    m_DirectXTKRenderer->SetSwapChain(p_SwapChain);
    m_ImguiRenderer->SetSwapChain(p_SwapChain);
}

void ModSDK::OnPresent(IDXGISwapChain3* p_SwapChain) {
    if (m_ImguiRenderer->IsVisible()) {
        m_DirectXTKRenderer->OnPresent(p_SwapChain);
        m_ImguiRenderer->OnPresent(p_SwapChain);
    }
}

void ModSDK::PostPresent(IDXGISwapChain3* p_SwapChain, HRESULT p_PresentResult) {
    if (m_ImguiRenderer->IsVisible()) {
        m_ImguiRenderer->PostPresent(p_SwapChain, p_PresentResult);
        m_DirectXTKRenderer->PostPresent(p_SwapChain, p_PresentResult);
    }
}

void ModSDK::SetCommandQueue(ID3D12CommandQueue* p_CommandQueue) {
    m_DirectXTKRenderer->SetCommandQueue(p_CommandQueue);
    m_ImguiRenderer->SetCommandQueue(p_CommandQueue);
}

void ModSDK::OnReset(IDXGISwapChain3* p_SwapChain) {
    m_DirectXTKRenderer->OnReset(p_SwapChain);
    m_ImguiRenderer->OnReset(p_SwapChain);
}

void ModSDK::PostReset(IDXGISwapChain3* p_SwapChain) {
    m_ImguiRenderer->PostReset(p_SwapChain);
    m_DirectXTKRenderer->PostReset(p_SwapChain);
}

void ModSDK::RequestUIFocus() {
    if (!m_UIEnabled)
        return;

    m_ImguiRenderer->SetFocus(true);
}

void ModSDK::ReleaseUIFocus() {
    if (!m_UIEnabled)
        return;

    m_ImguiRenderer->SetFocus(false);
}

ImGuiContext* ModSDK::GetImGuiContext() {
    return m_ImguiRenderer->GetContext();
}

ImGuiMemAllocFunc ModSDK::GetImGuiAlloc() {
    ImGuiMemAllocFunc s_AllocFunc;
    ImGuiMemFreeFunc s_FreeFunc;
    void* s_UserData;
    ImGui::GetAllocatorFunctions(&s_AllocFunc, &s_FreeFunc, &s_UserData);

    return s_AllocFunc;
}

ImGuiMemFreeFunc ModSDK::GetImGuiFree() {
    ImGuiMemAllocFunc s_AllocFunc;
    ImGuiMemFreeFunc s_FreeFunc;
    void* s_UserData;
    ImGui::GetAllocatorFunctions(&s_AllocFunc, &s_FreeFunc, &s_UserData);

    return s_FreeFunc;
}

void* ModSDK::GetImGuiAllocatorUserData() {
    ImGuiMemAllocFunc s_AllocFunc;
    ImGuiMemFreeFunc s_FreeFunc;
    void* s_UserData;
    ImGui::GetAllocatorFunctions(&s_AllocFunc, &s_FreeFunc, &s_UserData);

    return s_UserData;
}

ImFont* ModSDK::GetImGuiLightFont() {
    return m_ImguiRenderer->GetFontLight();
}

ImFont* ModSDK::GetImGuiRegularFont() {
    return m_ImguiRenderer->GetFontRegular();
}

ImFont* ModSDK::GetImGuiMediumFont() {
    return m_ImguiRenderer->GetFontMedium();
}

ImFont* ModSDK::GetImGuiBoldFont() {
    return m_ImguiRenderer->GetFontBold();
}

ImFont* ModSDK::GetImGuiBlackFont() {
    return m_ImguiRenderer->GetFontBlack();
}

ImPlotContext* ModSDK::GetImPlotContext() {
    return m_ImguiRenderer->GetImPlotContext();
}

bool ModSDK::GetPinName(int32_t p_PinId, ZString& p_Name) {
    std::string s_Name;
    if (TryGetPinName(p_PinId, s_Name)) {
        p_Name = s_Name;
        return true;
    }

    return false;
}

bool ModSDK::WorldToScreen(const SVector3& p_WorldPos, SVector2& p_Out) {
    return m_DirectXTKRenderer->WorldToScreen(p_WorldPos, p_Out);
}

bool ModSDK::ScreenToWorld(const SVector2& p_ScreenPos, SVector3& p_WorldPosOut, SVector3& p_DirectionOut) {
    return m_DirectXTKRenderer->ScreenToWorld(p_ScreenPos, p_WorldPosOut, p_DirectionOut);
}

void ModSDK::ImGuiGameRenderTarget(ZRenderDestination* p_RT, const ImVec2& p_Size) {
    if (!p_RT || !Globals::RenderManager->m_pDevice || !Globals::RenderManager->m_pDevice->m_pDevice)
        return;

    auto s_Size = p_Size;

    if (s_Size.x == 0 && s_Size.y == 0) {
        const auto s_Desc = p_RT->m_pTexture2D->m_pResource->GetDesc();
        s_Size = { static_cast<float>(s_Desc.Width), static_cast<float>(s_Desc.Height) };
    }

    const auto s_HandleIncrementSize = Globals::RenderManager->m_pDevice->m_pDevice->GetDescriptorHandleIncrementSize(
        D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV
    );

    D3D12_GPU_DESCRIPTOR_HANDLE s_Handle {};
    s_Handle.ptr = Globals::RenderManager->m_pDevice->m_pFrameHeapCBVSRVUAV->GetGPUDescriptorHandleForHeapStart().ptr +
        (p_RT->m_pSRV->m_nHeapDescriptorIndex * s_HandleIncrementSize);

    ImGui::GetWindowDrawList()->AddCallback(ImDrawCallback_SetGameDescriptorHeap, nullptr);
    ImGui::Image(s_Handle.ptr, s_Size);
    ImGui::GetWindowDrawList()->AddCallback(ImDrawCallback_ResetDescriptorHeap, nullptr);
}

void ModSDK::SetPluginSetting(
    IPluginInterface* p_Plugin,
    const ZString& p_Section,
    const ZString& p_Name,
    const ZString& p_Value
) {
    if (!p_Plugin) {
        return;
    }

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return;
    }

    s_Settings->SetSetting(p_Section.c_str(), p_Name.c_str(), p_Value.c_str());
}

void ModSDK::SetPluginSettingInt(
    IPluginInterface* p_Plugin,
    const ZString& p_Section,
    const ZString& p_Name,
    int64_t p_Value
) {
    if (!p_Plugin) {
        return;
    }

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return;
    }

    s_Settings->SetSetting(p_Section.c_str(), p_Name.c_str(), std::to_string(p_Value));
}

void ModSDK::SetPluginSettingUInt(
    IPluginInterface* p_Plugin,
    const ZString& p_Section,
    const ZString& p_Name,
    uint64_t p_Value
) {
    if (!p_Plugin) {
        return;
    }

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return;
    }

    s_Settings->SetSetting(p_Section.c_str(), p_Name.c_str(), std::to_string(p_Value));
}

void ModSDK::SetPluginSettingDouble(
    IPluginInterface* p_Plugin,
    const ZString& p_Section,
    const ZString& p_Name,
    double p_Value
) {
    if (!p_Plugin)
        return;

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return;
    }

    s_Settings->SetSetting(p_Section.c_str(), p_Name.c_str(), std::to_string(p_Value));
}

void ModSDK::SetPluginSettingBool(
    IPluginInterface* p_Plugin,
    const ZString& p_Section,
    const ZString& p_Name,
    bool p_Value
) {
    if (!p_Plugin) {
        return;
    }

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return;
    }

    s_Settings->SetSetting(p_Section.c_str(), p_Name.c_str(), p_Value ? "true" : "false");
}

ZString ModSDK::GetPluginSetting(
    IPluginInterface* p_Plugin,
    const ZString& p_Section,
    const ZString& p_Name,
    const ZString& p_DefaultValue
) {
    if (!p_Plugin) {
        return p_DefaultValue;
    }

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return p_DefaultValue;
    }

    return s_Settings->GetSetting(p_Section.c_str(), p_Name.c_str(), p_DefaultValue.c_str());
}

int64_t ModSDK::GetPluginSettingInt(
    IPluginInterface* p_Plugin,
    const ZString& p_Section,
    const ZString& p_Name,
    int64_t p_DefaultValue
) {
    if (!p_Plugin) {
        return p_DefaultValue;
    }

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return p_DefaultValue;
    }

    const auto s_Value = s_Settings->GetSetting(p_Section.c_str(), p_Name.c_str(), std::to_string(p_DefaultValue));

    try {
        return std::stoll(s_Value);
    }
    catch (const std::exception&) {
        return p_DefaultValue;
    }
}

uint64_t ModSDK::GetPluginSettingUInt(
    IPluginInterface* p_Plugin,
    const ZString& p_Section,
    const ZString& p_Name,
    uint64_t p_DefaultValue
) {
    if (!p_Plugin) {
        return p_DefaultValue;
    }

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return p_DefaultValue;
    }

    const auto s_Value = s_Settings->GetSetting(p_Section.c_str(), p_Name.c_str(), std::to_string(p_DefaultValue));

    try {
        return std::stoull(s_Value);
    }
    catch (const std::exception&) {
        return p_DefaultValue;
    }
}

double ModSDK::GetPluginSettingDouble(
    IPluginInterface* p_Plugin,
    const ZString& p_Section,
    const ZString& p_Name,
    double p_DefaultValue
) {
    if (!p_Plugin) {
        return p_DefaultValue;
    }

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return p_DefaultValue;
    }

    const auto s_Value = s_Settings->GetSetting(p_Section.c_str(), p_Name.c_str(), std::to_string(p_DefaultValue));

    try {
        return std::stod(s_Value);
    }
    catch (const std::exception&) {
        return p_DefaultValue;
    }
}

bool ModSDK::GetPluginSettingBool(
    IPluginInterface* p_Plugin,
    const ZString& p_Section,
    const ZString& p_Name,
    bool p_DefaultValue
) {
    if (!p_Plugin) {
        return p_DefaultValue;
    }

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return p_DefaultValue;
    }

    const auto s_Value = s_Settings->GetSetting(p_Section.c_str(), p_Name.c_str(), p_DefaultValue ? "true" : "false");

    if (s_Value == "true" || s_Value == "1" || s_Value == "yes" || s_Value == "on" || s_Value == "y") {
        return true;
    }
    else if (s_Value == "false" || s_Value == "0" || s_Value == "no" || s_Value == "off" || s_Value == "n") {
        return false;
    }
    else {
        return p_DefaultValue;
    }
}

bool ModSDK::HasPluginSetting(IPluginInterface* p_Plugin, const ZString& p_Section, const ZString& p_Name) {
    if (!p_Plugin) {
        return false;
    }

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return false;
    }

    return s_Settings->HasSetting(p_Section.c_str(), p_Name.c_str());
}

void ModSDK::RemovePluginSetting(IPluginInterface* p_Plugin, const ZString& p_Section, const ZString& p_Name) {
    if (!p_Plugin) {
        return;
    }

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return;
    }

    s_Settings->RemoveSetting(p_Section.c_str(), p_Name.c_str());
}

void ModSDK::ReloadPluginSettings(IPluginInterface* p_Plugin) {
    if (!p_Plugin) {
        return;
    }

    auto s_Settings = m_ModLoader->GetModSettings(p_Plugin);

    if (!s_Settings) {
        return;
    }

    s_Settings->Reload();
}

TEntityRef<ZHitman5> ModSDK::GetLocalPlayer() {
    if (!Globals::PlayerRegistry) {
        return {};
    }

    SNetPlayerData* s_PlayerData = nullptr;

    for (int i = 0; i < Globals::PlayerRegistry->m_PlayerData.size(); ++i) {
        if (!Globals::PlayerRegistry->m_PlayerData[i].m_Controller.m_pNetPlayer) {
            s_PlayerData = &Globals::PlayerRegistry->m_PlayerData[i];
            break;
        }

        // TODO: Game does some additional checks here but I have no idea what's going on currently and I'm not sure if it's necessary.
        // It might become relevant when dealing with multiplayer sessions. It seems to:
        // Keep going through the m_pPlayerData array until it finds a player without a s_PlayerData->m_Controller.m_pNetPlayer
        // or one that does have one but passes some check (no idea what that check is - some vfunc call).
    }

    // If we still don't have a player, pick the first one.
    if (!s_PlayerData && Globals::PlayerRegistry->m_PlayerData.size() > 0) {
        s_PlayerData = &Globals::PlayerRegistry->m_PlayerData[0];
    }

    // Still nothing? Return an empty entity.
    if (!s_PlayerData) {
        return {};
    }

    return TEntityRef<ZHitman5>(s_PlayerData->m_Controller.m_HitmanEntity);
}

bool ModSDK::CreateDDSTextureFromMemory(
    const void* p_Data,
    size_t p_DataSize,
    ScopedD3DRef<ID3D12Resource>& p_OutTexture,
    ImGuiTexture& p_OutImGuiTexture
) {
    return m_ImguiRenderer->CreateDDSTextureFromMemory(p_Data, p_DataSize, p_OutTexture, p_OutImGuiTexture);
}

bool ModSDK::CreateDDSTextureFromFile(
    const std::string& p_FilePath,
    ScopedD3DRef<ID3D12Resource>& p_OutTexture,
    ImGuiTexture& p_OutImGuiTexture
) {
    return m_ImguiRenderer->CreateDDSTextureFromFile(p_FilePath, p_OutTexture, p_OutImGuiTexture);
}

bool ModSDK::CreateWICTextureFromMemory(
    const void* p_Data,
    size_t p_DataSize,
    ScopedD3DRef<ID3D12Resource>& p_OutTexture,
    ImGuiTexture& p_OutImGuiTexture
) {
    return m_ImguiRenderer->CreateWICTextureFromMemory(p_Data, p_DataSize, p_OutTexture, p_OutImGuiTexture);
}

bool ModSDK::CreateWICTextureFromFile(
    const std::string& p_FilePath,
    ScopedD3DRef<ID3D12Resource>& p_OutTexture,
    ImGuiTexture& p_OutImGuiTexture
) {
    return m_ImguiRenderer->CreateWICTextureFromFile(p_FilePath, p_OutTexture, p_OutImGuiTexture);
}

bool ModSDK::CreateImGuiTextureSRV(ID3D12Resource* p_Texture, ImGuiTexture& p_OutImGuiTexture) {
    return m_ImguiRenderer->CreateImGuiTextureSRV(p_Texture, p_OutImGuiTexture);
}

void ModSDK::DestroyImGuiTextureSRV(ImGuiTexture& p_Texture) {
    return m_ImguiRenderer->DestroyImGuiTextureSRV(p_Texture);
}

void ModSDK::DestroyImGuiTexture(
    ScopedD3DRef<ID3D12Resource>& p_Texture,
    ImGuiTexture& p_ImGuiTexture
) {
    m_ImguiRenderer->DestroyImGuiTexture(p_Texture, p_ImGuiTexture);
}

void ModSDK::AllocateZString(ZString* p_Target, const char* p_Str, uint32_t p_Size) {
    if (Globals::Hitman5Module->IsEngineInitialized()) {
        // If engine is initialized, allocate the normal way.
        p_Target->m_nLength = p_Size;
        p_Target->m_pChars = Functions::ZStringCollection_Allocate->Call(p_Str, p_Size)->m_pDataStart;
    }
    else {
        // Otherwise, allocate ourselves and make the game think it's a static allocation.
        // This will leak memory, but best we can do for now before the engine is initialized.
        auto* s_String = new char[p_Size + 1] {};
        memcpy(s_String, p_Str, p_Size);
        s_String[p_Size] = '\0';

        *p_Target = ZString(std::string_view(s_String, p_Size));
    }
}

bool ModSDK::GetResourceID(const ZRuntimeResourceID& p_RuntimeResourceID, ZString& p_ResourceID) {
    std::lock_guard s_Lock(m_ResourceIDsMutex);
    const auto s_It = m_RuntimeResourceIDToResourceID.find(p_RuntimeResourceID);

    if (s_It == m_RuntimeResourceIDToResourceID.end() || s_It->second.m_Path.empty()) {
        return false;
    }

    p_ResourceID = s_It->second.m_Path;

    return true;
}

bool ModSDK::GetResourceIDInfo(const ZRuntimeResourceID& p_RuntimeResourceID, ResourceIDInfo& p_Info) {
    std::lock_guard s_Lock(m_ResourceIDsMutex);
    const auto s_It = m_RuntimeResourceIDToResourceID.find(p_RuntimeResourceID);

    if (s_It == m_RuntimeResourceIDToResourceID.end()) {
        return false;
    }

    const auto& s_Info = s_It->second;

    p_Info = {
        s_Info.m_ResourceType.c_str(),
        s_Info.m_Path.c_str(),
        s_Info.m_Hint.c_str(),
        s_Info.m_GameFlags
    };

    return true;
}

void ModSDK::EnumerateResourceIDs(
    const char* p_ResourceType,
    uint32_t p_GameFlags,
    ResourceIDCallback p_Callback,
    void* p_UserData
) {
    if (!p_Callback) {
        return;
    }

    std::lock_guard s_Lock(m_ResourceIDsMutex);

    for (const auto& [s_Hash, s_Info] : m_RuntimeResourceIDToResourceID) {
        if (p_ResourceType && *p_ResourceType &&
            s_Info.m_ResourceType != p_ResourceType) {
            continue;
        }

        if (p_GameFlags && (s_Info.m_GameFlags & p_GameFlags) != p_GameFlags) {
            continue;
        }

        const ResourceIDInfo s_PublicInfo{
            s_Info.m_ResourceType.c_str(),
            s_Info.m_Path.c_str(),
            s_Info.m_Hint.c_str(),
            s_Info.m_GameFlags
        };

        if (!p_Callback(s_Hash, s_PublicInfo, p_UserData)) {
            break;
        }
    }
}

bool ModSDK::AreResourceIDsLoaded() {
    return m_AreResourceIDsLoaded.load(std::memory_order_acquire);
}

bool ModSDK::GetLocalizationKey(uint32_t p_Hash, ZString& p_Key) {
    std::lock_guard s_Lock(m_LocalizationKeysMutex);
    const auto s_It = m_LocalizationKeys.find(p_Hash);

    if (s_It == m_LocalizationKeys.end()) {
        return false;
    }

    p_Key = s_It->second;

    return true;
}

bool ModSDK::AreLocalizationKeysLoaded() {
    return m_AreLocalizationKeysLoaded.load(std::memory_order_acquire);
}

DEFINE_DETOUR_WITH_CONTEXT(ModSDK, bool, Engine_Init, void* th, void* a2) {
    auto s_Result = p_Hook->CallOriginal(th, a2);

    OnEngineInit();

    return HookResult<bool>(HookAction::Return(), s_Result);
}

typedef int32_t EOS_Bool;
#define EOS_TRUE 1
#define EOS_FALSE 0

struct EOS_Platform_ClientCredentials {
    const char* ClientId;
    const char* ClientSecret;
};

struct EOS_Platform_Options {
    int32_t ApiVersion;
    void* Reserved;
    const char* ProductId;
    const char* SandboxId;
    EOS_Platform_ClientCredentials ClientCredentials;
    EOS_Bool bIsServer;
    const char* EncryptionKey;
    const char* OverrideCountryCode;
    const char* OverrideLocaleCode;
    const char* DeploymentId;
    uint64_t Flags;
    const char* CacheDirectory;
    uint32_t TickBudgetInMilliseconds;
};

#define EOS_PF_LOADING_IN_EDITOR 0x00001
#define EOS_PF_DISABLE_OVERLAY 0x00002

DEFINE_DETOUR_WITH_CONTEXT(ModSDK, EOS_PlatformHandle*, EOS_Platform_Create, EOS_Platform_Options* Options) {
    // Disable overlay in debug mode since it conflicts with Nsight and the like.
#if _DEBUG
    Logger::Debug("Disabling Epic overlay.");
    Options->Flags |= EOS_PF_LOADING_IN_EDITOR | EOS_PF_DISABLE_OVERLAY;
#endif

    return { HookAction::Continue() };
}

void ModSDK::UpdateSDKIni(std::function<void(mINI::INIMap<std::string>&)> p_Callback) {
    char s_ExePathStr[MAX_PATH];
    auto s_PathSize = GetModuleFileNameA(nullptr, s_ExePathStr, MAX_PATH);

    if (s_PathSize == 0)
        return;

    std::filesystem::path s_ExePath(s_ExePathStr);
    auto s_ExeDir = s_ExePath.parent_path();

    const auto s_IniPath = absolute(s_ExeDir / "mods.ini");

    mINI::INIFile s_File(s_IniPath.string());

    mINI::INIStructure s_Ini;

    if (is_regular_file(s_IniPath)) {
        s_File.read(s_Ini);
    }

    mINI::INIMap<std::string> s_SdkMap;

    if (s_Ini.has("sdk")) {
        s_SdkMap = s_Ini.get("sdk");
    }

    p_Callback(s_SdkMap);

    s_Ini.set("sdk", s_SdkMap);

    s_File.generate(s_Ini, true);
}

const char* ModSDK::GameStateToString(ZLevelManager::EGameState p_GameState) {
    switch (p_GameState) {
        case ZLevelManager::EGameState::EGS_Disabled: return "Disabled";
        case ZLevelManager::EGameState::EGS_PreloadAssets: return "Preload Assets";
        case ZLevelManager::EGameState::EGS_WaitingForLoadVideo: return "Waiting For Load Video";
        case ZLevelManager::EGameState::EGS_Precaching: return "Precaching";
        case ZLevelManager::EGameState::EGS_Preparing: return "Preparing";
        case ZLevelManager::EGameState::EGS_WaitingForPrecache: return "Waiting For Precache";
        case ZLevelManager::EGameState::EGS_LoadSaveGame: return "Load Save Game";
        case ZLevelManager::EGameState::EGS_Activating: return "Activating";
        case ZLevelManager::EGameState::EGS_ActivatedStart: return "Activated Start";
        case ZLevelManager::EGameState::EGS_Activated: return "Activated";
        case ZLevelManager::EGameState::EGS_Playing: return "Playing";
        case ZLevelManager::EGameState::EGS_Deactivating: return "Deactivating";
        default: return "Unknown";
    }
}

const char* ModSDK::SceneLoadingStageToString(ESceneLoadingStage p_SceneLoadingStage) {
    switch (p_SceneLoadingStage) {
        case ESceneLoadingStage::eLoading_Start: return "Start";
        case ESceneLoadingStage::eLoading_SceneStopped: return "Scene Stopped";
        case ESceneLoadingStage::eLoading_SceneDeleted: return "Scene Deleted";
        case ESceneLoadingStage::eLoading_AssetsLoaded: return "Assets Loaded";
        case ESceneLoadingStage::eLoading_SceneAllocated: return "Scene Allocated";
        case ESceneLoadingStage::eLoading_SceneStarted: return "Scene Started";
        case ESceneLoadingStage::eLoading_ScenePrecaching: return "Scene Precaching";
        case ESceneLoadingStage::eLoading_SceneActivated: return "Scene Activated";
        case ESceneLoadingStage::eLoading_ScenePlaying: return "Scene Playing";
        default: return "Unknown";
    }
}

void ModSDK::ImDrawCallback_SetGameDescriptorHeap(const ImDrawList*, const ImDrawCmd*) {
    GetInstance()->GetImguiRenderer()->SetGameDescriptorHeap();
}

void ModSDK::ImDrawCallback_ResetDescriptorHeap(const ImDrawList*, const ImDrawCmd*) {
    GetInstance()->GetImguiRenderer()->ResetDescriptorHeap();
}

namespace {
    using ResourceIDMap = std::unordered_map<ZRuntimeResourceID, ModSDK::ResourceIDData>;

    struct ParsedResourceIDs {
        std::string m_Version;
        ResourceIDMap m_ResourceIDs;
    };

    class ResourceIDVisitor : public msgpack::null_visitor {
    public:
        ParsedResourceIDs TakeResult() {
            return std::move(m_Result);
        }

        bool start_map(uint32_t p_Size) {
            if (m_Depth == 0) {
                // Root object.
            }
            else if (m_Depth == 1) {
                if (m_CurrentField != "hashes") {
                    return false;
                }

                m_HasHashes = true;
                m_Result.m_ResourceIDs.reserve(p_Size);
            }
            else if (m_Depth == 2) {
                m_CurrentInfo = {};
                m_HasResourceType = false;
                m_HasPath = false;
                m_HasHint = false;
                m_HasGameFlags = false;
            }
            else {
                return false;
            }

            ++m_Depth;
            return true;
        }

        bool end_map() {
            if (m_Depth == 0) {
                return false;
            }

            if (m_Depth == 3 && m_HasHash &&
                m_HasResourceType && m_HasPath &&
                m_HasHint && m_HasGameFlags) {
                m_Result.m_ResourceIDs.emplace(ZRuntimeResourceID(m_CurrentHash), std::move(m_CurrentInfo));
            }

            --m_Depth;
            return true;
        }

        bool start_map_key() {
            m_IsReadingKey = true;
            return true;
        }

        bool end_map_key() {
            m_IsReadingKey = false;
            return true;
        }

        bool visit_str(const char* p_Value, uint32_t p_Size) {
            const std::string_view s_Value(p_Value, p_Size);

            if (m_IsReadingKey) {
                if (m_Depth == 1) {
                    m_CurrentField = s_Value;
                }
                else if (m_Depth == 2) {
                    m_HasHash = ParseHash(s_Value, m_CurrentHash);
                }
                else if (m_Depth == 3) {
                    m_CurrentField = s_Value;
                }

                return true;
            }

            if (m_Depth != 3) {
                return false;
            }

            if (m_CurrentField == "resourceType") {
                m_CurrentInfo.m_ResourceType.assign(s_Value);
                m_HasResourceType = true;
            }
            else if (m_CurrentField == "path") {
                m_CurrentInfo.m_Path.assign(s_Value);
                m_HasPath = true;
            }
            else if (m_CurrentField == "hint") {
                m_CurrentInfo.m_Hint.assign(s_Value);
                m_HasHint = true;
            }

            return true;
        }

        bool visit_positive_integer(uint64_t p_Value) {
            if (m_Depth == 1 && !m_IsReadingKey && m_CurrentField == "version") {
                m_Result.m_Version = std::to_string(p_Value);
                m_HasVersion = true;
                return true;
            }

            if (m_Depth == 3 && !m_IsReadingKey && m_CurrentField == "gameFlags") {
                if (p_Value > UINT32_MAX) {
                    return false;
                }

                m_CurrentInfo.m_GameFlags = static_cast<uint32_t>(p_Value);
                m_HasGameFlags = true;
            }

            return true;
        }

        bool visit_negative_integer(int64_t) {
            if (m_Depth == 3 && !m_IsReadingKey && m_CurrentField == "gameFlags") {
                return false;
            }

            return true;
        }

        bool start_array(uint32_t) {
            return false;
        }

        bool IsValid() const {
            return m_Depth == 0 &&
                m_HasVersion &&
                m_HasHashes &&
                !m_Result.m_Version.empty() &&
                !m_Result.m_ResourceIDs.empty();
        }

    private:
        static bool ParseHash(std::string_view p_Hash, uint64_t& p_Result) {
            if (p_Hash.size() != 16) {
                return false;
            }

            const auto s_Result = std::from_chars(
                p_Hash.data(),
                p_Hash.data() + p_Hash.size(),
                p_Result,
                16
            );

            return s_Result.ec == std::errc{} && s_Result.ptr == p_Hash.data() + p_Hash.size();
        }

    private:
        ParsedResourceIDs m_Result;
        ModSDK::ResourceIDData m_CurrentInfo;

        std::string_view m_CurrentField;

        uint64_t m_CurrentHash = 0;
        uint32_t m_Depth = 0;

        bool m_IsReadingKey = false;
        bool m_HasHash = false;
        bool m_HasVersion = false;
        bool m_HasHashes = false;
        bool m_HasResourceType = false;
        bool m_HasPath = false;
        bool m_HasHint = false;
        bool m_HasGameFlags = false;
    };

    ParsedResourceIDs ParseResourceIDs(std::string_view p_Data) {
        ResourceIDVisitor s_Visitor;
        size_t s_Offset = 0;

        const bool s_Success = msgpack::parse(
            p_Data.data(),
            p_Data.size(),
            s_Offset,
            s_Visitor
        );

        if (!s_Success ||
            s_Offset != p_Data.size() ||
            !s_Visitor.IsValid()) {
            throw std::runtime_error("Invalid MessagePack resource database.");
        }

        return s_Visitor.TakeResult();
    }

    std::string DecompressResourceIDs(std::string_view p_CompressedData) {
        const auto s_Size = ZSTD_getFrameContentSize(p_CompressedData.data(), p_CompressedData.size());

        if (s_Size == ZSTD_CONTENTSIZE_ERROR ||
            s_Size == ZSTD_CONTENTSIZE_UNKNOWN ||
            s_Size > std::numeric_limits<size_t>::max()) {
            throw std::runtime_error("Invalid Zstd resource database size.");
        }

        std::string s_Result(static_cast<size_t>(s_Size), '\0');

        const size_t s_DecompressedSize = ZSTD_decompress(
            s_Result.data(),
            s_Result.size(),
            p_CompressedData.data(),
            p_CompressedData.size()
        );

        if (ZSTD_isError(s_DecompressedSize)) {
            throw std::runtime_error(ZSTD_getErrorName(s_DecompressedSize));
        }

        s_Result.resize(s_DecompressedSize);
        return s_Result;
    }

    std::string ReadFile(const std::filesystem::path& p_Path) {
        std::ifstream s_File(p_Path, std::ios::binary | std::ios::ate);

        if (!s_File) {
            throw std::runtime_error("Failed to open file.");
        }

        const std::streampos s_Size = s_File.tellg();

        if (s_Size < 0) {
            throw std::runtime_error("Failed to determine file size.");
        }

        if (static_cast<uintmax_t>(s_Size) >
            static_cast<uintmax_t>(std::numeric_limits<std::streamsize>::max())) {
            throw std::runtime_error("File is too large.");
        }

        std::string s_Data(static_cast<size_t>(s_Size), '\0');

        s_File.seekg(0, std::ios::beg);

        if (!s_File) {
            throw std::runtime_error("Failed to seek to beginning of file.");
        }

        if (!s_Data.empty()) {
            s_File.read(
                s_Data.data(),
                static_cast<std::streamsize>(s_Data.size())
            );

            if (!s_File) {
                throw std::runtime_error("Failed to read file.");
            }
        }

        return s_Data;
    }

    void WriteFileAtomic(const std::filesystem::path& p_Path, std::string_view p_Data) {
        if (!p_Path.parent_path().empty()) {
            std::filesystem::create_directories(p_Path.parent_path());
        }

        const auto s_TempPath = std::filesystem::path(p_Path.wstring() + L".tmp");

        {
            std::ofstream s_File(s_TempPath, std::ios::binary | std::ios::trunc);

            if (!s_File) {
                throw std::runtime_error("Failed to create temporary cache file.");
            }

            s_File.write(p_Data.data(), p_Data.size());
            s_File.flush();

            if (!s_File) {
                throw std::runtime_error("Failed to write temporary cache file.");
            }
        }

        if (!MoveFileExW(
            s_TempPath.c_str(),
            p_Path.c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH
        )) {
            const DWORD s_Error = GetLastError();

            std::error_code s_Ec;
            std::filesystem::remove(s_TempPath, s_Ec);

            throw std::system_error(
                static_cast<int32_t>(s_Error),
                std::system_category(),
                "Failed to replace cache file"
            );
        }
    }

    void TrimVersion(std::string& p_Version) {
        const auto s_Last = p_Version.find_last_not_of(" \t\r\n");

        if (s_Last == std::string::npos) {
            p_Version.clear();
        }
        else {
            p_Version.erase(s_Last + 1);
        }
    }

    ParsedResourceIDs LoadResourceIDs(std::string_view p_CompressedData) {
        const std::string s_DecompressedData = DecompressResourceIDs(p_CompressedData);

        return ParseResourceIDs(s_DecompressedData);
    }
}

void ModSDK::UpdateResourceIDsDownload() {
    constexpr const char* s_VersionUrl =
        "https://github.com/glacier-modding/Hitman-Hashes/releases/latest/download/version";

    constexpr const char* s_DatabaseUrl =
        "https://github.com/glacier-modding/Hitman-Hashes/releases/latest/download/hash_list.msgpack";

    const auto s_ExecutableDirectory = Util::ProcessUtils::GetExecutableDirectory();

    if (!s_ExecutableDirectory) {
        Logger::Error("Failed to get executable directory.");
        return;
    }

    const auto s_DatabasePath = *s_ExecutableDirectory / "hash_list.msgpack";
    const auto s_VersionPath = *s_ExecutableDirectory / "hash_list.version";

    m_ResourceIDsDownloadThread = std::jthread(
        [this, s_DatabasePath, s_VersionPath](std::stop_token p_StopToken) {
            if (p_StopToken.stop_requested()) {
                return;
            }

            const bool s_HasCachedDatabase = std::filesystem::exists(s_DatabasePath);

            std::string s_CachedVersion;
            std::string s_LatestVersion;

            try {
                if (std::filesystem::exists(s_VersionPath)) {
                    s_CachedVersion = ReadFile(s_VersionPath);
                    TrimVersion(s_CachedVersion);
                }
            }
            catch (const std::exception& s_Exception) {
                Logger::Error("Failed to read cached resource database version: {}", s_Exception.what());
            }

            try {
                s_LatestVersion = Util::HttpUtils::DownloadFromUrl(s_VersionUrl);

                TrimVersion(s_LatestVersion);
            }
            catch (const std::exception& s_Exception) {
                Logger::Error("Failed to check resource database version: {}", s_Exception.what());
            }

            const bool s_ShouldDownload =
                !s_HasCachedDatabase ||
                (!s_LatestVersion.empty() &&
                    !s_CachedVersion.empty() &&
                    s_CachedVersion != s_LatestVersion);

            auto s_InstallResourceIDs = [this](ParsedResourceIDs&& p_Parsed) {
                std::lock_guard s_Lock(m_ResourceIDsMutex);
                m_RuntimeResourceIDToResourceID = std::move(p_Parsed.m_ResourceIDs);
                m_AreResourceIDsLoaded.store(true, std::memory_order_release);
            };

            // Try the cached database first when an update
            // is not known to be necessary.
            if (!s_ShouldDownload && s_HasCachedDatabase) {
                try {
                    const std::string s_CachedData = ReadFile(s_DatabasePath);
                    auto s_Parsed = LoadResourceIDs(s_CachedData);

                    if (!s_CachedVersion.empty() &&
                        s_Parsed.m_Version != s_CachedVersion) {
                        throw std::runtime_error(
                            "Cached resource database version mismatch."
                        );
                    }

                    if (!s_LatestVersion.empty() &&
                        s_Parsed.m_Version != s_LatestVersion) {
                        throw std::runtime_error(
                            "Cached resource database is outdated."
                        );
                    }

                    // Recreate the local version file if missing.
                    if (s_CachedVersion.empty()) {
                        try {
                            WriteFileAtomic(s_VersionPath, s_Parsed.m_Version);
                        }
                        catch (const std::exception& s_Exception) {
                            Logger::Error("Failed to restore resource database version: {}", s_Exception.what());
                        }
                    }

                    s_InstallResourceIDs(std::move(s_Parsed));
                    return;
                }
                catch (const std::exception& s_Exception) {
                    Logger::Error("Failed to load cached resource database: {}", s_Exception.what());
                }
            }

            // Download a fresh database when the version changed,
            // the cache is missing, or the cache is invalid.
            constexpr int32_t s_MaxAttempts = 5;

            for (int32_t s_Attempt = 1; s_Attempt <= s_MaxAttempts && !p_StopToken.stop_requested(); ++s_Attempt) {
                try {
                    const std::string s_DownloadedData = Util::HttpUtils::DownloadFromUrl(s_DatabaseUrl);

                    if (s_DownloadedData.empty()) {
                        throw std::runtime_error("Downloaded resource database is empty.");
                    }

                    auto s_Parsed = LoadResourceIDs(s_DownloadedData);

                    if (!s_LatestVersion.empty() && s_Parsed.m_Version != s_LatestVersion) {
                        throw std::runtime_error("Downloaded resource database version mismatch.");
                    }

                    if (p_StopToken.stop_requested()) {
                        return;
                    }

                    const std::string s_DatabaseVersion = s_Parsed.m_Version;

                    // Install validated data even if cache writing fails.
                    s_InstallResourceIDs(std::move(s_Parsed));

                    try {
                        // Database must be saved before its version.
                        WriteFileAtomic(s_DatabasePath, s_DownloadedData);

                        WriteFileAtomic(s_VersionPath, s_DatabaseVersion);
                    }
                    catch (const std::exception& s_Exception) {
                        Logger::Error("Failed to update resource database cache: {}", s_Exception.what());
                    }

                    return;
                }
                catch (const std::exception& s_Exception) {
                    Logger::Error(
                        "Resource database download attempt {}/{} failed: {}",
                        s_Attempt,
                        s_MaxAttempts,
                        s_Exception.what()
                    );
                }

                if (s_Attempt < s_MaxAttempts) {
                    // Stop-aware 30-second retry delay.
                    for (int32_t i = 0; i < 300 && !p_StopToken.stop_requested(); ++i) {
                        std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    }
                }
            }

            if (p_StopToken.stop_requested()) {
                return;
            }

            // Final fallback: load the old cached database.
            // Do not modify either cache file.
            if (s_HasCachedDatabase) {
                try {
                    const std::string s_CachedData = ReadFile(s_DatabasePath);
                    auto s_Parsed = LoadResourceIDs(s_CachedData);

                    if (!s_CachedVersion.empty() && s_Parsed.m_Version != s_CachedVersion) {
                        throw std::runtime_error("Cached resource database version mismatch.");
                    }

                    s_InstallResourceIDs(std::move(s_Parsed));
                }
                catch (const std::exception& s_Exception) {
                    Logger::Error("Failed to load fallback resource database: {}", s_Exception.what());
                }
            }
        }
    );
}

namespace {
    constexpr uint32_t c_HMLAMagic = 0x414C4D48; // "HMLA"

    struct ParsedLocalizationKeys {
        uint32_t m_Version = 0;
        std::unordered_map<uint32_t, std::string> m_Keys;
    };

    ParsedLocalizationKeys LoadLocalizationKeys(const std::string& p_Data) {
        size_t s_Offset = 0;

        auto s_ReadUInt32 = [&]() -> uint32_t {
            if (s_Offset > p_Data.size() || p_Data.size() - s_Offset < sizeof(uint32_t)) {
                throw std::runtime_error("Unexpected end of localization database.");
            }

            const auto* s_Data = reinterpret_cast<const uint8_t*>(p_Data.data() + s_Offset);

            const uint32_t s_Value =
                static_cast<uint32_t>(s_Data[0]) |
                (static_cast<uint32_t>(s_Data[1]) << 8) |
                (static_cast<uint32_t>(s_Data[2]) << 16) |
                (static_cast<uint32_t>(s_Data[3]) << 24);

            s_Offset += sizeof(uint32_t);

            return s_Value;
            };

        auto s_ReadString = [&]() -> std::string {
            const size_t s_Start = s_Offset;

            while (s_Offset < p_Data.size() && p_Data[s_Offset] != '\0') {
                ++s_Offset;
            }

            if (s_Offset == p_Data.size()) {
                throw std::runtime_error("Unterminated localization key.");
            }

            std::string s_String(p_Data.data() + s_Start, s_Offset - s_Start);

            ++s_Offset;

            return s_String;
            };

        const uint32_t s_Magic = s_ReadUInt32();
        const uint32_t s_Version = s_ReadUInt32();
        const uint32_t s_Checksum = s_ReadUInt32();

        if (s_Magic != c_HMLAMagic) {
            throw std::runtime_error("Invalid localization database magic.");
        }

        const std::string_view s_Payload(
            p_Data.data() + s_Offset,
            p_Data.size() - s_Offset
        );

        if (Hash::Crc32(s_Payload.data(), s_Payload.length()) != s_Checksum) {
            throw std::runtime_error("Invalid localization database checksum.");
        }

        ParsedLocalizationKeys s_Result;
        s_Result.m_Version = s_Version;

        for (int32_t s_Section = 0; s_Section < 3; ++s_Section) {
            const uint32_t s_Count = s_ReadUInt32();

            if (s_Count > (p_Data.size() - s_Offset) / 5) {
                throw std::runtime_error("Invalid localization database section size.");
            }

            for (uint32_t i = 0; i < s_Count; ++i) {
                const uint32_t s_Hash = s_ReadUInt32();
                std::string s_Key = s_ReadString();

                // Only store LINE keys.
                if (s_Section == 2) {
                    auto [s_It, s_Inserted] = s_Result.m_Keys.emplace(s_Hash, std::move(s_Key));

                    if (!s_Inserted) {
                        throw std::runtime_error("Duplicate localization hash.");
                    }
                }
            }
        }

        if (s_Offset != p_Data.size()) {
            throw std::runtime_error("Unexpected trailing localization database data.");
        }

        return s_Result;
    }
}

void ModSDK::UpdateLocalizationKeysDownload() {
    constexpr const char* s_VersionUrl =
        "https://github.com/glacier-modding/Hitman-l10n-Hashes/releases/latest/download/version.json";

    constexpr const char* s_DatabaseUrl =
        "https://github.com/glacier-modding/Hitman-l10n-Hashes/releases/latest/download/hash_list.hmla";

    const auto s_ExecutableDirectory = Util::ProcessUtils::GetExecutableDirectory();

    if (!s_ExecutableDirectory) {
        Logger::Error("Failed to get executable directory.");
        return;
    }

    const auto s_DatabasePath = *s_ExecutableDirectory / "localization_keys.hmla";
    const auto s_VersionPath = *s_ExecutableDirectory / "localization_keys.version";

    m_LocalizationKeysDownloadThread = std::jthread(
        [this, s_DatabasePath, s_VersionPath](std::stop_token p_StopToken) {
            if (p_StopToken.stop_requested()) {
                return;
            }

            const bool s_HasCachedDatabase = std::filesystem::exists(s_DatabasePath);

            uint32_t s_CachedVersion = 0;
            uint32_t s_LatestVersion = 0;

            try {
                if (std::filesystem::exists(s_VersionPath)) {
                    const std::string s_Version = ReadFile(s_VersionPath);
                    s_CachedVersion = static_cast<uint32_t>(std::stoul(s_Version));
                }
            }
            catch (const std::exception& s_Exception) {
                Logger::Error("Failed to read cached localization database version: {}", s_Exception.what());
            }

            try {
                const std::string s_VersionJson = Util::HttpUtils::DownloadFromUrl(s_VersionUrl);

                s_LatestVersion = nlohmann::json::parse(s_VersionJson).at("version").get<uint32_t>();
            }
            catch (const std::exception& s_Exception) {
                Logger::Error("Failed to check localization database version: {}", s_Exception.what());
            }

            const bool s_ShouldDownload =
                !s_HasCachedDatabase ||
                (s_LatestVersion != 0 &&
                    s_CachedVersion != 0 &&
                    s_CachedVersion != s_LatestVersion);

            auto s_InstallLocalizationKeys = [this](ParsedLocalizationKeys&& p_Parsed) {
                std::lock_guard s_Lock(m_LocalizationKeysMutex);

                m_LocalizationKeys = std::move(p_Parsed.m_Keys);
                m_AreLocalizationKeysLoaded.store(true, std::memory_order_release);
                };

            // Try the cached database first when an update
            // is not known to be necessary.
            if (!s_ShouldDownload && s_HasCachedDatabase) {
                try {
                    const std::string s_CachedData = ReadFile(s_DatabasePath);
                    auto s_Parsed = LoadLocalizationKeys(s_CachedData);

                    if (s_CachedVersion != 0 &&
                        s_Parsed.m_Version != s_CachedVersion) {
                        throw std::runtime_error("Cached localization database version mismatch.");
                    }

                    if (s_LatestVersion != 0 &&
                        s_Parsed.m_Version != s_LatestVersion) {
                        throw std::runtime_error("Cached localization database is outdated.");
                    }

                    // Recreate the local version file if missing.
                    if (s_CachedVersion == 0) {
                        try {
                            WriteFileAtomic(s_VersionPath, std::to_string(s_Parsed.m_Version));
                        }
                        catch (const std::exception& s_Exception) {
                            Logger::Error("Failed to restore localization database version: {}", s_Exception.what());
                        }
                    }

                    s_InstallLocalizationKeys(std::move(s_Parsed));
                    return;
                }
                catch (const std::exception& s_Exception) {
                    Logger::Error(
                        "Failed to load cached localization database: {}",
                        s_Exception.what()
                    );
                }
            }

            // Download a fresh database when the version changed,
            // the cache is missing, or the cache is invalid.
            constexpr int32_t s_MaxAttempts = 5;

            for (int32_t s_Attempt = 1; s_Attempt <= s_MaxAttempts && !p_StopToken.stop_requested(); ++s_Attempt) {
                try {
                    const std::string s_DownloadedData = Util::HttpUtils::DownloadFromUrl(s_DatabaseUrl);

                    if (s_DownloadedData.empty()) {
                        throw std::runtime_error("Downloaded localization database is empty.");
                    }

                    auto s_Parsed = LoadLocalizationKeys(s_DownloadedData);

                    if (s_LatestVersion != 0 &&
                        s_Parsed.m_Version != s_LatestVersion) {
                        throw std::runtime_error("Downloaded localization database version mismatch.");
                    }

                    if (p_StopToken.stop_requested()) {
                        return;
                    }

                    const uint32_t s_DatabaseVersion = s_Parsed.m_Version;

                    // Install validated data even if cache writing fails.
                    s_InstallLocalizationKeys(std::move(s_Parsed));

                    try {
                        // Database must be saved before its version.
                        WriteFileAtomic(s_DatabasePath, s_DownloadedData);

                        WriteFileAtomic(s_VersionPath, std::to_string(s_DatabaseVersion));
                    }
                    catch (const std::exception& s_Exception) {
                        Logger::Error("Failed to update localization database cache: {}", s_Exception.what());
                    }

                    return;
                }
                catch (const std::exception& s_Exception) {
                    Logger::Error(
                        "Localization database download attempt {}/{} failed: {}",
                        s_Attempt,
                        s_MaxAttempts,
                        s_Exception.what()
                    );
                }

                if (s_Attempt < s_MaxAttempts) {
                    // Stop-aware 30-second retry delay.
                    for (int32_t i = 0; i < 300 && !p_StopToken.stop_requested(); ++i) {
                        std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    }
                }
            }

            if (p_StopToken.stop_requested()) {
                return;
            }

            // Final fallback: load the old cached database.
            // Do not modify either cache file.
            if (s_HasCachedDatabase) {
                try {
                    const std::string s_CachedData = ReadFile(s_DatabasePath);
                    auto s_Parsed = LoadLocalizationKeys(s_CachedData);

                    if (s_CachedVersion != 0 &&
                        s_Parsed.m_Version != s_CachedVersion) {
                        throw std::runtime_error("Cached localization database version mismatch.");
                    }

                    s_InstallLocalizationKeys(std::move(s_Parsed));
                }
                catch (const std::exception& s_Exception) {
                    Logger::Error("Failed to load fallback localization database: {}", s_Exception.what());
                }
            }
        }
    );
}

DEFINE_DETOUR_WITH_CONTEXT(
    ModSDK,
    void,
    DrawScaleform,
    ZRenderContext* ctx,
    ZRenderTargetView** rtv,
    uint32_t a3,
    ZRenderDepthStencilView** dsv,
    uint32_t a5,
    bool bCaptureOnly
) {
    if (dsv && *dsv && m_DirectXTKRenderer && (*dsv)->m_pTexture && (*dsv)->m_pTexture->m_pResource) {
        m_DirectXTKRenderer->SetDepthBuffer((*dsv)->m_pTexture->m_pResource);
    }

    return { HookAction::Continue() };
}

DEFINE_DETOUR_WITH_CONTEXT(
    ModSDK,
    bool,
    OnLoadScene,
    ZEntitySceneContext* th,
    SSceneInitParameters& p_Parameters
) {
    if (m_DirectXTKRenderer) {
        m_DirectXTKRenderer->ClearDepthBuffer();
    }

    static bool s_BypassedOnce = false;

    if ((p_Parameters.m_SceneResource == "assembly:/_PRO/Scenes/Frontend/MainMenu.entity" ||
        p_Parameters.m_SceneResource == "assembly:/_PRO/Scenes/Frontend/Boot.entity") && !s_BypassedOnce) {
        s_BypassedOnce = true;
        if (!m_AutoLoadScene.empty()) {
            p_Parameters.m_SceneResource = m_AutoLoadScene;
        }
    }

    const auto s_ScenePath = Util::StringUtils::ToLowerCase(p_Parameters.m_SceneResource.c_str());
    const auto s_Application = (*Globals::ComponentManager)->m_pApplication;

    // Otherwise the hub starts the contract again every time the player exits to the menu.
    if (!s_ScenePath.starts_with("assembly:/_pro/scenes/frontend/") &&
        s_Application->GetOption("AutoStartContractId").size() > 0) {
        s_Application->SetOption("AutoStartContractId", "");
    }

    return { HookAction::Continue() };
}

DEFINE_DETOUR_WITH_CONTEXT(ModSDK, void, OnClearScene, ZEntitySceneContext* th, bool p_FullyUnloadScene) {
    if (m_DirectXTKRenderer) {
        m_DirectXTKRenderer->ClearDepthBuffer();
    }

    return { HookAction::Continue() };
}

DEFINE_DETOUR_WITH_CONTEXT(
    ModSDK,
    void,
    ZUserChannelContractsProxyBase_GetForPlay2,
    const ZString& id,
    const ZString& locationId,
    const ZDynamicObject& extraGameChangedIds,
    int difficulty,
    const std::function<void(const ZDynamicObject&)>& onOk,
    const std::function<void(int)>& onError,
    ZAsyncContext* ctx,
    const SHttpRequestBehavior& behavior
) {
    /*Logger::Debug("GetForPlay2 called for id '{}' and location '{}'", id.c_str(), locationId.c_str());

    auto s_NewOkCb = [=](const ZDynamicObject& p_Response) {
        ZString s_SerializedResponse;
        Functions::ZDynamicObject_ToString->Call(
            const_cast<ZDynamicObject*>(&p_Response), &s_SerializedResponse
        );

        Logger::Debug(
            "[GetForPlay2] response: {}", s_SerializedResponse.c_str()
        );

        onOk(p_Response);
    };

    p_Hook->CallOriginal(
        id, locationId, extraGameChangedIds, difficulty, s_NewOkCb, onError, ctx, behavior
    );*/

    p_Hook->CallOriginal(id, locationId, extraGameChangedIds, difficulty, onOk, onError, ctx, behavior);

    return HookResult<void>(HookAction::Return());
}

DEFINE_DETOUR_WITH_CONTEXT(
    ModSDK,
    void,
    ZLevelManager_SetGameState,
    ZLevelManager* th,
    ZLevelManager::EGameState state
) {
    p_Hook->CallOriginal(th, state);

    if (m_IsGameStateLoggingEnabled) {
        Logger::Info("Game State: {}", GameStateToString(state));
    }

    return HookResult<void>(HookAction::Return());
}

DEFINE_DETOUR_WITH_CONTEXT(
    ModSDK,
    void,
    ZEntitySceneContext_SetLoadingStage,
    ZEntitySceneContext* th,
    ESceneLoadingStage stage
) {
    p_Hook->CallOriginal(th, stage);

    if (m_IsSceneLoadingLoggingEnabled) {
        Logger::Info("Scene Loading Stage: {}", SceneLoadingStageToString(stage));
        Logger::Info("Scene Loading Progress: {}%", th->GetLoadingProgress() * 100);
    }

    return HookResult<void>(HookAction::Return());
}

DEFINE_DETOUR_WITH_CONTEXT(
    ModSDK,
    void,
    Scaleform_GFx_AS3_MovieRoot_Output,
    Scaleform::GFx::AS3::MovieRoot* th,
    Scaleform::GFx::AS3::FlashUI::OutputMessageType type,
    const char* msg
) {
    if (!m_IsScaleformLoggingEnabled) {
        return HookResult<void>(HookAction::Continue());
    }

    if (!msg) {
        return HookResult<void>(HookAction::Continue());
    }

    std::string s_Message(msg);

    while (!s_Message.empty() && (s_Message.back() == '\n' || s_Message.back() == '\r')) {
        s_Message.pop_back();
    }

    switch (type) {
        case Scaleform::GFx::AS3::FlashUI::OutputMessageType::Output_Error:
            Logger::Error("[Scaleform] {}", s_Message);
            break;

        case Scaleform::GFx::AS3::FlashUI::OutputMessageType::Output_Warning:
            Logger::Warn("[Scaleform] {}", s_Message);
            break;

        case Scaleform::GFx::AS3::FlashUI::OutputMessageType::Output_Message:
        case Scaleform::GFx::AS3::FlashUI::OutputMessageType::Output_Action:
        default:
            Logger::Info("[Scaleform] {}", s_Message);
            break;
    }

    return HookResult<void>(HookAction::Continue());
}