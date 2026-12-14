// Compile with Build-Updater.ps1. Shares the local installer's model decoder and long-path IO.
// The remote repository supplies data and prebuilt files only. No downloaded script is run.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Web.Script.Serialization;
using Dict = System.Collections.Generic.Dictionary<string,object>;
using Disk = NovaDisk;

namespace Nova {
internal static class UpdateNova {
    const string Remote = "https://raw.githubusercontent.com/Geekiie/Cube-World-Nova/main/";
    const string Archive = "https://codeload.github.com/Geekiie/Cube-World-Nova/zip/refs/heads/main";
    const string Manifest = "nova/prebuilt/manifest.json";
    const string Models = "nova/vanilla-models/";
    const string Pending = "nova/.update-pending";
    const string ListFile = "nova/installed-files.txt";
    const string Version = "NOVA-VERSION.txt";
    const string Fingerprint = "PACK-FINGERPRINT.txt";
    static readonly StringComparer IC=StringComparer.OrdinalIgnoreCase;
    static readonly string Home=Disk.Full(AppDomain.CurrentDomain.BaseDirectory).TrimEnd('\\');
    static readonly JavaScriptSerializer Json=new JavaScriptSerializer { MaxJsonLength=32000000 };
    static readonly Regex Reserved=new Regex(@"^(con|prn|aux|nul|com[0-9]|lpt[0-9])(\.|$)",RegexOptions.IgnoreCase);
    static readonly Regex Payload=new Regex(@"^(NovaCube\.exe|NovaServer\.exe|(?:concrt140|msvcp140(?:_atomic_wait)?|nova-lua|vcruntime140(?:_1)?)\.dll|nova/(?:(?:content|native|bin|licenses|docs|engine-pack)/.+|(?:AI-MODDING|MAKE-MY-MOD)\.md|api\.lua|ids\.lua|mod\.schema\.json))\z",RegexOptions.IgnoreCase);
    static void Check(bool valid,string message) { if(!valid) throw new InvalidDataException(message); }
    static bool ValidName(string path) {
        if(String.IsNullOrEmpty(path) || path.Length>1000 || path.IndexOfAny(Path.GetInvalidPathChars())>=0 ||
           path.IndexOfAny(new[]{'\\',':','?','*','~'})>=0) return false;
        foreach(string part in path.Split('/'))
            if(part.Length==0 || part.Length>255 || part.EndsWith(".") || part.EndsWith(" ") || Reserved.IsMatch(part)) return false;
        return true;
    }
    internal static bool Managed(string name) {
        return ValidName(name) && Payload.IsMatch(name) &&
            !Regex.IsMatch(name,@"\.(cfg|db|sqlite|sqlite3)(?:-wal|-shm|-journal)?\z",RegexOptions.IgnoreCase);
    }
    static bool Metadata(string name) { return name==ListFile || name==Version || name==Fingerprint; }

    // Allow OneDrive placeholders, but never follow a junction, mount or symlink out of this installation.
    [StructLayout(LayoutKind.Explicit,Size=592)]
    struct FindData { [FieldOffset(36)] public uint tag; }
    [DllImport("kernel32",CharSet=CharSet.Unicode)] static extern IntPtr FindFirstFileW(string name,out FindData data);
    [DllImport("kernel32")] static extern bool FindClose(IntPtr h);
    static void NoLink(string path) {
        if((Disk.Attributes(path)&FileAttributes.ReparsePoint)==0) return;
        FindData data;
        IntPtr h=FindFirstFileW(Disk.Physical(path),out data);
        Check(h!=new IntPtr(-1),"Cannot inspect "+path);
        FindClose(h);
        Check((data.tag & 0x20000000u)==0,"A linked location cannot be updated safely: "+path);
    }
    static string Inspect(string root,string rel) {
        Check(ValidName(rel),"Invalid path: "+rel);
        string path=root;
        foreach(string part in rel.Split('/')) {
            path=Disk.Join(path,part);
            if(!Disk.DirectoryExists(path) && !Disk.FileExists(path)) break;
            NoLink(path);
        }
        return Disk.Join(root,rel);
    }
    static void Write(string path,string text) {
        Disk.MakeDirectory(Disk.Parent(path));
        byte[] bytes=Encoding.UTF8.GetBytes(text);
        using(var f=Disk.CreateNew(path)) { f.Write(bytes,0,bytes.Length); f.Flush(true); }
    }
    static void Download(string url,string file,long limit) {
        for(int round=0;;++round) {
            try {
                var req=(HttpWebRequest)WebRequest.Create(url);
                req.UserAgent="Cube-World-Nova-Updater/1";
                req.Timeout=90000; req.ReadWriteTimeout=90000;
                req.AllowAutoRedirect=false;
                using(var response=(HttpWebResponse)req.GetResponse()) {
                    Check(response.StatusCode==HttpStatusCode.OK,"GitHub did not return the requested build.");
                    using(var input=response.GetResponseStream())
                    using(var output=Disk.CreateNew(file)) {
                        var buffer=new byte[131072]; int got; long total=0, next=32L<<20;
                        while((got=input.Read(buffer,0,buffer.Length))>0) {
                            total+=got;
                            Check(total<=limit,"Download was larger than expected.");
                            output.Write(buffer,0,got);
                            if(total>=next) { Console.WriteLine("  {0} MB downloaded",total>>20); next+=32L<<20; }
                        }
                        Check(total>0 && (response.ContentLength<0 || total==response.ContentLength),"Incomplete download.");
                    }
                }
                return;
            } catch(WebException) {
                if(round==2) throw;
                Disk.DeleteFile(file);
                Console.WriteLine("Retrying GitHub ..."); Thread.Sleep(2000*(round+1));
            }
        }
    }
    static bool Running() {
        foreach(string app in new[]{"NovaCube","NovaServer","NovaPlan"}) {
            foreach(var process in Process.GetProcessesByName(app)) using(process) {
                try {
                    string path=Disk.Full(process.MainModule.FileName);
                    if(IC.Equals(path,Disk.Join(Home,app=="NovaPlan"?"nova/bin/NovaPlan.exe":app+".exe"))) return true;
                } catch(InvalidOperationException) {} catch(System.ComponentModel.Win32Exception) {}
            }
        }
        return false;
    }
    static void WaitForGame() {
        if(!Running()) return;
        Console.WriteLine("Waiting for this copy of Nova and its server to close. Save and exit normally to continue.");
        while(Running()) Thread.Sleep(1800);
    }

    internal static int CompareBuild(string stamp,string remote) {
        DateTime current, next;
        const string pattern="yyyy-MM-dd HH:mm:ss";
        var match=Regex.Match(stamp,@"\b(?:built|dev build) (\d{4}-\d\d-\d\d \d\d:\d\d:\d\d)");
        Check(DateTime.TryParseExact(remote,pattern,CultureInfo.InvariantCulture,DateTimeStyles.None,out next),"Invalid published build time.");
        if(!DateTime.TryParseExact(match.Groups[1].Value,pattern,CultureInfo.InvariantCulture,DateTimeStyles.None,out current)) return -1;
        return current.CompareTo(next);
    }
    static void Extract(ZipArchive zip,string source,string to,long limit) {
        Check(ValidName(source),"Invalid archive path.");
        var entry=zip.GetEntry("Cube-World-Nova-main/"+source);
        Check(entry!=null && entry.Length<=limit,"Missing or oversized file: "+source);
        Disk.MakeDirectory(Disk.Parent(to));
        using(var input=entry.Open()) using(var output=Disk.CreateNew(to)) {
            input.CopyTo(output);
            Check(output.Length==entry.Length,"Incomplete file: "+source);
        }
    }

    // Stage a complete, checked player image. Never extract unknown archive entries.
    static List<string> Prepare(string stage,string manifest,Dict info) {
        string archive=Disk.Join(stage,"main.zip"), image=Disk.Join(stage,"new");
        Console.WriteLine("Downloading the published game package from GitHub ...");
        Download(Archive,archive,2L<<30);
        var installed=new List<string>();
        var seen=new HashSet<string>(IC);
        var files=(Dict)info["files"];
        foreach(string required in new[]{"NovaCube.exe","NovaServer.exe","nova/bin/NovaPlan.exe","nova/engine-pack/pack.json"})
            Check(files.ContainsKey(required),"Incomplete package: "+required);
        using(var stream=Disk.OpenRead(archive))
        using(var zip=new ZipArchive(stream,ZipArchiveMode.Read)) {
            string copy=Disk.Join(stage,Manifest);
            Extract(zip,Manifest,copy,32000000);
            Check(Setup.Sha256(copy)==Setup.Sha256(manifest),"GitHub changed while downloading. Please run the updater again.");
            Console.WriteLine("Checking {0} package files ...",files.Count);
            foreach(var pair in files) {
                string name=pair.Key;
                // The installer supplies the update tool. Keep this executable
                // in place while updating the game from a newer package.
                if(IC.Equals(name,"Update Nova.exe")) continue;
                Check(Managed(name) && seen.Add(name),"Unexpected package destination: "+name);
                var item=(object[])pair.Value;
                string path=Disk.Join(image,name);
                Extract(zip,(string)item[0],path,512L<<20);
                Check(Setup.Sha256(path)==(string)item[1],"Checksum failed: "+name);
                installed.Add(name);
                if(installed.Count%1500==0) Console.WriteLine("  {0} files checked",installed.Count);
            }
            foreach(string part in new[]{"index.json","deltas.bin"})
                Extract(zip,Models+part,Disk.Join(stage,Models+part),128L<<20);
        }
        var index=(Dict)Json.DeserializeObject(Disk.Text(Disk.Join(stage,Models+"index.json")));
        foreach(Dict model in (object[])index["models"]) {
            string path=(string)model["path"];
            Check(path.StartsWith("mods/",StringComparison.Ordinal) && path.EndsWith(".cub",StringComparison.Ordinal) &&
                Managed("nova/content/"+path.Substring(5)) && seen.Add("nova/content/"+path.Substring(5)),"Unexpected model path: "+path);
        }
        Console.WriteLine("Rebuilding models from your own Alpha data ...");
        Setup.Models(Home,stage,image,installed);
        Check(seen.Count==installed.Count,"Incomplete model set.");
        string fp=(string)info["fingerprint"];
        Write(Disk.Join(image,Version),info["name"]+", built "+info["built"]+"\r\nmultiplayer fingerprint "+fp+"\r\n");
        Write(Disk.Join(image,Fingerprint),fp+"\r\n");
        installed.Add(Version); installed.Add(Fingerprint);
        Write(Disk.Join(image,ListFile),String.Join("\n",installed.ToArray())+"\n");
        installed.Add(ListFile);
        return installed;
    }

    static IEnumerable<string> Previous() {
        var list=Inspect(Home,ListFile);
        if(Disk.FileExists(list)) return Disk.Text(list).Split('\n');
        var dev=Inspect(Home,"nova/distribution-sha256.json");
        if(Disk.FileExists(dev)) {
            var names=new List<string>();
            foreach(string key in ((Dict)Json.DeserializeObject(Disk.Text(dev))).Keys)
                if(key.StartsWith("nova/content/",StringComparison.Ordinal)) names.Add(key);
            return names;
        }
        return new string[0];
    }
    static void Transfer(string from,string to) {
        Disk.MakeDirectory(Disk.Parent(to));
        Disk.Move(from,to);
    }
    // A journal is made durable before the first rename. Each rollback move
    // leaves the machine in a state where the same recovery can run again.
    internal static void Recover() {
        string pending=Inspect(Home,Pending);
        if(!Disk.FileExists(pending)) return;
        string leaf=Disk.Text(pending);
        Check(Regex.IsMatch(leaf,@"^\.nova-install-[0-9a-f]{32}\z"),"Invalid update recovery file.");
        string stage=Inspect(Home,leaf);
        string journal=Inspect(stage,"plan.txt");
        if(Disk.FileExists(journal)) {
            Console.WriteLine("Restoring the previous installation ...");
            WaitForGame();
            string[] steps=Disk.Text(journal).Split('\n');
            Array.Reverse(steps);
            foreach(string step in steps) {
                if(step.Length==0) continue;
                string name=step.Substring(1);
                Check((Managed(name)||Metadata(name)) && "+-=".IndexOf(step[0])>=0,"Invalid recovery record.");
                string home=Inspect(Home,name), old=Inspect(stage,"old/"+name), fresh=Inspect(stage,"new/"+name);
                if(Disk.FileExists(old)) {
                    if(Disk.FileExists(home)) Transfer(home,fresh);
                    Transfer(old,home);
                } else if(step[0]=='+' && !Disk.FileExists(fresh) && Disk.FileExists(home)) Transfer(home,fresh);
            }
        }
        Disk.DeleteFile(pending);
        Disk.RemoveStage(Home,stage);
    }
    internal static void Apply(string stage,List<string> installed) {
        var keep=new HashSet<string>(installed,IC);
        var steps=new List<string>();
        foreach(string line in Previous()) {
            var name=line.Trim();
            if(Managed(name) && keep.Add(name) && Disk.FileExists(Inspect(Home,name))) steps.Add("-"+name);
        }
        Console.WriteLine("Checking the installed files ...");
        foreach(string name in installed) {
            Check(Managed(name)||Metadata(name),"Unexpected destination: "+name);
            string home=Inspect(Home,name);
            string fresh=Inspect(stage,"new/"+name);
            if(Disk.FileExists(home)) {
                if(Setup.Sha256(home)==Setup.Sha256(fresh)) continue;
                steps.Add("="+name);
            } else steps.Add("+"+name);
        }
        WaitForGame();
        Console.WriteLine("Applying {0} changes. Keep this window open ...",steps.Count);
        string plan=Disk.Join(stage,"writing.txt");
        Write(plan,String.Join("\n",steps.ToArray()));
        Disk.Move(plan,Disk.Join(stage,"plan.txt"));
        foreach(string step in steps) {
            string name=step.Substring(1), home=Inspect(Home,name);
            if(step[0]!='+') Transfer(home,Disk.Join(stage,"old/"+name));
            if(step[0]!='-') Transfer(Disk.Join(stage,"new/"+name),home);
        }
    }
    static bool Update() {
        bool applied=false;
        Console.WriteLine("Cube World Nova   |   GitHub update\n{0}\n",Home);
        ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
        Recover();
        foreach(string file in new[]{"NovaCube.exe","NovaServer.exe","data1.db"})
            Check(Disk.FileExists(Inspect(Home,file)),"Keep Update Nova.exe in the Play Nova folder. Missing "+file);
        string leaf=".nova-install-"+Guid.NewGuid().ToString("N");
        string stage=Disk.Join(Home,leaf), pending=Inspect(Home,Pending);
        Disk.MakeDirectory(stage);
        Write(Disk.Join(stage,"pending"),leaf);
        Disk.Move(Disk.Join(stage,"pending"),pending);
        try {
            Console.WriteLine("Checking Geekiie/Cube-World-Nova on GitHub ...");
            string manifest=Disk.Join(stage,"release.json");
            Download(Remote+Manifest,manifest,32000000);
            var info=(Dict)Json.DeserializeObject(Disk.Text(manifest));
            Check(Convert.ToInt32(info["format"])==1 && Regex.IsMatch((string)info["fingerprint"],@"^[0-9a-f]{64}\z"),"Unknown package format.");
            string stamp=Inspect(Home,Version);
            string current=Disk.FileExists(stamp)?Disk.Text(stamp):"";
            int cmp=CompareBuild(current,(string)info["built"]);
            Console.WriteLine("Published build   {0}",info["built"]);
            if(cmp>0) {
                Console.WriteLine("Your local build is newer. Keeping it in place.");
            } else if(cmp==0 && current.IndexOf((string)info["fingerprint"],StringComparison.OrdinalIgnoreCase)>=0) {
                Console.WriteLine("You already have the latest published build.");
            } else {
                WaitForGame();
                var installed=Prepare(stage,manifest,info);
                Apply(stage,installed);
                applied=true;
                Console.WriteLine("Update complete. Your saves, worlds and settings are intact.");
            }
            Disk.DeleteFile(pending);
        } catch {
            Recover();
            throw;
        }
        Disk.RemoveStage(Home,stage);
        return applied;
    }
    internal static bool ShouldOpen(bool applied,string[] args) {
        return applied || (args.Length==1 && args[0]=="--return-to-game");
    }
    public static int Main(string[] args) {
        bool visible=!Console.IsOutputRedirected;
        int result=0;
        try {
            Process.GetCurrentProcess().PriorityClass=ProcessPriorityClass.BelowNormal;
            using(var mutex=new Mutex(false,@"Local\CubeWorldNova_GitHubUpdater")) {
                try { Check(mutex.WaitOne(0),"An update is already running."); } catch(AbandonedMutexException) {}
                try {
                    bool applied=Update();
                    if(ShouldOpen(applied,args)) {
                        WaitForGame();
                        try {
                            string game=Inspect(Home,"NovaCube.exe");
                            Check(Disk.FileExists(game),"NovaCube.exe is missing.");
                            Process.GetCurrentProcess().PriorityClass=ProcessPriorityClass.Normal;
                            using(var started=Process.Start(new ProcessStartInfo(game) {
                                UseShellExecute=false, WorkingDirectory=Home
                            })) {
                                Check(started!=null,"Could not open NovaCube.exe.");
                            }
                            visible=false;
                        } catch(Exception startError) {
                            Console.WriteLine("Nova is up to date. Open NovaCube.exe manually. "+startError.GetBaseException().Message);
                            result=2;
                        }
                    }
                } finally { mutex.ReleaseMutex(); }
            }
        } catch(Exception e) {
            Console.WriteLine("\nUpdate stopped. "+e.GetBaseException().Message);
            Console.WriteLine("Close Nova and run this updater again to retry or finish recovery.");
            result=1;
        }
        if(visible) Thread.Sleep(result==0?5500:15000);
        return result;
    }
}
}
