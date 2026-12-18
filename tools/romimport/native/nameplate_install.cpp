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

constexpr char dll[]="mods/unm_plates.dll", nrm[]="mods/unm_plates.nrm";
using Digests=std::map<std::string,std::string>;
const Digests release010{
    {dll,"b9b073f69fa37c3a279dc8562145515241e2c333149ce3cbe1e71ffe39062e12"},
    {nrm,"8f94b93eb4048827075e1e1f6c78fff5c2373702274a20a4238513a07454faf0"}
};
const Digests release011{
    {dll,"b115961a1494122539c437a6c6ebfe2a9e4b092be3640a1819d4908b11df7393"},
    {nrm,"e091b0603c5ecfda8f14ad5c3bd83ffdb6fc88e16c740ae5d4a24f8314de8ad3"}
};

const Digests release020{
    {dll,"61a5fe8a0ecbf55268fe6f327235443f73466cda8bfb2f2fab2881b5a553f21e"},
    {nrm,"592768a85b0fa6f0ac6ee6224b5f93c18ee6bdb7552a5be13c7ae3a9a54a6341"}
};
const Digests initial021{
    {dll,"76bcd3e1e67372fd84d9ec40cc5ad0da1654f669bdc4ecbafcdefb5f5d7c5986"},
    {nrm,"7cfc42e19d3f1d954e19f16b1f75e97330cd500398fd8d7deddee1f6cd066794"}
};
const Digests current{
    {dll,PLATE_DLL},{nrm,PLATE_NRM}
};
const std::pair<const char*,const Digests*> releases[]={
    {"v0.1.0",&release010},{"v0.1.1",&release011},
    {"v0.2.0",&release020},{"v0.2.1 (ilk paket)",&initial021},{"v0.2.1",&current}
};

std::string original(const fs::path& root,const Digests& previous,bool audit) {
    std::map<std::string,ojson> journals;
    for(auto& e:fs::directory_iterator(root/history)) {
        auto num=e.path().filename().string();
        if(num.size()!=8 || num.find_first_not_of("0123456789")!=std::string::npos) continue;
        safe(root,fs::path(history)/num/"complete.json");
        auto p=e.path()/"complete.json";
        if(!fs::exists(p)) continue;
        auto j=json_file(p);
        if(j.at("schema")!=1 || j.at("transaction")!=num || !j.at("files").is_object())
            fail("Özgün işlem kaydı geçersiz.");
        // While undoing a completed upgrade, ignore that upgrade's own journal.
        if(!audit && j.contains("previous") &&
           j.at("files").value(dll,std::string{})==PLATE_DLL &&
           j.at("files").value(nrm,std::string{})==PLATE_NRM) continue;
        journals.emplace(num,std::move(j));
    }
    std::string owner;
    Digests live;
    for(auto& [num,j]:journals) {
        const auto& files=j.at("files");
        if(files.contains(dll) || files.contains(nrm)) {
            if(!files.contains(dll) || !files.contains(nrm)) fail("Eksik mod çifti.");
            owner=num;
        }
        for(auto& [key,digest]:files.items()) {
            if(!allowed(key,num)) fail("Özgün işlem yolu geçersiz.");
            live[key]=digest.get<std::string>();
        }
    }
    if(owner.empty() || live.at(dll)!=previous.at(dll) || live.at(nrm)!=previous.at(nrm))
        fail("Önceki mod çifti ve işlem kaydı eşleşmiyor.");
    if(audit) for(auto& [key,digest]:live) {
        safe(root,key);
        verify(root/key,digest);
    }
    return owner;
}

// Every old file is either still live or in old/. Every new file is in
// stage/, live or in backup/. Preflight both halves before any rename.
// Also handles a crash between any two moves, including during recovery.
void restore_pair(const fs::path& root,const fs::path& txn,const ojson& j,bool pending) {
    const auto& files=j.at("files");
    const auto& saved=j.at("previous");
    const Digests* matched=nullptr;
    for(auto [version,digests]:releases)
        if(digests!=&current && saved==ojson(*digests)) matched=digests;
    if(!matched) fail("Eski mod çifti tanınmadı.");
    const auto& previous=*matched;
    if(j.at("owner")!=original(root,previous,false) ||
       files.size()!=2 || files.at(dll)!=PLATE_DLL || files.at(nrm)!=PLATE_NRM)
        fail("Güncelleme kaydı doğrulanamadı.");
    std::set<std::string> removeNew,restoreOld;
    for(auto& [key,digest]:previous) {
        safe(root,key);
        for(auto dir:{"old","stage","backup"}) safe(txn,fs::path(dir)/key);
        bool old=fs::exists(txn/"old"/key), stage=fs::exists(txn/"stage"/key),
             backup=fs::exists(txn/"backup"/key), live=fs::exists(root/key);
        if((stage && (!pending || backup)) || (old && live && (stage || backup)) ||
           ((!old || (!stage && !backup)) && !live) || (!old && !stage && !backup))
            fail("Eksik veya çakışan mod yedeği.");
        auto fresh=files.at(key).get<std::string>();
        if(stage || backup) verify(txn/(stage?"stage":"backup")/key,fresh);
        else { verify(root/key,fresh); removeNew.insert(key); }
        if(old) { verify(txn/"old"/key,digest); restoreOld.insert(key); }
        else verify(root/key,digest);
    }
    check_game_closed(root);
    for(auto key:{nrm,dll}) if(removeNew.count(key)) move_new(root/key,txn/"backup"/key);
    for(auto key:{dll,nrm}) {
        if(restoreOld.count(key)) move_new(txn/"old"/key,root/key);
        verify(root/key,previous.at(key));
    }
}

fs::path recover(const fs::path& root,const fs::path& txn) {
    if(txn.empty()) fail("Geri alınacak isimlik işlemi yok.");
    auto manifest=txn/(fs::exists(txn/"pending.json") ? "pending.json":"complete.json");
    auto j=json_file(manifest);
    auto number=txn.filename().string();
    if(j.at("schema")!=1 || j.at("transaction")!=number || !j.at("files").is_object())
        fail("İşlem kaydı geçersiz.");
    if(j.contains("previous")) {
        restore_pair(root,txn,j,manifest.filename()=="pending.json");
        move_new(manifest,txn/"undone.json");
        return txn/"undone.json";
    }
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

fs::path publish(const fs::path& root,const std::string& num,const Files& files,const std::string& owner={},const Digests& previous={}) {
    if(files.empty()) fail("Bu isimlikler zaten kurulu.");
    auto txn=root/history/num;
    ojson j={{"schema",1},{"transaction",num},{"files",ojson::object()}};
    for(auto& [key,data]:files) {
        if(!allowed(key,num)) fail("Hedef geçersiz.");
        safe(root,key);
        if(owner.empty() && fs::exists(root/key)) fail("Mevcut dosya korunuyor.");
        j["files"][key]=sha256_hex(data);
    }
    fs::create_directories(root/history);
    if(!fs::create_directory(txn)) fail("İşlem klasörü mevcut.");
    for(auto& [key,data]:files) {
        auto stage=txn/"stage"/key;
        write_file(stage,data);
        verify(stage,j["files"][key].get<std::string>());
    }
    if(!owner.empty()) {
        j["previous"]=previous;
        j["owner"]=owner;
    }
    write_file(txn/"manifest.tmp",j.dump(2));
    move_new(txn/"manifest.tmp",txn/"pending.json");
    try {
        check_game_closed(root);
        if(!owner.empty()) for(auto key:{nrm,dll}) {
            safe(root,key);
            verify(root/key,previous.at(key));
            move_new(root/key,txn/"old"/key);
            verify(txn/"old"/key,previous.at(key));
        }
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

fs::path upgrade(const fs::path& game) {
    auto root=installation(game);
    InstallationLock lock(root);
    check_game_closed(root);
    check_no_pending_polish(root);
    compatible(root);
    auto num=History(root).next();
    safe(root,dll);
    const auto dllHash=sha256_hex(bounded(root/dll,max_size));
    const Digests* matched=nullptr;
    for(auto [version,digests]:releases)
        if(digests!=&current && dllHash==digests->at(dll)) matched=digests;
    if(!matched) fail("Yükseltilebilecek yayımlanmış mod çifti bulunamadı.");
    const auto& previous=*matched;
    auto owner=original(root,previous,true);
    Files out;
    for(auto key:{dll,nrm}) {
        auto bytes=bounded(package()/fs::path(key).filename(),max_size);
        if(sha256_hex(bytes)!=(key==dll ? PLATE_DLL:PLATE_NRM)) fail("Güncelleme paketi bozuk.");
        out.emplace(key,std::move(bytes));
    }
    return publish(root,num,out,owner,previous);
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
std::string installed_version(const fs::path& game) {
    auto root=installation(game);
    Digests live;
    for(const auto key:{dll,nrm}) {
        safe(root,key);
        std::error_code error;
        if(!fs::exists(root/key,error)) {
            if(error) fail("Mod dosyası denetlenemedi.");
            return "DLL veya NRM eksik.";
        }
        live[key]=sha256_hex(bounded(root/key,max_size));
    }
    for(auto [version,digests]:releases)
        if(live==*digests) return std::string(version)+" · DLL ve NRM özetleri eşleşiyor.";
    return "DLL ve NRM yayımlanmış bir dosya çiftiyle eşleşmiyor.";
}

fs::path report(const fs::path& game) {
    auto txn=History(installation(game)).last;
    if(txn.empty()) fail("İsimlik kaydı bulunamadı.");
    return txn/(fs::exists(txn/"pending.json") ? "pending.json":"complete.json");
}
} // namespace plates
