using System;
using System.Threading;
using System.IO;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.Reflection;
using System.Net;
using System.Threading.Tasks;
using System.Text;
using System.Runtime.InteropServices;

internal sealed class Launcher : Form {
    readonly PackageStore store;
    readonly CancellationTokenSource skip=new CancellationTokenSource();
    readonly Button play=new Button();
    readonly Image mark;
    readonly Font title=new Font("Microsoft YaHei UI",23,FontStyle.Bold,GraphicsUnit.Pixel);
    readonly Font body=new Font("Microsoft YaHei UI",14,FontStyle.Regular,GraphicsUnit.Pixel);
    readonly Font mono=new Font("Consolas",14,FontStyle.Bold,GraphicsUnit.Pixel);
    readonly Color silver=Color.FromArgb(165,177,195);
    string caption="正在读取本地版本",details="上海国际赛车场",version;
    int percent=-1;
    bool quit,finishing;
    const string NameText="极速之境";
    [DllImport("user32.dll")]static extern bool ReleaseCapture();
    [DllImport("user32.dll")]static extern IntPtr SendMessage(IntPtr h,int msg,IntPtr w,IntPtr l);

    Launcher(PackageStore s) {
        store=s;version=BuildInfo.Seed;
        Text=NameText; FormBorderStyle=FormBorderStyle.None;
        StartPosition=FormStartPosition.CenterScreen;
        BackColor=Color.FromArgb(15,18,24);DoubleBuffered=true;
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        using(var str=Assembly.GetExecutingAssembly().GetManifestResourceStream("Mark"))
        using(var bmp=Image.FromStream(str)) mark=new Bitmap(bmp);
        ScaleFactor=CreateScale();
        ClientSize=new Size(Px(548),Px(214));
        Button stop=new Button();
        StyleButton(stop,500,9,38,32,"×",Color.FromArgb(15,18,24));
        stop.Click+=(o,e)=>Close();
        StyleButton(play,402,140,116,40,"直接启动",Color.FromArgb(205,28,46));
        play.Click+=(o,e)=>{play.Enabled=false;play.Text="准备启动";skip.Cancel();};
        Shown+=async (o,e)=>await Run();
        MouseDown+=(o,e)=>{if(e.Button==MouseButtons.Left){ReleaseCapture();SendMessage(Handle,0xA1,new IntPtr(2),IntPtr.Zero);}};
        FormClosing+=(o,e)=>{if(!finishing){quit=true;skip.Cancel();e.Cancel=true;Hide();}};
        KeyPreview=true;
        KeyDown+=(o,e)=>{if(e.KeyCode==Keys.Escape)Close();};
    }
    readonly float ScaleFactor;
    float CreateScale(){using(var g=CreateGraphics())return g.DpiX/96f;}
    int Px(int n){return (int)Math.Round(n*ScaleFactor);}
    void StyleButton(Button b,int x,int y,int w,int h,string text,Color color) {
        b.Bounds=new Rectangle(Px(x),Px(y),Px(w),Px(h));b.Text=text;
        b.FlatStyle=FlatStyle.Flat;b.FlatAppearance.BorderSize=0;
        b.BackColor=color;b.ForeColor=Color.White;
        b.Font=new Font("Microsoft YaHei UI",Px(14),FontStyle.Bold,GraphicsUnit.Pixel);
        b.Cursor=Cursors.Hand;Controls.Add(b);
    }
    protected override void OnPaint(PaintEventArgs e) {
        base.OnPaint(e);
        Graphics g=e.Graphics;g.ScaleTransform(ScaleFactor,ScaleFactor);
        g.SmoothingMode=SmoothingMode.AntiAlias;
        g.InterpolationMode=InterpolationMode.HighQualityBicubic;
        g.TextRenderingHint=System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;
        using(var ink=new SolidBrush(silver))
        using(var red=new SolidBrush(Color.FromArgb(242,41,60)))
        using(var rail=new SolidBrush(Color.FromArgb(46,53,64))) {
            g.FillRectangle(rail,0,0,548,3);g.FillRectangle(red,0,0,125,3);
            g.DrawImage(mark,29,25,70,70);
            g.DrawString(NameText,title,Brushes.White,112,32);
            g.DrawString("上海国际赛车场",body,ink,113,67);
            g.DrawString("V"+version,mono,ink,411,67);
            g.FillRectangle(rail,30,115,488,3);
            if(percent>=0)g.FillRectangle(red,30,115,488*Math.Min(100,percent)/100f,3);
            else for(int i=0;i<3;i++)g.FillPolygon(red,new Point[]{new Point(30+12*i,118),new Point(33+12*i,110),new Point(41+12*i,110),new Point(38+12*i,118)});
            g.DrawString(caption,body,Brushes.White,28,137);
            g.DrawString(details,body,ink,28,165);
            using(var p=new Pen(Color.FromArgb(66,75,91)))g.DrawRectangle(p,0,0,547,213);
        }
    }
    void ShowState(string a,string b,int p) {caption=a;details=b;percent=p;Invalidate();}
    void Post(string a,string b,int p) {
        BeginInvoke((Action)(()=>{if(!skip.IsCancellationRequested)ShowState(a,b,p);}));
    }
    async Task Run() {
        Version current=store.Seed,chosen=current;
        try{
            current=await Task.Run(()=>store.Current());chosen=current;
            version=current.ToString();
            if(quit)return;
            bool hold=false;
            try {
                ShowState("正在检查游戏更新","可直接进入本地版本",-1);
                var offer=await Task.Run(()=>ReleaseFeed.Check(current,skip.Token));
                if(offer!=null) {
                    string action="正在下载  v"+offer.Version;
                    ShowState(action,"正在连接 GitHub",0);
                    await Task.Run(()=>store.Fetch(offer,skip.Token,
                        (a,b)=>Post(action,String.Format("{0:N1} / {1:N1} MB     {2}%",a/1000000.0,b/1000000.0,a*100/b),(int)(a*100/b)),
                        p=>Post("正在校验新版文件","检查发行签名和游戏内容    "+p+"%",p)));
                    chosen=offer.Version;version=chosen.ToString();
                    ShowState("更新完成","正在进入赛道",100);
                } else ShowState("已是最新正式版","正在启动游戏",100);
            }catch(Exception ex) {
                bool cancelled=skip.IsCancellationRequested;
                bool web=ex is WebException || ex is TimeoutException;
                ShowState(cancelled?"本次已跳过更新":web?"暂时无法连接 GitHub":"更新未通过检查",
                          "将启动本地版本  v"+current,0);
                hold=!cancelled;
            }
            if(hold && !quit)await Task.Delay(1500);
            if(quit)return;
            play.Enabled=false;
            if(!skip.IsCancellationRequested)await Task.Delay(380);
            if(quit)return;
            bool failed=false;
            try{
                await Task.Run(()=>StartGame(store,chosen,null));
            }catch(Exception){
                if(chosen==store.Seed)throw;
                failed=true;
            }
            if(failed){
                Version fallback=chosen!=current?current:store.Seed;
                ShowState("新版未能正常启动","正在回到  v"+fallback,0);
                await Task.Delay(900);
                if(!quit)await Task.Run(()=>StartGame(store,fallback,null));
                return;
            }
            if(chosen>current && current>store.Seed) {
                try{await Task.Run(()=>store.Retire(current));}catch(Exception){/* preserve unknown files */}
            }
        }catch(Exception){
            if(!quit)MessageBox.Show("无法启动游戏。请先完整解压 ZIP，并保留 Windows 文件夹。请检查显卡和 Microsoft VC++ x64 运行库。",NameText,MessageBoxButtons.OK,MessageBoxIcon.Warning);
        }finally{finishing=true;Close();}
    }
    // Pass only supported controller flags to the UE bootstrap. Do not
    // forward arbitrary paths, console commands or verification arguments.
    static string WheelArguments(string[] args) {
        var parts=new System.Collections.Generic.List<string>();
        bool wheel=false;
        foreach(string arg in args){
            if(String.Equals(arg,"-Wheel",StringComparison.OrdinalIgnoreCase))wheel=true;
            if(System.Text.RegularExpressions.Regex.IsMatch(arg,
                @"\A-(Wheel(FFB)?|(GasAxis|BrakeAxis)=[1-7]|Wheel(Range|Lock)=[1-9][0-9]{1,3})\z",
                System.Text.RegularExpressions.RegexOptions.IgnoreCase|System.Text.RegularExpressions.RegexOptions.CultureInvariant))
                parts.Add(arg);
        }
        return wheel?String.Join(" ",parts.ToArray()):"";
    }
    static void StartGame(PackageStore s,Version v,string test) {
        string exe=s.Executable(v);
        if(!File.Exists(exe)|| !File.Exists(PackageStore.Local(s.Root(v),PackageStore.Binary)))throw new FileNotFoundException();
        var info=new ProcessStartInfo(exe){WorkingDirectory=Path.GetDirectoryName(exe),UseShellExecute=false};
        info.Arguments=WheelArguments(Environment.GetCommandLineArgs());
        if(test!=null){
            info.Arguments="-ShanghaiCapture -RenderOffscreen -Windowed -ResX=1280 -ResY=720 -muteaudio -unattended -nosplash -NoScreenMessages -corelimit=4 -UserDir=\""+test+"\"";
            info.WindowStyle=ProcessWindowStyle.Hidden;
        }
        using(var game=Process.Start(info)){
            if(game==null)throw new IOException();
            bool exited=game.WaitForExit(test==null?1800:240000);
            if(test!=null&&!exited)throw new TimeoutException();
            if(exited&&game.ExitCode!=0)throw new IOException();
        }
    }
    [STAThread]
    static int Main(string[] args) {
        try{
            var s=new PackageStore(AppDomain.CurrentDomain.BaseDirectory);
            if(args.Length==1 && args[0]=="--verify"){PackageStore.Verify(s.Home,s.Seed,true);return 0;}
            if(args.Length==1 && args[0]=="--check-only")
                return ReleaseFeed.Check(s.Current(),CancellationToken.None)==null ? 0 : 2;
            if(args.Length==1 && args[0]=="--verify-game"){
                string test=Path.Combine(s.Home,"QA-"+Guid.NewGuid().ToString("N"));
                Directory.CreateDirectory(test);
                StartGame(s,s.Current(),test);
                return File.ReadAllText(Path.Combine(test,@"Saved\ShanghaiCapture\Acceptance.txt")).StartsWith("PASS cars=6")?0:3;
            }
            bool owner;
            using(var guard=new Mutex(true,@"Local\JisuZhijing.GameStart",out owner)){
                if(!owner)return 0;
                Application.EnableVisualStyles();
                Application.SetCompatibleTextRenderingDefault(false);
                if(Process.GetProcessesByName("Shanghai-Win64-Shipping").Length!=0) {
                    MessageBox.Show("游戏已经在运行，请先返回游戏或关闭原来的窗口。",NameText);return 0;
                }
                Application.Run(new Launcher(s));
            }
            return 0;
        }catch(Exception){return 1;}
    }
}
