using System;
using System.ComponentModel;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

// The original game and its middleware still need an ordinary process working directory.
// For a deeply nested root, use the existing short spelling or a temporary per-session alias.
// Both spellings address the same saves and never copy game data.
internal sealed class NovaWorkingDirectory : IDisposable {
    const uint RawTarget=1, Remove=2, Exact=4, NoBroadcast=8;
    [DllImport("kernel32",CharSet=CharSet.Unicode,ExactSpelling=true,SetLastError=true)]
    static extern uint GetShortPathNameW(string full,StringBuilder result,uint size);
    [DllImport("kernel32",CharSet=CharSet.Unicode,ExactSpelling=true,SetLastError=true)]
    static extern uint QueryDosDeviceW(string name,StringBuilder buffer,uint length);
    [DllImport("kernel32",CharSet=CharSet.Unicode,ExactSpelling=true,SetLastError=true)]
    static extern bool DefineDosDeviceW(uint flags,string device,string target);
    string device, ntTarget;
    public string DirectoryName { get; private set; }
    public NovaWorkingDirectory(string installation) {
        string full=NovaDisk.Full(installation);
        DirectoryName=full;
        if(full.Length<=160) return;
        var shortName=new StringBuilder(32768);
        uint chars=GetShortPathNameW(NovaDisk.Physical(full),shortName,(uint)shortName.Capacity);
        if(chars>0 && chars<shortName.Capacity) {
            string alias=NovaDisk.Full(shortName.ToString());
            if(alias.Length<=160) { DirectoryName=alias; return; }
        }
        ntTarget=@"\??\"+NovaDisk.Physical(full).Substring(4).TrimEnd('\\');
        using(var guard=new Mutex(false,@"Local\CubeWorldNovaWorkingDrive")) {
            try { guard.WaitOne(); } catch(AbandonedMutexException) { }
            try {
                var existing=new StringBuilder(32768);
                for(char letter='Z';letter>='D';--letter) {
                    string candidate=letter+":";
                    if(QueryDosDeviceW(candidate,existing,(uint)existing.Capacity)!=0 ||
                       Marshal.GetLastWin32Error()!=2) continue;
                    if(!DefineDosDeviceW(RawTarget|NoBroadcast,candidate,ntTarget)) continue;
                    device=candidate;
                    DirectoryName=device+@"\";
                    return;
                }
                throw new IOException("This installation needs a short working-directory alias. All local drive letters are occupied or unavailable.");
            } finally { guard.ReleaseMutex(); }
        }
    }
    public void Dispose() {
        if(device==null) return;
        Environment.CurrentDirectory=Environment.SystemDirectory;
        if(!DefineDosDeviceW(RawTarget|Remove|Exact|NoBroadcast,device,ntTarget))
            throw new IOException("Could not release Nova's working drive "+device,new Win32Exception(Marshal.GetLastWin32Error()));
        device=null;
    }
}
