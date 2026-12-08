#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <uxtheme.h>

#include "roster_import.h"
#include <algorithm>
#include <atomic>
#include <memory>
#include <thread>

namespace {
using ri::fs::path;
using ri::ojson;

constexpr UINT WORK_EVENT = WM_APP + 1;
constexpr int PICK = 100, SCAN = 101, SELECT_ALL = 102, CLEAR = 103, IMPORT = 104, SAVE = 105, ROSTER = 106;
constexpr wchar_t CLASS_NAME[] = L"UltimateNoMercyImporter";

std::wstring wide(const std::string& value) {
    if (value.empty()) return {};
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), int(value.size()), nullptr, 0);
    if (!length) return L"Okunamayan metin";
    std::wstring result(size_t(length), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), int(value.size()), result.data(), length);
    return result;
}

std::wstring label(const std::string& value) {
    if (value == "wrestler") return L"Güreşçi";
    if (value == "woman") return L"Kadın güreşçi";
    if (value == "manager") return L"Menajer";
    if (value == "valet") return L"Refakatçi";
    if (value == "partial") return L"Kısmi başarı";
    if (value == "success") return L"Aktarıldı";
    if (value == "existing") return L"Önceden kurulu";
    if (value == "failed") return L"Başarısız";
    return wide(value);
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
        dialog->SetFileName(L"Saturday-Night-import-report.json");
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
    enum Kind { scanned, progress, finished, error } kind;
    importer::Scan scan;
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
        hwnd_ = CreateWindowExW(0, CLASS_NAME, L"Ultimate No Mercy Importer", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, 950, 768, nullptr, nullptr, instance_, this);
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
        if (self) return self->handle(msg, w, l);
        return DefWindowProcW(hwnd, msg, w, l);
    }

    LRESULT handle(UINT msg, WPARAM w, LPARAM l) {
        switch (msg) {
        case WM_CREATE: create_controls(); return 0;
        case WM_SIZE: if (list_ && w != SIZE_MINIMIZED) layout(LOWORD(l), HIWORD(l)); return 0;
        case WM_GETMINMAXINFO: {
            auto* info = reinterpret_cast<MINMAXINFO*>(l);
            info->ptMinTrackSize = { 710, 640 };
            return 0;
        }
        case WM_COMMAND: if (HIWORD(w) == BN_CLICKED) command(LOWORD(w)); return 0;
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
        status_ = control(L"STATIC", L"ROM’ları taramak için oyun klasörünü seçin.", SS_LEFT);
        list_ = control(WC_LISTVIEWW, L"", LVS_REPORT | LVS_SHOWSELALWAYS | WS_TABSTOP, ROSTER, WS_EX_CLIENTEDGE);
        SetWindowTheme(list_, L"Explorer", nullptr);
        ListView_SetExtendedListViewStyle(list_, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
        int col = 0;
        for (const wchar_t* name : { L"Güreşçi", L"Rol", L"Durum" }) {
            LVCOLUMNW column{};
            column.mask = LVCF_TEXT | LVCF_WIDTH;
            column.cx = 160;
            column.pszText = const_cast<wchar_t*>(name);
            ListView_InsertColumn(list_, col++, &column);
        }
        all_ = control(L"BUTTON", L"&Tümünü seç", BS_PUSHBUTTON | WS_TABSTOP, SELECT_ALL);
        clear_ = control(L"BUTTON", L"Seçimi &temizle", BS_PUSHBUTTON | WS_TABSTOP, CLEAR);
        import_ = control(L"BUTTON", L"&İçe aktar", BS_DEFPUSHBUTTON | WS_TABSTOP, IMPORT);
        bar_ = control(PROGRESS_CLASSW, L"", PBS_SMOOTH);
        report_label_ = control(L"STATIC", L"Aktarım raporu", SS_LEFT);
        save_ = control(L"BUTTON", L"&Raporu kaydet", BS_PUSHBUTTON | WS_TABSTOP, SAVE);
        report_ = control(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP,
            0, WS_EX_CLIENTEDGE);
        SendMessageW(report_, EM_SETLIMITTEXT, 500000, 0);
        enable();
    }

    void layout(int width, int height) const {
        const int margin = 22;
        MoveWindow(title_, margin, 16, width - 2 * margin, 37, TRUE);
        MoveWindow(path_label_, margin, 66, width - 2 * margin, 22, TRUE);
        MoveWindow(path_, margin, 94, width - 2 * margin - 263, 30, TRUE);
        MoveWindow(choose_, width - margin - 253, 93, 121, 32, TRUE);
        MoveWindow(rescan_, width - margin - 123, 93, 123, 32, TRUE);
        MoveWindow(status_, margin, 138, width - 2 * margin, 43, TRUE);
        MoveWindow(list_, margin, 183, width - 2 * margin, height - 416, TRUE);
        ListView_SetColumnWidth(list_, 0, width - 2 * margin - 330);
        ListView_SetColumnWidth(list_, 1, 146);
        ListView_SetColumnWidth(list_, 2, 153);
        MoveWindow(all_, margin, height - 221, 128, 32, TRUE);
        MoveWindow(clear_, margin + 138, height - 221, 142, 32, TRUE);
        MoveWindow(import_, width - margin - 150, height - 221, 150, 32, TRUE);
        MoveWindow(bar_, margin, height - 177, width - 2 * margin, 11, TRUE);
        MoveWindow(report_label_, margin, height - 151, 205, 24, TRUE);
        MoveWindow(save_, width - margin - 150, height - 154, 150, 30, TRUE);
        MoveWindow(report_, margin, height - 113, width - 2 * margin, 94, TRUE);
    }

    void enable() const {
        EnableWindow(choose_, !busy_);
        EnableWindow(rescan_, !busy_ && !game_.empty());
        EnableWindow(list_, !busy_);
        EnableWindow(all_, !busy_ && ready_);
        EnableWindow(clear_, !busy_ && ready_);
        EnableWindow(import_, importing_ || (!busy_ && ready_));
        EnableWindow(save_, !busy_ && !batch_.is_null());
    }

    void log(const std::wstring& text) const {
        const int length = GetWindowTextLengthW(report_);
        SendMessageW(report_, EM_SETSEL, length, length);
        SendMessageW(report_, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(text.c_str()));
    }

    void status_row(int row, const std::wstring& text) const {
        ListView_SetItemText(list_, row, 2, const_cast<wchar_t*>(text.c_str()));
    }

    void post(Event event) const {
        auto message = std::make_unique<Event>(std::move(event));
        if (PostMessageW(hwnd_, WORK_EVENT, 0, reinterpret_cast<LPARAM>(message.get()))) message.release();
    }

    void run_work(const std::vector<std::string>& selected = {}) {
        busy_ = true;
        importing_ = !selected.empty();
        cancel_ = false;
        SetWindowTextW(report_, L"");
        SendMessageW(bar_, PBM_SETPOS, 0, 0);
        SetWindowTextW(status_, importing_ ? L"Yerel ROM verileri dönüştürülüyor…" : L"Oyun klasöründeki ROM’lar taranıyor…");
        SetWindowTextW(import_, importing_ ? L"Durdur" : L"İçe aktar");
        enable();
        worker_ = std::thread([this, game = game_, selected] {
            try {
                if (selected.empty()) {
                    Event result{ Event::scanned };
                    result.scan = importer::scan_game(game);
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
                    });
                    Event result{ Event::finished };
                    result.data = std::move(batch);
                    post(std::move(result));
                }
            } catch (const std::exception& e) {
                Event result{ Event::error };
                result.message = e.what();
                post(std::move(result));
            }
        });
    }

    void receive(Event& event) {
        if (event.kind == Event::progress) {
            SendMessageW(bar_, PBM_SETRANGE32, 0, event.total);
            SendMessageW(bar_, PBM_SETPOS, event.done, 0);
            const auto key = event.data.at("id").get<std::string>();
            const auto state = event.data.at("status").get<std::string>();
            auto row = std::find_if(roster_.begin(), roster_.end(), [&](const auto& e) { return e.id == key; });
            if (row != roster_.end()) {
                row->installed = state != "failed";
                const int ix = int(row - roster_.begin());
                status_row(ix, label(state));
                ListView_SetCheckState(list_, ix, FALSE);
            }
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
        if (closing_) { DestroyWindow(hwnd_); return; }
        SetWindowTextW(import_, L"İçe aktar");
        if (event.kind == Event::scanned) {
            ready_ = event.scan.ready;
            roster_ = std::move(event.scan.wrestlers);
            ListView_DeleteAllItems(list_);
            for (size_t i = 0; i < roster_.size(); ++i) {
                const auto& e = roster_[i];
                auto name = wide(e.name);
                auto role = label(e.role);
                LVITEMW item{};
                item.mask = LVIF_TEXT;
                item.iItem = int(i);
                item.pszText = name.data();
                ListView_InsertItem(list_, &item);
                ListView_SetItemText(list_, int(i), 1, role.data());
                status_row(int(i), e.installed ? L"Önceden kurulu" : L"Hazır");
            }
            if (ready_) {
                const auto title = wide(event.scan.sources.front()) + L" · " + std::to_wstring(roster_.size()) + L" kayıt";
                SetWindowTextW(status_, title.c_str());
            } else SetWindowTextW(status_, wide(event.scan.message).c_str());
        } else if (event.kind == Event::finished) {
            batch_ = std::move(event.data);
            const auto& pages = batch_.at("select_pages");
            if (pages.at("status") == "failed") log(L"Kadro sayfaları — " + wide(pages.at("message").get<std::string>()) + L"\r\n");
            if (pages.at("status") == "updated") log(L"Saturday Night seçim sayfaları eklendi.\r\n");
            std::map<std::string, int> counts;
            for (const auto& row : batch_.at("wrestlers")) ++counts[row.at("status").get<std::string>()];
            if (batch_.at("cancelled").get<bool>()) log(L"Aktarım durduruldu.\r\n");
            const auto summary = std::to_wstring(counts["success"]) + L" tam · " + std::to_wstring(counts["partial"]) +
                L" kısmi · " + std::to_wstring(counts["existing"]) + L" mevcut · " + std::to_wstring(counts["failed"]) + L" başarısız";
            SetWindowTextW(status_, summary.c_str());
        } else {
            if (!was_importing) ready_ = false;
            log(wide(event.message) + L"\r\n");
            SetWindowTextW(status_, L"İşlem tamamlanamadı. Ayrıntılar raporda.");
        }
        enable();
    }

    void command(int id) {
        if (busy_) {
            if (id == IMPORT && importing_) {
                cancel_ = true;
                SetWindowTextW(status_, L"Geçerli güreşçi tamamlanınca aktarım duracak.");
                EnableWindow(import_, FALSE);
            }
            return;
        }
        if (id == PICK) {
            if (auto selected = file_dialog(hwnd_, false); !selected.empty()) {
                game_ = selected;
                ready_ = false;
                roster_.clear();
                batch_ = nullptr;
                ListView_DeleteAllItems(list_);
                SetWindowTextW(path_, game_.c_str());
                run_work();
            }
        } else if (id == SCAN && !game_.empty()) {
            run_work();
        } else if (id == SELECT_ALL || id == CLEAR) {
            for (int i = 0; i < int(roster_.size()); ++i) ListView_SetCheckState(list_, i, id == SELECT_ALL && !roster_[i].installed);
        } else if (id == IMPORT && ready_) {
            std::vector<std::string> selected;
            for (int i = 0; i < int(roster_.size()); ++i)
                if (ListView_GetCheckState(list_, i)) selected.push_back(roster_[i].id);
            if (selected.empty()) SetWindowTextW(status_, L"İçe aktarmak için en az bir güreşçi seçin.");
            else run_work(selected);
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
    HWND hwnd_{}, title_{}, path_label_{}, path_{}, choose_{}, rescan_{}, status_{}, list_{};
    HWND all_{}, clear_{}, import_{}, bar_{}, report_label_{}, save_{}, report_{};
    HFONT body_font_{}, title_font_{};
    bool busy_ = false, importing_ = false, ready_ = false, closing_ = false;
    std::atomic_bool cancel_ = false;
    std::thread worker_;
    path game_;
    std::vector<importer::Wrestler> roster_;
    ojson batch_;
};
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(com)) return 1;
    INITCOMMONCONTROLSEX controls{ sizeof(controls), ICC_LISTVIEW_CLASSES | ICC_PROGRESS_CLASS };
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
