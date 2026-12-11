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
