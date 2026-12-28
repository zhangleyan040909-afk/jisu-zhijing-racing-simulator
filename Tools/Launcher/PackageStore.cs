using System;
using System.Linq;
using System.IO;
using System.IO.Compression;
using System.Threading;
using System.Text;
using System.Text.RegularExpressions;
using System.Security.Cryptography;
using System.Collections.Generic;
using System.Globalization;

// Never patch a running game. Only a complete, signed directory can become a candidate.
internal sealed class PackageStore
{
    internal const string Folder="极速之境/";
    internal const string Game="Windows/Shanghai.exe";
    internal const string Binary="Windows/Shanghai/Binaries/Win64/Shanghai-Win64-Shipping.exe";
    internal readonly string Home, Cache;
    internal readonly Version Seed=new Version(BuildInfo.Seed);
    static readonly UTF8Encoding Utf8=new UTF8Encoding(false,true);
    internal PackageStore(string home) {
        Home=Path.GetFullPath(home);
        Cache=Path.Combine(Home,".jisu");
    }
    internal string Root(Version v) { return v==Seed ? Home : Path.Combine(Cache,"v"+v); }
    internal static string Local(string path,string name) { return Path.Combine(path,name.Replace('/','\\')); }
    internal string Executable(Version v) { return Local(Root(v), Game); }
    static void Need(bool ok) { if(!ok) throw new InvalidDataException("包内容与发行清单不符。"); }
    static void Plain(string path) { Need((File.GetAttributes(path)&FileAttributes.ReparsePoint)==0); }
    static void CheckName(string key) {
        Need(!String.IsNullOrEmpty(key) && key.Length<220 && !Path.IsPathRooted(key) && key.IndexOf('\\')<0);
        foreach(string word in key.Split('/')) {
            Need(word.Length>0 && word.IndexOfAny(Path.GetInvalidFileNameChars())<0 &&
                !word.EndsWith(".") && !word.EndsWith(" ") &&
                !Regex.IsMatch(word,@"^(con|prn|aux|nul|com[0-9]|lpt[0-9])(\.|$)",RegexOptions.IgnoreCase));
        }
    }
    sealed class Record { internal long Count; internal string Digest; }
    static Dictionary<string,Record> Read(byte[] list,byte[] sig,Version expected) {
        using(var rsa=RSA.Create()) {
            rsa.FromXmlString(BuildInfo.PublicKey);
            Need(rsa.VerifyData(list,Convert.FromBase64String(Encoding.ASCII.GetString(sig)),
                HashAlgorithmName.SHA256,RSASignaturePadding.Pkcs1));
        }
        string[] lines=Utf8.GetString(list).Split('\n');
        Need(lines.Length>=5 && lines.Length<=20002 && lines[0]=="JISU/1 "+expected && lines.Last()=="");
        var entries=new Dictionary<string,Record>(StringComparer.OrdinalIgnoreCase);
        long total=0;
        for(int i=1;i<lines.Length-1;i++) {
            string[] fields=lines[i].Split('\t');
            Need(fields.Length==3 && Regex.IsMatch(fields[0],"^[a-f0-9]{64}$"));
            CheckName(fields[2]);
            long n=long.Parse(fields[1],NumberStyles.None,CultureInfo.InvariantCulture);
            Need(n<=4000000000L && (total+=n)<=8000000000L);
            entries.Add(fields[2],new Record{Count=n,Digest=fields[0]});
        }
        Need(entries.ContainsKey(Game) && entries.ContainsKey(Binary) && entries.ContainsKey("极速之境.exe"));
        return entries;
    }
    static byte[] Metadata(ZipArchiveEntry entry,int limit) {
        Need(entry!=null && entry.Length>0 && entry.Length<=limit);
        using(var s=entry.Open())
        using(var rd=new BinaryReader(s)) {
            byte[] b=rd.ReadBytes((int)entry.Length);
            Need(b.Length==entry.Length && s.ReadByte()==-1);
            return b;
        }
    }
    static byte[] Bytes(string root,string file,int limit) {
        var p=Path.Combine(root,file);
        Plain(p);
        Need(new FileInfo(p).Length<=limit);
        return File.ReadAllBytes(p);
    }
    static void CheckHash(Stream src,Stream target,Record expected,CancellationToken token) {
        using(var sha=SHA256.Create()) {
            var data=new byte[131072];
            long size=0;
            int n;
            while((n=src.Read(data,0,data.Length))>0) {
                token.ThrowIfCancellationRequested();
                size+=n;
                Need(size<=expected.Count);
                sha.TransformBlock(data,0,n,null,0);
                if(target!=null)target.Write(data,0,n);
            }
            sha.TransformFinalBlock(data,0,0);
            Need(size==expected.Count && expected.Digest==BitConverter.ToString(sha.Hash).Replace("-","").ToLowerInvariant());
        }
    }
    internal static void Verify(string root,Version v,bool full) {
        Plain(root);
        var files=Read(Bytes(root,"update.manifest",4194304),Bytes(root,"update.sig",4096),v);
        foreach(var pair in files) {
            var path=Local(root,pair.Key);
            Plain(path);
            Need(new FileInfo(path).Length==pair.Value.Count);
            if(full || pair.Key==Game || pair.Key==Binary)
                using(var f=File.OpenRead(path)) CheckHash(f,null,pair.Value,CancellationToken.None);
        }
    }
    internal Version Current() {
        if(Directory.Exists(Cache)) {
            try {
                Plain(Cache);
                var versions=new List<Version>();
                foreach(var dir in Directory.GetDirectories(Cache,"v*")) {
                    var name=Path.GetFileName(dir);
                    Version v;
                    if(Version.TryParse(name.Substring(1),out v) && v.Build>=0 && v.Revision<0 && name=="v"+v && v>Seed)
                        versions.Add(v);
                }
                foreach(var v in versions.OrderByDescending(n=>n)) {
                    try { Verify(Root(v),v,true);return v; }
                    catch(Exception) { /* Ignore incomplete or damaged updates. */ }
                }
            }catch(IOException){}catch(UnauthorizedAccessException){}
        }
        return Seed;
    }
    static void SwitchDirectory(string source,string target,CancellationToken token) {
        // Windows can hold a newly closed executable for a brief indexing interval.
        for(int attempt=0;;attempt++){
            token.ThrowIfCancellationRequested();
            try { Directory.Move(source,target);return; }
            catch(IOException e) {
                int code=e.HResult&65535;
                if(attempt>=6 || (code!=5 && code!=32 && code!=33) || Directory.Exists(target))throw;
            }
            catch(UnauthorizedAccessException) {
                if(attempt>=6 || Directory.Exists(target))throw;
            }
            token.WaitHandle.WaitOne(50<<attempt);
        }
    }
    internal void Install(string zip,Version expected,CancellationToken token,Action<int> progress) {
        Need(expected>Current());
        Directory.CreateDirectory(Cache);
        Plain(Cache);
        var path=Path.Combine(Cache,"stage-"+Guid.NewGuid().ToString("N"));
        var ready=Root(expected);
        using(var archive=ZipFile.Open(zip,ZipArchiveMode.Read,Utf8)) {
            Need(archive.Entries.Count<=20002);
            var manifest=Metadata(archive.GetEntry(Folder+"update.manifest"),4194304);
            var sig=Metadata(archive.GetEntry(Folder+"update.sig"),4096);
            var files=Read(manifest,sig,expected);
            Need(files.Count+2==archive.Entries.Count);
            var unique=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            long sum=files.Values.Sum(i=>i.Count),done=0;
            foreach(var entry in archive.Entries) {
                Need(entry.FullName.StartsWith(Folder,StringComparison.Ordinal) && unique.Add(entry.FullName));
                string name=entry.FullName.Substring(Folder.Length);
                CheckName(name);
                if(name=="update.manifest" || name=="update.sig")continue;
                Need(files.ContainsKey(name) && entry.Length==files[name].Count);
            }
            var drive=new DriveInfo(Path.GetPathRoot(path));
            if(drive.AvailableFreeSpace<sum+33554432L)throw new IOException("磁盘可用空间不足。");
            Directory.CreateDirectory(path);
            try {
                Plain(path);
                foreach(var entry in archive.Entries) {
                    token.ThrowIfCancellationRequested();
                    string name=entry.FullName.Substring(Folder.Length);
                    if(name=="update.manifest" || name=="update.sig") continue;
                    string dest=Local(path,name);
                    Directory.CreateDirectory(Path.GetDirectoryName(dest));
                    using(var src=entry.Open())
                    using(var output=new FileStream(dest,FileMode.CreateNew,FileAccess.Write,FileShare.None))
                        CheckHash(src,output,files[name],token);
                    done+=entry.Length;
                    if(progress!=null)progress((int)(100L*done/Math.Max(sum,1L)));
                }
                File.WriteAllBytes(Path.Combine(path,"update.manifest"),manifest);
                File.WriteAllBytes(Path.Combine(path,"update.sig"),sig);
                token.ThrowIfCancellationRequested();
                // Preserve an already present but corrupted installation for inspection.
                if(Directory.Exists(ready)) {
                    Plain(ready);
                    SwitchDirectory(ready,Path.Combine(Cache,"damaged-"+Guid.NewGuid().ToString("N")),token);
                }
                SwitchDirectory(path,ready,token);
            } finally {
                // Only this invocation's fresh, private staging directory is disposable.
                if(Directory.Exists(path)) { Plain(path);Directory.Delete(path,true); }
            }
        }
    }
    internal void Fetch(ReleaseFeed.Item item,CancellationToken token,Action<long,long> progress,Action<int> verify) {
        Directory.CreateDirectory(Cache);
        Plain(Cache);
        var zip=Path.Combine(Cache,"incoming-"+Guid.NewGuid().ToString("N")+".zip");
        try{
            ReleaseFeed.Download(item,zip,progress,token);
            token.ThrowIfCancellationRequested();
            Install(zip,item.Version,token,verify);
        }finally{if(File.Exists(zip))File.Delete(zip);}
    }
    // Only retire a prior *verified* update, after a later build was used. Never touch
    // the original base, user settings, unknown files or non-package subdirectories.
    internal void Retire(Version v) {
        if(v<=Seed)return;
        Plain(Cache);
        var dir=Root(v);
        Verify(dir,v,true);
        var files=Read(Bytes(dir,"update.manifest",4194304),Bytes(dir,"update.sig",4096),v);
        var dirs=new HashSet<string>();
        foreach(var name in files.Keys) {
            string folder=Path.GetDirectoryName(Local(dir,name));
            while(folder!=dir) {
                Need(folder!=null && folder.StartsWith(dir+"\\",StringComparison.OrdinalIgnoreCase));
                Plain(folder);dirs.Add(folder);folder=Path.GetDirectoryName(folder);
            }
        }
        foreach(var name in files.Keys)File.Delete(Local(dir,name));
        File.Delete(Path.Combine(dir,"update.sig"));
        File.Delete(Path.Combine(dir,"update.manifest"));
        foreach(var path in dirs.OrderByDescending(x=>x.Length))if(!Directory.EnumerateFileSystemEntries(path).Any())Directory.Delete(path);
        if(!Directory.EnumerateFileSystemEntries(dir).Any())Directory.Delete(dir);
    }
}
