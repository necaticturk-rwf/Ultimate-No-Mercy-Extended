    // Kept separate from wrestler selections, preview and completion messages.
    enum { ARENA_TAB=201, ROM_PICK, ARENA_SEARCH, HIDE_INSTALLED, ARENA_LIST, ARENA_ALL, ARENA_CLEAR,
           ARENA_COMPATIBLE, ARENA_REVIEW, ARENA_IMPORT, ARENA_BATCH, ARENA_REPORT, ARENA_DIR, ARENA_UNDO, PHOTO };
    HWND tabs_{}, arena_list_{}, search_{}, hide_{}, photo_{}, details_{}, arena_status_{};
    std::vector<HWND> arena_controls_;
    path arena_rom_;
    importer::arenas::Catalog catalog_;
    importer::arenas::Selection arena_selection_;
    std::vector<size_t> shown_;
    bool arena_tab_=false, refreshing_=false;
    int photo_index_=-1;

    void create_arenas() {
        tabs_=control(WC_TABCONTROLW,L"",WS_TABSTOP|TCS_FIXEDWIDTH,ARENA_TAB);
        TabCtrl_SetItemSize(tabs_,110,32);
        for(auto text:{L"Güreşçiler",L"Arenalar",L"İsimlikler"}) {
            TCITEMW item{}; item.mask=TCIF_TEXT; item.pszText=const_cast<wchar_t*>(text);
            TabCtrl_InsertItem(tabs_,TabCtrl_GetItemCount(tabs_),&item);
        }
        auto button=[&](int id,const wchar_t* text) {
            arena_controls_.push_back(control(L"BUTTON",text,BS_PUSHBUTTON|WS_TABSTOP,id));
        };
        button(ROM_PICK,L"ECW ROM’u seç");
        search_=control(L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP,ARENA_SEARCH,WS_EX_CLIENTEDGE);
        SendMessageW(search_,EM_SETCUEBANNER,TRUE,reinterpret_cast<LPARAM>(L"Arena ara"));
        hide_=control(L"BUTTON",L"Kurulu olanları gizle",BS_AUTOCHECKBOX|WS_TABSTOP,HIDE_INSTALLED);
        arena_status_=control(L"STATIC",L"",SS_LEFT);
        arena_list_=control(WC_LISTVIEWW,L"",LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS|WS_TABSTOP,ARENA_LIST,WS_EX_CLIENTEDGE);
        SetWindowTheme(arena_list_,L"Explorer",nullptr);
        ListView_SetExtendedListViewStyle(arena_list_,LVS_EX_CHECKBOXES|LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
        int i=0;
        for(auto text:{L"Arena",L"Kaynak",L"Uyumluluk",L"Durum"}) {
            LVCOLUMNW col{}; col.mask=LVCF_TEXT|LVCF_WIDTH; col.cx=150;
            col.pszText=const_cast<wchar_t*>(text);
            ListView_InsertColumn(arena_list_,i++,&col);
        }
        photo_=control(L"STATIC",L"",SS_OWNERDRAW,PHOTO);
        details_=control(L"EDIT",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL|WS_TABSTOP,0,WS_EX_CLIENTEDGE);
        arena_controls_.insert(arena_controls_.end(),{search_,hide_,arena_list_,photo_,details_,arena_status_});
        button(ARENA_ALL,L"Tümünü seç");
        button(ARENA_CLEAR,L"Seçimi kaldır");
        button(ARENA_COMPATIBLE,L"Uyumluları seç");
        button(ARENA_REVIEW,L"Aktarımı önizle");
        button(ARENA_IMPORT,L"Seçilenleri aktar");
        button(ARENA_BATCH,L"Tüm uyumlu ECW arenalarını aktar");
        button(ARENA_REPORT,L"Raporu aç");
        button(ARENA_DIR,L"Klasörü aç");
        button(ARENA_UNDO,L"Son aktarımı geri al");
        for(auto h:arena_controls_) ShowWindow(h,SW_HIDE);
    }

    void layout_arenas(int w,int h) const {
        MoveWindow(tabs_,w-366,17,344,36,TRUE);
        auto move=[&](int id,int x,int y,int size){MoveWindow(GetDlgItem(hwnd_,id),x,y,size,32,TRUE);};
        move(ROM_PICK,22,136,168);
        move(ARENA_SEARCH,200,136,w-438);
        move(HIDE_INSTALLED,w-226,136,204);
        MoveWindow(arena_status_,22,178,w-44,42,TRUE);
        MoveWindow(arena_list_,22,222,w-44,h-506,TRUE);
        ListView_SetColumnWidth(arena_list_,0,w-540);
        ListView_SetColumnWidth(arena_list_,1,198);
        ListView_SetColumnWidth(arena_list_,2,153);
        ListView_SetColumnWidth(arena_list_,3,115);
        MoveWindow(photo_,22,h-273,192,144,TRUE);
        MoveWindow(details_,226,h-273,w-248,144,TRUE);
        int cell=(w-76)/5;
        for(int i=0;i<5;++i) move(ARENA_ALL+i,22+i*(cell+8),h-114,cell);
        move(ARENA_BATCH,22,h-70,w-491);
        move(ARENA_REPORT,w-460,h-70,111);
        move(ARENA_DIR,w-341,h-70,117);
        move(ARENA_UNDO,w-216,h-70,194);
    }

    void tabs_changed() {
        if(busy_) return;
        plate_tab_=TabCtrl_GetCurSel(tabs_)==2;
        arena_tab_=TabCtrl_GetCurSel(tabs_)==1;
        for(auto h:{status_,source_filter_,list_,all_,clear_,import_,select_pages_,bar_,saturday_label_,monday_label_,
            ecw_label_,saturday_profile_,monday_profile_,ecw_profile_,preview_saturday_,preview_monday_,preview_both_,
            restore_,report_label_,save_,polish_,report_}) ShowWindow(h,(arena_tab_||plate_tab_)?SW_HIDE:SW_SHOW);
        for(auto h:arena_controls_) ShowWindow(h,arena_tab_?SW_SHOW:SW_HIDE);
        for(auto h:plate_controls_) ShowWindow(h,plate_tab_?SW_SHOW:SW_HIDE);
        if(plate_tab_) refresh_plates();
        else if(!game_.empty()) {
            if(arena_tab_) arena_work(SCAN);
            else run_work();
        } else SetWindowTextW(arena_status_,L"Önce oyun klasörünü seçin.");
        enable();
    }

    void arena_enable() const {
        EnableWindow(tabs_,!busy_);
        for(auto h:arena_controls_) EnableWindow(h,!busy_ && !game_.empty());
        for(int id:{ARENA_ALL,ARENA_COMPATIBLE,ARENA_IMPORT,ARENA_BATCH,ARENA_CLEAR,ARENA_REVIEW})
            EnableWindow(GetDlgItem(hwnd_,id),!busy_ && !catalog_.rows.empty() && catalog_.warning.empty());
    }

    void show_arenas() {
        refreshing_=true;
        ListView_DeleteAllItems(arena_list_);
        shown_.clear();
        wchar_t term[120]{};
        GetWindowTextW(search_,term,120);
        const bool hide=SendMessageW(hide_,BM_GETCHECK,0,0)==BST_CHECKED;
        for (size_t i=0;i<catalog_.rows.size();++i) {
            const auto& v=catalog_.rows[i];
            auto name=wide(v.name);
            if ((hide && v.installed) || (*term && FindNLSStringEx(LOCALE_NAME_INVARIANT,
                FIND_FROMSTART|NORM_IGNORECASE,name.c_str(),-1,term,-1,nullptr,nullptr,nullptr,0)<0)) continue;
            int row=int(shown_.size());
            shown_.push_back(i);
            LVITEMW item{}; item.mask=LVIF_TEXT; item.iItem=row; item.pszText=name.data();
            ListView_InsertItem(arena_list_,&item);
            auto state=v.installed?L"Kurulu":v.conflict?L"Ad çakışıyor":catalog_.warning.empty()?L"Hazır":L"Eksik koşul";
            ListView_SetItemText(arena_list_,row,1,const_cast<wchar_t*>(L"ECW House Party SK 1.2"));
            ListView_SetItemText(arena_list_,row,2,const_cast<wchar_t*>(L"Geometri + doku"));
            ListView_SetItemText(arena_list_,row,3,const_cast<wchar_t*>(state));
            ListView_SetCheckState(arena_list_,row,arena_selection_.count(v.id)!=0);
        }
        refreshing_=false;
        photo_index_=-1;
        SetWindowTextW(details_,L"");
        if(!shown_.empty()) ListView_SetItemState(arena_list_,0,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
        InvalidateRect(photo_,nullptr,TRUE);
        arena_summary();
    }

    void arena_summary() const {
        auto text=std::to_wstring(catalog_.rows.size())+L" arena · "+std::to_wstring(arena_selection_.size())+
            L" seçili · "+(catalog_.warning.empty()?L"Kurulu içerik korunur. Arama dışındaki işaretler de seçime dahildir.":wide(catalog_.warning));
        SetWindowTextW(arena_status_,text.c_str());
    }
    void arena_change(NMLISTVIEW* info) {
        if(refreshing_ || info->iItem<0 || size_t(info->iItem)>=shown_.size()) return;
        auto index=shown_[info->iItem];
        const auto& v=catalog_.rows.at(index);
        if((info->uNewState^info->uOldState)&LVIS_STATEIMAGEMASK) {
            if (ListView_GetCheckState(arena_list_,info->iItem)) {
                if(v.installed || v.conflict || !catalog_.warning.empty()) {
                    ListView_SetCheckState(arena_list_,info->iItem,FALSE);
                    return;
                }
                arena_selection_.insert(v.id);
            } else arena_selection_.erase(v.id);
            arena_summary();
        }
        if(info->uNewState&LVIS_SELECTED) {
            photo_index_=int(index);
            InvalidateRect(photo_,nullptr,FALSE);
            auto text=wide(v.name)+L" · "+wide(v.id)+L"\r\nMaç sahnesi "+wide(v.details.at("stage_parts").dump())+
                L" parça · Giriş "+wide(v.details.at("entrance_parts").dump())+L" parça · Temel arena "+std::to_wstring(v.base)+
                L"\r\nECW modelleri, zemin, ring, bariyerler, seyirci ve paletler.\r\nÇarpışma, giriş yolu, ipler, kamera ve oyun menüsü fotoğrafı WM2000’den gelir. Soldaki görüntü dönüştürülen modelden üretildi. Windows’ta giriş ve kamera kontrolü gerekiyor.";
            SetWindowTextW(details_,text.c_str());
        }
    }

    void arena_photo(const DRAWITEMSTRUCT& item) const {
        FillRect(item.hDC,&item.rcItem,GetSysColorBrush(COLOR_WINDOW));
        if(photo_index_<0 || size_t(photo_index_)>=catalog_.rows.size()) return;
        auto data=catalog_.rows[photo_index_].preview;
        if(data.size()!=192*144*4) return;
        for(size_t i=0;i<data.size();i+=4) std::swap(data[i],data[i+2]);
        BITMAPINFO b{};
        b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        b.bmiHeader.biWidth=192; b.bmiHeader.biHeight=-144;
        b.bmiHeader.biPlanes=1; b.bmiHeader.biBitCount=32;
        SetDIBitsToDevice(item.hDC,0,0,192,144,0,0,0,144,data.data(),&b,DIB_RGB_COLORS);
    }

    void arena_work(int op,importer::arenas::Selection selected={}) {
        if(busy_ || game_.empty()) return;
        busy_=true;
        enable();
        SetWindowTextW(arena_status_,op==SCAN ? L"Arena modelleri ve paket tabloları doğrulanıyor…" : L"Arena işlemi sürüyor…");
        worker_=std::thread([this,op,game=game_,rom=arena_rom_,selected]{
            Event event{Event::arena_result};
            try {
                if(op==ARENA_UNDO) {
                    importer::arenas::undo(game);
                    event.message="Son arena işlemi geri alındı. Kaldırılan klasörler işlem yedeğinde.";
                } else if(op==ARENA_IMPORT) {
                    importer::arenas::install(catalog_,selected);
                    event.message=std::to_string(selected.size())+" arena kuruldu. Oyunda ARENA listesinin sonuna ilerleyin.";
                }
                try {event.arenas=importer::arenas::scan(game,rom);}
                catch(const std::exception& e) {event.message+=std::string(" Tarama: ")+e.what();}
            } catch (const std::exception& e) {event.message=e.what();}
            post(std::move(event));
        });
    }

    void arena_command(int id) {
        if (id==PICK) {
            auto dir=file_dialog(hwnd_,false);
            if (dir.empty()) return;
            game_=dir; arena_rom_.clear(); plate_rom_.clear();
            SetWindowTextW(path_,game_.c_str());
            ready_=false; batch_=nullptr; roster_.clear(); visible_.clear(); outcomes_.clear(); set_sources({});
            ListView_DeleteAllItems(list_);
            reset_preview();
            arena_work(SCAN);
        } else if(id==SCAN) arena_work(SCAN);
        else if(id==ROM_PICK) {
            auto file=file_dialog(hwnd_,false,true);
            if(file.empty()) return;
            arena_rom_=file;
            arena_work(SCAN);
        } else if(id==HIDE_INSTALLED || id==ARENA_SEARCH) show_arenas();
        else if(id==ARENA_UNDO) {
            if(MessageBoxW(hwnd_,L"Son veya yarım kalan işlemin değiştirilmemiş arena klasörleri yedeğe taşınsın mı?",
                L"Arena aktarımını geri al",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)==IDYES) arena_work(id);
        } else if(id==ARENA_REPORT || id==ARENA_DIR) {
            auto target=id==ARENA_DIR?game_/L"arenas":importer::arenas::last_report(game_);
            if(target.empty() || !ri::fs::exists(target)) ri::fail("Rapor veya klasör bulunamadı.");
            if(INT_PTR(ShellExecuteW(hwnd_,L"open",target.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
                ri::fail("Dosya veya klasör açılamadı.");
        } else if(id==ARENA_ALL || id==ARENA_COMPATIBLE || id==ARENA_CLEAR) {
            arena_selection_.clear();
            if(id!=ARENA_CLEAR)
                for(auto& v:catalog_.rows) if(!v.installed && !v.conflict) arena_selection_.insert(v.id);
            show_arenas();
        } else if(id==ARENA_REVIEW || id==ARENA_IMPORT || id==ARENA_BATCH) {
            auto selected=arena_selection_;
            if(id==ARENA_BATCH)
                for(auto& v:catalog_.rows) if(!v.installed && !v.conflict) selected.insert(v.id);
            auto r=importer::arenas::review(catalog_,selected);
            auto number=[&](const char* key){return wide(r.at(key).dump());};
            std::wstring msg=L"ECW House Party SK v1.2\nBulunan "+number("discovered")+L" · Tam 0 · Kısmi "+
                number("geometry_and_texture")+L" · Desteksiz 0\nKurulu "+number("installed")+L" · Çakışma "+
                number("conflicts")+L" · Seçili "+number("selected")+L"\n";
            for(auto& v:catalog_.rows) if(selected.count(v.id)) msg+=L"\n• "+wide(v.name);
            msg+=L"\n\nYaklaşık "+std::to_wstring((r.at("estimated_bytes").get<uint64_t>()+1023)/1024)+
                L" KiB veri + dosya sistemi alanı. Yalnızca arenas altında yeni klasörler ve .unm-arena-history işlem kaydı eklenecek."
                L"\n\nNo Mercy Rev 1, ECW SK 1.2 ve etkin WM2000 arenaları gerekir. Kamera, çarpışma, giriş yolu ve menü resmi temel arenadan gelir."
                L" Windows’ta oynanış kontrolü gerekiyor. WM2000 veya Revenge paketlerini değiştirmeden önce aktarımı geri alın.";
            if(id==ARENA_REVIEW || selected.empty()) MessageBoxW(hwnd_,msg.c_str(),L"Arena önizlemesi",MB_OK);
            else if(MessageBoxW(hwnd_,(msg+L"\n\nArena kurulumunu onaylıyor musunuz?").c_str(),
                L"Arena kurulumu",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES) arena_work(ARENA_IMPORT,selected);
        }
    }
