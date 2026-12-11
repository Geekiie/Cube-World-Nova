"""Link the production traveler storage against Windows SQLite, then exercise a temporary save."""
import argparse
from pathlib import Path
import subprocess
import tempfile

def check(composed, alpha):
    source=(composed/"src/cube/Database.cpp").read_text()
    # Keep Alpha's production table, write, readOptional and connection lifecycle.
    # Compression and loose-asset routing belong to the full client.
    spans=[
        ("Database::Database()","void BytesIO::compress()"),
        ("bool Database::isOpen()","// Historical saves"),
        ("bool Database::readOptional(","bool Database::read(const std::string &key, BytesIO &value)"),
        ("bool Database::write(const std::string &key, BytesIO &value)",None)]
    body=""
    for start,end in spans:
        a=source.index(start)
        b=source.index(end,a) if end else source.rfind("}")
        body+=source[a:b]+"\n"
    # Windows supplies the SQLite C ABI and import library. Use the game's own public headers.
    with tempfile.TemporaryDirectory(prefix="nova-identity-") as temp:
        work=Path(temp)
        (work/"sqlite3.h").write_text("#include <windows.h>\n#include <winsqlite/winsqlite3.h>\n")
        db=work/"database-fixture.cpp"
        db.write_text('#include "cube/Database.h"\n#include "cube/BytesIO.h"\n#include "sqlite3.h"\nnamespace cube {\n'+body+'}\n')
        exe=work/"identity.exe"
        subprocess.run(["cl","/nologo","/std:c++17","/EHsc","/UNDEBUG","/DNOMINMAX","/I"+str(work),
                        "/I"+str(composed/"include"),"/I"+str(alpha/"include"),"/I"+str(alpha/"plasma/include"),str(Path(__file__).with_name("traveler_identity.cpp")),
                        str(composed/"src/cube/TravelerStore.cpp"),str(db),"winsqlite3.lib","/Fe:"+str(exe)],
                       cwd=work,check=True)
        subprocess.run([str(exe),str(work/"save.db")],cwd=work,check=True)
if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--composed",type=Path,required=True)
    parser.add_argument("--alpha",type=Path,required=True)
    args=parser.parse_args()
    check(args.composed.resolve(),args.alpha.resolve())

