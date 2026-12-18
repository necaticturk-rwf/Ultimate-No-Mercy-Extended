    enum { PL_ROM=301, PL_LIST, PL_IMAGE, PL_ALL, PL_NONE, PL_INSTALL, PL_BATCH, PL_ASSIGN,
           PL_WWF, PL_UNDO, PL_REPORT, PL_TARGET, PL_UPGRADE };
    bool plate_tab_=false;
    path plate_rom_;
    std::vector<HWND> plate_controls_;
    HWND plate_list_{},plate_target_{},plate_image_{},plate_info_{},plate_status_{};
    ri::Bytes plate_pixels_[6];
    bool plate_ready_[6]{};
    int plate_row_=-1;

    void create_plates() {
        plate_list_=control(WC_LISTVIEWW,L"",LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS|WS_TABSTOP,PL_LIST,WS_EX_CLIENTEDGE);
        SetWindowTheme(plate_list_,L"Explorer",nullptr);
        ListView_SetExtendedListViewStyle(plate_list_,LVS_EX_CHECKBOXES|LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
        int i=0;
        for(auto text:{L"İsimlik ve arena",L"Kaynak",L"Uyumluluk",L"Durum"}) {
            LVCOLUMNW col{}; col.mask=LVCF_TEXT|LVCF_WIDTH; col.cx=150;
            col.pszText=const_cast<wchar_t*>(text);
            ListView_InsertColumn(plate_list_,i++,&col);
        }
        plate_target_=control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,PL_TARGET);
        const wchar_t* arenas[]={L"Raw Is War",L"No Mercy",L"SmackDown",L"King of the Ring",L"SummerSlam",
            L"Survivor Series",L"Royal Rumble",L"WrestleMania",L"Backlash",L"Armageddon",
            L"",L"",L"",L"Raw Is War WM 2000",L"",L"",L"",L"Sunday Night Heat",L"Royal Rumble WM 2000",
            L"King of the Ring WM 2000",L"Survivor Series WM 2000",L"WrestleMania WM 2000",L"SummerSlam WM 2000"};
        for(int a=0;a<23;++a) {
            auto label=std::to_wstring(a)+L" · "+arenas[a];
            for(auto& s:plates::shows) if(s.arena==a) label=std::to_wstring(a)+L" · "+wide(s.title);
            SendMessageW(plate_target_,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
        }
        SendMessageW(plate_target_,CB_SETCURSEL,10,0);
        plate_image_=control(L"STATIC",L"",SS_OWNERDRAW,PL_IMAGE);
        plate_info_=control(L"STATIC",L"",SS_LEFT);
        plate_status_=control(L"STATIC",L"",SS_LEFT);
        plate_controls_={plate_list_,plate_target_,plate_image_,plate_info_,plate_status_};
        auto button=[&](int id,const wchar_t* name) {
            plate_controls_.push_back(control(L"BUTTON",name,BS_PUSHBUTTON|WS_TABSTOP,id));
        };
        button(PL_ROM,L"Revenge ROM’u seç");
        button(PL_UPGRADE,L"v0.2.1’e yükselt");
        button(PL_ALL,L"Tümünü seç");
        button(PL_NONE,L"Seçimi kaldır");
        button(PL_INSTALL,L"Seçilenleri kur");
        button(PL_BATCH,L"Altısını da kur");
        button(PL_ASSIGN,L"Satırı arenaya ata");
        button(PL_WWF,L"WWF’ye dön");
        button(PL_UNDO,L"Son işlemi geri al");
        button(PL_REPORT,L"Sürüm / rapor");
        for(auto h:plate_controls_) ShowWindow(h,SW_HIDE);
    }

    void layout_plates(int w,int h) const {
        auto move=[&](int id,int x,int y,int width){MoveWindow(GetDlgItem(hwnd_,id),x,y,width,33,TRUE);};
        move(PL_ROM,22,136,193);
        move(PL_UPGRADE,w-206,136,184);
        MoveWindow(plate_status_,227,136,w-445,44,TRUE);
        MoveWindow(plate_list_,22,184,w-44,h-449,TRUE);
        ListView_SetColumnWidth(plate_list_,0,w-542);
        ListView_SetColumnWidth(plate_list_,1,180);
        ListView_SetColumnWidth(plate_list_,2,168);
        ListView_SetColumnWidth(plate_list_,3,119);
        MoveWindow(plate_image_,22,h-254,380,106,TRUE);
        MoveWindow(plate_info_,416,h-254,w-438,110,TRUE);
        int cell=(w-76)/5;
        for(int i=0;i<4;++i) move(PL_ALL+i,22+(cell+8)*i,h-127,cell);
        move(PL_REPORT,22+(cell+8)*4,h-127,cell);
        MoveWindow(plate_target_,22,h-77,w-541,265,TRUE);
        move(PL_ASSIGN,w-511,h-78,169);
        move(PL_WWF,w-334,h-78,128);
        move(PL_UNDO,w-198,h-78,176);
    }

    void plate_draw(const DRAWITEMSTRUCT& item) const {
        FillRect(item.hDC,&item.rcItem,GetSysColorBrush(COLOR_WINDOW));
        auto rect=item.rcItem;
        if(plate_row_<0 || plate_pixels_[plate_row_].empty()) {
            DrawTextW(item.hDC,L"Önizleme için ROM ve satır seçin.",-1,&rect,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            return;
        }
        BITMAPINFO info{};
        info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth=480; info.bmiHeader.biHeight=-88;
        info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32;
        StretchDIBits(item.hDC,0,0,rect.right,rect.bottom,0,0,480,88,
            plate_pixels_[plate_row_].data(),&info,DIB_RGB_COLORS,SRCCOPY);
    }

    void plate_detail() {
        int row=ListView_GetNextItem(plate_list_,-1,LVNI_SELECTED);
        plate_row_=(row>=0 && row<6)?row:-1;
        InvalidateRect(plate_image_,nullptr,TRUE);
        if(plate_row_<0) { SetWindowTextW(plate_info_,L""); return; }
        auto& show=plates::shows[row];
        auto text=wide(show.title)+L" · "+std::to_wstring(show.layers.size())+
            L" katman\r\nSabit kare, yazısız. Oyunda ad ve süre No Mercy’den gelir.\r\n";
        if(show.venue==2) text+=L"Logo düşer, ad zıplar. ";
        text+=L"Atama için alttan hedef arenayı seçin.";
        SetWindowTextW(plate_info_,text.c_str());
    }

    void refresh_plates() {
        plate_row_=-1;
        ListView_DeleteAllItems(plate_list_);
        std::wstring status=game_.empty()?L"Oyun klasörünü seçin.":L"Kurulum için orijinal Revenge USA ROM’unu seçin.";
        try {
            if(!game_.empty()) plates::compatible(game_);
            if(!plate_rom_.empty()) status=L"ROM doğrulandı. Önizleme için satıra, kurulum için kutuya tıklayın.";
        } catch(const std::exception& e) {status=wide(e.what());}
        for(int i=0;i<6;++i) {
            auto& s=plates::shows[i];
            const wchar_t* state=L"Kurulmadı";
            plate_ready_[i]=false;
            if(plate_rom_.empty()) plate_pixels_[i].clear();
            try {
                auto dir=game_/"nameplates"/s.id;
                if(!game_.empty() && ri::fs::exists(dir) && !ri::fs::is_empty(dir)) {
                    plate_pixels_[i]=plates::preview(s,plates::load(game_,s));
                    state=L"Kurulu";
                } else plate_ready_[i]=!plate_rom_.empty();
            } catch(...) {state=L"Çakışma";}
            auto name=wide(s.title)+L"  ("+std::to_wstring(s.arena)+L")";
            LVITEMW item{}; item.mask=LVIF_TEXT; item.iItem=i; item.pszText=name.data();
            ListView_InsertItem(plate_list_,&item);
            ListView_SetItemText(plate_list_,i,1,const_cast<wchar_t*>(L"WCW/nWo Revenge"));
            ListView_SetItemText(plate_list_,i,2,const_cast<wchar_t*>(L"Kısmi · özgün doku"));
            ListView_SetItemText(plate_list_,i,3,const_cast<wchar_t*>(state));
        }
        ListView_SetItemState(plate_list_,0,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
        SetWindowTextW(plate_status_,status.c_str());
        enable();
    }

    void plate_change(NMLISTVIEW* item) {
        if(item->iItem<0 || item->iItem>=6) return;
        if((item->uNewState&LVIS_STATEIMAGEMASK)==INDEXTOSTATEIMAGEMASK(2) && !plate_ready_[item->iItem])
            ListView_SetCheckState(plate_list_,item->iItem,FALSE);
        if((item->uOldState^item->uNewState)&LVIS_SELECTED) plate_detail();
    }

    void plate_command(int id) {
        if(id==PICK) {
            auto dir=file_dialog(hwnd_,false);
            if(dir.empty()) return;
            game_=dir; plate_rom_.clear(); arena_rom_.clear(); arena_selection_.clear();
            SetWindowTextW(path_,game_.c_str());
            ready_=false; batch_=nullptr; roster_.clear(); visible_.clear(); outcomes_.clear(); set_sources({});
            ListView_DeleteAllItems(list_);
            reset_preview();
            refresh_plates();
        } else if(id==PL_ROM) {
            auto rom=file_dialog(hwnd_,false,true,true);
            if(rom.empty()) return;
            plate_rom_.clear();
            refresh_plates();
            auto f=plates::source(rom);
            for(int i=0;i<6;++i) {
                auto& s=plates::shows[i];
                plate_pixels_[i]=plates::preview(s,plates::extract(f,s));
            }
            plate_rom_=rom;
            refresh_plates();
        } else if(id==SCAN) refresh_plates();
        else if(id==PL_ALL || id==PL_NONE) {
            for(int i=0;i<6;++i) ListView_SetCheckState(plate_list_,i,id==PL_ALL && plate_ready_[i]);
        } else if(id==PL_REPORT) {
            std::wstring report=L"Kurulu mod dosyaları\n"+wide(plates::installed_version(game_))+
                L"\n\nÇalışan sürümü doğrulamak için oyun EXE’sinin yanında unm-vs-diagnostics klasörünü oluşturup oyunu başlatın.";
            try {
                auto file=plates::report(game_);
                auto j=plates::json_file(file);
                report+=L"\n\nİşlem "+wide(j.at("transaction").get<std::string>())+L" · "+file.filename().wstring()+L"\n";
                for(auto& [key,digest]:j.at("files").items()) report+=L"\n"+wide(key);
                report+=L"\n\n"+file.wstring();
            } catch(...) {
                report+=L"\n\nİşlem kaydı okunamadı.";
            }
            MessageBoxW(hwnd_,report.c_str(),L"İsimlik sürümü ve aktarım raporu",MB_OK);
        } else if(id==PL_INSTALL || id==PL_BATCH || id==PL_UNDO || id==PL_ASSIGN || id==PL_WWF || id==PL_UPGRADE) {
            auto arena=int(SendMessageW(plate_target_,CB_GETCURSEL,0,0));
            plates::Selection selected;
            std::string choice="wwf";
            std::wstring msg;
            if(id==PL_INSTALL || id==PL_BATCH) {
                msg=L"Yalnızca isimlikler, iki mod dosyası ve işlem kaydı eklenecek. Mevcut atamalar korunacak.\n";
                for(int i=0;i<6;++i) if(plate_ready_[i] && (id==PL_BATCH || ListView_GetCheckState(plate_list_,i))) {
                    selected.insert(plates::shows[i].id);
                    msg+=L"\n• "+wide(plates::shows[i].title);
                }
                if(selected.empty()) ri::fail("ROM’u seçin ve kurulmamış isimlikleri işaretleyin.");
            } else if(id==PL_UPGRADE) msg=L"Önceki sürümün kaydı ve dosyaları denetlenecek. DLL ve NRM yedeklenip birlikte güncellenecek. Atamalar ve isimlikler korunacak.";
            else if(id==PL_UNDO) msg=L"Son işlem geri alınacak. Güncellemeyi geri alırsanız önceki DLL ve NRM birlikte geri yüklenecek.";
            else {
                if(id==PL_ASSIGN) {
                    if(plate_row_<0) ri::fail("Kurulu bir isimlik seçin.");
                    choice=plates::shows[plate_row_].id;
                    plates::load(game_,plates::shows[plate_row_]);
                }
                msg=L"Hedef arena "+std::to_wstring(arena)+L"\nYeni sunum "+wide(choice);
            }
            msg+=L"\n\nOyun kapalı olmalı. Devam etmek istiyor musunuz?";
            if(MessageBoxW(hwnd_,msg.c_str(),L"İsimlik işlemini onaylayın",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES) return;
            if(id==PL_UNDO) plates::undo(game_);
            else if(id==PL_UPGRADE) plates::upgrade(game_);
            else if(!selected.empty()) plates::install(game_,plate_rom_,selected);
            else plates::assign(game_,arena,choice);
            refresh_plates();
            SetWindowTextW(plate_status_,L"İşlem tamamlandı. Değişiklikler oyun yeniden açıldığında geçerli olur.");
        }
    }
