# Cube World Nova: the installer of a ready-built package. "Install Nova.cmd" runs it.
#
# Put the package's folder inside your Cube World Alpha folder and run "Install Nova.cmd". The installer
#   1. checks that every file of the package arrived whole,
#   2. copies your own game's data files beside Nova (your game folder is only read),
#   3. rebuilds the models that start from the game's own models, from your data1.db
#      (the package holds only Nova's changes to them, see nova\vanilla-models),
#   4. checks that the result is the build everyone else has, so you can play together.
# It installs nothing outside this folder and can be run again at any time.
[CmdletBinding()]
param([string]$Game)
$ErrorActionPreference = 'Stop'
if (-not ('Nova.Setup' -as [type])) {
    Add-Type -ReferencedAssemblies 'System.Web.Extensions' -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using Microsoft.Win32.SafeHandles;

// Unicode physical IO, including under Windows PowerShell's .NET Framework host.
// Logical relative names used for module resolution and fingerprints never acquire a prefix.
public static class NovaDisk {
    [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)]
    struct Found {
        public FileAttributes attributes;
        public System.Runtime.InteropServices.ComTypes.FILETIME created, accessed, written;
        public uint high, low, reserved1, reserved2;
        [MarshalAs(UnmanagedType.ByValTStr,SizeConst=260)] public string name;
        [MarshalAs(UnmanagedType.ByValTStr,SizeConst=14)] public string alternate;
    }
    [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern uint GetFullPathNameW(string path,uint size,StringBuilder result,IntPtr tail);
    [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern uint GetFileAttributesW(string path);
    [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern IntPtr FindFirstFileW(string pattern,out Found entry);
    [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern bool FindNextFileW(IntPtr handle,out Found entry);
    [DllImport("kernel32",SetLastError=true)] static extern bool FindClose(IntPtr handle);
    [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern SafeFileHandle CreateFileW(string name,uint access,uint sharing,IntPtr security,uint creation,uint flags,IntPtr template);
    [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern bool CreateDirectoryW(string name,IntPtr security);
    [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern bool MoveFileW(string source,string target);
    [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern bool DeleteFileW(string name);
    [DllImport("kernel32",CharSet=CharSet.Unicode,SetLastError=true)] static extern bool RemoveDirectoryW(string name);
    static Exception Error(int code,string path) { return new IOException(path+": "+new Win32Exception(code).Message,new Win32Exception(code)); }
    [ThreadStatic] public static string Root;
    public static string Full(string path) {
        if(String.IsNullOrEmpty(path)) throw new ArgumentException("Empty path.");
        path=path.Replace('/','\\');
        if(path.StartsWith(@"\\?\UNC\",StringComparison.OrdinalIgnoreCase)) path=@"\\"+path.Substring(8);
        else if(path.StartsWith(@"\\?\",StringComparison.Ordinal)) path=path.Substring(4);
        if(path.StartsWith(@"\\.\",StringComparison.Ordinal)) throw new IOException("Expected a filesystem path.");
        if(Root!=null && !Path.IsPathRooted(path)) path=Join(Root,path);
        var result=new StringBuilder(512);
        for(;;) {
            uint n=GetFullPathNameW(path,(uint)result.Capacity,result,IntPtr.Zero);
            if(n==0) throw Error(Marshal.GetLastWin32Error(),path);
            if(n<result.Capacity) return result.ToString();
            result.Capacity=checked((int)n+1);
        }
    }
    public static string Physical(string path) {
        string full=Full(path);
        return full.StartsWith(@"\\",StringComparison.Ordinal) ? @"\\?\UNC\"+full.Substring(2) : @"\\?\"+full;
    }
    public static string Join(string dir,string leaf) { return dir.TrimEnd('\\','/')+"\\"+leaf.Replace('/','\\'); }
    public static string Parent(string path) {
        string full=Full(path).TrimEnd('\\');
        int cut=full.LastIndexOf('\\');
        if(cut<0 || (full.StartsWith(@"\\") && cut<=full.IndexOf('\\',2))) return null;
        return cut==2 && full[1]==':' ? full.Substring(0,3) : full.Substring(0,cut);
    }
    static uint Attr(string path) {
        uint a=GetFileAttributesW(Physical(path));
        if(a==UInt32.MaxValue) {
            int code=Marshal.GetLastWin32Error();
            if(code!=2 && code!=3) throw Error(code,path);
        }
        return a;
    }
    public static FileAttributes Attributes(string path) {
        uint a=Attr(path);
        if(a==UInt32.MaxValue) throw new FileNotFoundException(path);
        return (FileAttributes)a;
    }
    public static bool FileExists(string p) { uint a=Attr(p); return a!=UInt32.MaxValue && (a&16)==0; }
    public static bool DirectoryExists(string p) { uint a=Attr(p); return a!=UInt32.MaxValue && (a&16)!=0; }
    public static List<string> Entries(string dir,bool directories) {
        var result=new List<string>();
        Found f;
        IntPtr h=FindFirstFileW(Join(Physical(dir),"*"),out f);
        if(h==new IntPtr(-1)) {
            int code=Marshal.GetLastWin32Error();
            if(code==2) return result;
            throw Error(code,dir);
        }
        try {
            do {
                if(f.name!="." && f.name!=".." && ((f.attributes&FileAttributes.Directory)!=0)==directories)
                    result.Add(Join(dir,f.name));
            } while(FindNextFileW(h,out f));
            int code=Marshal.GetLastWin32Error();
            if(code!=18) throw Error(code,dir);
        } finally { FindClose(h); }
        return result;
    }
    static FileStream Stream(string path,bool write) {
        var h=CreateFileW(Physical(path),write?0x40000000u:0x80000000u,write?0u:1u,IntPtr.Zero,write?1u:3u,0x80,IntPtr.Zero);
        if(h.IsInvalid) { int code=Marshal.GetLastWin32Error(); h.Dispose(); throw Error(code,path); }
        try { return new FileStream(h,write?FileAccess.Write:FileAccess.Read); }
        catch { h.Dispose();throw; }
    }
    public static FileStream OpenRead(string path) { return Stream(path,false); }
    public static FileStream CreateNew(string path) { return Stream(path,true); }
    public static byte[] Bytes(string path) { using(var f=OpenRead(path)) using(var m=new MemoryStream()) { f.CopyTo(m); return m.ToArray(); } }
    public static string Text(string path) { using(var f=OpenRead(path)) using(var r=new StreamReader(f,true)) return r.ReadToEnd(); }
    public static void CopyNew(string from,string to) { using(var i=OpenRead(from)) using(var o=CreateNew(to)) i.CopyTo(o); }
    public static void MakeDirectory(string path) {
        if(DirectoryExists(path)) return;
        string parent=Parent(path);
        if(parent!=null && !DirectoryExists(parent)) MakeDirectory(parent);
        if(!CreateDirectoryW(Physical(path),IntPtr.Zero)) {
            int code=Marshal.GetLastWin32Error();
            if(code!=183 || !DirectoryExists(path)) throw Error(code,path);
        }
    }
    // The file's size and last write time, read without opening it (the launcher's fingerprint cache).
    public static string Stamp(string path) {
        Found f;
        IntPtr h=FindFirstFileW(Physical(path),out f);
        if(h==new IntPtr(-1)) throw Error(Marshal.GetLastWin32Error(),path);
        FindClose(h);
        ulong size=((ulong)f.high<<32)|f.low;
        long written=((long)(uint)f.written.dwHighDateTime<<32)|(uint)f.written.dwLowDateTime;
        return size.ToString()+":"+written.ToString();
    }
    public static void DeleteFile(string path) { if(!DeleteFileW(Physical(path))) { int code=Marshal.GetLastWin32Error(); if(code!=2) throw Error(code,path); } }
    public static void Move(string from,string to) { if(!MoveFileW(Physical(from),Physical(to))) throw Error(Marshal.GetLastWin32Error(),from); }
    static void RemoveOwnedTree(string path) {
        if((Attributes(path)&FileAttributes.ReparsePoint)==0) {
            foreach(string f in Entries(path,false)) if(!DeleteFileW(Physical(f))) throw Error(Marshal.GetLastWin32Error(),f);
            foreach(string d in Entries(path,true)) RemoveOwnedTree(d);
        }
        if(!RemoveDirectoryW(Physical(path))) throw Error(Marshal.GetLastWin32Error(),path);
    }
    public static void RemoveStage(string root,string stage) {
        string path=Full(stage);
        if(!String.Equals(Parent(path).TrimEnd('\\'),Full(root).TrimEnd('\\'),StringComparison.OrdinalIgnoreCase))
            throw new IOException("Unexpected stage parent.");
        string leaf=path.Substring(path.LastIndexOf('\\')+1);
        if(!System.Text.RegularExpressions.Regex.IsMatch(leaf,@"^\.nova-install-[0-9a-f]{32}\z")) throw new IOException("Unexpected stage name.");
        if(DirectoryExists(path)) RemoveOwnedTree(path);
    }
}

namespace Nova {
    using System.IO.Compression;
    using System.Security.Cryptography;
    using System.Web.Script.Serialization;

    public static class Setup {
        // The SQLite that ships with Windows 10 and 11 reads the game's data1.db.
        [DllImport("winsqlite3",CallingConvention=CallingConvention.StdCall)] static extern int sqlite3_open_v2(byte[] name,out IntPtr db,int flags,IntPtr vfs);
        [DllImport("winsqlite3",CallingConvention=CallingConvention.StdCall)] static extern int sqlite3_close(IntPtr db);
        [DllImport("winsqlite3",CallingConvention=CallingConvention.StdCall)] static extern int sqlite3_prepare_v2(IntPtr db,byte[] sql,int bytes,out IntPtr statement,IntPtr tail);
        [DllImport("winsqlite3",CallingConvention=CallingConvention.StdCall)] static extern int sqlite3_bind_text(IntPtr statement,int index,byte[] text,int bytes,IntPtr lifetime);
        [DllImport("winsqlite3",CallingConvention=CallingConvention.StdCall)] static extern int sqlite3_step(IntPtr statement);
        [DllImport("winsqlite3",CallingConvention=CallingConvention.StdCall)] static extern int sqlite3_reset(IntPtr statement);
        [DllImport("winsqlite3",CallingConvention=CallingConvention.StdCall)] static extern IntPtr sqlite3_column_blob(IntPtr statement,int column);
        [DllImport("winsqlite3",CallingConvention=CallingConvention.StdCall)] static extern int sqlite3_column_bytes(IntPtr statement,int column);
        [DllImport("winsqlite3",CallingConvention=CallingConvention.StdCall)] static extern int sqlite3_finalize(IntPtr statement);

        static byte[] Utf8(string text) { return Encoding.UTF8.GetBytes(text+"\0"); }
        static string Hex(byte[] hash) { return BitConverter.ToString(hash).Replace("-","").ToLowerInvariant(); }
        static Dictionary<string,object> Json(string text) {
            var reader=new JavaScriptSerializer();
            reader.MaxJsonLength=Int32.MaxValue;
            return (Dictionary<string,object>)reader.DeserializeObject(text);
        }
        public static string Sha256(string path) {
            using(var hash=SHA256.Create()) using(var file=NovaDisk.OpenRead(path)) return Hex(hash.ComputeHash(file));
        }

        // Every file the package lists, against its recorded SHA-256. Returns what is missing or damaged.
        public static List<string> Verify(string root) {
            var problems=new List<string>();
            foreach(var entry in Json(NovaDisk.Text(NovaDisk.Join(root,"nova/distribution-sha256.json")))) {
                string path=NovaDisk.Join(root,entry.Key);
                if(!NovaDisk.FileExists(path)) problems.Add("missing: "+entry.Key);
                else if(Sha256(path)!=(string)entry.Value) problems.Add("damaged: "+entry.Key);
            }
            return problems;
        }

        static byte[] Unscramble(byte[] data,int[] offsets) {
            var value=(byte[])data.Clone();
            int size=value.Length,count=offsets.Length;
            for(int i=size-1;i>=0;--i) {
                int j=(int)(((long)i+offsets[i%count])%size);
                if(j<0) j+=size;
                byte swap=value[i]; value[i]=value[j]; value[j]=swap;
            }
            for(int i=0;i<size;++i) value[i]=(byte)(255-value[i]);
            return value;
        }

        // model: a game model file. changes[start..start+length): Nova's changes. Returns the finished Nova model.
        static byte[] Apply(byte[] model,byte[] changes,int start,int length) {
            int bx=BitConverter.ToInt32(model,0),by=BitConverter.ToInt32(model,4),bz=BitConverter.ToInt32(model,8);
            if(model.Length!=12+3*bx*by*bz) throw new InvalidDataException("unexpected game model size");
            int nx=BitConverter.ToInt32(changes,start),ny=BitConverter.ToInt32(changes,start+4),nz=BitConverter.ToInt32(changes,start+8);
            int dx=BitConverter.ToInt32(changes,start+12),dy=BitConverter.ToInt32(changes,start+16),dz=BitConverter.ToInt32(changes,start+20);
            int flip=BitConverter.ToInt32(changes,start+24),filled=BitConverter.ToInt32(changes,start+28);
            int at=start+32,seen=0;
            var result=new byte[12+3*nx*ny*nz];
            BitConverter.GetBytes(nx).CopyTo(result,0);
            BitConverter.GetBytes(ny).CopyTo(result,4);
            BitConverter.GetBytes(nz).CopyTo(result,8);
            for(int z=0;z<bz;++z) {
                int sz=(flip&4)!=0 ? bz-1-z : z;
                for(int y=0;y<by;++y) {
                    int sy=(flip&2)!=0 ? by-1-y : y;
                    for(int x=0;x<bx;++x) {
                        int sx=(flip&1)!=0 ? bx-1-x : x;
                        int from=12+3*((sz*by+sy)*bx+sx);
                        byte r=model[from],g=model[from+1],b=model[from+2];
                        if(r==0 && g==0 && b==0) continue;
                        ++seen;
                        int change=changes[at++];
                        if(change==1) continue;
                        if(change==2) { r=changes[at]; g=changes[at+1]; b=changes[at+2]; at+=3; }
                        else if(change!=0) throw new InvalidDataException("unknown change");
                        int tx=x+dx,ty=y+dy,tz=z+dz;
                        if(tx<0 || tx>=nx || ty<0 || ty>=ny || tz<0 || tz>=nz) throw new InvalidDataException("change outside the model");
                        int to=12+3*((tz*ny+ty)*nx+tx);
                        result[to]=r; result[to+1]=g; result[to+2]=b;
                    }
                }
            }
            if(seen!=filled) throw new InvalidDataException("the game model has a different shape than expected");
            int added=BitConverter.ToInt32(changes,at);
            at+=4;
            for(int i=0;i<added;++i) {
                int to=12+3*BitConverter.ToInt32(changes,at);
                result[to]=changes[at+4]; result[to+1]=changes[at+5]; result[to+2]=changes[at+6];
                at+=7;
            }
            if(at!=start+length) throw new InvalidDataException("trailing change data");
            return result;
        }

        static bool Same(byte[] a,byte[] b) {
            if(a.Length!=b.Length) return false;
            for(int i=0;i<a.Length;++i) if(a[i]!=b[i]) return false;
            return true;
        }

        // Rebuilds every model listed in nova/vanilla-models from the game's data1.db. Returns total, written, already there.
        public static int[] Models(string game,string root) {
            const string wrongGame=" Your copy of the game may be a different version than the one Nova is made for (the 2013 Alpha).";
            string store=NovaDisk.Join(root,"nova/vanilla-models");
            var index=Json(NovaDisk.Text(NovaDisk.Join(store,"index.json")));
            if(Convert.ToInt32(index["format"])!=2) throw new InvalidDataException("Unknown vanilla-models format.");
            var scramble=(object[])index["scramble"];
            var offsets=new int[scramble.Length];
            for(int i=0;i<offsets.Length;++i) offsets[i]=Convert.ToInt32(scramble[i]);
            byte[] packed=NovaDisk.Bytes(NovaDisk.Join(store,"deltas.bin")),changes;
            using(var source=new MemoryStream(packed,2,packed.Length-2))       // zlib: two header bytes, then deflate
            using(var inflate=new DeflateStream(source,CompressionMode.Decompress))
            using(var plain=new MemoryStream()) { inflate.CopyTo(plain); changes=plain.ToArray(); }
            IntPtr db,statement=IntPtr.Zero;
            if(sqlite3_open_v2(Utf8(NovaDisk.Full(NovaDisk.Join(game,"data1.db"))),out db,1,IntPtr.Zero)!=0) {
                sqlite3_close(db);
                throw new IOException("Your game's data1.db could not be opened.");
            }
            int total=0,written=0,same=0;
            try {
                if(sqlite3_prepare_v2(db,Utf8("select value from blobs where key=?"),-1,out statement,IntPtr.Zero)!=0)
                    throw new InvalidDataException("Your game's data1.db is not the database Nova expects."+wrongGame);
                var bases=new Dictionary<string,byte[]>(StringComparer.Ordinal);
                using(var hash=SHA256.Create())
                foreach(object item in (object[])index["models"]) {
                    var entry=(Dictionary<string,object>)item;
                    string name=(string)entry["base"],path=(string)entry["path"];
                    byte[] model;
                    if(!bases.TryGetValue(name,out model)) {
                        sqlite3_reset(statement);
                        byte[] key=Encoding.UTF8.GetBytes(name);
                        if(sqlite3_bind_text(statement,1,key,key.Length,new IntPtr(-1))!=0 || sqlite3_step(statement)!=100)
                            throw new InvalidDataException("Your game data has no model named "+name+"."+wrongGame);
                        IntPtr blob=sqlite3_column_blob(statement,0);
                        model=new byte[sqlite3_column_bytes(statement,0)];
                        if(model.Length>0) Marshal.Copy(blob,model,0,model.Length);
                        model=Unscramble(model,offsets);
                        bases.Add(name,model);
                    }
                    byte[] finished;
                    try { finished=Apply(model,changes,Convert.ToInt32(entry["offset"]),Convert.ToInt32(entry["length"])); }
                    catch(Exception problem) {
                        if(!(problem is InvalidDataException || problem is IndexOutOfRangeException || problem is ArgumentException)) throw;
                        throw new InvalidDataException(path+": "+problem.Message+" (game model "+name+")."+wrongGame);
                    }
                    if(Hex(hash.ComputeHash(finished))!=(string)entry["sha256"])
                        throw new InvalidDataException(path+": the rebuilt model differs from the recorded one (game model "+name+")."+wrongGame);
                    ++total;
                    string target=NovaDisk.Join(root,path);
                    if(NovaDisk.FileExists(target)) {
                        if(Same(NovaDisk.Bytes(target),finished)) { ++same; continue; }
                        NovaDisk.DeleteFile(target);
                    }
                    NovaDisk.MakeDirectory(NovaDisk.Parent(target));
                    using(var file=NovaDisk.CreateNew(target)) file.Write(finished,0,finished.Length);
                    ++written;
                }
            } finally {
                if(statement!=IntPtr.Zero) sqlite3_finalize(statement);
                sqlite3_close(db);
            }
            return new int[] { total, written, same };
        }
    }
}
'@
}

$owned = @('data1.db','data2.db','data3.db','data4.db','db.dat','gui.plx','cursor.plx','start.plx',
           'help.plx','quest-tag.plx','logo.bmp','resource1.dat','resource2.dat','FreeImage.dll')
function Test-Game([string]$folder) {
    foreach ($name in $owned) { if (-not [NovaDisk]::FileExists([NovaDisk]::Join($folder,$name))) { return $false } }
    return $true
}
try {
    $root = [NovaDisk]::Full([NovaDisk]::Join($PSScriptRoot,'..\..'))
    if (-not [NovaDisk]::FileExists([NovaDisk]::Join($root,'nova/distribution-sha256.json'))) {
        throw 'This installer belongs to a ready-built Nova package. To build Nova from the source, run Build-Nova.cmd instead.'
    }
    if ($Game) {
        $Game = $Game.Trim().Trim('"')
        if ($Game -notmatch '^(?:[A-Za-z]:[\\/]|[\\/]{2})') { $Game = [NovaDisk]::Join($PWD.ProviderPath,$Game) }
        $Game = [NovaDisk]::Full($Game)
    } else {
        $folder = [NovaDisk]::Parent($root)
        for ($i = 0; $i -lt 3 -and $folder; $i++) {
            if (Test-Game $folder) { $Game = $folder; break }
            $folder = [NovaDisk]::Parent($folder)
        }
        if (-not $Game) {
            Write-Host 'This folder is not inside a Cube World Alpha folder.'
            Write-Host 'Type or paste the path of your Cube World Alpha folder (the one with data1.db), then press Enter:'
            $Game = [NovaDisk]::Full((Read-Host).Trim().Trim('"'))
        }
    }
    $missing = @($owned | Where-Object { -not [NovaDisk]::FileExists([NovaDisk]::Join($Game,$_)) })
    if ($missing.Count) { throw "$Game is not a complete Cube World Alpha folder. Missing: $($missing -join ', ')" }
    if ($Game.TrimEnd('\') -eq $root.TrimEnd('\')) { throw 'Keep Nova in its own folder, inside or beside the game folder.' }
    Write-Host "Cube World Alpha: $Game"
    Write-Host "Cube World Nova:  $root"
    Write-Host ''

    Write-Host 'Checking the download ...'
    $problems = [Nova.Setup]::Verify($root)
    if ($problems.Count) {
        $problems | Select-Object -First 10 | ForEach-Object { Write-Host "  $_" }
        throw "The package is incomplete or damaged ($($problems.Count) files). Extract the ZIP again, or download it again."
    }

    Write-Host "Copying your game's own files ..."
    foreach ($name in $owned) {
        $from = [NovaDisk]::Join($Game,$name)
        $to = [NovaDisk]::Join($root,$name)
        if ([NovaDisk]::FileExists($to)) {
            if ([Nova.Setup]::Sha256($from) -eq [Nova.Setup]::Sha256($to)) { continue }
            [NovaDisk]::DeleteFile($to)
        }
        [NovaDisk]::CopyNew($from,$to)
    }

    Write-Host "Rebuilding the models that start from the game's own ..."
    $models = [Nova.Setup]::Models($Game,$root)
    Write-Host "  $($models[0]) models: $($models[1]) written, $($models[2]) already in place."

    Write-Host 'Checking the result ...'
    $expected = [NovaDisk]::Text([NovaDisk]::Join($root,'PACK-FINGERPRINT.txt')).Trim()
    $actual = $null
    try {
        $planner = [Reflection.Assembly]::Load([NovaDisk]::Bytes([NovaDisk]::Join($root,'nova/bin/NovaPlan.exe')))
        $resolver = $planner.GetType('Launcher',$true).GetMethod('FingerprintAt',[Reflection.BindingFlags]'NonPublic,Static')
        $actual = [string]$resolver.Invoke($null,[object[]]@($root))
    } catch {
        Write-Host "  The multiplayer check could not run: $($_.Exception.GetBaseException().Message)"
    }
    Write-Host ''
    if ($actual -eq $expected) {
        Write-Host 'Cube World Nova is installed, and it is the same build other players have.'
    } else {
        Write-Host 'Cube World Nova is installed, but it is not identical to the published build.'
        Write-Host 'Your Cube World files may be another version than the one Nova is made for (the 2013 Alpha).'
        Write-Host 'You can play alone. Joining other players may be refused.'
    }
    $audio = if ([Environment]::Is64BitOperatingSystem) { 'SysWOW64' } else { 'System32' }
    if (-not (Test-Path -LiteralPath (Join-Path (Join-Path $env:SystemRoot $audio) 'XAudio2_7.dll'))) {
        Write-Host ''
        Write-Host 'One more thing: the game needs the DirectX End-User Runtime (June 2010) for its sound.'
        Write-Host 'Get it from https://www.microsoft.com/en-us/download/details.aspx?id=8109 before you start.'
    }
    Write-Host ''
    Write-Host "To play, start NovaCube.exe in $root"
    Write-Host 'To host a server for friends, start NovaServer.exe there.'
    exit 0
} catch {
    Write-Host ''
    Write-Host "Cube World Nova could not be installed: $($_.Exception.GetBaseException().Message)"
    exit 1
}
