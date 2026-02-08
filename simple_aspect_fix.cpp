// Minimal RE Engine Aspect Ratio Fix
// Simple dinput8.dll wrapper that patches aspect ratio in memory
// No external dependencies - compiles with just Windows SDK

#include <windows.h>
#include <stdio.h>

// Original DLL handle
static HMODULE g_originalDInput = nullptr;

// Logging
void Log(const char* msg) {
    FILE* f = fopen("aspectfix.log", "a");
    if (f) {
        fprintf(f, "%s\n", msg);
        fclose(f);
    }
    OutputDebugStringA(msg);
}

// Patch aspect ratio values in memory
DWORD WINAPI PatchThread(LPVOID param) {
    Log("Aspect ratio patch thread started");
    Sleep(3000); // Wait for game to initialize
    
    HMODULE gameModule = GetModuleHandleA(NULL);
    if (!gameModule) {
        Log("Failed to get game module");
        return 0;
    }
    
    // Get module info
    MODULEINFO modInfo;
    if (!GetModuleInformation(GetCurrentProcess(), gameModule, &modInfo, sizeof(modInfo))) {
        Log("Failed to get module info");
        return 0;
    }
    
    char logBuf[256];
    sprintf(logBuf, "Scanning %zu MB of memory...", modInfo.SizeOfImage / 1048576);
    Log(logBuf);
    
    // Patterns
    const unsigned char pattern169[] = {0x39, 0x8E, 0xE3, 0x3F}; // 16:9 float
    const unsigned char pattern1610[] = {0xCD, 0xCC, 0xCC, 0x3F}; // 16:10 float
    
    int patchCount = 0;
    unsigned char* baseAddr = (unsigned char*)modInfo.lpBaseOfDll;
    size_t scanSize = modInfo.SizeOfImage;
    
    // Scan memory
    for (size_t i = 0; i < scanSize - 4; i++) {
        // Check for 16:9 pattern
        if (baseAddr[i] == 0x39 && baseAddr[i+1] == 0x8E && 
            baseAddr[i+2] == 0xE3 && baseAddr[i+3] == 0x3F) {
            
            // Change memory protection
            DWORD oldProtect;
            if (VirtualProtect(&baseAddr[i], 4, PAGE_EXECUTE_READWRITE, &oldProtect)) {
                // Patch to 16:10
                memcpy(&baseAddr[i], pattern1610, 4);
                VirtualProtect(&baseAddr[i], 4, oldProtect, &oldProtect);
                patchCount++;
            }
        }
    }
    
    sprintf(logBuf, "Patched %d aspect ratio values to 16:10", patchCount);
    Log(logBuf);
    
    return 0;
}

// DLL initialization
BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        
        // Load original dinput8.dll from system32
        char sysPath[MAX_PATH];
        GetSystemDirectoryA(sysPath, MAX_PATH);
        strcat_s(sysPath, MAX_PATH, "\\dinput8.dll");
        
        g_originalDInput = LoadLibraryA(sysPath);
        if (!g_originalDInput) {
            Log("ERROR: Failed to load original dinput8.dll");
            return FALSE;
        }
        
        Log("Aspect ratio fix DLL loaded - starting patch thread");
        
        // Start patching thread
        CreateThread(NULL, 0, PatchThread, NULL, 0, NULL);
    }
    else if (reason == DLL_PROCESS_DETACH) {
        if (g_originalDInput) {
            FreeLibrary(g_originalDInput);
        }
    }
    
    return TRUE;
}

// Export DirectInput8Create by forwarding to original DLL
extern "C" {
    __declspec(dllexport) HRESULT WINAPI DirectInput8Create(
        HINSTANCE hinst, DWORD dwVersion, REFIID riidltf,
        LPVOID* ppvOut, LPUNKNOWN punkOuter)
    {
        typedef HRESULT (WINAPI *DI8Create)(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
        
        if (!g_originalDInput) return E_FAIL;
        
        DI8Create origFunc = (DI8Create)GetProcAddress(g_originalDInput, "DirectInput8Create");
        if (!origFunc) return E_FAIL;
        
        return origFunc(hinst, dwVersion, riidltf, ppvOut, punkOuter);
    }
}
