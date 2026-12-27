/* esp_render — desenha o box de ESP com D3D11 e COMPROVA o resultado.
 *
 * Renderiza offscreen (sem janela), usando esp_box_from_world() para posicionar a
 * caixa de um "inimigo" numa posição de mundo conhecida, desenha o contorno com
 * D3D11 cru (line list + shaders mínimos), lê o render target de volta para a CPU,
 * conta os pixels verdes do contorno e salva um .bmp para inspeção visual.
 *
 * É o elo que faltava do ESP (o desenho), agora verificável: a imagem é gerada e
 * lida de volta nesta máquina, sem precisar de um jogo nem de olho humano externo.
 *
 * Build: cl /nologo /EHsc esp_render.cpp d3d11.lib d3dcompiler.lib
 */
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <cstdio>
#include <cstdint>
#include <vector>
#include "esp_box.h"

static const int W = 320, H = 240;

/* matriz view-projection simples (w = z), igual aos testes de w2s/esp_box */
static const float VP[16] = { 1,0,0,0, 0,1,0,0, 0,0,0,0, 0,0,1,0 };

struct Vtx { float x, y; };  /* posição já em NDC */

static Vtx ndc(float px, float py) {
    Vtx v;
    v.x = px / W * 2.0f - 1.0f;
    v.y = 1.0f - py / H * 2.0f;
    return v;
}

static const char* VS_SRC =
    "float4 main(float2 p : POSITION) : SV_POSITION { return float4(p, 0, 1); }";
static const char* PS_SRC =
    "float4 main() : SV_TARGET { return float4(0, 1, 0, 1); }";  /* verde */

static void writeBMP(const char* path, const uint8_t* rgba, int w, int h, int rowPitch) {
    FILE* f = NULL; fopen_s(&f, path, "wb");
    if (!f) return;
    int rowBytes = w * 3;
    int pad = (4 - (rowBytes % 4)) % 4;
    int imgSize = (rowBytes + pad) * h;
    uint8_t fh[14] = {'B','M'};
    uint32_t fsize = 14 + 40 + imgSize;
    memcpy(fh + 2, &fsize, 4);
    uint32_t off = 54; memcpy(fh + 10, &off, 4);
    fwrite(fh, 1, 14, f);
    uint8_t ih[40] = {0}; uint32_t v;
    v = 40; memcpy(ih + 0, &v, 4);
    v = w;  memcpy(ih + 4, &v, 4);
    v = h;  memcpy(ih + 8, &v, 4);
    uint16_t planes = 1, bpp = 24;
    memcpy(ih + 12, &planes, 2); memcpy(ih + 14, &bpp, 2);
    fwrite(ih, 1, 40, f);
    std::vector<uint8_t> row(rowBytes + pad, 0);
    for (int y = h - 1; y >= 0; y--) {                 /* BMP é bottom-up */
        const uint8_t* src = rgba + (size_t)y * rowPitch;
        for (int x = 0; x < w; x++) {
            row[x*3+0] = src[x*4+2];  /* B */
            row[x*3+1] = src[x*4+1];  /* G */
            row[x*3+2] = src[x*4+0];  /* R */
        }
        fwrite(row.data(), 1, rowBytes + pad, f);
    }
    fclose(f);
}

int main() {
    /* 1) device (sem swapchain) */
    ID3D11Device* dev = nullptr; ID3D11DeviceContext* ctx = nullptr;
    D3D_DRIVER_TYPE drv[] = { D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP };
    HRESULT hr = E_FAIL;
    for (int i = 0; i < 2 && FAILED(hr); i++)
        hr = D3D11CreateDevice(nullptr, drv[i], nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &dev, nullptr, &ctx);
    if (FAILED(hr)) { printf("D3D11CreateDevice falhou 0x%08lX\n", (unsigned long)hr); return 2; }

    /* 2) render target texture + RTV */
    D3D11_TEXTURE2D_DESC td = {0};
    td.Width = W; td.Height = H; td.MipLevels = 1; td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM; td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT; td.BindFlags = D3D11_BIND_RENDER_TARGET;
    ID3D11Texture2D* rt = nullptr;
    dev->CreateTexture2D(&td, nullptr, &rt);
    ID3D11RenderTargetView* rtv = nullptr;
    dev->CreateRenderTargetView(rt, nullptr, &rtv);

    D3D11_VIEWPORT vp = { 0, 0, (float)W, (float)H, 0, 1 };
    ctx->RSSetViewports(1, &vp);
    ctx->OMSetRenderTargets(1, &rtv, nullptr);
    float bg[4] = { 0.07f, 0.07f, 0.12f, 1.0f };     /* fundo escuro */
    ctx->ClearRenderTargetView(rtv, bg);

    /* 3) box do inimigo via esp_box_from_world (pés (0,-1,3), cabeça (0,1,3)) */
    EspBox box;
    if (!esp_box_from_world(VP, 0,-1,3, 0,1,3, W, H, 0.5f, &box)) {
        printf("esp_box rejeitou (inesperado)\n"); return 1;
    }
    printf("box calculado: x=%.1f y=%.1f w=%.1f h=%.1f\n", box.x, box.y, box.w, box.h);

    /* 4) vértices do contorno (line list) em NDC */
    Vtx tl = ndc(box.x, box.y), tr = ndc(box.x+box.w, box.y);
    Vtx br = ndc(box.x+box.w, box.y+box.h), bl = ndc(box.x, box.y+box.h);
    Vtx verts[] = { tl,tr, tr,br, br,bl, bl,tl };

    /* 5) shaders */
    ID3DBlob* vsb = nullptr; ID3DBlob* psb = nullptr; ID3DBlob* err = nullptr;
    D3DCompile(VS_SRC, strlen(VS_SRC), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, 0, &vsb, &err);
    D3DCompile(PS_SRC, strlen(PS_SRC), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &psb, &err);
    if (!vsb || !psb) { printf("compilacao de shader falhou\n"); return 1; }
    ID3D11VertexShader* vs = nullptr; ID3D11PixelShader* ps = nullptr;
    dev->CreateVertexShader(vsb->GetBufferPointer(), vsb->GetBufferSize(), nullptr, &vs);
    dev->CreatePixelShader(psb->GetBufferPointer(), psb->GetBufferSize(), nullptr, &ps);
    D3D11_INPUT_ELEMENT_DESC il = { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 };
    ID3D11InputLayout* layout = nullptr;
    dev->CreateInputLayout(&il, 1, vsb->GetBufferPointer(), vsb->GetBufferSize(), &layout);

    /* 6) vertex buffer */
    D3D11_BUFFER_DESC bd = {0};
    bd.ByteWidth = sizeof(verts); bd.Usage = D3D11_USAGE_DEFAULT; bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA srd = {0}; srd.pSysMem = verts;
    ID3D11Buffer* vb = nullptr; dev->CreateBuffer(&bd, &srd, &vb);
    UINT stride = sizeof(Vtx), offset = 0;
    ctx->IASetInputLayout(layout);
    ctx->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
    ctx->VSSetShader(vs, nullptr, 0);
    ctx->PSSetShader(ps, nullptr, 0);

    /* 7) desenha o contorno */
    ctx->Draw(8, 0);
    ctx->Flush();

    /* 8) readback para a CPU */
    td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* stg = nullptr; dev->CreateTexture2D(&td, nullptr, &stg);
    ctx->CopyResource(stg, rt);
    D3D11_MAPPED_SUBRESOURCE map;
    if (FAILED(ctx->Map(stg, 0, D3D11_MAP_READ, 0, &map))) { printf("Map falhou\n"); return 1; }
    const uint8_t* px = (const uint8_t*)map.pData;

    /* conta pixels verdes (contorno) */
    long verdes = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            const uint8_t* p = px + (size_t)y*map.RowPitch + (size_t)x*4;
            if (p[1] > 200 && p[0] < 80 && p[2] < 80) verdes++;
        }
    /* checa que há verde nas quatro bordas do box */
    int bx = (int)box.x, by = (int)box.y, bw = (int)box.w, bh = (int)box.h;
    auto isGreen = [&](int x, int y) {
        if (x<0||y<0||x>=W||y>=H) return false;
        const uint8_t* p = px + (size_t)y*map.RowPitch + (size_t)x*4;
        return p[1] > 200 && p[0] < 80 && p[2] < 80;
    };
    /* varre cada borda com tolerância de 1px (rasterização de linha pode deslocar) */
    auto greenNear = [&](int x, int y) {
        for (int dy=-1; dy<=1; dy++) for (int dx=-1; dx<=1; dx++) if (isGreen(x+dx,y+dy)) return true;
        return false;
    };
    int topoN=0, baseN=0, esqN=0, dirN=0;
    for (int x=bx; x<=bx+bw; x++) { if (greenNear(x,by)) topoN++; if (greenNear(x,by+bh)) baseN++; }
    for (int y=by; y<=by+bh; y++) { if (greenNear(bx,y)) esqN++; if (greenNear(bx+bw,y)) dirN++; }
    int topo = topoN > bw/2, base = baseN > bw/2, esq = esqN > bh/2, dir = dirN > bh/2;

    writeBMP("C:\\Users\\tmncs\\re-lab\\esp_render\\esp_frame.bmp", px, W, H, (int)map.RowPitch);
    ctx->Unmap(stg, 0);

    printf("pixels verdes no contorno: %ld\n", verdes);
    printf("bordas verdes -> topo:%d base:%d esq:%d dir:%d\n", topo, base, esq, dir);
    printf("bmp salvo: esp_frame.bmp\n");

    int ok = (verdes > 100) && topo && base && esq && dir;
    printf(ok ? "OK: box de ESP desenhado e comprovado nos pixels.\n"
              : "FALHA: contorno nao encontrado nos pixels esperados.\n");

    stg->Release(); vb->Release(); layout->Release(); ps->Release(); vs->Release();
    if (psb) psb->Release(); if (vsb) vsb->Release();
    rtv->Release(); rt->Release(); ctx->Release(); dev->Release();
    return ok ? 0 : 1;
}
