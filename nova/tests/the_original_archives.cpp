#include "cube/Database.h"
#include "cube/BytesIO.h"
#include "Nova.h"
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <fstream>

using namespace cube;
namespace fs = std::filesystem;
static void check(bool condition, const char *message) {
    if (!condition) { std::fprintf(stderr, "Failed: %s\n", message); std::exit(1); }
}
static std::string contents(Database &db, const char *key, bool unpack = false) {
    BytesIO value;
    if (!db.read(key, value)) return {};
    if (unpack) value.descramble();
    return std::string(value.m_data.begin(), value.m_data.end());
}
int main() {
    Database db;
    check(!db.openArchive("missing/data2.db") && !db.isOpen(), "missing explicit archive");
    check(!fs::exists("missing"), "no counterfeit folder or file");
    std::ofstream("broken.db") << "untouched";
    check(!db.openArchive("broken.db") && !db.isOpen(), "invalid file rejected");
    check(fs::file_size("broken.db") == 9, "invalid file preserved");
    check(db.openArchive("data4.db") && contents(db, "shortcuts") == "executable", "shortcut directory fallback");
    db.writeLater("shortcuts", "other", 5);
    check(!db.write("shortcuts", "other", 5) && !db.erase("shortcuts") &&
          contents(db, "shortcuts") == "executable", "read-only immediate and deferred access");
    check(!fs::exists("data4.db"), "nothing written beside working directory");
    std::ofstream("data4.db") << "local choice";
    check(!db.openArchive("data4.db"), "bad explicit local installation stays visible");
    check(db.open("save.db") && db.write("traveler", "local", 5), "writable save");
    check(db.open("save.db") && contents(db, "traveler") == "local", "save survives reopen");
    check(nova::start(), "load isolated loose asset map");
    check(!db.openArchive("absent/data1.db") && contents(db,"probe.cub",true)=="mod replacement",
          "loose replacement without original archive");
    check(contents(db,"absent.cub").empty(), "missing original and replacement");
    check(db.open("save.db") && contents(db, "probe.cub").empty(), "archive identity cleared on reuse");
    const char *keys[] = {"aim.cub", "Fireball.wav", "aim.png", "dict_en.xml"};
    for (int i=0; i<4; ++i) {
        const auto path = "original/data" + std::to_string(i+1) + ".db";
        check(db.openArchive(path), "original Alpha schema");
        const auto data = contents(db, keys[i], true);
        check(data.size()>16, "real archived content");
        if (i==0) check(data.size()==13836, "packed voxel model");
        if (i==1) check(data.compare(0,4,"RIFF")==0, "audio samples");
        if (i==2) check(data.compare(1,3,"PNG")==0, "menu artwork");
        if (i==3) check(data.find("singular")!=std::string::npos, "spoken dictionary");
    }
    db.close();
    std::puts("PASS: original voxel, audio, artwork and dictionary archives, immutable reads, working directory precedence, shortcut fallback, mod-only archive, ordinary saves");
}
