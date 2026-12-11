"""Verify the composed region writer's SQL, rollback and no-op behavior against native mission records."""
import argparse
from contextlib import closing
import json
from pathlib import Path
import re
import sqlite3
import subprocess
import tempfile


def check(source,original,bundled_lib=None):
    text=(source/"src/cube/Database.cpp").read_text(encoding="utf8")
    body=text[text.index("bool Database::writeIfChanged("):]
    literals=re.search(r'const char \*sql=(.*?);',body,re.S)[1]
    sql="".join(re.findall(r'"([^"]*)"',literals))
    with sqlite3.connect(original.resolve().as_uri()+"?mode=ro",uri=True) as saved:
        rows=saved.execute("SELECT key,value FROM blobs WHERE key GLOB 'mission*' OR key GLOB 'monster*' ORDER BY key").fetchall()
    if len(rows)!=128:raise ValueError("Expected one originally saved 2.1.1 region")
    with tempfile.TemporaryDirectory(prefix="region-atomic-") as temp:
        file=Path(temp)/"region.db"
        writer=sqlite3.connect(file,isolation_level=None)
        reader=sqlite3.connect(file,isolation_level=None)
        writer.execute("CREATE TABLE blobs(key TEXT PRIMARY KEY,value BLOB)")
        writer.execute("BEGIN");writer.executemany("INSERT INTO blobs VALUES(?,?)",rows);writer.commit()
        def snapshot(db):return db.execute("SELECT key,value FROM blobs WHERE key NOT LIKE 'outer%' ORDER BY key").fetchall()
        def transaction(ops,inject=None):
            writer.execute("SAVEPOINT nova_write_group")
            try:
                for index,(key,value) in enumerate(ops):
                    writer.execute(sql,(key,value))
                    if inject and index==64:inject()
                writer.execute("RELEASE nova_write_group")
            except BaseException:
                writer.execute("ROLLBACK TO nova_write_group");writer.execute("RELEASE nova_write_group")
                raise
        before=writer.total_changes
        transaction(rows)
        assert writer.total_changes==before and snapshot(reader)==rows
        changes=[(k,v[:-1]+bytes((v[-1]^11,))) for k,v in rows]
        writer.execute("CREATE TRIGGER fail_region BEFORE INSERT ON blobs WHEN NEW.key='"+rows[63][0]+"' BEGIN SELECT RAISE(ABORT,'fixture'); END")
        writer.execute("BEGIN");writer.execute("INSERT INTO blobs VALUES('outer',X'01')")
        try:transaction(changes);raise AssertionError("Fault was swallowed")
        except sqlite3.IntegrityError:pass
        assert snapshot(reader)==snapshot(writer)==rows and writer.in_transaction
        assert reader.execute("SELECT COUNT(*) FROM blobs WHERE key='outer'").fetchone()==(0,)
        writer.commit();writer.execute("DROP TRIGGER fail_region")
        def interrupt():
            assert snapshot(reader)==rows
            raise RuntimeError("serialization interrupted")
        try:transaction(changes,interrupt);raise AssertionError("Exception was swallowed")
        except RuntimeError:pass
        assert snapshot(reader)==snapshot(writer)==rows
        transaction(changes,lambda:None)
        assert snapshot(reader)==snapshot(writer)==changes
        writer.close();reader.close()
        embedded_result=None
        if bundled_lib:
            work=Path(temp)
            target=work/"native-world.db"
            with closing(sqlite3.connect(original.resolve().as_uri()+"?mode=ro",uri=True)) as old,closing(sqlite3.connect(target)) as copy:
                old.backup(copy)
            statement=work/"region.sql"
            statement.write_text(sql,encoding="ascii")
            exe=work/"region-fixture.exe"
            helper="bool changeBlobKey("
            include=work/"blob_key_operations.inc"
            if helper in text:
                def method(start,end):
                    return text[text.index(start):text.index(end,text.index(start))]
                change=method(helper,"bool Database::erase(").rsplit("}",1)[0]
                erase=method("bool Database::erase(","bool Database::isOpen()")
                rename=method("bool Database::rename(","bool Database::write(")
                include.write_text("#define CHECK_BLOB_KEY_OPERATIONS 1\n"+change+erase+rename,encoding="utf8")
            else:
                include.touch()
            subprocess.run(["cl","/nologo","/MP1","/MD","/std:c++17","/EHsc","/UNDEBUG",
                            "/I"+str(work),"/I"+str((source/"thirdparty/sqlite").resolve()),str(Path(__file__).with_name("region_sqlite.cpp").resolve()),
                            str(bundled_lib.resolve()),"/Fe:"+str(exe)],cwd=work,check=True)
            embedded_result=subprocess.check_output([str(exe),str(target),str(statement)],cwd=work,text=True).strip()
    return {"input":original.name,"native_mission_and_monster_rows":len(rows),"unchanged_rows_modified":0,
            "failed_update_rolled_back":True,"throw_rolled_back":True,"outer_transaction_preserved":True,
            "reader_saw_partial_region":False,"entire_new_region_committed":True,"embedded_result":embedded_result}


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--composed",type=Path,required=True)
    parser.add_argument("--world",type=Path,required=True)
    parser.add_argument("--bundled-lib",type=Path,help="Built x86 sqlite.lib from Alpha; run in an x86 Visual Studio shell")
    args=parser.parse_args()
    print(json.dumps(check(args.composed,args.world,args.bundled_lib),indent=2))
