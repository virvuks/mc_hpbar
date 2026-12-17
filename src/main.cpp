#include <cstdio>
#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <MinHook.h>
#include "imgui.h"
#include "backends/imgui_impl_dx11.h"

using PresentFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
static PresentFn oPresent = nullptr;
static bool g_init = false;
static ID3D11Device* g_dev = nullptr;
static ID3D11DeviceContext* g_ctx = nullptr;

// TODO: найти через реверс
static bool GetPlayerHealth(float& hp, float& maxHp) {
    return false;
}

static void DrawHpBar(float hp, float maxHp) {
    ImVec2 ds = ImGui::GetIO().DisplaySize;
    float w = 220, h = 18;
    ImVec2 p0(ds.x * 0.5f - w * 0.5f, ds.y - 110);
    ImVec2 p1(p0.x + w, p0.y + h);
    float k = maxHp > 0 ? hp / maxHp : 0;
    k = k < 0 ? 0 : (k > 1 ? 1 : k);

    auto* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(p0, p1, IM_COL32(20, 20, 20, 180), 4);
    ImU32 col = k > 0.5f ? IM_COL32(60, 200, 60, 255)
              : k > 0.25f ? IM_COL32(230, 180, 40, 255)
                          : IM_COL32(220, 50, 50, 255);
    dl->AddRectFilled(p0, ImVec2(p0.x + w * k, p1.y), col, 4);
    dl->AddRect(p0, p1, IM_COL32(255, 255, 255, 200), 4);

    char buf[32];
    snprintf(buf, sizeof(buf), "%.1f / %.1f", hp, maxHp);
    ImVec2 ts = ImGui::CalcTextSize(buf);
    dl->AddText(ImVec2(p0.x + (w - ts.x) * 0.5f, p0.y + (h - ts.y) * 0.5f),
                IM_COL32_WHITE, buf);
}

static HRESULT __stdcall hkPresent(IDXGISwapChain* sc, UINT sync, UINT flags) {
    if (!g_init) {
        if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&g_dev)))
            return oPresent(sc, sync, flags);
        g_dev->GetImmediateContext(&g_ctx);
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui_ImplDX11_Init(g_dev, g_ctx);
        g_init = true;
    }

    DXGI_SWAP_CHAIN_DESC d;
    sc->GetDesc(&d);
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)d.BufferDesc.Width, (float)d.BufferDesc.Height);
    io.DeltaTime = 1.0f / 60.0f;

    ID3D11Texture2D* bb = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb);
    g_dev->CreateRenderTargetView(bb, nullptr, &rtv);
    bb->Release();

    ImGui_ImplDX11_NewFrame();
    ImGui::NewFrame();

    float hp, maxHp;
    if (!GetPlayerHealth(hp, maxHp)) { hp = 14; maxHp = 20; } // заглушка для теста
    DrawHpBar(hp, maxHp);

    ImGui::Render();
    g_ctx->OMSetRenderTargets(1, &rtv, nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    rtv->Release();

    return oPresent(sc, sync, flags);
}

static void* GetPresentAddr() {
    WNDCLASSEXA wc = { sizeof(wc), CS_CLASSDC, DefWindowProcA, 0, 0,
                       GetModuleHandleA(nullptr), 0, 0, 0, 0, "dummy_wc", 0 };
    RegisterClassExA(&wc);
    HWND hw = CreateWindowA("dummy_wc", "", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100,
                            0, 0, wc.hInstance, 0);

    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 1;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hw;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;

    IDXGISwapChain* sc = nullptr; ID3D11Device* dev = nullptr; ID3D11DeviceContext* ctx = nullptr;
    void* addr = nullptr;
    if (SUCCEEDED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
            nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, &ctx))) {
        addr = (*(void***)sc)[8]; // Present
        sc->Release(); dev->Release(); ctx->Release();
    }
    DestroyWindow(hw);
    UnregisterClassA("dummy_wc", wc.hInstance);
    return addr;
}

static DWORD WINAPI MainThread(LPVOID) {
    Sleep(5000);
    void* present = GetPresentAddr();
    if (!present || MH_Initialize() != MH_OK) return 0;
    MH_CreateHook(present, &hkPresent, (void**)&oPresent);
    MH_EnableHook(MH_ALL_HOOKS);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        CreateThread(nullptr, 0, MainThread, nullptr, 0, nullptr);
    }
    return TRUE;
}
