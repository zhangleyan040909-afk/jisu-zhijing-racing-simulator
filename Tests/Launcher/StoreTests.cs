using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Threading;

// Only compile in the store test executable, never in the production launcher.
internal static class BuildInfo
{
    public const string Seed = "1.0.0";
    public static string PublicKey;
}

internal static class StoreTests
{
    static readonly UTF8Encoding Utf8 = new UTF8Encoding(false, true);
    static string work;
    static RSA signer;
    static PackageStore store;
    static readonly Version V1 = new Version("1.0.0");
    static readonly Version V2 = new Version("2.0.0");
    static readonly Version V3 = new Version("3.0.0");
    const string Data = "Windows/Shanghai/Content/Paks/simulator.pak";
    static int count;

    static void Test(bool result, string message) {
        if (!result) throw new Exception("FAIL " + message);
        ++count;
    }

    static void Put(ZipArchive zip, string name, byte[] bytes) {
        var entry = zip.CreateEntry(PackageStore.Folder + name);
        using (var output = entry.Open()) output.Write(bytes, 0, bytes.Length);
    }

    static string Make(Version version, string mode = "", string extra = null) {
        string zipFile = Path.Combine(work, "fixture.zip");
        var files = new Dictionary<string, byte[]> {
            { "极速之境.exe", Utf8.GetBytes("INERT marker") },
            { PackageStore.Game, Utf8.GetBytes("NOT-EXECUTABLE " + version) },
            { PackageStore.Binary, Utf8.GetBytes("SIM " + version) },
            { Data, Utf8.GetBytes("test payload") },
            { "游戏说明.txt", Utf8.GetBytes("台架测试") }
        };
        if (extra != null) files.Add(extra, Utf8.GetBytes("filtered"));
        if (mode == "missing") files.Remove(PackageStore.Binary);
        var list = new StringBuilder("JISU/1 " + version + "\n");
        using (var file = File.Create(zipFile))
        using (var zip = new ZipArchive(file, ZipArchiveMode.Create, false, Utf8))
        using (var sha = SHA256.Create()) {
            foreach (var item in files) {
                byte[] body = item.Value;
                var digest = BitConverter.ToString(sha.ComputeHash(body)).Replace("-", "").ToLowerInvariant();
                list.Append(digest).Append('\t').Append(body.Length).Append('\t').Append(item.Key).Append('\n');
                if (mode == "modified" && item.Key == Data) body[0] ^= 1;
                Put(zip, item.Key, body);
            }
            if (mode == "unexpected") Put(zip, "extra.txt", new byte[] { 1 });
            var bytes = Utf8.GetBytes(list.ToString());
            var sig = signer.SignData(bytes, HashAlgorithmName.SHA256, RSASignaturePadding.Pkcs1);
            if (mode == "wrongkey") {
                using (var rogue = new RSACryptoServiceProvider(2048) { PersistKeyInCsp = false }) {
                    rogue.KeySize = 2048;
                    sig = rogue.SignData(bytes, HashAlgorithmName.SHA256, RSASignaturePadding.Pkcs1);
                }
            }
            if (mode == "sig") sig[0] ^= 1;
            if (mode == "badlist") bytes[0] ^= 1;
            Put(zip, "update.manifest", bytes);
            Put(zip, "update.sig", Encoding.ASCII.GetBytes(Convert.ToBase64String(sig)));
        }
        return zipFile;
    }

    static void Reject(Version expected, string zip, string reason) {
        Version previous = store.Current();
        bool blocked = false;
        try { store.Install(zip, expected, CancellationToken.None, null); }
        catch (InvalidDataException) { blocked = true; }
        catch (ArgumentException) { blocked = true; }
        catch (CryptographicException) { blocked = true; }
        Test(blocked && previous == store.Current(), reason);
        Test(Directory.GetDirectories(store.Cache, "stage-*").Length == 0, "staging cleaned");
    }

    static void Run() {
        Test(store.Current() == V1, "fallback to seed");
        var seedPath = store.Executable(V1);
        Directory.CreateDirectory(Path.GetDirectoryName(seedPath));
        File.WriteAllText(seedPath, "unchanged");
        int pct = 0;
        store.Install(Make(V2), V2, CancellationToken.None, delegate(int p) {
            Test(p >= pct && p <= 100, "progress"); pct = p;
        });
        Test(pct == 100 && store.Current() == V2, "valid upgrade");
        PackageStore.Verify(store.Root(V2), V2, true);
        Reject(V1, Make(V1), "older");
        Reject(V2, Make(V2), "same version");
        Reject(V3, Make(V2), "mismatched version");
        foreach (string mode in new[] {"sig","wrongkey","badlist","modified","missing","unexpected"})
            Reject(V3, Make(V3, mode), mode);
        foreach (string invalid in new[] {"../escape.txt","Windows/../../escape.txt","/escape.txt",
            "Windows/./foo","Windows/foo.","Windows/aux.txt","Windows/nul","Windows/a:b","Windows/foo ",
            "Windows//foo","Windows" + (char)92 + "bad","Windows/SHANGHAI.EXE"})
            Reject(V3, Make(V3, "", invalid), invalid);
        Test(!File.Exists(Path.Combine(work, "escape.txt")) &&
             !File.Exists(Path.Combine(store.Cache, "escape.txt")), "no escaped file");

        foreach (bool early in new[] { true, false }) {
            bool cancelled = false;
            using (var cts = new CancellationTokenSource()) {
                if (early) cts.Cancel();
                try { store.Install(Make(V3), V3, cts.Token, delegate(int p) { if (p >= 100) cts.Cancel(); }); }
                catch (OperationCanceledException) { cancelled = true; }
            }
            Test(cancelled && store.Current() == V2 &&
                 Directory.GetDirectories(store.Cache, "stage-*").Length == 0, "cancel rollback");
        }
        store.Install(Make(V3), V3, CancellationToken.None, null);
        Test(store.Current() == V3, "two updates");
        string damaged = PackageStore.Local(store.Root(V3), Data);
        var bytes = File.ReadAllBytes(damaged);
        bytes[0] ^= 1;
        File.WriteAllBytes(damaged, bytes);
        Test(store.Current() == V2, "damaged cache rollback");
        bool refused = false;
        try { store.Retire(V3); } catch (InvalidDataException) { refused = true; }
        Test(refused && File.Exists(damaged), "corrupt cache not deleted");
        store.Install(Make(V3), V3, CancellationToken.None, null);
        Test(store.Current() == V3 && Directory.GetDirectories(store.Cache, "damaged-*").Length == 1,
             "repair with quarantine");
        var save = Path.Combine(store.Root(V2), "Windows", "player.save");
        File.WriteAllText(save, "kept");
        store.Retire(V2);
        store.Retire(V1);
        Test(File.ReadAllText(save) == "kept" && !File.Exists(store.Executable(V2)) &&
             File.ReadAllText(seedPath) == "unchanged" && store.Current() == V3, "selective retirement");
        File.Delete(store.Executable(V3));
        Test(store.Current() == V1, "fallback to seed on damage");
    }

    public static void Main() {
        try { Execute(); }
        catch(Exception e) {
            Console.Error.WriteLine(e.GetType().FullName);
            Console.Error.WriteLine(e.Message);
            Console.Error.WriteLine(e.StackTrace);
            Environment.ExitCode=1;
        }
    }

    static void Execute() {
        work = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "case-" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(work);
        store = new PackageStore(work);
        using (signer = new RSACryptoServiceProvider(2048) { PersistKeyInCsp = false }) {
            signer.KeySize = 2048;
            BuildInfo.PublicKey = signer.ToXmlString(false);
            Run();
        }
        Console.WriteLine("PASS {0} checks: updates, cancellation, release pinning, signatures, paths, rollback, recovery, selective retire", count);
    }
}
