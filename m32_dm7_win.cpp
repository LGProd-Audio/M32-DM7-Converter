#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <filesystem>
#include "m32_dm7_core.hpp"

namespace fs = std::filesystem;

#define ID_BTN_OPEN    1001
#define ID_BTN_TPL     1002
#define ID_BTN_OUT     1003
#define ID_BTN_CONVERT 1004
#define ID_BTN_ABOUT   1005
#define ID_EDIT_IN     1006
#define ID_EDIT_TPL    1007
#define ID_EDIT_OUT    1008
#define ID_LBL_DIR     1009
#define ID_LBL_STATUS  1010

HWND hEditIn, hEditTpl, hEditOut, hLblDir, hLblStatus, hBtnConvert;
std::vector<fs::path> g_batchFiles;
std::string g_embeddedBasePath;

std::string toUtf8(const std::wstring& w) {
    if (w.empty()) return "";
    int sz = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string res(sz - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &res[0], sz, nullptr, nullptr);
    return res;
}

std::wstring toWide(const std::string& s) {
    if (s.empty()) return L"";
    int sz = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring res(sz - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &res[0], sz);
    return res;
}

void extractEmbeddedTemplate() {
    HRSRC hRes = FindResource(nullptr, MAKEINTRESOURCE(101), RT_RCDATA);
    if (!hRes) return;
    HGLOBAL hData = LoadResource(nullptr, hRes);
    if (!hData) return;
    DWORD sz = SizeofResource(nullptr, hRes);
    void* ptr = LockResource(hData);
    if (!ptr || sz == 0) return;

    fs::path tmpPath = fs::temp_directory_path() / "m32dm7_embedded_base.dm7f";
    std::ofstream f(tmpPath, std::ios::binary);
    if (f.is_open()) {
        f.write(reinterpret_cast<const char*>(ptr), sz);
        f.close();
        g_embeddedBasePath = toUtf8(tmpPath.wstring());
    }
}

void loadInputPaths(const std::vector<fs::path>& paths) {
    g_batchFiles.clear();
    for (const auto& p : paths) {
        if (fs::is_directory(p)) {
            for (const auto& entry : fs::directory_iterator(p)) {
                auto ext = entry.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                if (ext == ".scn" || ext == ".dm7f") g_batchFiles.push_back(entry.path());
            }
        } else {
            auto ext = p.extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            if (ext == ".scn" || ext == ".dm7f") g_batchFiles.push_back(p);
        }
    }
    if (g_batchFiles.empty()) {
        SetWindowTextW(hLblDir, L"Mode : Aucun fichier .scn ou .dm7f valide détecté.");
        EnableWindow(hBtnConvert, FALSE);
        return;
    }
    if (g_batchFiles.size() == 1) {
        const auto& f = g_batchFiles[0];
        SetWindowTextW(hEditIn, f.wstring().c_str());
        auto ext = f.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        fs::path outP = f.parent_path() / (f.stem().wstring() + (ext == ".scn" ? L"_DM7.dm7f" : L"_M32.scn"));
        SetWindowTextW(hEditOut, outP.wstring().c_str());
        EnableWindow(hEditOut, TRUE);
        SetWindowTextW(hLblDir, ext == ".scn"
            ? L"Sens : Midas M32 (.scn) -> Yamaha DM7 (.dm7f complet + Rapport)"
            : L"Sens : Yamaha DM7 (.dm7f) -> Midas M32 (.scn complet)");
    } else {
        std::wstring msg = std::to_wstring(g_batchFiles.size()) + L" fichiers sélectionnés (Mode Lot / Batch)";
        SetWindowTextW(hEditIn, msg.c_str());
        SetWindowTextW(hEditOut, L"(Enregistrement automatique dans le dossier d'origine)");
        EnableWindow(hEditOut, FALSE);
        SetWindowTextW(hLblDir, L"Mode Lot (Batch) prêt à convertir");
    }
    EnableWindow(hBtnConvert, TRUE);
    SetWindowTextW(hLblStatus, L"");
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
            auto mkLbl = [&](const wchar_t* t, int x, int y, int w, int h, int id = 0) {
                HWND hw = CreateWindowW(L"STATIC", t, WS_VISIBLE | WS_CHILD, x, y, w, h, hwnd, (HMENU)(intptr_t)id, nullptr, nullptr);
                SendMessage(hw, WM_SETFONT, (WPARAM)hFont, TRUE);
                return hw;
            };
            auto mkEdit = [&](int x, int y, int w, int h, int id, bool ro = false) {
                HWND hw = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL | (ro ? ES_READONLY : 0),
                                          x, y, w, h, hwnd, (HMENU)(intptr_t)id, nullptr, nullptr);
                SendMessage(hw, WM_SETFONT, (WPARAM)hFont, TRUE);
                return hw;
            };
            auto mkBtn = [&](const wchar_t* t, int x, int y, int w, int h, int id) {
                HWND hw = CreateWindowW(L"BUTTON", t, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, x, y, w, h, hwnd, (HMENU)(intptr_t)id, nullptr, nullptr);
                SendMessage(hw, WM_SETFONT, (WPARAM)hFont, TRUE);
                return hw;
            };
            mkLbl(L"1. Fichier(s) ou dossier (.scn / .dm7f) — Glissez-déposez ici ou cliquez sur Ouvrir :", 20, 15, 560, 20);
            hEditIn = mkEdit(20, 38, 440, 24, ID_EDIT_IN, true);
            mkBtn(L"Ouvrir...", 470, 37, 110, 26, ID_BTN_OPEN);

            mkLbl(L"2. Fichier modèle Yamaha DM7 (base.dm7f intégré par défaut) :", 20, 75, 560, 20);
            hEditTpl = mkEdit(20, 98, 440, 24, ID_EDIT_TPL, false);
            if (!g_embeddedBasePath.empty()) SetWindowTextW(hEditTpl, toWide(g_embeddedBasePath).c_str());
            mkBtn(L"Modèle...", 470, 97, 110, 26, ID_BTN_TPL);

            hLblDir = mkLbl(L"Mode : En attente d'un fichier ou dossier source", 20, 135, 560, 20, ID_LBL_DIR);
            hEditOut = mkEdit(20, 160, 440, 24, ID_EDIT_OUT, false);
            mkBtn(L"Enregistrer sous...", 470, 159, 110, 26, ID_BTN_OUT);

            hBtnConvert = mkBtn(L"Convertir + Rapport", 140, 205, 190, 34, ID_BTN_CONVERT);
            EnableWindow(hBtnConvert, FALSE);
            mkBtn(L"À propos", 350, 205, 105, 34, ID_BTN_ABOUT);
            mkBtn(L"Quitter", 470, 205, 110, 34, IDCANCEL);

            hLblStatus = mkLbl(L"", 20, 252, 560, 22, ID_LBL_STATUS);
            DragAcceptFiles(hwnd, TRUE);
            break;
        }
        case WM_DROPFILES: {
            HDROP hDrop = (HDROP)wParam;
            UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
            std::vector<fs::path> dropped;
            for (UINT i = 0; i < count; ++i) {
                wchar_t buf[MAX_PATH];
                if (DragQueryFileW(hDrop, i, buf, MAX_PATH)) dropped.emplace_back(buf);
            }
            DragFinish(hDrop);
            loadInputPaths(dropped);
            break;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == ID_BTN_OPEN) {
                wchar_t fileBuf[4096] = {0};
                OPENFILENAMEW ofn{}; ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = hwnd;
                ofn.lpstrFilter = L"Fichiers M32 / DM7 (*.scn;*.dm7f)\0*.scn;*.dm7f\0Tous les fichiers\0*.*\0";
                ofn.lpstrFile = fileBuf; ofn.nMaxFile = 4096;
                ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_ALLOWMULTISELECT;
                if (GetOpenFileNameW(&ofn)) {
                    std::vector<fs::path> sel;
                    wchar_t* p = fileBuf;
                    std::wstring dir = p;
                    p += dir.size() + 1;
                    if (*p == 0) sel.emplace_back(dir);
                    else { while (*p) { sel.push_back(fs::path(dir) / p); p += wcslen(p) + 1; } }
                    loadInputPaths(sel);
                }
            } else if (id == ID_BTN_TPL) {
                wchar_t fileBuf[MAX_PATH] = {0};
                OPENFILENAMEW ofn{}; ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = hwnd;
                ofn.lpstrFilter = L"Modèle Yamaha DM7 (*.dm7f)\0*.dm7f\0";
                ofn.lpstrFile = fileBuf; ofn.nMaxFile = MAX_PATH; ofn.Flags = OFN_FILEMUSTEXIST;
                if (GetOpenFileNameW(&ofn)) SetWindowTextW(hEditTpl, fileBuf);
            } else if (id == ID_BTN_OUT) {
                wchar_t fileBuf[MAX_PATH] = {0};
                GetWindowTextW(hEditOut, fileBuf, MAX_PATH);
                OPENFILENAMEW ofn{}; ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = hwnd;
                ofn.lpstrFile = fileBuf; ofn.nMaxFile = MAX_PATH; ofn.Flags = OFN_OVERWRITEPROMPT;
                if (GetSaveFileNameW(&ofn)) SetWindowTextW(hEditOut, fileBuf);
            } else if (id == ID_BTN_CONVERT) {
                wchar_t tplBuf[MAX_PATH] = {0};
                GetWindowTextW(hEditTpl, tplBuf, MAX_PATH);
                std::string tplPath = toUtf8(tplBuf);
                int okCount = 0;
                fs::path lastOut;

                for (const auto& f : g_batchFiles) {
                    auto ext = f.extension().string();
                    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                    fs::path outP;
                    if (g_batchFiles.size() == 1) {
                        wchar_t outBuf[MAX_PATH] = {0};
                        GetWindowTextW(hEditOut, outBuf, MAX_PATH);
                        outP = outBuf;
                    } else {
                        outP = f.parent_path() / (f.stem().wstring() + (ext == ".scn" ? L"_DM7.dm7f" : L"_M32.scn"));
                    }
                    bool ok = (ext == ".scn")
                        ? convertM32ToDM7(toUtf8(f.wstring()), toUtf8(outP.wstring()), tplPath)
                        : convertDM7ToM32(toUtf8(f.wstring()), toUtf8(outP.wstring()));
                    if (ok) { okCount++; lastOut = outP; }
                }

                if (okCount > 0) {
                    std::wstring st = std::to_wstring(okCount) + L"/" + std::to_wstring(g_batchFiles.size()) + L" conversion(s) réussie(s) + Rapport généré !";
                    SetWindowTextW(hLblStatus, st.c_str());
                    ShellExecuteW(nullptr, L"open", L"explorer.exe", (L"/select,\"" + lastOut.wstring() + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
                    fs::path repP = lastOut.wstring() + L"_Rapport.txt";
                    if (fs::exists(repP)) ShellExecuteW(nullptr, L"open", repP.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                } else {
                    SetWindowTextW(hLblStatus, L"Erreur lors de la conversion.");
                }
            } else if (id == ID_BTN_ABOUT) {
                int res = MessageBoxW(hwnd,
                    L"M32 DM7 Converter — Version 10.0 Ultimate (Windows x64)\n\n"
                    L"Convertisseur bidirectionnel Midas M32-Edit <-> Yamaha DM7 Editor\n\n"
                    L"Développé par : LGProd-Audio\n"
                    L"Date : Décembre 2026\n"
                    L"GitHub : https://github.com"
                    L"Licence : GNU General Public License v3 (GNU GPLv3)\n\n"
                    L"Voulez-vous ouvrir la page GitHub de LGProd-Audio ?",
                    L"À propos de M32 DM7 Converter", MB_YESNO | MB_ICONINFORMATION);
                if (res == IDYES) ShellExecuteW(nullptr, L"open", L"https://github.com", nullptr, nullptr, SW_SHOWNORMAL);
            } else if (id == IDCANCEL) {
                PostQuitMessage(0);
            }
            break;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    extractEmbeddedTemplate();
    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"M32DM7ConverterClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(hInst, MAKEINTRESOURCE(1));
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"M32DM7ConverterClass",
        L"Convertisseur Midas M32-Edit <-> Yamaha DM7 Editor (v10.0 Ultimate — Licence GNU GPLv3)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 615, 325, nullptr, nullptr, hInst, nullptr);

    ShowWindow(hwnd, nCmdShow);
    MSG msg{};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
