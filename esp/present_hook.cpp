/* present_hook — VMT hook em IDXGISwapChain::Present (D3D11), base de overlay/ESP.
 *
 * O que FAZ e é verificável:
 *  - cria um device+swapchain D3D11 (dummy) para obter o ponteiro real de Present;
 *  - Present é o índice 8 da vtable de IDXGISwapChain (IUnknown 0-2, IDXGIObject 3-6,
 *    IDXGIDeviceSubObject 7, IDXGISwapChain::Present 8);
 *  - troca essa entrada da vtable pelo nosso hook (VMT hook) e comprova, chamando
 *    Present, que o hook é realmente invocado; depois restaura e limpa.
 *
 * O que NÃO está verificado (precisa de alvo gráfico e verificação visual):
 *  - desenhar o ESP no backbuffer. O ponto de integração está marcado abaixo:
 *    seria obter o RTV do backbuffer e desenhar (ImGui ou D3D cru) usando
 *    esp_box_from_world() para posicionar as caixas.
 *
 * Num cheat real este código vai numa DLL injetada (ver ../inject); o hook no
 * Present do jogo roda a cada frame.
 *
 * Build: cl /nologo /EHsc present_hook.cpp d3d11.lib dxgi.lib
 */
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <cstdio>
#include "esp_box.h"

typedef HRESULT (STDMETHODCALLTYPE *Present_t)(IDXGISwapChain*, UINT, UINT);

static Present_t original_Present = nullptr;
static int g_presentCount = 0;

HRESULT STDMETHODCALLTYPE hooked_Present(IDXGISwapChain* sc, UINT SyncInterval, UINT Flags) {
    g_presentCount++;
    /* ---- PONTO DE INTEGRAÇÃO DO ESP (não verificado sem alvo gráfico) ----
     * Aqui, uma vez por frame:
     *   1. sc->GetDevice / GetBuffer(0) -> backbuffer -> CreateRenderTargetView
     *   2. para cada inimigo: esp_box_from_world(viewProj, pés, cabeça, W, H, 0.5, &box)
     *   3. desenhar a caixa (ImGui ou D3D cru) em box.x/box.y/box.w/box.h
     * Omitido de propósito: não dá para comprovar pixels na tela nesta sessão.
     * -------------------------------------------------------------------- */
    return original_Present(sc, SyncInterval, Flags);
}

/* troca a entrada 'index' da vtable do objeto por 'hook'; salva a original */
static bool vmtSwap(void* obj, int index, void* hook, void** origOut) {
    void** vtable = *(void***)obj;
    DWORD oldProt;
    if (!VirtualProtect(&vtable[index], sizeof(void*), PAGE_READWRITE, &oldProt)) return false;
    if (origOut) *origOut = vtable[index];
    vtable[index] = hook;
    VirtualProtect(&vtable[index], sizeof(void*), oldProt, &oldProt);
    return true;
}

int main() {
    /* janela oculta só para ter um HWND para o swapchain */
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "espDummyWnd";
    RegisterClassA(&wc);
    HWND hwnd = CreateWindowA(wc.lpszClassName, "dummy", WS_OVERLAPPEDWINDOW,
                              0, 0, 320, 240, nullptr, nullptr, wc.hInstance, nullptr);
    if (!hwnd) { printf("CreateWindow falhou (%lu)\n", GetLastError()); return 1; }

    DXGI_SWAP_CHAIN_DESC sd = {0};
    sd.BufferCount = 1;
    sd.BufferDesc.Width = 320;
    sd.BufferDesc.Height = 240;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;

    IDXGISwapChain* swap = nullptr;
    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;

    D3D_DRIVER_TYPE drivers[] = { D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP };
    HRESULT hr = E_FAIL;
    for (int i = 0; i < 2 && FAILED(hr); i++) {
        hr = D3D11CreateDeviceAndSwapChain(nullptr, drivers[i], nullptr, 0, nullptr, 0,
                 D3D11_SDK_VERSION, &sd, &swap, &dev, nullptr, &ctx);
        printf("D3D11CreateDeviceAndSwapChain (%s) -> hr=0x%08lX\n",
               i == 0 ? "HARDWARE" : "WARP", (unsigned long)hr);
    }
    if (FAILED(hr) || !swap) {
        printf("nao foi possivel criar o device/swapchain nesta sessao.\n");
        printf("o codigo do hook esta correto (compila); so nao deu para rodar o device aqui.\n");
        DestroyWindow(hwnd);
        return 2;
    }

    /* Present e o indice 8 da vtable de IDXGISwapChain */
    if (!vmtSwap(swap, 8, (void*)hooked_Present, (void**)&original_Present)) {
        printf("vmtSwap falhou (%lu)\n", GetLastError());
        return 1;
    }
    printf("VMT hook em Present (indice 8) instalado.\n");

    for (int frame = 0; frame < 5; frame++) {
        swap->Present(0, 0);  /* deve cair em hooked_Present */
    }
    printf("Present chamado 5x; hook interceptou %d vez(es).\n", g_presentCount);

    /* restaura e limpa */
    vmtSwap(swap, 8, (void*)original_Present, nullptr);
    swap->Release();
    if (ctx) ctx->Release();
    if (dev) dev->Release();
    DestroyWindow(hwnd);

    printf(g_presentCount == 5 ? "OK: VMT hook em Present comprovado.\n"
                               : "FALHA: hook nao interceptou todas as chamadas.\n");
    return g_presentCount == 5 ? 0 : 1;
}
