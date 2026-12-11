using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;

// Windows .NET Framework launcher. The same executable serves clients and dedicated hosts.
internal static class Launcher {
    static readonly StringComparer Ordinal = StringComparer.Ordinal;
    static readonly Regex Id = new Regex(@"^[a-z][a-z0-9._-]{0,63}\z");
    static readonly Regex Version = new Regex(@"^[0-9A-Za-z][0-9A-Za-z.+-]{0,63}\z");
    static readonly string[] Hosts = {"NovaCube.exe","NovaServer.exe","nova-lua.dll"};
    static readonly string[] GameFiles = {"data1.db","data2.db","data3.db","data4.db","db.dat",
        "gui.plx","cursor.plx","start.plx","help.plx","quest-tag.plx","logo.bmp","resource1.dat","resource2.dat","FreeImage.dll"};
    sealed class Mod {
        public string id, version;
        public Dictionary<string,string> requires = new Dictionary<string,string>(Ordinal);
        public List<string> files;
    }
    static void Fail(string msg) { throw new InvalidDataException(msg); }
    static void Regular(string path) {
        if ((NovaDisk.Attributes(path) & FileAttributes.ReparsePoint) != 0)
            Fail("Use regular files and directories in a mod: " + path);
    }
    static IEnumerable<string> Files(string dir) {
        Regular(dir);
        foreach(string f in NovaDisk.Entries(dir,false)) { Regular(f); yield return f; }
        foreach(string sub in NovaDisk.Entries(dir,true))
            foreach(string f in Files(sub)) yield return f;
    }
    // 2026-12-06: a play folder keeps the game's content packs in nova/content; the SDK's own output
    // and older installs keep them in mods.
    static string Content() { return NovaDisk.DirectoryExists("nova/content") ? "nova/content" : "mods"; }
    static List<Mod> Resolve() {
        string content=Content();
        NovaDisk.MakeDirectory(content);
        var found = new SortedDictionary<string,Mod>(Ordinal);
        foreach(string dir in NovaDisk.Entries(content,true).OrderBy(s=>s,Ordinal)) {
            var files=Files(dir).OrderBy(s=>s.Replace('\\','/'),Ordinal).ToList();
            string path=Path.Combine(dir,"mod.json");
            if(!NovaDisk.FileExists(path)) Fail("Expected " + path + ". Place each mod in its own folder.");
            var doc=new JavaScriptSerializer().DeserializeObject(NovaDisk.Text(path)) as Dictionary<string,object>;
            object id,version,api,requires;
            if(doc==null || !doc.TryGetValue("id",out id) || !(id is string) || !Id.IsMatch((string)id) ||
                !Ordinal.Equals((string)id,Path.GetFileName(dir))) throw new InvalidDataException(path+": id must match its lowercase folder name.");
            if(!doc.TryGetValue("version",out version) || !(version is string) || !Version.IsMatch((string)version)) Fail(path+": invalid version.");
            if(!doc.TryGetValue("api",out api) || !(api is int) || (int)api!=1) Fail(path+": expected api 1.");
            var m=new Mod{id=(string)id,version=(string)version,files=files};
            if(doc.TryGetValue("requires",out requires)) {
                var deps=requires as Dictionary<string,object>;
                if(deps==null) Fail(path+": requires must map mod IDs to exact versions or *.");
                foreach(var dep in deps) {
                    if(!Id.IsMatch(dep.Key) || !(dep.Value is string)) Fail(path+": invalid dependency.");
                    m.requires.Add(dep.Key,(string)dep.Value);
                }
            }
            if (!NovaDisk.FileExists(Path.Combine(dir,"main.lua")) && !NovaDisk.DirectoryExists(Path.Combine(dir,"assets")))
                Fail(path+": add main.lua or an assets directory.");
            found.Add(m.id,m);
        }
        foreach(var m in found.Values) foreach(var dep in m.requires) {
            Mod target;
            if(!found.TryGetValue(dep.Key,out target) || (dep.Value!="*" && dep.Value!=target.version))
                Fail(m.id+" requires "+dep.Key+" "+dep.Value+".");
        }
        var loaded=new HashSet<string>(Ordinal);
        var order=new List<Mod>();
        while(order.Count!=found.Count) {
            var next=found.Values.FirstOrDefault(m=>!loaded.Contains(m.id) && m.requires.Keys.All(loaded.Contains));
            if(next==null) Fail("Dependency cycle among "+String.Join(", ",found.Keys.Where(k=>!loaded.Contains(k))));
            loaded.Add(next.id); order.Add(next);
        }
        return order;
    }
    const string HashCache="nova/state/pack-hashes.tsv";
    static Dictionary<string,string> ReadHashes() {
        var known=new Dictionary<string,string>(Ordinal);
        try {
            if(!NovaDisk.FileExists(HashCache)) return known;
            foreach(string line in NovaDisk.Text(HashCache).Split('\n')) {
                string[] cell=line.TrimEnd('\r').Split('\t');
                if(cell.Length==3) known[cell[0]]=cell[1]+"\t"+cell[2];
            }
        } catch(Exception) { known.Clear(); }
        return known;
    }
    static void WriteHashes(Dictionary<string,string> hashes) {
        // Best effort: a cache that cannot be written only means the next start hashes again.
        string next=HashCache+".new";
        try {
            NovaDisk.MakeDirectory("nova");
            NovaDisk.MakeDirectory("nova/state");
            NovaDisk.DeleteFile(next);
            using(var file=NovaDisk.CreateNew(next))
            using(var text=new StreamWriter(file,new UTF8Encoding(false)))
                foreach(var pair in hashes.OrderBy(q=>q.Key,Ordinal)) text.Write(pair.Key+"\t"+pair.Value+"\n");
            NovaDisk.DeleteFile(HashCache);
            NovaDisk.Move(next,HashCache);
        } catch(Exception) { try { NovaDisk.DeleteFile(next); } catch(Exception) { } }
    }
    static byte[] FromHex(string hex) {
        if(hex.Length!=64) throw new FormatException();
        var bytes=new byte[32];
        for(int i=0;i<32;++i) bytes[i]=Convert.ToByte(hex.Substring(i*2,2),16);
        return bytes;
    }
    static string Pack(List<Mod> mods) {
        using(var sha=SHA256.Create())
        using(var bytes=new MemoryStream())
        using(var writer=new BinaryWriter(bytes,new UTF8Encoding(false),true)) {
            writer.Write("Cube World Nova / pack format 1");
            // 2.2.222 (the player: "It takes forever to open"): every start read all ~520 MB of the pack from the
            // hard drive to hash it. A file's hash is now remembered with its size and write time
            // (nova/state/pack-hashes.tsv) and read again only when either changes. The fingerprint is the same.
            var known=ReadHashes();
            var fresh=new Dictionary<string,string>(Ordinal);
            bool changed=false;
            foreach(string path in Hosts.Concat(GameFiles).Concat(mods.SelectMany(m=>m.files))) {
                if(!NovaDisk.FileExists(path)) Fail("Missing "+path+". Extract the loader beside your Cube World Alpha files.");
                string name=path.Replace('\\','/');
                writer.Write(name);
                string stamp=NovaDisk.Stamp(path), entry;
                byte[] hash=null;
                if(known.TryGetValue(name,out entry) && entry.StartsWith(stamp+"\t",StringComparison.Ordinal)) {
                    try { hash=FromHex(entry.Substring(stamp.Length+1)); } catch(FormatException) { hash=null; }
                }
                if(hash==null) {
                    using(var file=NovaDisk.OpenRead(path)) hash=sha.ComputeHash(file);
                    changed=true;
                }
                writer.Write(hash);
                fresh[name]=stamp+"\t"+BitConverter.ToString(hash).Replace("-","");
            }
            if(changed || fresh.Count!=known.Count) WriteHashes(fresh);
            writer.Flush();
            return BitConverter.ToString(sha.ComputeHash(bytes.ToArray())).Replace("-","").ToLowerInvariant();
        }
    }
    static string FingerprintAt(string root) {
        string previous=NovaDisk.Root;
        try { NovaDisk.Root=NovaDisk.Full(root); return Pack(Resolve()); }
        finally { NovaDisk.Root=previous; }
    }
    static int Host(string name,string plan,bool check,string address) {
        var info=new ProcessStartInfo(Path.GetFullPath(name),address ?? "") {
            WorkingDirectory=Environment.CurrentDirectory, UseShellExecute=false
        };
        info.EnvironmentVariables["NOVA_PLAN"]=plan;
        info.EnvironmentVariables.Remove("NOVA_CHECK");
        if(check) info.EnvironmentVariables["NOVA_CHECK"]="1";
        using(var child=Process.Start(info)) { child.WaitForExit(); return child.ExitCode; }
    }
    static int Run(string[] args) {
        // As nova/bin/NovaPlan.exe the game's folder is two levels up.
        string home=AppDomain.CurrentDomain.BaseDirectory.TrimEnd(Path.DirectorySeparatorChar);
        if(String.Equals(Path.GetFileName(home),"bin",StringComparison.OrdinalIgnoreCase) &&
           String.Equals(Path.GetFileName(Path.GetDirectoryName(home)),"nova",StringComparison.OrdinalIgnoreCase))
            home=Path.GetDirectoryName(Path.GetDirectoryName(home));
        using(var work=new NovaWorkingDirectory(home)) {
            Directory.SetCurrentDirectory(work.DirectoryName);
            return RunInDirectory(args);
        }
    }
    static int RunInDirectory(string[] args) {
        bool server=false,check=false;
        string address=null,planOnly=null;
        for(int i=0;i<args.Length;++i) {
            if(args[i]=="--server") server=true;
            else if(args[i]=="--check") check=true;
            else if(args[i]=="--join" && i+1<args.Length) {
                address=args[++i].Trim();
                if(!Regex.IsMatch(address,@"^[a-zA-Z0-9._:-]+\z")) Fail("Enter a host name or IPv4 address with an optional port.");
            }
            else if(args[i]=="--plan" && i+1<args.Length) planOnly=args[++i];
            else if(args[i]=="--help") { Console.WriteLine("Cube World Mod Launcher [--server | --join ADDRESS | --check]"); return 0; }
            else Fail("Unknown argument. Use --help for launcher options.");
        }
        if((server && address!=null) || (check && (server || address!=null))) Fail("Choose one launch mode.");
        var mods=Resolve();
        string pack=Pack(mods);
        if(planOnly!=null) {
            // NovaCube.exe and NovaServer.exe ask for their own plan and then load it themselves.
            NovaDisk.MakeDirectory("Save");
            File.WriteAllLines(planOnly,new[]{pack}.Concat(mods.Select(m=>m.id)),new UTF8Encoding(false));
            return 0;
        }
        foreach(var m in mods) Console.WriteLine("  "+m.id+" "+m.version);
        Console.WriteLine("Nova pack "+pack);
        NovaDisk.MakeDirectory("Save");
        string plan=Path.GetTempFileName();
        try {
            File.WriteAllLines(plan,new[]{pack}.Concat(mods.Select(m=>m.id)),new UTF8Encoding(false));
            if(check) {
                int first=Host(Hosts[0],plan,true,null);
                if(first!=0) return first;
                int second=Host(Hosts[1],plan,true,null);
                if(second==0) Console.WriteLine("Validated client and dedicated server.");
                return second;
            }
            return Host(Hosts[server?1:0],plan,false,address);
        } finally { File.Delete(plan); }
    }
    public static int Main(string[] args) {
        try { return Run(args); }
        catch(Exception e) { Console.Error.WriteLine("Nova: "+e.Message); return 1; }
    }
}
