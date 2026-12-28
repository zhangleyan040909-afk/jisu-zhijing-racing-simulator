using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Net;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;

// The feed discovers versions. Only the launcher's pinned public key authorizes a game.
internal static class ReleaseFeed
{
    const string Repo = "zhangleyan040909-afk/jisu-zhijing-racing-simulator";
    const string Latest = "https://api.github.com/repos/" + Repo + "/releases/latest";
    const long MaxZip = 2000000000L;
    const int MaxJson = 1024 * 1024;
    public sealed class Item
    {
        public Version Version;
        public string Url;
        public long Size;
        internal string Digest;
    }

    static string Name(Version v) { return "Shanghai-" + v + "-Win64.zip"; }
    static string Asset(Version v)
    {
        return "https://github.com/" + Repo + "/releases/download/v" + v + "/" + Name(v);
    }

    static Item Parse(string json, Version current)
    {
        var parsed = new JavaScriptSerializer { MaxJsonLength = MaxJson, RecursionLimit = 32 };
        var data = (IDictionary<string,object>)parsed.DeserializeObject(json);
        if ((bool)data["draft"] || (bool)data["prerelease"]) return null;
        var tag = data["tag_name"] as string;
        Version v;
        if (string.IsNullOrEmpty(tag) || tag[0] != 'v' || !Version.TryParse(tag.Substring(1), out v)
            || v.Build < 0 || v.Revision >= 0 || tag != "v" + v)
            throw new InvalidDataException("Unexpected release tag.");
        if (v <= current) return null;

        Item found = null;
        foreach (var value in (object[])data["assets"])
        {
            var a = (IDictionary<string,object>)value;
            if (Name(v) != (a["name"] as string)) continue;
            if (found != null || (a["state"] as string) != "uploaded"
                || (a["browser_download_url"] as string) != Asset(v) || !(a["size"] is int))
                throw new InvalidDataException("Unexpected release asset.");
            int size = (int)a["size"];
            if (size <= 0 || size > MaxZip) throw new InvalidDataException("Invalid release size.");
            object digest;
            string expected = null;
            if (a.TryGetValue("digest", out digest) && digest != null)
            {
                string text = digest as string;
                if (text == null || text.Length != 71 || !text.StartsWith("sha256:", StringComparison.Ordinal))
                    throw new InvalidDataException("Unexpected asset digest.");
                expected = text.Substring(7);
                foreach (char c in expected)
                    if (!Uri.IsHexDigit(c)) throw new InvalidDataException("Invalid SHA-256.");
            }
            found = new Item { Version = v, Url = Asset(v), Size = size, Digest = expected };
        }
        if (found == null) throw new InvalidDataException("Missing release ZIP.");
        return found;
    }

    static HttpWebRequest Request(Uri url, bool check)
    {
        ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
        var req = (HttpWebRequest)WebRequest.Create(url);
        // HttpWebRequest uses the Windows user's proxy settings by default.
        req.AllowAutoRedirect = false;
        req.UseDefaultCredentials = false;
        req.UserAgent = "JisuZhijing-Win64/1.0";
        req.Accept = check ? "application/vnd.github+json" : "application/octet-stream";
        req.CachePolicy = new System.Net.Cache.RequestCachePolicy(System.Net.Cache.RequestCacheLevel.NoCacheNoStore);
        req.Timeout = check ? 6500 : 15000;
        req.ReadWriteTimeout = check ? 6500 : 30000;
        return req;
    }

    static HttpWebResponse Send(HttpWebRequest req)
    {
        try { return (HttpWebResponse)req.GetResponse(); }
        catch (WebException e) { if (e.Response != null) e.Response.Close(); throw; }
    }

    // A shared network can exhaust GitHub's anonymous API allowance. The public
    // latest-release redirect needs no token, and doesn't transfer the game.
    static Version LatestTag(CancellationToken token)
    {
        string prefix="https://github.com/"+Repo+"/releases/tag/v";
        var req=Request(new Uri("https://github.com/"+Repo+"/releases/latest"),true);
        req.Method="HEAD";req.Accept="*/*";req.Timeout=4000;
        using(token.Register(req.Abort))
        using(var response=Send(req))
        {
            var url=response.Headers["Location"];
            Version v;
            if((int)response.StatusCode!=302 || url==null || !url.StartsWith(prefix,StringComparison.Ordinal)
                || !Version.TryParse(url.Substring(prefix.Length),out v) || v.Build<0 || v.Revision>=0 || prefix+v!=url)
                throw new InvalidDataException("Unexpected latest redirect.");
            return v;
        }
    }

    static Item CheckAsset(Version v,CancellationToken token)
    {
        var url=new Uri(Asset(v));
        for(int i=0;i<4;i++) {
            token.ThrowIfCancellationRequested();
            var req=Request(url,true);
            req.Method="HEAD";req.Accept="*/*";
            using(token.Register(req.Abort))
            using(var response=Send(req)) {
                int code=(int)response.StatusCode;
                if(code==301 || code==302 || code==303 || code==307 || code==308){
                    url=Redirect(response.Headers["Location"]);continue;
                }
                if(code!=200 || response.ContentLength<1 || response.ContentLength>MaxZip)
                    throw new InvalidDataException("Invalid update size.");
                return new Item{Version=v,Url=Asset(v),Size=response.ContentLength};
            }
        }
        throw new InvalidDataException("Too many redirects.");
    }

    public static Item Check(Version current,CancellationToken token)
    {
        token.ThrowIfCancellationRequested();
        using(var timeout=CancellationTokenSource.CreateLinkedTokenSource(token)) {
            timeout.CancelAfter(16000);
            var t=timeout.Token;
            Version v=null;
            try{v=LatestTag(t);}
            catch(WebException){t.ThrowIfCancellationRequested();}
            catch(InvalidDataException){t.ThrowIfCancellationRequested();}
            if(v!=null && v<=current)return null;
            try{return Api(current,t);}
            catch(WebException){
                t.ThrowIfCancellationRequested();
                if(v==null)throw;
                return CheckAsset(v,t);
            }
        }
    }

    static Item Api(Version current, CancellationToken token)
    {
        token.ThrowIfCancellationRequested();
        var req = Request(new Uri(Latest), true);
        using (var deadline = CancellationTokenSource.CreateLinkedTokenSource(token))
        {
            deadline.CancelAfter(7500);
            try
            {
                using (deadline.Token.Register(req.Abort))
                using (var response = Send(req))
                {
                    if (response.StatusCode != HttpStatusCode.OK || response.ContentLength > MaxJson)
                        throw new InvalidDataException("Invalid GitHub response.");
                    using (var stream = response.GetResponseStream())
                    using (var bytes = new MemoryStream())
                    {
                        byte[] buffer = new byte[8192];
                        int n;
                        while ((n = stream.Read(buffer, 0, buffer.Length)) > 0)
                        {
                            deadline.Token.ThrowIfCancellationRequested();
                            if (bytes.Length + n > MaxJson) throw new InvalidDataException("Release JSON too large.");
                            bytes.Write(buffer, 0, n);
                        }
                        deadline.Token.ThrowIfCancellationRequested();
                        return Parse(new UTF8Encoding(false, true).GetString(bytes.ToArray()), current);
                    }
                }
            }
            catch
            {
                token.ThrowIfCancellationRequested();
                if (deadline.IsCancellationRequested) throw new TimeoutException("Release check timed out.");
                throw;
            }
        }
    }

    static Uri Redirect(string location)
    {
        Uri target;
        if (!Uri.TryCreate(location, UriKind.Absolute, out target) || target.Scheme != Uri.UriSchemeHttps
            || target.Port != 443 || target.UserInfo.Length != 0 || target.Fragment.Length != 0
            || (target.Host != "release-assets.githubusercontent.com" && target.Host != "objects.githubusercontent.com"
                && target.Host != "github-releases.githubusercontent.com"))
            throw new InvalidDataException("Unexpected redirect.");
        return target;
    }

    static void Copy(Stream source, FileStream output, Item item, Action<long,long> progress, CancellationToken token)
    {
        long count = 0;
        byte[] buffer = new byte[131072];
        using (var hash = SHA256.Create())
        {
            var notify = Stopwatch.StartNew();
            int n;
            while ((n = source.Read(buffer, 0, buffer.Length)) > 0)
            {
                token.ThrowIfCancellationRequested();
                count += n;
                if (count > item.Size) throw new InvalidDataException("Oversize ZIP.");
                output.Write(buffer, 0, n);
                hash.TransformBlock(buffer, 0, n, null, 0);
                if (progress != null && notify.ElapsedMilliseconds >= 100)
                {
                    progress(count, item.Size);
                    notify.Restart();
                }
            }
            token.ThrowIfCancellationRequested();
            if (count != item.Size) throw new InvalidDataException("Incomplete ZIP.");
            hash.TransformFinalBlock(buffer, 0, 0);
            if (item.Digest != null && !string.Equals(BitConverter.ToString(hash.Hash).Replace("-", ""),
                item.Digest, StringComparison.OrdinalIgnoreCase)) throw new InvalidDataException("SHA-256 mismatch.");
            output.Flush(true);
            if (progress != null) progress(count, item.Size);
        }
    }

    public static void Download(Item item, string destination, Action<long,long> progress, CancellationToken token)
    {
        token.ThrowIfCancellationRequested();
        if (item.Size < 1 || item.Size > MaxZip || item.Version == null || item.Url != Asset(item.Version))
            throw new InvalidDataException("Invalid download.");
        var url = new Uri(item.Url);
        string partial = destination + "." + Guid.NewGuid().ToString("N") + ".part";
        bool created = false;
        try
        {
            for (int i = 0; i < 4; ++i)
            {
                token.ThrowIfCancellationRequested();
                var req = Request(url, false);
                using (token.Register(req.Abort))
                using (var response = Send(req))
                {
                    int code = (int)response.StatusCode;
                    if (code == 301 || code == 302 || code == 303 || code == 307 || code == 308)
                    {
                        url = Redirect(response.Headers["Location"]);
                        continue;
                    }
                    if (code != 200 || (response.ContentLength >= 0 && response.ContentLength != item.Size))
                        throw new InvalidDataException("Invalid download response.");
                    using (var stream = response.GetResponseStream())
                    using (var output = new FileStream(partial, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                    {
                        created = true;
                        Copy(stream, output, item, progress, token);
                    }
                    token.ThrowIfCancellationRequested();
                    File.Move(partial, destination);
                    created = false;
                    return;
                }
            }
            throw new InvalidDataException("Too many redirects.");
        }
        catch
        {
            if (created) { try { File.Delete(partial); } catch (IOException) { } }
            token.ThrowIfCancellationRequested();
            throw;
        }
    }
}
