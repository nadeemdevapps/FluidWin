// L'ultima immagine di una finestra prima che venga ridotta a icona. DWM non compone piu' una finestra
// ridotta, quindi la sua miniatura dal vivo (DwmRegisterThumbnail) e' vuota: al suo posto le anteprime del
// dock e la panoramica mostrano questa foto ferma, come fa la barra di Windows con le sue.
//
// Su questo Windows EVENT_SYSTEM_MINIMIZESTART arriva a finestra GIA' ridotta (IsIconic=1,
// GetWindowRect = -32000): li' non c'e' piu' niente da fotografare. Misurato: StretchBlt dallo schermo
// riprende la finestra che c'e' dietro, PrintWindow sulla ridotta da' un'immagine nera. Per questo la foto
// si tiene PRIMA: ogni 400 ms, dal timer che gia' c'e', si fotografa la finestra in primo piano (quella
// che l'utente sta per ridurre) in una piccola cache "recenti"; all'evento di riduzione la sua foto
// passa nella cache finale per quel HWND. Nessun thread, nessun timer nuovo, nessun messaggio alle app:
// uno StretchBlt dallo schermo non puo' restare appeso. La foto e' ferma e puo' essere vecchia al massimo
// 400 ms.
// Tutto si usa dal thread principale (eventi, timer e disegno): nessuna protezione serve.
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwmapi.h>
#include <d2d1.h>
#include <unordered_map>
#include <vector>
#include <algorithm>
#include <cmath>

namespace istantanee {

constexpr int LATO = 400;             // lato lungo della foto, in pixel: basta per una miniatura
constexpr size_t MASSIMO = 20;        // finestre ricordate (una foto al massimo ~360 KB)
constexpr ULONGLONG OGNI = 400;       // ms fra due foto della finestra in primo piano

struct Voce {
    DWORD pid = 0;
    int w = 0, h = 0;
    std::vector<UINT> px;             // BGRA, alfa forzato a 255
};

inline std::unordered_map<HWND, Voce>& voci() {
    static std::unordered_map<HWND, Voce>* m = new std::unordered_map<HWND, Voce>;
    return *m;
}

// Ultime finestre viste in primo piano (foto ancora "in attesa"): alla riduzione si cerca qui quella
// giusta per HWND. Piu' di una perche' il cambio di primo piano puo' arrivare prima o dopo l'evento
// di riduzione, a seconda di come Windows la esegue
inline std::unordered_map<HWND, Voce>& recenti() {
    static std::unordered_map<HWND, Voce>* m = new std::unordered_map<HWND, Voce>;
    return *m;
}

inline void dimentica(HWND h) { voci().erase(h); recenti().erase(h); }

// Fotografa una finestra ANCORA VISIBILE, gia' ridotta alla misura della miniatura.
// false: non c'era niente da prendere (fuori schermo, secondo desktop, foto tutta nera).
inline bool fotografa(HWND h, Voce& out) {
    if (!h || !IsWindow(h) || !IsWindowVisible(h)) return false;
    BOOL velata = FALSE;
    if (FAILED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &velata, sizeof(velata))) || velata) return false;
    RECT wr{};
    if (!GetWindowRect(h, &wr)) return false;
    const int ww = (int)(wr.right - wr.left), hh = (int)(wr.bottom - wr.top);
    if (ww < 80 || hh < 60) return false;
    const LONG vx = GetSystemMetrics(SM_XVIRTUALSCREEN), vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    const RECT virtuale{vx, vy, vx + GetSystemMetrics(SM_CXVIRTUALSCREEN), vy + GetSystemMetrics(SM_CYVIRTUALSCREEN)};
    RECT dentro{};
    if (!IntersectRect(&dentro, &wr, &virtuale)) return false;

    // StretchBlt riduce direttamente: una DIB grande quanto la finestra non serve a niente
    const float s = std::min(1.0f, (float)LATO / (float)std::max(ww, hh));
    const int dw = std::max(1, (int)std::lround(ww * s)), dh = std::max(1, (int)std::lround(hh * s));
    BITMAPINFO bi{};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), dw, -dh, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* bits = nullptr;
    HDC scr = GetDC(nullptr);
    if (!scr) return false;
    HBITMAP dib = CreateDIBSection(scr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HDC mem = dib ? CreateCompatibleDC(scr) : nullptr;
    bool ok = false;
    if (dib && bits && mem) {
        HGDIOBJ vecchio = SelectObject(mem, dib);
        SetStretchBltMode(mem, HALFTONE);
        SetBrushOrgEx(mem, 0, 0, nullptr);   // con HALFTONE serve, altrimenti il motivo sfasa di un pixel
        ok = StretchBlt(mem, 0, 0, dw, dh, scr, wr.left, wr.top, ww, hh, SRCCOPY) != FALSE;
        GdiFlush();
        SelectObject(mem, vecchio);
    }
    if (dib && bits && ok) {
        const UINT* src = (const UINT*)bits;
        Voce v;
        v.w = dw; v.h = dh;
        v.px.resize((size_t)dw * dh);
        GetWindowThreadProcessId(h, &v.pid);
        // la DIB di uno schermo non ha alfa: senza 255 la bitmap di D2D sarebbe trasparente
        UINT nonNeri = 0, campioni = 0;
        for (int y = 0; y < dh; y++) for (int x = 0; x < dw; x++) {
            const size_t i = (size_t)y * dw + x;
            const UINT p = src[i];
            v.px[i] = p | 0xFF000000u;
            if (y % 8 == 0 && x % 8 == 0) { campioni++; if ((p & 0xFFFFFFu) != 0) nonNeri++; }
        }
        // tutto nero = non c'era niente da fotografare: meglio il vecchio segnaposto
        if (campioni && nonNeri) out = std::move(v);
        else ok = false;
    }
    if (mem) DeleteDC(mem);
    if (dib) DeleteObject(dib);
    ReleaseDC(nullptr, scr);
    return ok;
}

// Dal timer gia' esistente (o al cambio di finestra in primo piano, con subito=true).
// Una foto per finestra, al massimo 4: poca memoria e si trova anche se il primo piano e' gia' cambiato.
inline void aggiorna(bool subito = false) {
    static ULONGLONG ultimo = 0;
    const ULONGLONG ora = GetTickCount64();
    if (!subito && ora - ultimo < OGNI) return;
    ultimo = ora;
    HWND h = GetAncestor(GetForegroundWindow(), GA_ROOT);
    if (!h || !IsWindowVisible(h) || IsIconic(h)) return;
    wchar_t c[32] = L""; GetClassNameW(h, c, 32);
    if (!wcsncmp(c, L"FluidWin.", 9) || !wcscmp(c, L"Shell_TrayWnd") || !wcscmp(c, L"Progman") ||
        !wcscmp(c, L"WorkerW") || !wcscmp(c, L"Windows.UI.Core.CoreWindow")) return;
    Voce v;
    if (!fotografa(h, v)) return;
    auto& r = recenti();
    if (r.size() >= 4) r.erase(r.begin());
    r[h] = std::move(v);
}

// EVENT_SYSTEM_MINIMIZESTART: la foto presa poco prima diventa quella di questa finestra
inline void ridotta(HWND h) {
    auto& r = recenti();
    auto it = r.find(h);
    if (it == r.end()) return;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);   // HWND riutilizzato: la foto non e' sua
    if (pid != it->second.pid) { r.erase(it); return; }
    auto& m = voci();
    if (m.size() >= MASSIMO) m.erase(m.begin());
    m[h] = std::move(it->second);
    r.erase(it);
}

// HWND riutilizzato da un altro processo: la foto non e' sua
inline const Voce* trova(HWND h) {
    auto& m = voci();
    auto it = m.find(h);
    if (it == m.end()) return nullptr;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    if (pid != it->second.pid) { m.erase(it); return nullptr; }
    return &it->second;
}

// Rettangolo della foto dentro r, senza deformarla (la finestra puo' essere stata ingrandita)
inline D2D1_RECT_F adatta(const D2D1_RECT_F& r, int w, int h) {
    const float s = std::min((r.right - r.left) / (float)std::max(1, w), (r.bottom - r.top) / (float)std::max(1, h));
    const float cw = w * s, ch = h * s, cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
    return {cx - cw / 2, cy - ch / 2, cx + cw / 2, cy + ch / 2};
}

// La bitmap sta sul render target di chi disegna: si rifa' se il target e' stato ricreato (giroRt)
// o se la foto non c'e' piu'. false: niente foto, chi chiama disegna il segnaposto.
inline bool disegna(ID2D1RenderTarget* rt, HWND h, ID2D1Bitmap*& bmp, unsigned& giro, unsigned giroRt,
                    const D2D1_RECT_F& r, float opacita = 1.0f) {
    if (bmp && giro != giroRt) { bmp->Release(); bmp = nullptr; }
    const Voce* v = rt ? trova(h) : nullptr;
    if (!v) { if (bmp) { bmp->Release(); bmp = nullptr; } return false; }
    if (!bmp) {
        if (FAILED(rt->CreateBitmap(D2D1::SizeU(v->w, v->h), v->px.data(), (UINT32)(v->w * 4),
                                    D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                                                                               D2D1_ALPHA_MODE_PREMULTIPLIED)), &bmp))) {
            bmp = nullptr;
            return false;
        }
        giro = giroRt;
    }
    const D2D1_SIZE_F s = bmp->GetSize();
    rt->DrawBitmap(bmp, adatta(r, (int)s.width, (int)s.height), opacita, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    return true;
}

}  // namespace istantanee
