using System;
using System.IO;
using System.Threading;

// Check a full signed ZIP as if upgrading an older portable copy. No external traffic.
internal static class InstallTest {
    public static void Main(string[] args) {
        var store=new PackageStore(args[0]);
        var version=new Version(args[1]);
        if(Directory.Exists(store.Cache))throw new InvalidOperationException("Use a new test folder.");
        store.Install(args[2],version,CancellationToken.None,null);
        if(store.Current()!=version)throw new InvalidDataException("Activation failed.");
        PackageStore.Verify(store.Root(version),version,true);
        Console.WriteLine("PASS signed update {0} -> {1}",store.Seed,store.Current());
    }
}
