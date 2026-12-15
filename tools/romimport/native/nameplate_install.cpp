#define NOMINMAX
#include "importer_install.h"
#include "nameplates.h"
#include "plate_hashes.h"
#include <map>

namespace plates {
namespace {
using namespace importer::detail;
constexpr char history[]=".unm-nameplate-history";
constexpr size_t max_size=8*1024*1024;
using Files=std::map<std::string,Bytes>;

void verify(const fs::path& path,const std::string& digest,size_t limit=max_size) {
    if(sha256_hex(bounded(path,limit))!=digest) fail("Dosya farklı veya değiştirilmiş. İşlem durduruldu.");
}

fs::path package() {
    wchar_t file[32768];
    auto length=GetModuleFileNameW(nullptr,file,32768);
    if (!length || length>=32768) fail("Paket yolu okunamadı.");
    return fs::path(file).parent_path();
}

// Only paths generated here may be published or moved back, including
// during recovery from a user-readable journal. Reject junctions too.
void safe(const fs::path& root,const fs::path& relative) {
    auto current=root;
    for(const auto& part:relative) {
        current/=part;
        auto attr=GetFileAttributesW(current.c_str());
        if(attr==INVALID_FILE_ATTRIBUTES) {
            if(GetLastError()==ERROR_PATH_NOT_FOUND || GetLastError()==ERROR_FILE_NOT_FOUND) break;
            fail("Yol denetlenemedi.");
        }
        if(attr&FILE_ATTRIBUTE_REPARSE_POINT) fail("Bağlantı içeren hedefe yazılamaz.");
    }
}

std::string assignment(int arena,const std::string& num) {
    return "nameplates/assignments/"+std::to_string(arena)+"/"+num+".json";
}

bool allowed(const std::string& path,const std::string& num) {
    if(path=="mods/unm_plates.nrm" || path=="mods/unm_plates.dll") return true;
    for(auto& show:shows) {
        auto dir=std::string("nameplates/")+show.id+"/";
        if(path==dir+"layers.tex" || path==dir+"nameplate.json") return true;
    }
    for(int a=0;a<23;++a) if(path==assignment(a,num)) return true;
    return false;
}

struct History {
    int high=0;
    fs::path last;
    explicit History(const fs::path& root) {
        safe(root,history);
        if(!fs::exists(root/history)) return;
        for(auto& e:fs::directory_iterator(root/history)) {
            auto n=e.path().filename().string();
            if(n.size()!=8 || n.find_first_not_of("0123456789")!=std::string::npos) continue;
            safe(root,fs::path(history)/n);
            high=std::max(high,std::stoi(n));
            if(fs::exists(e.path()/"pending.json") || fs::exists(e.path()/"complete.json"))
                last=std::max(last,e.path());
        }
    }
    std::string next() const {
        if(high>=99999999 || (!last.empty() && fs::exists(last/"pending.json")))
            fail("Önce yarım kalan isimlik işlemini geri alın.");
        return std::to_string(100000001+high).substr(1);
    }
};

void move_new(const fs::path& from,const fs::path& to) {
    fs::create_directories(to.parent_path());
    if(!MoveFileExW(from.c_str(),to.c_str(),MOVEFILE_WRITE_THROUGH))
        fail("Dosya taşınamadı. Mevcut dosyalar korunuyor (Windows %lu).",GetLastError());
}

fs::path recover(const fs::path& root,const fs::path& txn) {
    if(txn.empty()) fail("Geri alınacak isimlik işlemi yok.");
    auto manifest=txn/(fs::exists(txn/"pending.json") ? "pending.json":"complete.json");
    auto j=json_file(manifest);
    auto number=txn.filename().string();
    if(j.at("schema")!=1 || j.at("transaction")!=number || !j.at("files").is_object())
        fail("İşlem kaydı geçersiz.");
    std::vector<std::string> paths;
    for(auto& [key,digest]:j.at("files").items()) {
        if(!allowed(key,number)) fail("İşlem yolu geçersiz.");
        safe(root,key);
        safe(txn,fs::path("backup")/key);
        safe(txn,fs::path("stage")/key);
        if(fs::exists(txn/"stage"/key) || fs::exists(txn/"backup"/key)) continue;
        if(fs::exists(root/key)) {
            verify(root/key,digest.get<std::string>());
            paths.push_back(key);
        }
    }
    // Preflight the whole set. Disable the hook before moving its DLL.
    std::sort(paths.begin(),paths.end(),std::greater<>());
    for(auto& key:paths) move_new(root/key,txn/"backup"/key);
    move_new(manifest,txn/"undone.json");
    return txn/"undone.json";
}

Bytes serialize(const ojson& j) {
    auto str=j.dump(2);
    return Bytes(str.begin(),str.end());
}

fs::path publish(const fs::path& root,const std::string& num,const Files& files) {
    if(files.empty()) fail("Bu isimlikler zaten kurulu.");
    auto txn=root/history/num;
    ojson j={{"schema",1},{"transaction",num},{"files",ojson::object()}};
    for(auto& [key,data]:files) {
        if(!allowed(key,num)) fail("Hedef geçersiz.");
        safe(root,key);
        if(fs::exists(root/key)) fail("Mevcut dosya korunuyor.");
        j["files"][key]=sha256_hex(data);
    }
    fs::create_directories(root/history);
    if(!fs::create_directory(txn)) fail("İşlem klasörü mevcut.");
    for(auto& [key,data]:files) {
        auto stage=txn/"stage"/key;
        write_file(stage,data);
        verify(stage,j["files"][key].get<std::string>());
    }
    write_file(txn/"manifest.tmp",j.dump(2));
    move_new(txn/"manifest.tmp",txn/"pending.json");
    try {
        check_game_closed(root);
        // std::map sorts DLL before NRM. The renderer requires a complete,
        // digest-checked pair for each show before touching the display list.
        for(auto& [key,data]:files) {
            safe(root,key);
            move_new(txn/"stage"/key,root/key);
            verify(root/key,j["files"][key].get<std::string>());
        }
        move_new(txn/"pending.json",txn/"complete.json");
    } catch(...) {
        recover(root,txn);
        throw;
    }
    return txn/"complete.json";
}

void runtime(const fs::path& root, Files& files, bool add) {
    for(auto [key,digest]:{std::pair{"mods/unm_plates.dll",PLATE_DLL},std::pair{"mods/unm_plates.nrm",PLATE_NRM}}) {
        safe(root,key);
        if(fs::exists(root/key) || !add) verify(root/key,digest);
        else {
            auto path=package()/fs::path(key).filename();
            auto bytes=bounded(path,max_size);
            if(sha256_hex(bytes)!=digest) fail("Paket bozuk. Arşivi yeniden açın.");
            files.emplace(key,std::move(bytes));
        }
    }
}
} // namespace

void compatible(const fs::path& root) {
    if(!fs::is_regular_file(root/"portable.txt") || !fs::is_regular_file(root/"mods/nomercy_arcade.nrm"))
        fail("Önce taşınabilir 0.87.0 kurulumunda Arcade modunu başlatın.");
    verify(root/"Ultimate No Mercy.exe","0f525303ba8b23db7f2afbb52ca5c83534b971a8d585b12994b86dcffb5adf9b",40000000);
    verify(root/"firstrun/mod_syms.bin","4ca1f822d07fe57fe619a0de0eacd40bd559f1c7662671b186923e59da44eb78",16000000);
    verify(root/"wwf.nomercy.us.z64","fc561fce443010b114cc8ea41226772b7b2a2d33055be163fad91ac9c3b096cb",33554432);
}

fs::path install(const fs::path& game,const fs::path& rom,const Selection& ids) {
    auto root=installation(game);
    InstallationLock lock(root);
    check_game_closed(root);
    check_no_pending_polish(root);
    compatible(root);
    auto num=History(root).next();
    if(ids.empty()) fail("İsimlik seçin.");
    auto files=source(rom);
    Files out;
    runtime(root,out,true);
    for(auto& id:ids) {
        auto show=by_id(id);
        if(!show) fail("Bilinmeyen isimlik.");
        auto dir="nameplates/"+id+"/";
        safe(root,dir);
        if(fs::exists(root/dir) && !fs::is_empty(root/dir)) {
            load(root,*show);
            continue;
        }
        out.emplace(dir+"layers.tex",extract(files,*show));
        out.emplace(dir+"nameplate.json",serialize(metadata(*show)));
    }
    return publish(root,num,out);
}

fs::path assign(const fs::path& game,int arena,const std::string& id) {
    auto root=installation(game);
    InstallationLock lock(root);
    check_game_closed(root);
    check_no_pending_polish(root);
    compatible(root);
    auto num=History(root).next();
    Files out;
    runtime(root,out,false);
    if(arena<0 || arena>=23) fail("Arena numarası geçersiz.");
    if(auto show=by_id(id)) load(root,*show);
    else if(id!="wwf") fail("İsimlik kimliği geçersiz.");
    auto key=assignment(arena,num);
    safe(root,key);
    auto dir=(root/key).parent_path();
    if(fs::exists(dir)) for(auto& e:fs::directory_iterator(dir))
        if(e.path().extension()==".json" && e.path()>=root/key) fail("Harici atama korunuyor.");
    out[key]=serialize({{"schema",1},{"arena",arena},{"nameplate",id}});
    return publish(root,num,out);
}

fs::path undo(const fs::path& game) {
    auto root=installation(game);
    InstallationLock lock(root);
    check_game_closed(root);
    check_no_pending_polish(root);
    return recover(root,History(root).last);
}
fs::path report(const fs::path& game) {
    auto txn=History(installation(game)).last;
    if(txn.empty()) fail("İsimlik kaydı bulunamadı.");
    return txn/(fs::exists(txn/"pending.json") ? "pending.json":"complete.json");
}
} // namespace plates
