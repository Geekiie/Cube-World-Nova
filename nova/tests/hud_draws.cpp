#include "plasma/TextDrawAudit.h"
#include <cassert>
#include <iostream>
#include <iterator>

int main()
{
    namespace audit = plasma::text_audit;
    assert(!audit::current);
    const auto file = std::filesystem::temp_directory_path() /
        ("nova-hud-" + std::to_string(GetCurrentProcessId()) + ".tsv");
    float transform[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 22,33,0,1};
    const float ink[] = {1,1,1,1}, clear[] = {1,1,1,0};
    {
        audit::Window run(file, 2, 700, 10);
        assert(run.opened());
        for (int i=0; i<2; ++i)
            run.draw('S', L"[R] Talk", 8, 7, transform, ink, nullptr);
        run.draw('P', L"invisible", 0, 0, transform, clear, nullptr);
        assert(run.frame(11, 1000, true));
        run.draw('S', L"[R] Talk", 8, 7, transform, ink, nullptr);
        run.draw('P', L"hello\tby the brook\n", 3, 5, transform, ink, nullptr);
        assert(run.frame(12, 2000, true));
        assert(!run.frame(13, 2700, true));
    }
    std::ifstream in(file, std::ios::binary);
    std::string text((std::istreambuf_iterator<char>(in)), {});
    assert(text.find("text\t1\t[R] Talk") != text.npos);
    assert(text.find("invisible") == text.npos);
    assert(text.find("hello\\tby the brook\\n") != text.npos);
    const std::string key = "draw\t1\t30\t40\tS\t4294967295\t0\t0\t";
    assert(text.find(key + "2\n") != text.npos && text.find(key + "1\n") != text.npos);
    assert(text.find(key + "0\n") != text.npos);
    assert(text.find("end\t13\t2700\telapsed") != text.npos);
    in.close();
    {
        audit::Window run(file, 10, 3000, 21);
        assert(!run.frame(22, 3001, false));
    }
    std::filesystem::remove(file);
    std::cout << "Bounded text audit retained exact draw counts, placement, privacy and world exit.\n";
}
