# Rebuild the launcher tile from the game's own silver "上" and red apex contours.
# Only System.Drawing and the C# compiler shipped with .NET Framework are needed.
$ErrorActionPreference='Stop'
$sandbox=Join-Path (Split-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) -Parent) '.local\launch25\art'
New-Item -ItemType Directory -Path $sandbox -Force |Out-Null
$compiler=Join-Path $env:SystemRoot 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$oldTmp=$env:TMP
$oldTemp=$env:TEMP
try {
    $env:TEMP=$env:TMP=$sandbox
    $source=@'
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

class RacingTile {
    static Color Ink(int rgb) {return Color.FromArgb(255,rgb>>16,(rgb>>8)&255,rgb&255);}
    static int Byte(double v) {return Math.Min(255, Math.Max(0, (int)(v+.5)));}
    static double Clamp(double v) {return v<0?0:v>1?1:v;}
    static double Square(double v) {return v*v;}
    static double Spot(double dx,double dy,double a,double b) {return Math.Exp(-Square(dx/a)-Square(dy/b));}
    // Rounded-box signed distance gives continuous metal highlights around all four corners.
    static Bitmap Enamel(int px,int output) {
        var image=new Bitmap(px,px,PixelFormat.Format32bppArgb);
        var data=image.LockBits(new Rectangle(0,0,px,px),ImageLockMode.WriteOnly,image.PixelFormat);
        byte[] row=new byte[data.Stride];
        for(int j=0;j<px;++j) {
            double y=(j+.5)*256/px;
            for(int i=0;i<px;++i) {
                double x=(i+.5)*256/px;
                double a=Math.Abs(x-128)-75, b=Math.Abs(y-128)-75;
                double d=50-Math.Sqrt(Square(Math.Max(a,0))+Square(Math.Max(b,0)))-Math.Min(Math.Max(a,b),0);
                int k=i*4;
                row[k+3]=(byte)(d<0?0:255);
                if(d<0)continue;
                double upper=Spot(x-55,y-7,110,88), lower=Spot(x-209,y-183,97,61);
                double light=5+33*upper+7*Spot(x-223,y-232,102,60);
                double heat=lower*23+13*Spot(x-93,y-209,73,21);
                // Two-over-two twill. Fade the weave out at small sizes to prevent moire.
                if(output>=96 && d>7) {
                    double u=(x+.38*y)/3.6+20, v=(y-.38*x)/3.6+40;
                    bool cross=((int)(Math.Floor(u)+Math.Floor(v))%4)<2;
                    double t=cross?u:v;
                    double strand=Math.Sin(Math.PI*(t-Math.Floor(t)));
                    light+=(cross?4.7:1.7)*strand*strand*(1+upper);
                }
                double r=light*.94+heat, g=light*1.1+2+heat*.08, bl=light*1.35+6+heat*.14;
                if(d<=7) {
                    double exposure=1.4*Spot(x-40,y-16,45,33)+Spot(x-182,y-1,70,22)
                                 +.85*Spot(x-6,y-135,17,74)+.27*Spot(x-222,y-242,41,34);
                    double edge=d<1.2?14:d<2.25?78+101*exposure:d<5.25?25+38*exposure:
                                d<6.25?5:12+13*exposure;
                    r=edge*.93+heat*.55;g=edge*1.03;bl=edge*1.18;
                } else {
                    double rim=Clamp((d-7)/8)*.39+.61;
                    r*=rim;g*=rim;bl*=rim;
                }
                row[k]=(byte)Byte(bl);row[k+1]=(byte)Byte(g);row[k+2]=(byte)Byte(r);
            }
            Marshal.Copy(row,0,IntPtr.Add(data.Scan0,j*data.Stride),row.Length);
        }
        image.UnlockBits(data);
        return image;
    }
    static GraphicsPath Poly(params float[] coords) {
        var points=new PointF[coords.Length/2];
        for(int i=0;i<points.Length;++i)points[i]=new PointF(coords[2*i],coords[2*i+1]);
        var p=new GraphicsPath(); p.AddPolygon(points); return p;
    }
    static void Face(Graphics g, GraphicsPath path,float x,float y,float sx,float sy,params int[] colors) {
        var blend=new ColorBlend(colors.Length);
        for(int i=0;i<colors.Length;++i){
            blend.Colors[i]=Ink(colors[i]);blend.Positions[i]=(float)i/(colors.Length-1);
        }
        using(var brush=new LinearGradientBrush(new PointF(x,y),new PointF(sx,sy),blend.Colors[0],blend.Colors[1])) {
            brush.InterpolationColors=blend;
            brush.WrapMode=WrapMode.TileFlipXY;
            g.FillPath(brush,path);
        }
    }
    static void Edge(Graphics g,int rgb,float weight,params float[] xy) {
        using(var pen=new Pen(Ink(rgb),weight))
            for(int i=2;i<xy.Length;i+=2)g.DrawLine(pen,xy[i-2],xy[i-1],xy[i],xy[i+1]);
    }
    static void Accent(Graphics g,float x,float y,int rgb,float rx,float ry, int alpha) {
        using(var oval=new GraphicsPath()) {
            oval.AddEllipse(x-rx,y-ry,rx*2,ry*2);
            using(var glow=new PathGradientBrush(oval)) {
                glow.CenterColor=Color.FromArgb(alpha,Ink(rgb));
                glow.SurroundColors=new[]{Color.FromArgb(0,Ink(rgb))};
                g.FillPath(glow,oval);
            }
        }
    }
    static void Stack(Graphics g,GraphicsPath p,int depth,bool red) {
        for(int j=14;j>=2;j-=2) {
            var state=g.Save();g.TranslateTransform(1,j*.5f+depth);
            using(var pen=new Pen(Color.FromArgb(27,0,0,0),j)) {
                pen.LineJoin=LineJoin.Round;g.DrawPath(pen,p);
            }
            g.Restore(state);
        }
        if(red){
            // Join the lower edge as a single face and taper back to the tip.
            using(var side=new GraphicsPath()) {
                side.AddLine(5,118,184,98);
                side.AddBezier(184,98,195,97,202,93,212,78);
                side.AddLine(212,78,205,93);
                side.AddBezier(205,93,201,99,194,102,184,103);
                side.CloseFigure();
                Face(g,side,0,0,214,0,0x500513,0x89091B,0x4A0010,0xBB0010,0x650011);
            }
            return;
        }
        for(int j=depth;j>=1;--j) {
            var state=g.Save();g.TranslateTransform(0,j);
            Face(g,p,12,89,189,23,0x182230,0x56677A,0x1E2938,0x6A7585,0x192330);
            g.Restore(state);
        }
    }
    static void Emblem(Graphics g,int size) {
        // The original 214 x 116 brand coordinate system. Use separate optical
        // cuts at low DPI so the red hairpin and the crossbar survive at 16 px.
        bool small=size<=32;
        g.TranslateTransform(small?14:19,small?41:43);
        g.ScaleTransform(small?1.065f:1.027f,small?1.48f:1.42f);
        using(var mast=small?Poly(66,76,101,10,136,0,120,32,184,32,173,51,110,51,97,74):
                             Poly(70,77,104,11,134,0,117,34,183,34,173,50,109,50,96,75))
        using(var blade=small?Poly(0,109,16,87,179,76,170,82):Poly(0,109,17,89,182,76,175,81))
        using(var turn=new GraphicsPath()) {
            turn.AddLine(5,118,180,85);
            turn.AddBezier(180,85,188,84,192,81,194,76);
            turn.AddBezier(194,76,196,72,194,71,188,70);
            turn.AddLine(188,70,small?125:138,59);
            turn.AddLine(small?125:138,59,203,64);
            turn.AddBezier(203,64,215,65,217,70,212,78);
            turn.AddLine(212,78,205,90);
            turn.AddBezier(205,90,201,96,194,99,184,100);
            turn.CloseFigure();
            if(!small){
                Accent(g,161,91,0xFF1029,60,20,85);
                Stack(g,mast,4,false);Stack(g,blade,2,false);Stack(g,turn,3,true);
            }
            Face(g,mast,68,76,159,-3,0xADBED2,0xFBFFFF,0xC4D3E3,0xFFFFFF,0xD5E1EC);
            Face(g,blade,0,110,148,45,0x889CAF,0xE0E9F3,0xFFFFFF,0xA7BBCC,0xFBFFFF);
            Face(g,turn,6,112,209,72,0xBF000E,0xFD1C2D,0xFF3A3D,0xFC0816,0xFF2E31,0xD3000F);
            if(!small) {
                using(var head=Poly(104,11,134,0,117,34,98,46))
                    Face(g,head,105,10,128,33,0xFFFFFF,0xF4FCFF,0xCDDBE9);
                using(var flank=Poly(98,46,117,34,183,34,173,50,109,50))
                    Face(g,flank,98,53,178,28,0xACBECF,0xE2ECF4,0xFFFFFF,0xC4D1DF);
                using(var facet=Poly(70,77,104,11,134,0,109,14))
                    Face(g,facet,94,10,84,70,0xFFFFFF,0xD9E4EB,0xA3BDD4);
                using(var chamfer=Poly(70,77,94,71,108,47,173,47,183,34,173,50,109,50,96,75))
                    Face(g,chamfer,73,76,167,35,0x4C6073,0x9FB3C8,0x55677A,0xD8E5EF);
                using(var face=Poly(0,109,17,89,182,76,22,91))
                    Face(g,face,15,95,150,79,0xEEF9FF,0xFFFFFF,0x8BA4BE);
                using(var crest=Poly(5,118,180,85,189,82,171,89))
                    Face(g,crest,7,111,178,89,0xFF2D31,0xFF9A8F,0xFF5761);
                using(var side=Poly(138,59,203,64,198,67,188,70))
                    Face(g,side,152,60,200,70,0xFF2227,0xFF7167,0xFF161A);
                Edge(g,0xFFFFFF,.88f,71,76,104,11,133,0);
                Edge(g,0xFFFFFF,.8f,117,34,182,34);
                Edge(g,0xF6FDFF,.7f,17,89,181,76);
                Edge(g,0xFFA49A,.73f,23,114.6f,180,85);
                Accent(g,194,89,0xFF613C,14,3,84);
            }
        }
    }
    static Bitmap Raster(int n) {
        int resolution=n<=64?512:n<=128?768:n<=256?1024:1536;
        var target=new Bitmap(n,n,PixelFormat.Format32bppArgb);
        using(var image=Enamel(resolution,n)) {
            using(var g=Graphics.FromImage(image)){
                g.SmoothingMode=SmoothingMode.AntiAlias;
                g.PixelOffsetMode=PixelOffsetMode.HighQuality;
                g.ScaleTransform(resolution/256f,resolution/256f);
                Emblem(g,n);
            }
            using(var g=Graphics.FromImage(target)){
                g.InterpolationMode=InterpolationMode.HighQualityBicubic;
                g.PixelOffsetMode=PixelOffsetMode.HighQuality;
                g.DrawImage(image,0,0,n,n);
            }
        }
        return target;
    }
    // DIB streams with alpha AND masks work with Framework csc as well as Explorer.
    static byte[] Encode(Bitmap frame) {
        int n=frame.Width;
        using(var m=new MemoryStream())
        using(var w=new BinaryWriter(m)){
            w.Write(40);w.Write(n);w.Write(n*2);w.Write((short)1);w.Write((short)32);
            w.Write(0);w.Write(4*n*n);w.Write(new byte[16]);
            var bits=frame.LockBits(new Rectangle(0,0,n,n),ImageLockMode.ReadOnly,frame.PixelFormat);
            int pitch=((n+31)/32)*4;
            byte[] row=new byte[n*4],mask=new byte[pitch*n];
            for(int j=0;j<n;j++){
                Marshal.Copy(IntPtr.Add(bits.Scan0,bits.Stride*(n-1-j)),row,0,row.Length);
                w.Write(row);
                for(int i=0;i<n;i++)
                    if(row[i*4+3]==0)mask[pitch*j+i/8]|=(byte)(128>>(i&7));
            }
            frame.UnlockBits(bits);w.Write(mask);w.Flush();return m.ToArray();
        }
    }
    static void Main(string[] args) {
        string dest=args[0];
        int[] sizes={16,20,24,32,40,48,64,96,128,256};
        using(var img=Raster(512))img.Save(Path.Combine(dest,"Racing.png"),ImageFormat.Png);
        using(var w=new BinaryWriter(File.Create(Path.Combine(dest,"Racing.ico")))){
            int start=6+sizes.Length*16;
            w.Write((short)0);w.Write((short)1);w.Write((short)sizes.Length);
            var blocks=new byte[sizes.Length][];
            for(int k=0;k<sizes.Length;++k) {
                int n=sizes[k];
                using(var tile=Raster(n))blocks[k]=Encode(tile);
                w.Write((byte)(n%256));w.Write((byte)(n%256));w.Write((short)0);
                w.Write((short)1);w.Write((short)32);w.Write(blocks[k].Length);w.Write(start);
                start+=blocks[k].Length;
            }
            foreach(var block in blocks)w.Write(block);
        }
    }
}
'@
    $src=Join-Path $sandbox 'RacingTile.cs'
    $exe=Join-Path $sandbox 'RacingTile.exe'
    Set-Content -LiteralPath $src -Value $source -Encoding utf8BOM
    & $compiler /nologo /optimize+ /r:System.Drawing.dll "/out:$exe" $src
    if($LASTEXITCODE){throw 'Unable to build the icon renderer.'}
    & $exe $PSScriptRoot
    if($LASTEXITCODE){throw 'Unable to render Racing.ico.'}
} finally {
    $env:TMP=$oldTmp
    $env:TEMP=$oldTemp
}
