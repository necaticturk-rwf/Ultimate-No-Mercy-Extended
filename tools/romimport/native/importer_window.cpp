#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <uxtheme.h>

#include "roster_import.h"
#include "ecw_arenas.h"
#include "nameplates.h"
#include "plate_preview.h"
#include <algorithm>
#include <atomic>
#include <memory>
#include <thread>

namespace {
using ri::fs::path;
using ri::ojson;

constexpr UINT WORK_EVENT = WM_APP + 1;
constexpr int PICK = 100, SCAN = 101, SELECT_ALL = 102, CLEAR = 103, IMPORT = 104, SAVE = 105, ROSTER = 106, POLISH = 107,
              SOURCE_FILTER = 108, SATURDAY_PROFILE = 109, MONDAY_PROFILE = 110, PREVIEW_SATURDAY = 111,
              PREVIEW_MONDAY = 112, PREVIEW_BOTH = 113, RESTORE = 114, ECW_PROFILE = 115, SELECT_PAGES = 116;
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
    if (value == "conflict") return L"Korundu";
    if (value == "change") return L"Önerilen";
    if (value == "already") return L"Zaten uygulanmış";
    return wide(value);
}

path file_dialog(HWND owner, bool save, bool rom=false, bool revenge=false) {
    IFileDialog* dialog = nullptr;
    const HRESULT init = CoCreateInstance(save ? CLSID_FileSaveDialog : CLSID_FileOpenDialog, nullptr,
        CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog));
    if (FAILED(init)) return {};
    DWORD options = 0;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_FORCEFILESYSTEM | (save ? FOS_OVERWRITEPROMPT : (rom ? FOS_FILEMUSTEXIST : FOS_PICKFOLDERS)));
    if (save) {
        dialog->SetTitle(L"Aktarım raporunu kaydet");
        dialog->SetFileName(L"Ultimate-No-Mercy-import-report.json");
        dialog->SetDefaultExtension(L"json");
    } else if (rom) {
        dialog->SetTitle(revenge?L"WCW/nWo Revenge USA ROM’unu seçin":L"ECW House Party SK v1.2 ROM’unu seçin");
        static const COMDLG_FILTERSPEC filters[]={{L"N64 ROM",L"*.z64;*.n64;*.v64;*.zip"}};
        dialog->SetFileTypes(1,filters);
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
    enum Kind { scanned, progress, finished, error, polish_preview, polish_finished, polish_error, arena_result } kind;
    importer::arenas::Catalog arenas;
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
            info->ptMinTrackSize = { 780, 700 };
            return 0;
        }
        case WM_DRAWITEM:
            if (w==PL_IMAGE) {plate_draw(*reinterpret_cast<DRAWITEMSTRUCT*>(l)); return TRUE;}
            if (w==PHOTO) {arena_photo(*reinterpret_cast<DRAWITEMSTRUCT*>(l)); return TRUE;}
            return DefWindowProcW(hwnd_,msg,w,l);
        case WM_NOTIFY: {
            auto hdr=reinterpret_cast<NMHDR*>(l);
            if (hdr->idFrom==ARENA_TAB && hdr->code==TCN_SELCHANGE) tabs_changed();
            if (hdr->idFrom==PL_LIST && hdr->code==LVN_ITEMCHANGED) plate_change(reinterpret_cast<NMLISTVIEW*>(l));
            if (hdr->idFrom==ARENA_LIST && hdr->code==LVN_ITEMCHANGED) arena_change(reinterpret_cast<NMLISTVIEW*>(l));
            return 0;
        }
        case WM_COMMAND:
            if (plate_tab_) {
                if (!busy_ && HIWORD(w)==BN_CLICKED) {
                    try {plate_command(LOWORD(w));}
                    catch(const std::exception& e) {MessageBoxW(hwnd_,wide(e.what()).c_str(),L"İsimlikler",MB_OK|MB_ICONWARNING);}
                }
                return 0;
            }
            if (arena_tab_ && !busy_ && (HIWORD(w)==BN_CLICKED || (LOWORD(w)==ARENA_SEARCH && HIWORD(w)==EN_CHANGE))) {
                try { arena_command(LOWORD(w)); }
                catch (const std::exception& e) {MessageBoxW(hwnd_,wide(e.what()).c_str(),L"Arenalar",MB_OK|MB_ICONWARNING);}
                return 0;
            }
            if (arena_tab_) return 0;
            if (LOWORD(w) == SOURCE_FILTER && HIWORD(w) == CBN_SELCHANGE) show_roster();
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
        status_ = control(L"STATIC", L"ROM’ları taramak için oyun klasörünü seçin.", SS_LEFT);
        source_filter_ = control(WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, SOURCE_FILTER);
        SendMessageW(source_filter_, CB_SETDROPPEDWIDTH, 365, 0);
        set_sources({});
        list_ = control(WC_LISTVIEWW, L"", LVS_REPORT | LVS_SHOWSELALWAYS | WS_TABSTOP, ROSTER, WS_EX_CLIENTEDGE);
        SetWindowTheme(list_, L"Explorer", nullptr);
        ListView_SetExtendedListViewStyle(list_, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
        int col = 0;
        for (const wchar_t* name : { L"Güreşçi", L"Rol", L"Durum", L"Kaynak" }) {
            LVCOLUMNW column{};
            column.mask = LVCF_TEXT | LVCF_WIDTH;
            column.cx = 160;
            column.pszText = const_cast<wchar_t*>(name);
            ListView_InsertColumn(list_, col++, &column);
        }
        all_ = control(L"BUTTON", L"&Tümünü seç", BS_PUSHBUTTON | WS_TABSTOP, SELECT_ALL);
        clear_ = control(L"BUTTON", L"Seçimi &temizle", BS_PUSHBUTTON | WS_TABSTOP, CLEAR);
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
        report_label_ = control(L"STATIC", L"Aktarım raporu", SS_LEFT);
        save_ = control(L"BUTTON", L"&Raporu kaydet", BS_PUSHBUTTON | WS_TABSTOP, SAVE);
        polish_ = control(L"BUTTON", L"Önizlemeyi uygula", BS_PUSHBUTTON | WS_TABSTOP, POLISH);
        report_ = control(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP,
            0, WS_EX_CLIENTEDGE);
        create_arenas();
        create_plates();
        SendMessageW(report_, EM_SETLIMITTEXT, 500000, 0);
        enable();
    }

#include "arena_window.inc"
#include "plate_window.inc"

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

    importer::ImportProfiles profiles() const {
        const auto profile = [](HWND box) {
            return SendMessageW(box, CB_GETCURSEL, 0, 0) == 1 ? importer::PolishProfile::enhanced :
                importer::PolishProfile::original;
        };
        return {profile(saturday_profile_), profile(monday_profile_), profile(ecw_profile_)};
    }

    void layout(int width, int height) const {
        const int margin = 22;
        layout_arenas(width,height);
        layout_plates(width,height);
        MoveWindow(title_, margin, 16, width - 396, 37, TRUE);
        MoveWindow(path_label_, margin, 66, width - 2 * margin, 22, TRUE);
        MoveWindow(path_, margin, 94, width - 2 * margin - 263, 30, TRUE);
        MoveWindow(choose_, width - margin - 253, 93, 121, 32, TRUE);
        MoveWindow(rescan_, width - margin - 123, 93, 123, 32, TRUE);
        MoveWindow(status_, margin, 138, width - 2 * margin - 263, 43, TRUE);
        MoveWindow(source_filter_, width - margin - 253, 133, 253, 170, TRUE);
        MoveWindow(list_, margin, 183, width - 2 * margin, height - 544, TRUE);
        ListView_SetColumnWidth(list_, 0, width - 2 * margin - 432);
        ListView_SetColumnWidth(list_, 1, 126);
        ListView_SetColumnWidth(list_, 2, 130);
        ListView_SetColumnWidth(list_, 3, 155);
        MoveWindow(all_, margin, height - 351, 128, 32, TRUE);
        MoveWindow(clear_, margin + 138, height - 351, 142, 32, TRUE);
        MoveWindow(import_, width - margin - 150, height - 351, 150, 32, TRUE);
        MoveWindow(select_pages_, margin + 298, height - 351, 200, 32, TRUE);
        MoveWindow(bar_, margin, height - 312, width - 2 * margin, 9, TRUE);
        const int profile_width = (width - 2 * margin - 16) / 3;
        int x = margin;
        const HWND labels[] = {saturday_label_, monday_label_, ecw_label_};
        const HWND boxes[] = {saturday_profile_, monday_profile_, ecw_profile_};
        for (int i = 0; i < 3; ++i, x += profile_width + 8) {
            MoveWindow(labels[i], x, height - 295, profile_width, 24, TRUE);
            MoveWindow(boxes[i], x, height - 274, profile_width, 120, TRUE);
        }
        const int button = (width - 2 * margin - 24) / 4;
        MoveWindow(preview_saturday_, margin, height - 239, button, 31, TRUE);
        MoveWindow(preview_monday_, margin + button + 8, height - 239, button, 31, TRUE);
        MoveWindow(preview_both_, margin + 2 * (button + 8), height - 239, button, 31, TRUE);
        MoveWindow(restore_, margin + 3 * (button + 8), height - 239, button, 31, TRUE);
        MoveWindow(report_label_, margin, height - 193, 168, 24, TRUE);
        MoveWindow(polish_, margin + 178, height - 197, std::min(320, width - 2 * margin - 338), 31, TRUE);
        MoveWindow(save_, width - margin - 150, height - 197, 150, 30, TRUE);
        MoveWindow(report_, margin, height - 155, width - 2 * margin, 136, TRUE);
    }

    void enable() const {
        arena_enable();
        for(auto h:plate_controls_) EnableWindow(h,!busy_ && !game_.empty());
        EnableWindow(choose_, !busy_);
        EnableWindow(rescan_, !busy_ && !game_.empty());
        EnableWindow(source_filter_, !busy_ && !sources_.empty());
        EnableWindow(list_, !busy_);
        EnableWindow(all_, !busy_ && ready_);
        EnableWindow(clear_, !busy_ && ready_);
        EnableWindow(import_, importing_ || (!busy_ && ready_));
        for (auto control : {saturday_profile_, monday_profile_, ecw_profile_, select_pages_,
            preview_saturday_, preview_monday_, preview_both_, restore_})
            EnableWindow(control, !busy_ && !game_.empty());
        EnableWindow(polish_, !busy_ && bool(preview_.files));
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
        const auto choice = SendMessageW(source_filter_, CB_GETCURSEL, 0, 0);
        visible_.clear();
        ListView_DeleteAllItems(list_);
        for (size_t index = 0; index < roster_.size(); ++index) {
            const auto& wrestler = roster_[index];
            if (choice > 0 && wrestler.source != sources_.at(size_t(choice - 1))) continue;
            const int row = int(visible_.size());
            visible_.push_back(index);
            auto name = wide(wrestler.name);
            auto role = label(wrestler.role);
            auto source = wrestler.source.starts_with("WCW Saturday Night") ? std::wstring(L"Saturday Night") : wide(wrestler.source);
            LVITEMW item{};
            item.mask = LVIF_TEXT;
            item.iItem = row;
            item.pszText = name.data();
            ListView_InsertItem(list_, &item);
            ListView_SetItemText(list_, row, 1, role.data());
            ListView_SetItemText(list_, row, 3, source.data());
            const auto state = outcomes_.find(wrestler.id);
            status_row(row, state != outcomes_.end() ? label(state->second) : (wrestler.installed ? L"Önceden kurulu" : L"Hazır"));
        }
    }

    void post(Event event) const {
        auto message = std::make_unique<Event>(std::move(event));
        if (PostMessageW(hwnd_, WORK_EVENT, 0, reinterpret_cast<LPARAM>(message.get()))) message.release();
    }

    void run_work(const std::vector<std::string>& selected = {}) {
        reset_preview();
        busy_ = true;
        importing_ = !selected.empty();
        cancel_ = false;
        SetWindowTextW(report_, L"");
        SendMessageW(bar_, PBM_SETPOS, 0, 0);
        SetWindowTextW(status_, importing_ ? L"Yerel ROM verileri dönüştürülüyor…" : L"Oyun klasöründeki ROM’lar taranıyor…");
        SetWindowTextW(import_, importing_ ? L"Durdur" : L"İçe aktar");
        enable();
        const bool add_pages = SendMessageW(select_pages_, BM_GETCHECK, 0, 0) == BST_CHECKED;
        worker_ = std::thread([this, game = game_, selected, selected_profiles = profiles(), add_pages] {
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
                    }, add_pages, selected_profiles);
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

    void reset_preview() {
        preview_ = {};
        SetWindowTextW(polish_, L"Önizlemeyi uygula");
    }

    void run_polish(bool apply, importer::PolishOptions options = {}, bool restore = false) {
        busy_ = true;
        SetWindowTextW(status_, apply ? L"Yedekler ve rötuşlar işleniyor…" : L"Kurulu güreşçiler karşılaştırılıyor…");
        enable();
        worker_ = std::thread([this, apply, restore, options, game = game_, preview = preview_] {
            try {
                Event event{ apply ? Event::polish_finished : Event::polish_preview };
                if (apply) {
                    event.data = importer::apply_roster_polish(preview);
                    try { event.scan = importer::scan_game(game); }
                    catch (const std::exception& e) { event.data["scan_message"] = e.what(); }
                } else {
                    event.preview = restore ? importer::preview_polish_rollback(game) : importer::preview_roster_polish(game, options);
                }
                post(std::move(event));
            } catch (const std::exception& e) {
                Event event{ Event::polish_error };
                event.message = e.what();
                post(std::move(event));
            }
        });
    }

    void show_preview(const ojson& review) const {
        SetWindowTextW(report_, L"");
        if (review["status"] == "recovery_required") {
            log(L"Yarım kalmış güncelleme. Yedek: " + wide(review.at("backup").get<std::string>()) + L"\r\n");
            return;
        }
        if (review["status"] == "rollback_preview") {
            log(L"Yedek · " + wide(review.at("backup").get<std::string>()) + L"\r\n");
            for (const auto& file : review.at("paths"))
                log(label(file.at("status").get<std::string>()) + L" · " + wide(file.at("path").get<std::string>()) + L"\r\n");
            return;
        }
        if (!review.contains("packs")) {
            log(L"Geri alınabilecek bir rötuş yedeği bulunamadı.\r\n");
            return;
        }
        log(L"Rötuş önizlemesi · " + std::to_wstring(review.at("files").get<size_t>()) + L" dosya\r\n");
        for (const auto& group : review.at("packs"))
            log(wide(group.at("source").get<std::string>()) + L" · " + wide(group.at("profile").get<std::string>()) +
                L" · " + std::to_wstring(group.at("installed").get<size_t>()) + L" kurulu güreşçi\r\n");
        for (const auto& wrestler : review.at("wrestlers")) {
            const auto& fields = wrestler.at("fields");
            if (fields.empty() && !wrestler.contains("conflict") && !wrestler.contains("report_conflict")) continue;
            log(L"\r\n" + wide(wrestler.at("name").get<std::string>()) + L"\r\n");
            if (wrestler.contains("conflict")) log(L"  Korundu · " + wide(wrestler.at("conflict").get<std::string>()) + L"\r\n");
            if (wrestler.contains("report_conflict"))
                log(L"  " + wide(wrestler.at("report_conflict").get<std::string>()) + L"\r\n");
            for (const auto& field : fields)
                log(L"  " + label(field.at("status").get<std::string>()) + L" · " + wide(field.at("field").get<std::string>()) +
                    L"  " + wide(field.at("old").dump(-1, ' ', false)) + L" → " + wide(field.at("new").dump(-1, ' ', false)) + L"\r\n");
        }
        SendMessageW(report_, EM_SETSEL, 0, 0);
        SendMessageW(report_, EM_SCROLLCARET, 0, 0);
    }

    void receive(Event& event) {
        if (event.kind == Event::progress) {
            SendMessageW(bar_, PBM_SETRANGE32, 0, event.total);
            SendMessageW(bar_, PBM_SETPOS, event.done, 0);
            const auto key = event.data.at("id").get<std::string>();
            const auto state = event.data.at("status").get<std::string>();
            auto row = std::find_if(roster_.begin(), roster_.end(), [&](const auto& e) { return e.id == key; });
            if (row != roster_.end()) {
                outcomes_[key] = state;
                const auto visible_row = std::find(visible_.begin(), visible_.end(), size_t(row - roster_.begin()));
                if (visible_row != visible_.end()) {
                    const int ix = int(visible_row - visible_.begin());
                    status_row(ix, label(state));
                    ListView_SetCheckState(list_, ix, FALSE);
                }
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
        if (event.kind==Event::arena_result) {
            catalog_=std::move(event.arenas);
            arena_selection_.clear();
            show_arenas();
            if (!event.message.empty()) SetWindowTextW(arena_status_,wide(event.message).c_str());
            enable();
            return;
        }
        if (event.kind == Event::scanned) {
            ready_ = event.scan.ready;
            roster_ = std::move(event.scan.wrestlers);
            outcomes_.clear();
            set_sources(std::move(event.scan.sources));
            show_roster();
            if (ready_) {
                const auto title = std::to_wstring(sources_.size()) + L" kaynak · " + std::to_wstring(roster_.size()) + L" kayıt";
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
                    wrestler.installed = row.value("disk_verified", false);
                    break;
                }
            }
            show_roster();
            if (batch_.at("cancelled").get<bool>()) log(L"Aktarım durduruldu.\r\n");
            const auto summary = std::to_wstring(counts["success"]) + L" tam · " + std::to_wstring(counts["partial"]) +
                L" kısmi · " + std::to_wstring(counts["existing"]) + L" mevcut · " + std::to_wstring(counts["failed"]) + L" başarısız";
            SetWindowTextW(status_, summary.c_str());
        } else if (event.kind == Event::polish_preview) {
            batch_ = event.preview.report;
            show_preview(batch_);
            if (batch_["status"] == "unchanged") {
                reset_preview();
                SetWindowTextW(status_, L"Uygulanabilir değişiklik yok. Ayrıntılar önizlemede.");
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
                outcomes_.clear();
                set_sources(std::move(event.scan.sources));
                show_roster();
            }
            if (result == "applied") SetWindowTextW(status_, L"Rötuşlar uygulandı ve dosyalar yeniden okundu.");
            else if (result == "rolled_back") SetWindowTextW(status_, L"Yedekten geri alındı. Yeni önizleme oluşturabilirsiniz.");
            else if (result == "recovery_conflict") SetWindowTextW(status_, L"Bazı dosyalar korunarak atlandı. Yedek ve ayrıntılar raporda.");
            else SetWindowTextW(status_, L"Uygulanabilir değişiklik yok.");
            if (batch_.contains("backup")) log(L"\r\nYedek · " + wide(batch_.at("backup").get<std::string>()) + L"\r\n");
            if (batch_.contains("conflicts")) for (const auto& row : batch_["conflicts"])
                log(wide(row.at("path").get<std::string>()) + L" · " + wide(row.at("message").get<std::string>()) + L"\r\n");
            if (batch_.contains("error")) log(wide(batch_.at("error").get<std::string>()) + L"\r\n");
            if (batch_.contains("scan_message")) log(wide(batch_.at("scan_message").get<std::string>()) + L"\r\n");
        } else {
            if (event.kind == Event::polish_error) reset_preview();
            if (event.kind == Event::error && !was_importing) ready_ = false;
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
                plate_rom_.clear();
                arena_rom_.clear();
                ready_ = false;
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
        } else if (id == SELECT_ALL || id == CLEAR) {
            for (int i = 0; i < int(visible_.size()); ++i)
                ListView_SetCheckState(list_, i, id == SELECT_ALL && !roster_[visible_[i]].installed);
        } else if (id == IMPORT && ready_) {
            std::vector<std::string> selected;
            for (int i = 0; i < int(visible_.size()); ++i)
                if (ListView_GetCheckState(list_, i)) selected.push_back(roster_[visible_[i]].id);
            if (selected.empty()) SetWindowTextW(status_, L"İçe aktarmak için en az bir güreşçi seçin.");
            else {
                const auto p = profiles();
                const bool enhanced = std::any_of(selected.begin(), selected.end(), [&](const auto& key) {
                    auto choice = p.monday;
                    if (key.starts_with("saturday_night_")) choice = p.saturday;
                    if (key.starts_with("ecw_house_party_")) choice = p.ecw;
                    return choice == importer::PolishProfile::enhanced;
                });
                if (!enhanced || MessageBoxW(hwnd_, L"Seçili kadroları belirtilen Enhanced profilleriyle içe aktarmak istiyor musunuz?",
                    L"İçe aktarma profilleri", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) run_work(selected);
            }
        } else if (!game_.empty() && (id == PREVIEW_SATURDAY || id == PREVIEW_MONDAY || id == PREVIEW_BOTH || id == RESTORE)) {
            const auto p = profiles();
            importer::PolishOptions options{std::nullopt, std::nullopt};
            if (id == PREVIEW_SATURDAY || id == PREVIEW_BOTH) options.saturday = p.saturday;
            if (id == PREVIEW_MONDAY || id == PREVIEW_BOTH) options.monday = p.monday;
            reset_preview();
            run_polish(false, options, id == RESTORE);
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
    HWND preview_saturday_{}, preview_monday_{}, preview_both_{}, restore_{};
    HFONT body_font_{}, title_font_{};
    bool busy_ = false, importing_ = false, ready_ = false, closing_ = false;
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
