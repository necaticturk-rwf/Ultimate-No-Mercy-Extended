#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <uxtheme.h>

#include "roster_import.h"
#include "diagnostics.h"
#include "preview_text.h"
#include <algorithm>
#include <atomic>
#include <memory>
#include <set>
#include <thread>

namespace {
using ri::fs::path;
using ri::ojson;

constexpr UINT WORK_EVENT = WM_APP + 1;
constexpr int PICK = 100, SCAN = 101, SELECT_ALL = 102, CLEAR = 103, IMPORT = 104, SAVE = 105, ROSTER = 106, POLISH = 107,
              SOURCE_FILTER = 108, SATURDAY_PROFILE = 109, MONDAY_PROFILE = 110, PREVIEW_SATURDAY = 111,
              PREVIEW_MONDAY = 112, PREVIEW_BOTH = 113, RESTORE = 114, ECW_PROFILE = 115, SELECT_PAGES = 116,
              TABS = 117, SEARCH = 118, VIEW_FILTER = 119, SELECT_COMPATIBLE = 120, BROWSE_ROM = 121, OPEN_OUTPUT = 122,
              OPEN_REPORT = 123, HULK_REPAIR = 124;
constexpr int STATUS_COLUMN = 3;
constexpr wchar_t CLASS_NAME[] = L"UltimateNoMercyImporter";

std::wstring wide(const std::string& value) {
    if (value.empty()) return {};
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), int(value.size()), nullptr, 0);
    if (!length) return L"Okunamayan metin";
    std::wstring result(size_t(length), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), int(value.size()), result.data(), length);
    return result;
}

std::wstring label(const std::string& value) { return wide(importer::status_label(value)); }

std::wstring lower(std::wstring text) {
    CharLowerBuffW(text.data(), DWORD(text.size()));
    return text;
}

std::wstring megabytes(const ojson& bytes) {
    if (!bytes.is_number()) return L"hesaplanamadı";
    const double mb = bytes.get<double>() / (1024.0 * 1024.0);
    wchar_t text[64];
    swprintf(text, 64, L"yaklaşık %.1f MB", mb);
    return text;
}

path rom_dialog(HWND owner) {
    IFileDialog* dialog = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return {};
    DWORD options = 0;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST);
    const COMDLG_FILTERSPEC types[] = { { L"N64 ROM", L"*.z64;*.n64;*.v64;*.zip" }, { L"Tüm dosyalar", L"*.*" } };
    dialog->SetFileTypes(2, types);
    dialog->SetTitle(L"Kaynak ROM dosyasını seçin (Hulkamania 64 - Beta 2 Release)");
    path result;
    if (SUCCEEDED(dialog->Show(owner))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item))) {
            PWSTR text = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &text))) {
                result = text;
                CoTaskMemFree(text);
            }
            item->Release();
        }
    }
    dialog->Release();
    return result;
}

path file_dialog(HWND owner, bool save) {
    IFileDialog* dialog = nullptr;
    const HRESULT init = CoCreateInstance(save ? CLSID_FileSaveDialog : CLSID_FileOpenDialog, nullptr,
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog));
    if (FAILED(init)) return {};
    DWORD options = 0;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_FORCEFILESYSTEM | (save ? FOS_OVERWRITEPROMPT : FOS_PICKFOLDERS));
    if (save) {
        dialog->SetTitle(L"Aktarım raporunu kaydet");
        dialog->SetFileName(L"Ultimate-No-Mercy-import-report.json");
        dialog->SetDefaultExtension(L"json");
    } else dialog->SetTitle(L"Ultimate No Mercy 0.87.0 klasörünü seçin");
    path result;
    if (SUCCEEDED(dialog->Show(owner))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item))) {
            PWSTR text = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &text))) {
                result = text;
                CoTaskMemFree(text);
            }
            item->Release();
        }
    }
    dialog->Release();
    return result;
}

struct Event {
    enum Kind { scanned, progress, finished, error, polish_preview, polish_finished, polish_error, repair_progress } kind;
    importer::Scan scan;
    importer::PolishPreview preview;
    ojson data;
    std::string message;
    size_t done = 0, total = 0;
};

class Window {
public:
    explicit Window(HINSTANCE instance) : instance_(instance) {}

    int run(int show, const path& initial_game) {
        WNDCLASSEXW klass{ sizeof(WNDCLASSEXW) };
        klass.lpfnWndProc = dispatch;
        klass.hInstance = instance_;
        klass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        klass.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
        klass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        klass.lpszClassName = CLASS_NAME;
        if (!RegisterClassExW(&klass)) return 1;
        hwnd_ = CreateWindowExW(0, CLASS_NAME, L"Ultimate No Mercy Importer 2.0.1", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 1060, 820, nullptr, nullptr, instance_, this);
        if (!hwnd_) return 1;
        ShowWindow(hwnd_, show);
        if (!initial_game.empty()) {
            game_ = initial_game;
            SetWindowTextW(path_, game_.c_str());
            run_work();
        }
        MSG msg{};
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            if (IsDialogMessageW(hwnd_, &msg)) continue;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (worker_.joinable()) worker_.join();
        if (body_font_) DeleteObject(body_font_);
        if (title_font_) DeleteObject(title_font_);
        return int(msg.wParam);
    }

private:
    static LRESULT CALLBACK dispatch(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
        Window* self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            self = static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            self->hwnd_ = hwnd;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        if (!self) return DefWindowProcW(hwnd, msg, w, l);
        // (2.0.1) An exception must never leave the window procedure: in 2.0 one did (the repair preview's text) and
        // the process ended with no message. Now it is logged, shown in Turkish, and the window stays open.
        try { return self->handle(msg, w, l); }
        catch (const std::exception& e) { self->window_error(e.what()); }
        catch (...) { self->window_error("bilinmeyen hata"); }
        return msg == WM_COMMAND || msg == WM_NOTIFY || msg == WORK_EVENT ? 0 : DefWindowProcW(hwnd, msg, w, l);
    }

    void window_error(const std::string& what) {
        importer::diag::line("ERROR in the window: " + what);
        const auto where = importer::diag::current();
        if (worker_.joinable()) {
            cancel_ = true;      // the worker still runs: it stops at its next step and posts its end as usual
        } else {
            importer::diag::finish("failed (window error)");
            busy_ = importing_ = repairing_ = false;
            enable();
        }
        std::wstring text = L"Beklenmeyen bir hata oluştu, işlem durduruldu. Oyun dosyalarında onaylanmamış hiçbir değişiklik "
            L"yapılmadı.\n\nHata: " + wide(what);
        if (!where.empty()) text += L"\n\nTanı dosyası:\n" + where.wstring();
        SetWindowTextW(status_, L"İşlem tamamlanamadı. Ayrıntılar tanı dosyasında.");
        MessageBoxW(hwnd_, text.c_str(), L"Ultimate No Mercy Importer", MB_OK | MB_ICONERROR);
    }

    LRESULT handle(UINT msg, WPARAM w, LPARAM l) {
        switch (msg) {
        case WM_CREATE: create_controls(); return 0;
        case WM_SIZE: if (list_ && w != SIZE_MINIMIZED) layout(LOWORD(l), HIWORD(l)); return 0;
        case WM_GETMINMAXINFO: {
            auto* info = reinterpret_cast<MINMAXINFO*>(l);
            info->ptMinTrackSize = { 920, 760 };
            return 0;
        }
        case WM_NOTIFY: notify(reinterpret_cast<NMHDR*>(l)); return 0;
        case WM_COMMAND:
            if ((LOWORD(w) == SOURCE_FILTER || LOWORD(w) == VIEW_FILTER) && HIWORD(w) == CBN_SELCHANGE) show_roster();
            else if (LOWORD(w) == SEARCH && HIWORD(w) == EN_CHANGE) show_roster();
            else if ((LOWORD(w) == SATURDAY_PROFILE || LOWORD(w) == MONDAY_PROFILE) && HIWORD(w) == CBN_SELCHANGE && preview_.files) {
                reset_preview();
                SetWindowTextW(status_, L"Profil değişti. Yeni bir önizleme oluşturun.");
                enable();
            }
            else if (HIWORD(w) == BN_CLICKED) command(LOWORD(w));
            return 0;
        case WORK_EVENT: {
            std::unique_ptr<Event> event(reinterpret_cast<Event*>(l));
            receive(*event);
            return 0;
        }
        case WM_CLOSE:
            if (busy_) {
                closing_ = true;
                cancel_ = true;
                SetWindowTextW(status_, L"Geçerli işlem bitince pencere kapanacak.");
                return 0;
            }
            DestroyWindow(hwnd_);
            return 0;
        case WM_DESTROY: PostQuitMessage(0); return 0;
        default: return DefWindowProcW(hwnd_, msg, w, l);
        }
    }

    HWND control(const wchar_t* kind, const wchar_t* text, DWORD style, int id = 0, DWORD ex = 0) {
        HWND item = CreateWindowExW(ex, kind, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 0, 0,
            hwnd_, reinterpret_cast<HMENU>(INT_PTR(id)), instance_, nullptr);
        SendMessageW(item, WM_SETFONT, reinterpret_cast<WPARAM>(body_font_), FALSE);
        return item;
    }

    void create_controls() {
        body_font_ = CreateFontW(-17, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        title_font_ = CreateFontW(-28, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        title_ = control(L"STATIC", L"Ultimate No Mercy Importer", SS_LEFT);
        SendMessageW(title_, WM_SETFONT, reinterpret_cast<WPARAM>(title_font_), FALSE);
        path_label_ = control(L"STATIC", L"Ultimate No Mercy 0.87.0 oyun klasörü", SS_LEFT);
        path_ = control(L"EDIT", L"", ES_LEFT | ES_READONLY | ES_AUTOHSCROLL | WS_TABSTOP, 0, WS_EX_CLIENTEDGE);
        choose_ = control(L"BUTTON", L"Klasör &seç", BS_PUSHBUTTON | WS_TABSTOP, PICK);
        rescan_ = control(L"BUTTON", L"Yeniden &tara", BS_PUSHBUTTON | WS_TABSTOP, SCAN);
        browse_ = control(L"BUTTON", L"&Kaynak ROM seç…", BS_PUSHBUTTON | WS_TABSTOP, BROWSE_ROM);
        status_ = control(L"STATIC", L"ROM’ları taramak için oyun klasörünü seçin.", SS_LEFT);
        source_filter_ = control(WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, SOURCE_FILTER);
        SendMessageW(source_filter_, CB_SETDROPPEDWIDTH, 365, 0);
        set_sources({});
        tabs_ = control(WC_TABCONTROLW, L"", WS_TABSTOP, TABS);
        for (const wchar_t* name : { L"Güreşçiler", L"Arenalar" }) {
            TCITEMW tab{};
            tab.mask = TCIF_TEXT;
            tab.pszText = const_cast<wchar_t*>(name);
            TabCtrl_InsertItem(tabs_, TabCtrl_GetItemCount(tabs_), &tab);
        }
        search_label_ = control(L"STATIC", L"Ara", SS_RIGHT | SS_CENTERIMAGE);
        search_ = control(L"EDIT", L"", ES_LEFT | ES_AUTOHSCROLL | WS_TABSTOP, SEARCH, WS_EX_CLIENTEDGE);
        view_filter_ = control(WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, VIEW_FILTER);
        for (const wchar_t* name : { L"Tümünü göster", L"Kurulu olanları gizle", L"Yalnız kurulu olanlar",
                                     L"Yalnız uyumlu", L"Kısmi uyumluluk", L"Desteklenmeyen" })
            SendMessageW(view_filter_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name));
        SendMessageW(view_filter_, CB_SETCURSEL, 0, 0);
        list_ = control(WC_LISTVIEWW, L"", LVS_REPORT | LVS_SHOWSELALWAYS | WS_TABSTOP, ROSTER, WS_EX_CLIENTEDGE);
        SetWindowTheme(list_, L"Explorer", nullptr);
        ListView_SetExtendedListViewStyle(list_, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
        set_columns();
        all_ = control(L"BUTTON", L"&Tümünü seç", BS_PUSHBUTTON | WS_TABSTOP, SELECT_ALL);
        clear_ = control(L"BUTTON", L"Seçimi &temizle", BS_PUSHBUTTON | WS_TABSTOP, CLEAR);
        compatible_ = control(L"BUTTON", L"Yalnız &uyumluları seç", BS_PUSHBUTTON | WS_TABSTOP, SELECT_COMPATIBLE);
        import_ = control(L"BUTTON", L"&İçe aktar", BS_DEFPUSHBUTTON | WS_TABSTOP, IMPORT);
        select_pages_ = control(L"BUTTON", L"Seçim grubu ekle", BS_AUTOCHECKBOX | WS_TABSTOP, SELECT_PAGES);
        SendMessageW(select_pages_, BM_SETCHECK, BST_CHECKED, 0);
        bar_ = control(PROGRESS_CLASSW, L"", PBS_SMOOTH);
        saturday_label_ = control(L"STATIC", L"Saturday Night", SS_LEFT);
        monday_label_ = control(L"STATIC", L"Monday Night Raw", SS_LEFT);
        saturday_profile_ = profile_box(SATURDAY_PROFILE);
        monday_profile_ = profile_box(MONDAY_PROFILE);
        ecw_label_ = control(L"STATIC", L"ECW House Party", SS_LEFT);
        ecw_profile_ = profile_box(ECW_PROFILE);
        preview_saturday_ = control(L"BUTTON", L"SN rötuşlarını önizle", BS_PUSHBUTTON | WS_TABSTOP, PREVIEW_SATURDAY);
        preview_monday_ = control(L"BUTTON", L"MNR rötuşlarını önizle", BS_PUSHBUTTON | WS_TABSTOP, PREVIEW_MONDAY);
        preview_both_ = control(L"BUTTON", L"İkisini birlikte önizle", BS_PUSHBUTTON | WS_TABSTOP, PREVIEW_BOTH);
        restore_ = control(L"BUTTON", L"Son rötuşu geri al", BS_PUSHBUTTON | WS_TABSTOP, RESTORE);
        hulk_repair_ = control(L"BUTTON", L"Hulkamania 64 — Mevcut Güreşçileri Onar / Güncelle", BS_PUSHBUTTON | WS_TABSTOP,
                               HULK_REPAIR);
        report_label_ = control(L"STATIC", L"Aktarım raporu", SS_LEFT);
        save_ = control(L"BUTTON", L"&Raporu kaydet", BS_PUSHBUTTON | WS_TABSTOP, SAVE);
        open_output_ = control(L"BUTTON", L"Çıktı klasörü", BS_PUSHBUTTON | WS_TABSTOP, OPEN_OUTPUT);
        open_report_ = control(L"BUTTON", L"Raporu aç", BS_PUSHBUTTON | WS_TABSTOP, OPEN_REPORT);
        polish_ = control(L"BUTTON", L"Önizlemeyi uygula", BS_PUSHBUTTON | WS_TABSTOP, POLISH);
        report_ = control(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP,
            0, WS_EX_CLIENTEDGE);
        SendMessageW(report_, EM_SETLIMITTEXT, 500000, 0);
        enable();
    }

    HWND profile_box(int id) {
        const auto window = control(WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | WS_TABSTOP, id);
        for (const auto profile : {importer::PolishProfile::original, importer::PolishProfile::enhanced}) {
            const auto name = wide(importer::profile_name(profile));
            SendMessageW(window, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name.c_str()));
        }
        SendMessageW(window, CB_SETCURSEL, 0, 0);
        SendMessageW(window, CB_SETDROPPEDWIDTH, 280, 0);
        return window;
    }

    void set_columns() {
        while (ListView_DeleteColumn(list_, 0)) {}
        static const wchar_t* const wrestlers[] = { L"Güreşçi", L"Kısa ad", L"Rol", L"Durum", L"Uyumluluk", L"Kostüm",
                                                    L"Slot / ID", L"Kaynak" };
        static const wchar_t* const arenas[] = { L"Arena", L"Kaynak ID", L"Önizleme", L"Durum", L"Uyumluluk",
                                                 L"Bileşenler", L"Kaynak" };
        const bool arena_tab = tab_ == 1;
        const size_t count = arena_tab ? std::size(arenas) : std::size(wrestlers);
        for (size_t i = 0; i < count; ++i) {
            LVCOLUMNW column{};
            column.mask = LVCF_TEXT | LVCF_WIDTH;
            column.cx = 110;
            column.pszText = const_cast<wchar_t*>(arena_tab ? arenas[i] : wrestlers[i]);
            ListView_InsertColumn(list_, int(i), &column);
        }
        RECT box{};
        GetClientRect(list_, &box);
        size_columns(box.right - box.left);
    }

    void size_columns(int width) const {
        if (tab_ == 1) {
            const int fixed[] = { 0, 80, 110, 120, 120, 0, 150 };
            const int rest = std::max(200, width - 580 - 24);
            ListView_SetColumnWidth(list_, 0, rest * 2 / 5);
            for (int i = 1; i < 7; ++i) ListView_SetColumnWidth(list_, i, i == 5 ? rest * 3 / 5 : fixed[i]);
        } else {
            const int fixed[] = { 0, 110, 105, 120, 120, 60, 135, 150 };
            int used = 0;
            for (int value : fixed) used += value;
            ListView_SetColumnWidth(list_, 0, std::max(160, width - used - 24));
            for (int i = 1; i < 8; ++i) ListView_SetColumnWidth(list_, i, fixed[i]);
        }
    }

    importer::ImportProfiles profiles() const {
        const auto profile = [](HWND box) {
            return SendMessageW(box, CB_GETCURSEL, 0, 0) == 1 ? importer::PolishProfile::enhanced :
                importer::PolishProfile::original;
        };
        return {profile(saturday_profile_), profile(monday_profile_), profile(ecw_profile_)};
    }

    void layout(int width, int height) const {
        const int margin = 22;
        MoveWindow(title_, margin, 16, width - 2 * margin, 37, TRUE);
        MoveWindow(path_label_, margin, 66, width - 2 * margin, 22, TRUE);
        MoveWindow(path_, margin, 94, width - 2 * margin - 434, 30, TRUE);
        MoveWindow(browse_, width - margin - 424, 93, 161, 32, TRUE);
        MoveWindow(choose_, width - margin - 253, 93, 121, 32, TRUE);
        MoveWindow(rescan_, width - margin - 123, 93, 123, 32, TRUE);
        MoveWindow(status_, margin, 138, width - 2 * margin - 263, 43, TRUE);
        MoveWindow(source_filter_, width - margin - 253, 133, 253, 170, TRUE);
        MoveWindow(tabs_, margin, 185, 260, 30, TRUE);
        MoveWindow(search_label_, margin + 270, 187, 40, 26, TRUE);
        MoveWindow(search_, margin + 316, 186, std::max(120, width - 2 * margin - 316 - 263), 28, TRUE);
        MoveWindow(view_filter_, width - margin - 253, 185, 253, 200, TRUE);
        MoveWindow(list_, margin, 219, width - 2 * margin, height - 580, TRUE);
        size_columns(width - 2 * margin);
        MoveWindow(all_, margin, height - 351, 128, 32, TRUE);
        MoveWindow(clear_, margin + 136, height - 351, 142, 32, TRUE);
        MoveWindow(compatible_, margin + 286, height - 351, 186, 32, TRUE);
        MoveWindow(import_, width - margin - 150, height - 351, 150, 32, TRUE);
        MoveWindow(select_pages_, margin + 482, height - 351, 180, 32, TRUE);
        MoveWindow(bar_, margin, height - 312, width - 2 * margin, 9, TRUE);
        const int profile_width = (width - 2 * margin - 16) / 3;
        int x = margin;
        const HWND labels[] = {saturday_label_, monday_label_, ecw_label_};
        const HWND boxes[] = {saturday_profile_, monday_profile_, ecw_profile_};
        for (int i = 0; i < 3; ++i, x += profile_width + 8) {
            MoveWindow(labels[i], x, height - 295, profile_width, 24, TRUE);
            MoveWindow(boxes[i], x, height - 274, profile_width, 120, TRUE);
        }
        const int button = (width - 2 * margin - 32) / 6;
        MoveWindow(preview_saturday_, margin, height - 239, button, 31, TRUE);
        MoveWindow(preview_monday_, margin + button + 8, height - 239, button, 31, TRUE);
        MoveWindow(preview_both_, margin + 2 * (button + 8), height - 239, button, 31, TRUE);
        MoveWindow(restore_, margin + 3 * (button + 8), height - 239, button, 31, TRUE);
        MoveWindow(hulk_repair_, margin + 4 * (button + 8), height - 239, width - margin - (margin + 4 * (button + 8)), 31, TRUE);
        MoveWindow(report_label_, margin, height - 193, 168, 24, TRUE);
        MoveWindow(polish_, margin + 178, height - 197, 210, 31, TRUE);
        MoveWindow(open_output_, margin + 396, height - 197, 140, 31, TRUE);
        MoveWindow(open_report_, margin + 544, height - 197, 120, 31, TRUE);
        MoveWindow(save_, width - margin - 150, height - 197, 150, 30, TRUE);
        MoveWindow(report_, margin, height - 155, width - 2 * margin, 136, TRUE);
    }

    void enable() const {
        EnableWindow(choose_, !busy_);
        EnableWindow(rescan_, !busy_ && !game_.empty());
        EnableWindow(source_filter_, !busy_ && !sources_.empty());
        EnableWindow(list_, !busy_);
        EnableWindow(all_, !busy_ && ready_);
        EnableWindow(clear_, !busy_ && ready_);
        EnableWindow(compatible_, !busy_ && ready_);
        EnableWindow(import_, importing_ || (!busy_ && ready_));
        EnableWindow(browse_, !busy_ && !game_.empty());
        EnableWindow(tabs_, !busy_);
        EnableWindow(open_output_, !busy_ && !game_.empty());
        EnableWindow(open_report_, !busy_ && !last_report_.empty());
        for (auto control : {saturday_profile_, monday_profile_, ecw_profile_, select_pages_,
            preview_saturday_, preview_monday_, preview_both_, restore_, hulk_repair_})
            EnableWindow(control, !busy_ && !game_.empty());
        if (repairing_ && busy_ && !cancel_ && !preview_.files) EnableWindow(hulk_repair_, TRUE);   // (2.0.1: "durdur" during the scan)
        EnableWindow(polish_, !busy_ && bool(preview_.files));
        EnableWindow(save_, !busy_ && !batch_.is_null());
    }

    void log(const std::wstring& text) const {
        const int length = GetWindowTextLengthW(report_);
        SendMessageW(report_, EM_SETSEL, length, length);
        SendMessageW(report_, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(text.c_str()));
    }

    void status_row(int row, const std::wstring& text) const {
        ListView_SetItemText(list_, row, STATUS_COLUMN, const_cast<wchar_t*>(text.c_str()));
    }

    // The ID behind a visible row of the current tab.
    const std::string& row_id(size_t row) const {
        return tab_ == 1 ? arenas_.at(visible_.at(row)).id : roster_.at(visible_.at(row)).id;
    }
    std::set<std::string>& checked() { return tab_ == 1 ? checked_arenas_ : checked_; }

    void notify(NMHDR* header) {
        if (header->idFrom == TABS && header->code == TCN_SELCHANGE) {
            tab_ = TabCtrl_GetCurSel(tabs_);
            set_columns();
            show_roster();
            return;
        }
        if (header->idFrom != ROSTER || header->code != LVN_ITEMCHANGED || syncing_) return;
        const auto* change = reinterpret_cast<NMLISTVIEW*>(header);
        if (change->iItem < 0 || size_t(change->iItem) >= visible_.size() || !(change->uChanged & LVIF_STATE)) return;
        const UINT before = (change->uOldState & LVIS_STATEIMAGEMASK) >> 12, after = (change->uNewState & LVIS_STATEIMAGEMASK) >> 12;
        const auto& id = row_id(size_t(change->iItem));
        if (before && after && before != after) {
            if (after == 2) checked().insert(id);
            else checked().erase(id);
            show_selection_count();
        }
        if ((change->uNewState & LVIS_FOCUSED) && !(change->uOldState & LVIS_FOCUSED)) {
            const std::string& note = tab_ == 1 ? arenas_.at(visible_.at(size_t(change->iItem))).note
                                                : roster_.at(visible_.at(size_t(change->iItem))).note;
            std::wstring text = note.empty() ? std::wstring() : wide(note);
            if (tab_ == 0) {
                const auto& w = roster_.at(visible_.at(size_t(change->iItem)));
                if (!w.variants.empty()) text += (text.empty() ? L"" : L" ") + std::wstring(L"Aynı adlı: ") + wide(w.variants.front());
            }
            if (!text.empty()) SetWindowTextW(status_, text.c_str());
        }
    }

    void show_selection_count() const {
        const auto text = std::to_wstring(checked_.size()) + L" güreşçi · " + std::to_wstring(checked_arenas_.size()) +
            L" arena seçili";
        SetWindowTextW(status_, text.c_str());
    }

    bool passes(const std::string& name, const std::string& extra, const std::string& source, bool installed,
                const std::string& compatibility, bool importable) const {
        const auto choice = SendMessageW(source_filter_, CB_GETCURSEL, 0, 0);
        if (choice > 0 && source != sources_.at(size_t(choice - 1))) return false;
        switch (SendMessageW(view_filter_, CB_GETCURSEL, 0, 0)) {
        case 1: if (installed) return false; break;
        case 2: if (!installed) return false; break;
        case 3: if (!importable) return false; break;
        case 4: if (compatibility != "partial") return false; break;
        case 5: if (importable) return false; break;
        default: break;
        }
        wchar_t buffer[128]{};
        GetWindowTextW(search_, buffer, 128);
        const std::wstring needle = lower(buffer);
        if (needle.empty()) return true;
        return lower(wide(name)).find(needle) != std::wstring::npos || lower(wide(extra)).find(needle) != std::wstring::npos;
    }

    void set_sources(std::vector<std::string> sources) {
        sources_ = std::move(sources);
        SendMessageW(source_filter_, CB_RESETCONTENT, 0, 0);
        SendMessageW(source_filter_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Tüm kaynaklar"));
        for (const auto& source : sources_) {
            const auto text = wide(source);
            SendMessageW(source_filter_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
        }
        SendMessageW(source_filter_, CB_SETCURSEL, 0, 0);
    }

    void show_roster() {
        syncing_ = true;
        visible_.clear();
        ListView_DeleteAllItems(list_);
        const auto add_row = [&](size_t index, std::vector<std::wstring> cells, const std::string& id) {
            const int row = int(visible_.size());
            visible_.push_back(index);
            LVITEMW item{};
            item.mask = LVIF_TEXT;
            item.iItem = row;
            item.pszText = cells[0].data();
            ListView_InsertItem(list_, &item);
            for (size_t c = 1; c < cells.size(); ++c) ListView_SetItemText(list_, row, int(c), cells[c].data());
            ListView_SetCheckState(list_, row, checked().count(id) ? TRUE : FALSE);
        };
        const auto state_of = [&](const std::string& id, bool installed) {
            const auto state = outcomes_.find(id);
            return state != outcomes_.end() ? label(state->second) : (installed ? std::wstring(L"Önceden kurulu") : std::wstring(L"Hazır"));
        };
        const auto source_text = [](const std::string& source) {
            return source.starts_with("WCW Saturday Night") ? std::wstring(L"Saturday Night") : wide(source);
        };
        if (tab_ == 1) {
            for (size_t index = 0; index < arenas_.size(); ++index) {
                const auto& a = arenas_[index];
                if (!passes(a.name, a.id, a.source, a.installed, a.compatibility, a.importable)) continue;
                std::wstring components;
                for (const auto& part : a.components) components += (components.empty() ? L"" : L"; ") + wide(part);
                add_row(index, { wide(a.name), wide(a.source_id), L"Önizleme yok", state_of(a.id, a.installed),
                                 label(a.compatibility), components, source_text(a.source) }, a.id);
            }
        } else {
            for (size_t index = 0; index < roster_.size(); ++index) {
                const auto& w = roster_[index];
                if (!passes(w.name, w.short_name + " " + w.id, w.source, w.installed, w.compatibility, w.importable)) continue;
                std::wstring compatibility = label(w.compatibility);
                if (!w.variants.empty()) compatibility += L" · varyant";
                const std::wstring slot = w.slot >= 0 ? std::to_wstring(w.slot) + L" / " + wide(w.source_id) : std::wstring(L"—");
                add_row(index, { wide(w.name), wide(w.short_name), label(w.role), state_of(w.id, w.installed), compatibility,
                                 w.attires ? std::to_wstring(w.attires) : std::wstring(L"—"), slot, source_text(w.source) }, w.id);
            }
        }
        syncing_ = false;
    }

    // Updates one row of the current tab after an import step.
    void refresh_row(const std::string& id, const std::string& state) {
        for (size_t row = 0; row < visible_.size(); ++row) {
            if (row_id(row) != id) continue;
            syncing_ = true;
            status_row(int(row), label(state));
            ListView_SetCheckState(list_, int(row), FALSE);
            syncing_ = false;
        }
    }

    void post(Event event) const {
        auto message = std::make_unique<Event>(std::move(event));
        if (PostMessageW(hwnd_, WORK_EVENT, 0, reinterpret_cast<LPARAM>(message.get()))) message.release();
    }

    void run_work(const std::vector<std::string>& selected = {}, const std::vector<std::string>& arenas = {}) {
        reset_preview();
        busy_ = true;
        importing_ = !selected.empty() || !arenas.empty();
        cancel_ = false;
        SetWindowTextW(report_, L"");
        SendMessageW(bar_, PBM_SETPOS, 0, 0);
        SetWindowTextW(status_, importing_ ? L"Yerel ROM verileri dönüştürülüyor…" : L"Oyun klasöründeki ROM’lar taranıyor…");
        SetWindowTextW(import_, importing_ ? L"Durdur" : L"İçe aktar");
        enable();
        const bool add_pages = SendMessageW(select_pages_, BM_GETCHECK, 0, 0) == BST_CHECKED;
        worker_ = std::thread([this, game = game_, selected, arenas, selected_profiles = profiles(), add_pages,
                               extra = extra_rom_, importing = importing_] {
            try {
                if (!importing) {
                    Event result{ Event::scanned };
                    result.scan = importer::scan_game(game, extra);
                    post(std::move(result));
                } else {
                    auto batch = importer::import_game(game, selected, [this](size_t done, size_t total, const ojson& row) {
                        Event result{ Event::progress };
                        result.done = done;
                        result.total = total;
                        result.data = { { "id", row["id"] }, { "name", row["name"] }, { "status", row["status"] },
                            { "message", row["message"] } };
                        if (row.contains("report")) result.data["report"] = row["report"];
                        if (row.contains("details")) {
                            const auto& details = row["details"];
                            result.data["unconverted_moves"] = details.at("moveset").at("unconverted").size();
                            result.data["entrance"] = details.at("assets").at("music_status");
                        }
                        post(std::move(result));
                        return !cancel_.load();
                    }, add_pages, selected_profiles, arenas, extra);
                    Event result{ Event::finished };
                    try {
                        const auto text = importer::save_import_report(game, batch).u8string();
                        result.message.assign(text.begin(), text.end());
                    }
                    catch (const std::exception& e) { batch["report_error"] = e.what(); }
                    result.data = std::move(batch);
                    post(std::move(result));
                }
            } catch (const std::exception& e) {
                Event result{ Event::error };
                result.message = e.what();
                post(std::move(result));
            } catch (...) {
                Event result{ Event::error };
                result.message = "Bilinmeyen bir hata oluştu.";
                post(std::move(result));
            }
        });
    }

    void reset_preview() {
        preview_ = {};
        SetWindowTextW(polish_, L"Önizlemeyi uygula");
    }

    void run_polish(bool apply, importer::PolishOptions options = {}, bool restore = false, bool repair = false) {
        busy_ = true;
        cancel_ = false;
        repairing_ = repair || (apply && preview_.report.value("kind", std::string()) == "hulkamania_repair");
        if (repairing_) {
            // (2.0.1) one log per repair attempt, in <game>\import-reports\diagnostics
            const auto log_file = importer::diag::start(game_, apply ? "repair-apply" : "repair-preview");
            importer::diag::linef("GUI: %s, %zu wrestlers selected (none = all installed), overwrite %s, extra ROM %s",
                apply ? "apply confirmed by the user" : "repair preview requested", repair_ids_.size(),
                repair_overwrite_ ? "yes" : "no", extra_rom_.empty() ? "no" : "yes");
            for (const auto& id : repair_ids_) importer::diag::line("  selected " + id);
            SendMessageW(bar_, PBM_SETRANGE32, 0, 100);
            SendMessageW(bar_, PBM_SETPOS, 0, 0);
            if (!log_file.empty()) log(L"Tanı dosyası · " + log_file.wstring() + L"\r\n");
        }
        SetWindowTextW(status_, apply ? L"Yedekler ve rötuşlar işleniyor…" : repair ?
            L"Onarım taraması başlıyor: ROM doğrulanıyor ve kurulu Hulkamania 64 güreşçileri bulunuyor…" :
            L"Kurulu güreşçiler karşılaştırılıyor…");
        if (repair) SetWindowTextW(hulk_repair_, L"Onarım taramasını durdur");
        enable();
        worker_ = std::thread([this, apply, restore, repair, options, game = game_, preview = preview_, ids = repair_ids_,
                               overwrite = repair_overwrite_, rom = extra_rom_] {
            importer::diag::worker_thread_started();
            const auto failed = [this](const std::string& message) {
                importer::diag::line("ERROR " + message);
                Event event{ Event::polish_error };
                event.message = message;
                post(std::move(event));
            };
            try {
                Event event{ apply ? Event::polish_finished : Event::polish_preview };
                if (apply) {
                    event.data = importer::apply_roster_polish(preview);
                    importer::diag::line("apply: status " + event.data.value("status", std::string()) +
                                         ", backup " + event.data.value("backup", std::string("-")));
                    try { event.scan = importer::scan_game(game); }
                    catch (const std::exception& e) { event.data["scan_message"] = e.what(); }
                } else if (repair) {
                    importer::RepairHooks hooks;
                    hooks.progress = [this](const ojson& step) {
                        Event progress{ Event::repair_progress };
                        progress.data = step;
                        post(std::move(progress));
                        return !cancel_.load();
                    };
                    // (2.0.1) Windows CI only: the GUI test drives this same path on a synthetic installation
                    if (const wchar_t* fixture = _wgetenv(L"UNM_IMPORTER_TEST_REPAIR_FIXTURE"); fixture && *fixture)
                        hooks.fixture = ri::fs::path(fixture);
                    event.preview = importer::preview_hulkamania_repair(game, ids, overwrite, rom, hooks);
                } else {
                    event.preview = restore ? importer::preview_polish_rollback(game) : importer::preview_roster_polish(game, options);
                }
                post(std::move(event));
            } catch (const std::bad_alloc&) {
                failed("Bellek yetersiz. Daha az güreşçi seçip yeniden deneyin.");
            } catch (const std::exception& e) {
                failed(e.what());
            } catch (...) {
                failed("Bilinmeyen bir hata oluştu.");
            }
        });
    }

    void repair_step(const ojson& step) {
        const auto done = step.value("done", size_t(0)), total = step.value("total", size_t(0));
        const auto phase = step.value("phase", std::string());
        // four steps per wrestler: convert, convert_earlier, compare, done
        const size_t sub = phase == "convert" ? 0 : phase == "convert_earlier" ? 1 : phase == "compare" ? 2 : 0;
        const size_t percent = total ? std::min<size_t>(100, (done * 4 + sub) * 100 / (total * 4)) : 100;
        SendMessageW(bar_, PBM_SETPOS, int(percent), 0);
        const std::wstring what = phase == "convert" ? L"düzeltilmiş dönüşüm hazırlanıyor" :
            phase == "convert_earlier" ? L"önceki sürümün çıktısı karşılaştırma için yeniden üretiliyor" :
            phase == "compare" ? L"kurulu dosyalarla karşılaştırılıyor" : L"tamamlandı";
        const auto shown = std::min(total, phase == "done" ? done : done + 1);
        const auto text = L"Onarım taraması · " + std::to_wstring(shown) + L"/" + std::to_wstring(total) + L" · " +
            wide(step.value("name", std::string())) + L" · " + what + L" · %" + std::to_wstring(percent) +
            (cancel_ ? L" · durduruluyor…" : L"");
        SetWindowTextW(status_, text.c_str());
    }

    void show_preview(const ojson& review) const {
        std::wstring text;
        for (const auto& line : importer::preview_lines(review)) text += wide(line) + L"\r\n";
        const auto current = GetWindowTextLengthW(report_);
        if (current > 0 && repairing_) {
            // keep the diagnostics line written when the repair started
            std::wstring head(current + 1, L'\0');
            GetWindowTextW(report_, head.data(), current + 1);
            head.resize(current);
            text = head + L"\r\n" + text;
        }
        SetWindowTextW(report_, text.c_str());
        SendMessageW(report_, EM_SETSEL, 0, 0);
        SendMessageW(report_, EM_SCROLLCARET, 0, 0);
    }

    void receive(Event& event) {
        if (event.kind == Event::repair_progress) { repair_step(event.data); return; }
        if (event.kind == Event::progress) {
            SendMessageW(bar_, PBM_SETRANGE32, 0, event.total);
            SendMessageW(bar_, PBM_SETPOS, event.done, 0);
            const auto key = event.data.at("id").get<std::string>();
            const auto state = event.data.at("status").get<std::string>();
            outcomes_[key] = state;
            checked_.erase(key);
            checked_arenas_.erase(key);
            refresh_row(key, state);
            log(wide(event.data.at("name").get<std::string>()) + L" · " + label(state) + L" — " +
                wide(event.data.at("message").get<std::string>()) + L"\r\n");
            if (event.data.contains("report")) {
                const auto not_mapped = std::to_wstring(event.data.at("unconverted_moves").get<size_t>());
                log(L"    " + not_mapped + L" eşleştirilemeyen hareket · " +
                    wide(event.data.at("report").get<std::string>()) + L"\r\n");
            }
            return;
        }
        worker_.join();
        const bool was_importing = importing_;
        busy_ = importing_ = false;
        const bool was_repairing = repairing_;
        repairing_ = false;
        SetWindowTextW(hulk_repair_, L"Hulkamania 64 — Mevcut Güreşçileri Onar / Güncelle");
        if (closing_) { importer::diag::finish("window closed by the user after the running step ended"); DestroyWindow(hwnd_); return; }
        SetWindowTextW(import_, L"İçe aktar");
        if (event.kind == Event::scanned) {
            ready_ = event.scan.ready;
            roster_ = std::move(event.scan.wrestlers);
            arenas_ = std::move(event.scan.arenas);
            outcomes_.clear();
            keep_known_selection();
            set_sources(std::move(event.scan.sources));
            show_roster();
            if (ready_) {
                const auto title = std::to_wstring(sources_.size()) + L" kaynak · " + std::to_wstring(roster_.size()) +
                    L" güreşçi · " + std::to_wstring(arenas_.size()) + L" arena. Yeni kaynakların seçimleri boş başlar.";
                SetWindowTextW(status_, title.c_str());
            } else SetWindowTextW(status_, wide(event.scan.message).c_str());
        } else if (event.kind == Event::finished) {
            batch_ = std::move(event.data);
            const auto& pages = batch_.at("select_pages");
            if (pages.contains("message")) log(L"Kadro sayfaları — " + wide(pages.at("message").get<std::string>()) + L"\r\n");
            if (pages.value("configuration_written", false)) log(L"Kaynak kadroları seçim sayfalarına eklendi.\r\n");
            const auto& relations = batch_.at("relationships");
            const auto log_relations = [&](const ojson& group) {
                if (group.contains("conflict")) log(L"Rakip eşleştirmeleri · " + wide(group.at("conflict").get<std::string>()) + L"\r\n");
                if (group.contains("message")) log(L"Rakip eşleştirmeleri · " + wide(group.at("message").get<std::string>()) + L"\r\n");
            };
            log_relations(relations);
            if (relations.contains("monday_night_raw")) log_relations(relations.at("monday_night_raw"));
            if (relations.contains("ecw_house_party")) log_relations(relations.at("ecw_house_party"));
            std::map<std::string, int> counts;
            for (const auto& row : batch_.at("wrestlers")) {
                const auto& id = row.at("id").get_ref<const std::string&>();
                const auto& status = row.at("status").get_ref<const std::string&>();
                outcomes_[id] = status;
                ++counts[status];
                for (auto& wrestler : roster_) {
                    if (wrestler.id != id) continue;
                    if (status != "unsupported") wrestler.installed = row.value("disk_verified", false);
                    break;
                }
            }
            for (const auto& row : batch_.at("arenas")) {
                outcomes_[row.at("id").get<std::string>()] = row.at("status").get<std::string>();
                ++counts[row.at("status").get<std::string>()];
            }
            show_roster();
            if (batch_.at("cancelled").get<bool>()) log(L"Aktarım durduruldu.\r\n");
            if (!event.message.empty()) {
                last_report_ = ri::fs::u8path(event.message);
                log(L"Rapor kaydedildi · " + last_report_.wstring() + L"\r\n");
            }
            if (batch_.contains("report_error")) log(L"Rapor dosyası yazılamadı · " + wide(batch_["report_error"].get<std::string>()) + L"\r\n");
            const auto summary = std::to_wstring(counts["success"]) + L" tam · " + std::to_wstring(counts["partial"]) +
                L" kısmi · " + std::to_wstring(counts["existing"]) + L" mevcut · " + std::to_wstring(counts["unsupported"]) +
                L" desteklenmeyen · " + std::to_wstring(counts["failed"]) + L" başarısız";
            SetWindowTextW(status_, summary.c_str());
        } else if (event.kind == Event::polish_preview) {
            batch_ = event.preview.report;
            repairing_ = was_repairing;
            show_preview(batch_);
            repairing_ = false;
            if (was_repairing) {
                SendMessageW(bar_, PBM_SETPOS, 100, 0);
                importer::diag::linef("GUI: preview shown: status %s, %zu files, %zu updates, %zu conflicts",
                    batch_.value("status", std::string()).c_str(), batch_.value("files", size_t(0)),
                    batch_.value("field_updates", size_t(0)), batch_.value("conflicts", size_t(0)));
                importer::diag::finish("preview ready (no file of the game was changed)");
            }
            if (batch_["status"] == "unchanged") {
                reset_preview();
                SetWindowTextW(status_, L"Uygulanabilir değişiklik yok. Ayrıntılar önizlemede.");
            } else if (batch_.value("kind", std::string()) == "hulkamania_repair" && !repair_overwrite_ &&
                       batch_.value("conflicts", size_t(0)) > 0 &&
                       MessageBoxW(hwnd_, (std::to_wstring(batch_.at("conflicts").get<size_t>()) +
                           L" alanda kullanıcı düzenlemesi veya beklenmeyen içerik bulundu (ayrıntılar raporda).\n\n"
                           L"Bu alanların ÜZERİNE YAZILSIN MI?\n\nHayır (önerilen): düzenlemeleriniz korunur, yalnız importer'ın "
                           L"eski değerleri güncellenir.\nEvet: yedek alınarak yeni dönüşüm yazılır.").c_str(),
                           L"Hulkamania 64 onarımı", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
                repair_overwrite_ = true;
                importer::diag::line("GUI: the user chose to overwrite the kept fields; a new preview follows");
                run_polish(false, {}, false, true);
                return;
            } else {
                preview_ = std::move(event.preview);
                const bool recover = batch_["status"] == "recovery_required";
                const bool restore = batch_["status"] == "rollback_preview";
                SetWindowTextW(polish_, recover || restore ? L"Geri almayı onayla" : L"Önizlemeyi uygula");
                SetWindowTextW(status_, recover ? L"Devam etmek için önce yarım kalan güncellemeyi geri alın."
                    : L"Önizleme hazır. Alanları inceleyip uygulamayı onaylayın.");
            }
        } else if (event.kind == Event::polish_finished) {
            reset_preview();
            batch_ = std::move(event.data);
            const auto& result = batch_.at("status");
            if (event.scan.ready) {
                ready_ = true;
                roster_ = std::move(event.scan.wrestlers);
                arenas_ = std::move(event.scan.arenas);
                keep_known_selection();
                outcomes_.clear();
                set_sources(std::move(event.scan.sources));
                show_roster();
            }
            if (result == "applied") SetWindowTextW(status_, L"Rötuşlar uygulandı ve dosyalar yeniden okundu.");
            else if (result == "rolled_back") SetWindowTextW(status_, L"Yedekten geri alındı. Yeni önizleme oluşturabilirsiniz.");
            else if (result == "recovery_conflict") SetWindowTextW(status_, L"Bazı dosyalar korunarak atlandı. Yedek ve ayrıntılar raporda.");
            else SetWindowTextW(status_, L"Uygulanabilir değişiklik yok.");
            for (const auto& line : importer::result_lines(batch_)) log(wide(line) + L"\r\n");
            if (was_repairing) {
                importer::diag::finish("apply " + batch_.value("status", std::string()));
                if (result == "applied")
                    MessageBoxW(hwnd_, L"Hulkamania 64 onarımı uygulandı. Dosyalar yeniden okunarak doğrulandı ve yedek alındı.\n\n"
                        L"Geri almak için \"Son rötuşu geri al\" düğmesini kullanabilirsiniz.", L"Hulkamania 64 onarımı",
                        MB_OK | MB_ICONINFORMATION);
            }
            if (batch_.contains("scan_message")) log(wide(batch_.at("scan_message").get<std::string>()) + L"\r\n");
        } else {
            if (event.kind == Event::polish_error) reset_preview();
            if (was_repairing) {
                const auto where = importer::diag::current();
                importer::diag::finish("failed: " + event.message);
                std::wstring text = L"Hulkamania 64 onarımı tamamlanamadı. Onaylanmadığı için oyun dosyalarında hiçbir değişiklik "
                    L"yapılmadı.\n\n" + wide(event.message);
                if (!where.empty()) text += L"\n\nTanı dosyası:\n" + where.wstring();
                MessageBoxW(hwnd_, text.c_str(), L"Hulkamania 64 onarımı", MB_OK | MB_ICONWARNING);
            }
            if (event.kind == Event::error && !was_importing) ready_ = false;
            log(wide(event.message) + L"\r\n");
            SetWindowTextW(status_, L"İşlem tamamlanamadı. Ayrıntılar raporda.");
        }
        enable();
    }

    // Drops selections whose IDs a new scan no longer lists; new sources start with nothing selected.
    void keep_known_selection() {
        std::set<std::string> wrestlers, arenas;
        for (const auto& w : roster_) if (checked_.count(w.id)) wrestlers.insert(w.id);
        for (const auto& a : arenas_) if (checked_arenas_.count(a.id)) arenas.insert(a.id);
        checked_ = std::move(wrestlers);
        checked_arenas_ = std::move(arenas);
    }

    // The import review: nothing is written unless the player confirms this summary.
    bool review(const std::vector<std::string>& selected, const std::vector<std::string>& arenas) {
        ojson summary;
        try {
            importer::Scan scan;
            scan.wrestlers = roster_;
            scan.arenas = arenas_;
            summary = importer::review_import(game_, scan, selected, arenas);
        } catch (const std::exception& e) {
            MessageBoxW(hwnd_, wide(e.what()).c_str(), L"Aktarım incelemesi", MB_OK | MB_ICONERROR);
            return false;
        }
        std::wstring text;
        const auto list = [&](const char* key, const wchar_t* title) {
            const auto& rows = summary.at(key);
            text += std::wstring(title) + L": " + std::to_wstring(rows.size()) + L"\n";
            size_t shown = 0;
            for (const auto& row : rows) {
                if (++shown > 6) { text += L"   …\n"; break; }
                auto line = wide(row.get<std::string>());
                if (line.size() > 150) line = line.substr(0, 147) + L"…";
                text += L"   • " + line + L"\n";
            }
        };
        list("selected_wrestlers", L"Seçilen güreşçiler");
        list("selected_arenas", L"Seçilen arenalar");
        list("new", L"Yeni içerik (yazılacak)");
        list("previously_imported", L"Önceden aktarılmış (korunacak, atlanacak)");
        list("unsupported", L"Desteklenmeyen (hiçbir dosya yazılmayacak)");
        list("partial_warnings", L"Kısmi uyumluluk uyarıları");
        list("potential_conflicts", L"Olası çakışmalar / aynı adlı varyantlar");
        list("required_shared_assets", L"Gerekli ortak dosyalar");
        text += L"Tahmini disk kullanımı: " + megabytes(summary.at("estimated_disk_bytes")) + L" (" +
            wide(summary.at("estimate_basis").get<std::string>()) + L")\n\n";
        text += summary.at("writes").get<size_t>() == 0
            ? L"Bu seçimde oyuna yazılacak içerik yok. Yalnızca aktarım raporu oluşturulsun mu?"
            : L"Yalnızca yukarıdaki yeni içerikler aktarılacak. Devam edilsin mi?";
        return MessageBoxW(hwnd_, text.c_str(), L"Aktarım incelemesi", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES;
    }

    void command(int id) {
        if (busy_) {
            if (id == IMPORT && importing_) {
                cancel_ = true;
                SetWindowTextW(status_, L"Geçerli güreşçi tamamlanınca aktarım duracak.");
                EnableWindow(import_, FALSE);
            }
            if (id == HULK_REPAIR && repairing_ && !preview_.files) {
                cancel_ = true;
                importer::diag::line("GUI: the user asked to stop the repair scan");
                SetWindowTextW(status_, L"Geçerli adım bitince onarım taraması duracak. Hiçbir dosya değiştirilmedi.");
                EnableWindow(hulk_repair_, FALSE);
            }
            return;
        }
        if (id == PICK) {
            if (auto selected = file_dialog(hwnd_, false); !selected.empty()) {
                game_ = selected;
                ready_ = false;
                extra_rom_.clear();
                last_report_.clear();
                checked_.clear();
                checked_arenas_.clear();
                arenas_.clear();
                roster_.clear();
                visible_.clear();
                outcomes_.clear();
                set_sources({});
                batch_ = nullptr;
                ListView_DeleteAllItems(list_);
                SetWindowTextW(path_, game_.c_str());
                run_work();
            }
        } else if (id == SCAN && !game_.empty()) {
            run_work();
        } else if (id == SELECT_ALL || id == SELECT_COMPATIBLE) {
            // "Tümünü seç" keeps the earlier behaviour (every visible entry not yet installed);
            // "Yalnız uyumluları seç" also leaves out what the adapter cannot convert.
            for (size_t row = 0; row < visible_.size(); ++row) {
                const bool installed = tab_ == 1 ? arenas_[visible_[row]].installed : roster_[visible_[row]].installed;
                const bool importable = tab_ == 1 ? arenas_[visible_[row]].importable : roster_[visible_[row]].importable;
                const bool on = !installed && (id == SELECT_ALL || importable);
                if (on) checked().insert(row_id(row)); else checked().erase(row_id(row));
            }
            show_roster();
            show_selection_count();
        } else if (id == CLEAR) {
            checked_.clear();
            checked_arenas_.clear();
            show_roster();
            show_selection_count();
        } else if (id == BROWSE_ROM && !game_.empty()) {
            if (auto rom = rom_dialog(hwnd_); !rom.empty()) {
                extra_rom_ = rom;
                run_work();
            }
        } else if (id == OPEN_OUTPUT && !game_.empty()) {
            std::error_code error;
            const auto other = game_ / L"wrestlers" / L"Other";
            const auto target = ri::fs::is_directory(other, error) ? other : game_;
            ShellExecuteW(hwnd_, L"open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        } else if (id == OPEN_REPORT && !last_report_.empty()) {
            ShellExecuteW(hwnd_, L"open", last_report_.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        } else if (id == IMPORT && ready_) {
            std::vector<std::string> selected, arenas;
            for (const auto& w : roster_) if (checked_.count(w.id)) selected.push_back(w.id);
            for (const auto& a : arenas_) if (checked_arenas_.count(a.id)) arenas.push_back(a.id);
            if (selected.empty() && arenas.empty()) {
                SetWindowTextW(status_, L"İçe aktarmak için en az bir güreşçi veya arena seçin.");
                return;
            }
            if (!review(selected, arenas)) return;
            const auto p = profiles();
            const bool enhanced = std::any_of(selected.begin(), selected.end(), [&](const auto& key) {
                if (key.starts_with("hulkamania64_")) return false;
                auto choice = p.monday;
                if (key.starts_with("saturday_night_")) choice = p.saturday;
                if (key.starts_with("ecw_house_party_")) choice = p.ecw;
                return choice == importer::PolishProfile::enhanced;
            });
            if (!enhanced || MessageBoxW(hwnd_, L"Seçili kadroları belirtilen Enhanced profilleriyle içe aktarmak istiyor musunuz?",
                L"İçe aktarma profilleri", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) run_work(selected, arenas);
        } else if (!game_.empty() && (id == PREVIEW_SATURDAY || id == PREVIEW_MONDAY || id == PREVIEW_BOTH || id == RESTORE)) {
            const auto p = profiles();
            importer::PolishOptions options{std::nullopt, std::nullopt};
            if (id == PREVIEW_SATURDAY || id == PREVIEW_BOTH) options.saturday = p.saturday;
            if (id == PREVIEW_MONDAY || id == PREVIEW_BOTH) options.monday = p.monday;
            reset_preview();
            run_polish(false, options, id == RESTORE);
        } else if (id == HULK_REPAIR && !game_.empty()) {
            // The checked, installed Hulkamania wrestlers; none checked -- every installed one ("tümünü onar").
            repair_ids_.clear();
            for (const auto& w : roster_)
                if (w.installed && checked_.count(w.id) && w.id.rfind("hulkamania64_beta2_", 0) == 0) repair_ids_.push_back(w.id);
            const auto question = repair_ids_.empty()
                ? std::wstring(L"Kurulu bütün Hulkamania 64 güreşçileri ten/saç/yüz, portre ve taunt düzeltmeleri için "
                               L"taransın mı?\n\nÖnce yalnızca önizleme hazırlanır; hiçbir dosya değişmez.")
                : std::to_wstring(repair_ids_.size()) + L" seçili kurulu Hulkamania 64 güreşçisi taransın mı?\n\n"
                  L"Önce yalnızca önizleme hazırlanır; hiçbir dosya değişmez.";
            if (MessageBoxW(hwnd_, question.c_str(), L"Hulkamania 64 onarımı", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
            repair_overwrite_ = false;
            reset_preview();
            run_polish(false, {}, false, true);
        } else if (id == POLISH && preview_.files) {
            const bool recover = preview_.report["status"] == "recovery_required" || preview_.report["status"] == "rollback_preview";
            if (MessageBoxW(hwnd_, recover ? L"Önizlemedeki güncelleme yedekten geri alınsın mı?"
                : L"Önizlemedeki değişiklikler yedek alındıktan sonra uygulansın mı?",
                L"Kadro rötuşları", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) run_polish(true);
        } else if (id == SAVE && !batch_.is_null()) {
            if (const auto dest = file_dialog(hwnd_, true); !dest.empty()) {
                try {
                    if (ri::fs::exists(dest)) ri::fail("Choose a new report filename.");
                    ri::write_new_file(dest, batch_.dump(2) + "\n");
                } catch (const std::exception& e) {
                    MessageBoxW(hwnd_, wide(e.what()).c_str(), L"Rapor kaydedilemedi", MB_OK | MB_ICONERROR);
                }
            }
        }
    }

    HINSTANCE instance_;
    HWND hwnd_{}, title_{}, path_label_{}, path_{}, choose_{}, rescan_{}, status_{}, list_{}, source_filter_{};
    HWND all_{}, clear_{}, import_{}, bar_{}, report_label_{}, save_{}, polish_{}, report_{};
    HWND saturday_label_{}, monday_label_{}, saturday_profile_{}, monday_profile_{};
    HWND ecw_label_{}, ecw_profile_{}, select_pages_{};
    HWND preview_saturday_{}, preview_monday_{}, preview_both_{}, restore_{}, hulk_repair_{};
    std::vector<std::string> repair_ids_;      // (the Hulkamania repair's selection: empty -- every installed one)
    bool repair_overwrite_ = false;
    HWND browse_{}, tabs_{}, search_label_{}, search_{}, view_filter_{}, compatible_{}, open_output_{}, open_report_{};
    HFONT body_font_{}, title_font_{};
    bool busy_ = false, importing_ = false, ready_ = false, closing_ = false, syncing_ = false, repairing_ = false;
    int tab_ = 0;
    path extra_rom_, last_report_;
    std::vector<importer::Arena> arenas_;
    std::set<std::string> checked_, checked_arenas_;
    std::atomic_bool cancel_ = false;
    std::thread worker_;
    path game_;
    std::vector<importer::Wrestler> roster_;
    std::vector<std::string> sources_;
    std::vector<size_t> visible_;
    std::map<std::string, std::string> outcomes_;
    ojson batch_;
    importer::PolishPreview preview_;
};
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    importer::diag::install_crash_handlers(true);   // (2.0.1) never close without a word
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(com)) return 1;
    INITCOMMONCONTROLSEX controls{ sizeof(controls), ICC_LISTVIEW_CLASSES | ICC_PROGRESS_CLASS | ICC_TAB_CLASSES };
    InitCommonControlsEx(&controls);
    SetProcessDPIAware();
    path initial_game;
    int argc = 0;
    if (auto argv = CommandLineToArgvW(GetCommandLineW(), &argc)) {
        if (argc == 2) initial_game = argv[1];
        LocalFree(argv);
    }
    const int result = Window(instance).run(show, initial_game);
    CoUninitialize();
    return result;
}
