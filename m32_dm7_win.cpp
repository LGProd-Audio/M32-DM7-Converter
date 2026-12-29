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
#define ID_BTN_LANG    1006
#define ID_EDIT_IN     1007
#define ID_EDIT_TPL    1008
#define ID_EDIT_OUT    1009
#define ID_EDIT_PREV   1010
#define ID_CHK_DANTE   1011
#define ID_CHK_MERGE   1012
#define ID_LBL_HDR1    1013
#define ID_LBL_HDR2    1014
#define ID_LBL_DIR     1015
#define ID_LBL_STATUS  1016

HWND hEditIn, hEditTpl, hEditOut, hEditPrev, hChkDante, hChkMerge;
HWND hLblHdr1, hLblHdr2, hLblDir, hLblStatus, hBtnOpen, hBtnTpl, hBtnOut, hBtnConvert, hBtnAbout, hBtnQuit, hBtnLang;
std::vector<fs::path> g_batchFiles;
std::string g_embeddedBasePath;
bool g_isEnglish = false;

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

void loadInputPaths(const std::vector<fs::path>& paths);

void updateLanguageUI(HWND hwnd) {
    if (g_isEnglish) {
        SetWindowTextW(hwnd, L"Midas M32-Edit <-> Yamaha DM7 Editor Converter (v12.0.0 Stage Edition — GNU GPLv3)");
        SetWindowTextW(hBtnLang, L"FR / [EN]");
        SetWindowTextW(hLblHdr1, L"1. Input File(s) or Folder (.scn / .shw / .dm7f) — Drag & Drop or Open:");
        SetWindowTextW(hLblHdr2, L"2. Yamaha DM7 Template File (embedded base.dm7f by default):");
        SetWindowTextW(hBtnOpen, L"Open...");
        SetWindowTextW(hBtnTpl, L"Template...");
        SetWindowTextW(hBtnOut, L"Save As...");
        SetWindowTextW(hChkDante, L"Remap Inputs 1..32 to Dante 1..32 (otherwise keep template patch)");
        SetWindowTextW(hChkMerge, L"Assemble multiple .scn files into a single multi-scene DM7 Show (Scenes 001..030)");
        SetWindowTextW(hBtnConvert, L"Convert + Patch HTML/CSV");
        SetWindowTextW(hBtnAbout, L"About");
        SetWindowTextW(hBtnQuit, L"Quit");
    } else {
        SetWindowTextW(hwnd, L"Convertisseur Midas M32-Edit <-> Yamaha DM7 Editor (v12.0.0 Stage Edition — Licence GNU GPLv3)");
        SetWindowTextW(hBtnLang, L"[FR] / EN");
        SetWindowTextW(hLblHdr1, L"1. Fichier(s) ou dossier (.scn / .shw / .dm7f) — Glissez-déposez ici ou cliquez sur Ouvrir :");
        SetWindowTextW(hLblHdr2, L"2. Fichier modèle Yamaha DM7 (base.dm7f embarqué par défaut) :");
        SetWindowTextW(hBtnOpen, L"Ouvrir...");
        SetWindowTextW(hBtnTpl, L"Modèle...");
        SetWindowTextW(hBtnOut, L"Enregistrer sous...");
        SetWindowTextW(hChkDante, L"Remapper les entrées 1..32 vers Dante 1..32 (sinon conserver le patch du modèle)");
        SetWindowTextW(hChkMerge, L"Assembler plusieurs fichiers .scn en un seul Show DM7 multi-scènes (Scènes 001..030)");
        SetWindowTextW(hBtnConvert, L"Convertir + Patch HTML/CSV");
        SetWindowTextW(hBtnAbout, L"À propos");
        SetWindowTextW(hBtnQuit, L"Quitter");
    }
    if (!g_batchFiles.empty()) {
        loadInputPaths(std::vector<fs::path>(g_batchFiles));
    } else {
        SetWindowTextW(hLblDir, g_isEnglish ? L"Mode: Waiting for source file or folder" : L"Mode : En attente d'un fichier ou dossier source");
        SetWindowTextW(hEditPrev, g_isEnglish ? L"Channel preview (drag & drop a .scn, .shw, or .dm7f file to inspect)..." : L"Aperçu des tranches (glissez un fichier .scn, .shw ou .dm7f pour inspecter les voies)...");
    }
}

void updatePreviewForPath(const fs::path& p) {
    auto ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    if (ext == ".shw") {
        auto shwScenes = parseM32ShowFile(toUtf8(p.wstring()));
        std::ostringstream oss;
        oss << "Show Midas/Behringer (.shw) : " << shwScenes.size() << (g_isEnglish ? " scene(s) detected!\r\n" : " scène(s) détectée(s) !\r\n");
        oss << "----------------------------------------------------------------------------------\r\n";
        for (size_t s = 0; s < shwScenes.size(); ++s) {
            oss << "Scene " << std::setw(3) << (s + 1) << " : \"" << shwScenes[s].sceneName << "\" | Stereo Links: "
                << shwScenes[s].linkCount << " | EQ: " << shwScenes[s].eqActive << " | Comp: " << shwScenes[s].dynActive << "\r\n";
        }
        SetWindowTextW(hEditPrev, toWide(oss.str()).c_str());
    } else if (ext == ".scn") {
        ShowParseResult parsed = parseM32SceneFile(toUtf8(p.wstring()));
        std::ostringstream oss;
        oss << (g_isEnglish ? "Scene: \"" : "Scène : \"") << parsed.sceneName << "\" | Stereo Links: " << parsed.linkCount
            << (g_isEnglish ? " | Active EQs: " : " | EQ actives: ") << parsed.eqActive << " | Comp: " << parsed.dynActive << " | Sends: " << parsed.sendActive << "\r\n";
        oss << "----------------------------------------------------------------------------------\r\n";
        for (int i = 1; i <= 32; ++i) {
            const auto& st = parsed.strips["CH_" + std::to_string(i)];
            oss << "CH " << std::setw(2) << i << " | " << std::left << std::setw(14) << st.name
                << " | " << std::setw(6) << st.color << (st.stereoLinked ? " [ST]" : "     ")
                << " | Gain:" << std::right << std::setw(5) << std::fixed << std::setprecision(1) << st.gain << "dB"
                << " | 48V:" << (st.phantom48V ? "ON " : "OFF")
                << " | EQ:" << (st.eqOn ? "ON " : "OFF")
                << " | Comp:" << (st.comp.on ? "ON " : "OFF") << "\r\n";
        }
        SetWindowTextW(hEditPrev, toWide(oss.str()).c_str());
    } else {
        SetWindowTextW(hEditPrev, g_isEnglish ? L"Yamaha DM7 (.dm7f) file ready for full extraction to Midas M32 (.scn)." : L"Fichier Yamaha DM7 (.dm7f) prêt pour extraction complète vers Midas M32 (.scn).");
    }
}

void loadInputPaths(const std::vector<fs::path>& paths) {
    g_batchFiles.clear();
    for (const auto& p : paths) {
        if (fs::is_directory(p)) {
            for (const auto& entry : fs::directory_iterator(p)) {
                auto ext = entry.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                if (ext == ".scn" || ext == ".shw" || ext == ".dm7f") g_batchFiles.push_back(entry.path());
            }
        } else {
            auto ext = p.extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            if (ext == ".scn" || ext == ".shw" || ext == ".dm7f") g_batchFiles.push_back(p);
        }
    }
    std::sort(g_batchFiles.begin(), g_batchFiles.end());

    if (g_batchFiles.empty()) {
        SetWindowTextW(hLblDir, g_isEnglish ? L"Mode: No valid .scn, .shw, or .dm7f file detected." : L"Mode : Aucun fichier .scn, .shw ou .dm7f valide détecté.");
        EnableWindow(hBtnConvert, FALSE);
        return;
    }

    updatePreviewForPath(g_batchFiles[0]);

    if (g_batchFiles.size() == 1) {
        const auto& f = g_batchFiles[0];
        SetWindowTextW(hEditIn, f.wstring().c_str());
        auto ext = f.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        fs::path outP = f.parent_path() / (f.stem().wstring() + ((ext == ".scn" || ext == ".shw") ? L"_DM7.dm7f" : L"_M32.scn"));
        SetWindowTextW(hEditOut, outP.wstring().c_str());
        SetWindowTextW(hLblDir, (ext == ".scn" || ext == ".shw")
            ? g_isEnglish ? L"Direction: Midas M32 (.scn/.shw) -> Yamaha DM7 (.dm7f + Patch List)" : L"Sens : Midas M32 (.scn/.shw) -> Yamaha DM7 (.dm7f complet + Fiche Patch)"
            : g_isEnglish ? L"Direction: Yamaha DM7 (.dm7f) -> Midas M32 (.scn)" : L"Sens : Yamaha DM7 (.dm7f) -> Midas M32 (.scn complet)");
    } else {
        std::wstring msg = std::to_wstring(g_batchFiles.size()) + (g_isEnglish ? L" files selected (Batch / Multi-Scene Show)" : L" fichiers sélectionnés (Batch / Multi-Scènes)");
        SetWindowTextW(hEditIn, msg.c_str());
        fs::path outShow = g_batchFiles[0].parent_path() / L"Show_Complet_DM7.dm7f";
        SetWindowTextW(hEditOut, outShow.wstring().c_str());
        SetWindowTextW(hLblDir, g_isEnglish ? L"Batch Mode ready (Individual conversion or Multi-Scene Show)" : L"Mode Lot prêt (Conversion individuelle ou Show Multi-Scènes)");
    }
    EnableWindow(hBtnConvert, TRUE);
    SetWindowTextW(hLblStatus, L"");
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
            HFONT hMono = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
            auto mkLbl = [&](const wchar_t* t, int x, int y, int w, int h, int id = 0) {
                HWND hw = CreateWindowW(L"STATIC", t, WS_VISIBLE | WS_CHILD, x, y, w, h, hwnd, (HMENU)(intptr_t)id, nullptr, nullptr);
                SendMessage(hw, WM_SETFONT, (WPARAM)hFont, TRUE);
                return hw;
            };
            auto mkEdit = [&](int x, int y, int w, int h, int id, DWORD extra = 0) {
                HWND hw = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | WS_CHILD | extra, x, y, w, h, hwnd, (HMENU)(intptr_t)id, nullptr, nullptr);
                SendMessage(hw, WM_SETFONT, (WPARAM)hFont, TRUE);
                return hw;
            };
            auto mkBtn = [&](const wchar_t* t, int x, int y, int w, int h, int id) {
                HWND hw = CreateWindowW(L"BUTTON", t, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, x, y, w, h, hwnd, (HMENU)(intptr_t)id, nullptr, nullptr);
                SendMessage(hw, WM_SETFONT, (WPARAM)hFont, TRUE);
                return hw;
            };
            auto mkChk = [&](const wchar_t* t, int x, int y, int w, int h, int id) {
                HWND hw = CreateWindowW(L"BUTTON", t, WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX, x, y, w, h, hwnd, (HMENU)(intptr_t)id, nullptr, nullptr);
                SendMessage(hw, WM_SETFONT, (WPARAM)hFont, TRUE);
                return hw;
            };

            hLblHdr1 = mkLbl(L"", 20, 15, 530, 20, ID_LBL_HDR1);
            hBtnLang = mkBtn(L"[FR] / EN", 565, 11, 90, 24, ID_BTN_LANG);
            hEditIn = mkEdit(20, 38, 515, 24, ID_EDIT_IN, ES_AUTOHSCROLL | ES_READONLY);
            hBtnOpen = mkBtn(L"Ouvrir...", 545, 37, 110, 26, ID_BTN_OPEN);

            hLblHdr2 = mkLbl(L"", 20, 72, 635, 20, ID_LBL_HDR2);
            hEditTpl = mkEdit(20, 95, 515, 24, ID_EDIT_TPL, ES_AUTOHSCROLL);
            if (!g_embeddedBasePath.empty()) SetWindowTextW(hEditTpl, toWide(g_embeddedBasePath).c_str());
            hBtnTpl = mkBtn(L"Modèle...", 545, 94, 110, 26, ID_BTN_TPL);

            hChkDante = mkChk(L"", 20, 128, 635, 20, ID_CHK_DANTE);
            hChkMerge = mkChk(L"", 20, 152, 635, 20, ID_CHK_MERGE);

            hLblDir = mkLbl(g_isEnglish ? L"Mode: Waiting for source file or folder" : L"Mode : En attente d'un fichier ou dossier source", 20, 180, 635, 20, ID_LBL_DIR);
            hEditOut = mkEdit(20, 204, 515, 24, ID_EDIT_OUT, ES_AUTOHSCROLL);
            hBtnOut = mkBtn(L"Enregistrer sous...", 545, 203, 110, 26, ID_BTN_OUT);

            hEditPrev = mkEdit(20, 240, 635, 145, ID_EDIT_PREV, ES_MULTILINE | ES_READONLY | WS_VSCROLL | WS_HSCROLL);
            SendMessage(hEditPrev, WM_SETFONT, (WPARAM)hMono, TRUE);
            SetWindowTextW(hEditPrev, g_isEnglish ? L"Channel preview (drag & drop a .scn, .shw, or .dm7f file to inspect)..." : L"Aperçu des tranches (glissez un fichier .scn, .shw ou .dm7f pour inspecter les voies)...");

            hBtnConvert = mkBtn(L"Convertir + Patch HTML/CSV", 20, 398, 210, 34, ID_BTN_CONVERT);
            EnableWindow(hBtnConvert, FALSE);
            hBtnAbout = mkBtn(L"À propos", 435, 398, 105, 34, ID_BTN_ABOUT);
            hBtnQuit = mkBtn(L"Quitter", 550, 398, 105, 34, IDCANCEL);

            hLblStatus = mkLbl(L"", 20, 442, 635, 22, ID_LBL_STATUS);
            updateLanguageUI(hwnd);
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
            if (id == ID_BTN_LANG) {
                g_isEnglish = !g_isEnglish;
                updateLanguageUI(hwnd);
            } else if (id == ID_BTN_OPEN) {
                wchar_t fileBuf[4096] = {0};
                OPENFILENAMEW ofn{}; ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = hwnd;
                ofn.lpstrFilter = L"Fichiers M32 / DM7 (*.scn;*.shw;*.dm7f)\0*.scn;*.shw;*.dm7f\0Tous les fichiers\0*.*\0";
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
                bool forceDante = (SendMessage(hChkDante, BM_GETCHECK, 0, 0) == BST_CHECKED);
                bool mergeScenes = (SendMessage(hChkMerge, BM_GETCHECK, 0, 0) == BST_CHECKED);
                int okCount = 0;
                fs::path lastOut;
                std::string lastErr;

                if (mergeScenes && g_batchFiles.size() > 1) {
                    std::vector<ShowParseResult> allScenes;
                    for (const auto& f : g_batchFiles) {
                        auto ext = f.extension().string();
                        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                        if (ext == ".scn") allScenes.push_back(parseM32SceneFile(toUtf8(f.wstring())));
                    }
                    wchar_t outBuf[MAX_PATH] = {0};
                    GetWindowTextW(hEditOut, outBuf, MAX_PATH);
                    lastOut = outBuf;
                    ConvertResult res = writeDM7FromScenesEx(allScenes, toUtf8(lastOut.wstring()), tplPath, forceDante);
                    if (res.success) okCount = static_cast<int>(allScenes.size());
                    else lastErr = res.errorMessage;
                } else {
                    for (const auto& f : g_batchFiles) {
                        auto ext = f.extension().string();
                        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                        fs::path outP;
                        if (g_batchFiles.size() == 1) {
                            wchar_t outBuf[MAX_PATH] = {0};
                            GetWindowTextW(hEditOut, outBuf, MAX_PATH);
                            outP = outBuf;
                        } else {
                            outP = f.parent_path() / (f.stem().wstring() + ((ext == ".scn" || ext == ".shw") ? L"_DM7.dm7f" : L"_M32.scn"));
                        }
                        ConvertResult res;
                        if (ext == ".shw") res = writeDM7FromScenesEx(parseM32ShowFile(toUtf8(f.wstring())), toUtf8(outP.wstring()), tplPath, forceDante);
                        else if (ext == ".scn") res = writeDM7FromScenesEx({ parseM32SceneFile(toUtf8(f.wstring())) }, toUtf8(outP.wstring()), tplPath, forceDante);
                        else res = convertDM7ToM32Ex(toUtf8(f.wstring()), toUtf8(outP.wstring()));
                        if (res.success) { okCount++; lastOut = outP; }
                        else lastErr = res.errorMessage;
                    }
                }

                if (okCount > 0) {
                    std::wstring st = std::to_wstring(okCount) + (g_isEnglish ? L" scene(s) converted successfully!" : L" scène(s) convertie(s) avec succès !");
                    SetWindowTextW(hLblStatus, st.c_str());
                    ShellExecuteW(nullptr, L"open", L"explorer.exe", (L"/select,\"" + lastOut.wstring() + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
                    fs::path htmlP = lastOut.wstring() + L"_PatchList.html";
                    if (fs::exists(htmlP)) ShellExecuteW(nullptr, L"open", htmlP.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                    fs::path repP = lastOut.wstring() + L"_Rapport.txt";
                    if (fs::exists(repP)) ShellExecuteW(nullptr, L"open", repP.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                } else {
                    std::wstring errW = (g_isEnglish ? L"Error: " : L"Erreur : ") + toWide(lastErr.empty() ? "Conversion failed" : lastErr);
                    SetWindowTextW(hLblStatus, errW.c_str());
                }
            } else if (id == ID_BTN_ABOUT) {
                std::string ghUrl = std::string("https://github.com") + "LGProd-Audio";
                std::wstring msg = g_isEnglish
                    ? L"M32 DM7 Converter — Version 12.0.0 Stage Edition (Windows x64)\n\n"
                      L"Bidirectional Midas M32-Edit <-> Yamaha DM7 Editor Converter\n\n"
                      L"Developed by: LGProd-Audio\nDate: December 2026\nGitHub: https://github.com"
                      L"License: GNU General Public License v3 (GNU GPLv3)\n\nOpen LGProd-Audio GitHub page?"
                    : L"M32 DM7 Converter — Version 12.0.0 Stage Edition (Windows x64)\n\n"
                      L"Convertisseur bidirectionnel Midas M32-Edit <-> Yamaha DM7 Editor\n\n"
                      L"Développé par : LGProd-Audio\nDate : Décembre 2026\nGitHub : https://github.com"
                      L"Licence : GNU General Public License v3 (GNU GPLv3)\n\nVoulez-vous ouvrir la page GitHub de LGProd-Audio ?";
                int res = MessageBoxW(hwnd, msg.c_str(), L"M32 DM7 Converter", MB_YESNO | MB_ICONINFORMATION);
                if (res == IDYES) ShellExecuteW(nullptr, L"open", toWide(ghUrl).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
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
    int argc = 0;
    LPWSTR* argvW = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argvW && argc > 1) {
        std::vector<std::string> args;
        for (int i = 0; i < argc; ++i) args.push_back(toUtf8(argvW[i]));
        LocalFree(argvW);
        int cliRet = runCliMode(args, g_embeddedBasePath);
        if (cliRet >= 0) return cliRet;
    }
    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"M32DM7ConverterClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(hInst, MAKEINTRESOURCE(1));
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"M32DM7ConverterClass",
        L"Convertisseur Midas M32-Edit <-> Yamaha DM7 Editor (v12.0.0 Stage Edition — Licence GNU GPLv3)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 690, 510, nullptr, nullptr, hInst, nullptr);

    ShowWindow(hwnd, nCmdShow);
    MSG msg{};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
