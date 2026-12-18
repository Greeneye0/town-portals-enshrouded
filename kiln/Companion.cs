using System;
using System.Collections.Generic;
using System.IO.MemoryMappedFiles;
using Kiln;

namespace TownPortalControls;
#pragma warning disable KILNX033
public enum PortalQualityMode { Auto, Low, High }

public enum PortalColorMode {
    [Swatch("#82878F")] Auto,
    [Swatch("#FFD228")] Yellow,
    [Swatch("#2878FF")] Blue,
    [Swatch("#EB3232")] Red,
    [Swatch("#3CC850")] Green,
    [Swatch("#A050E6")] Purple,
    [Swatch("#FF821E")] Orange,
    [Swatch("#28D2DC")] Cyan,
    [Swatch("#F05AAA")] Pink,
    [Swatch("#EBEBEB")] White,
    [Swatch("#AAE628")] Lime,
    [Swatch("#14968C")] Teal,
    [Swatch("#D228D2")] Magenta,
    [Swatch("#965F32")] Brown,
    [Swatch("#2832A0")] Navy,
    [Swatch("#828228")] Olive,
    [Swatch("#8C1E32")] Maroon
}

public enum LiveViewMode { Auto, [PreviewImage("previews/live-view.png", 384, 186, 24, 8)] Full, Balanced, Fast, [PreviewImage("previews/still-view.png", 384, 186, 24, 8)] Off }

public sealed class AppearanceOptions
{
    [Comment("Choose a preferred portal and map color. Auto uses join order. If taken, the host assigns another color.")]
    public PortalColorMode Color { get; set; } = PortalColorMode.Auto;
    [Comment("Low simplifies effects and removes portal lighting. High restores both. Auto follows game graphics. The picture shows Low on the left and High on the right.")]
    [PreviewImage("previews/quality.png")]
    public PortalQualityMode Quality { get; set; } = PortalQualityMode.Auto;
    [Comment("What you see through a portal. Full shows the other side live. Balanced leaves out its water and Fast also its bounced light for a higher frame rate. Off shows a still picture that shifts as you move. Auto goes live only with the Ultra preset on an NVIDIA card with 8 GB or more, because other cards can slow down or freeze.")]
    [PreviewImage("previews/live-view.png", 384, 186, 24, 8)]
    public LiveViewMode LiveView { get; set; } = LiveViewMode.Auto;
}

public sealed class Preferences
{
[Comment("Allow casting and using portals. Existing portals and multiplayer synchronization continue. Disable both launcher entries to skip loading next time.")]
    [PreviewImage("previews/town-portal.png")]
    public bool Enabled { get; set; } = true;
    [Comment("Play a voice line when a portal cannot open.")]
    public bool VoiceFeedback { get; set; } = true;
    public AppearanceOptions Appearance { get; set; } = new();
}

#pragma warning restore KILNX033
public sealed class Companion : Mod
{

    static readonly string Id = "town-portal", Title = "Town Portals";
    internal record Field(Func<Preferences,int> Read, Action<Preferences,int> Write, int Min, int Max);
    internal static readonly Field[] Fields = {
new(s=>s.Enabled?1:0,(s,v)=>s.Enabled=v!=0,0,1),
        new(s=>s.VoiceFeedback?1:0,(s,v)=>s.VoiceFeedback=v!=0,0,1),
        new(s=>(int)s.Appearance.Quality,(s,v)=>s.Appearance.Quality=(PortalQualityMode)v,0,2),
        new(s=>(int)s.Appearance.Color,(s,v)=>s.Appearance.Color=(PortalColorMode)v,0,16),
        new(s=>(int)s.Appearance.LiveView,(s,v)=>s.Appearance.LiveView=(LiveViewMode)v,0,4)
    };
    internal static readonly (string id,string label)[] Actions = {
("Cast","Cast / hold to close")
    };
    readonly List<KeyBinding> keys = new();
    readonly List<int> defaults = new();
    readonly int[] last = new int[Fields.Length];
    MemoryMappedFile? file;
    MemoryMappedViewAccessor view = null!;
    ModConfig<Preferences> config = null!;
    MenuEntry? button;
    bool? displayed;
    int requested;
    long next;
    bool initial = true;

    public override void OnLoad()
    {
        config=Config.Register<Preferences>(ConfigKind.Client);
        for(int i=0;i<Fields.Length;i++) last[i]=Fields[i].Read(config.Value);
        
        file=MemoryMappedFile.CreateOrOpen(@"Local\Greeneye."+Id+".Controls.1."+Environment.ProcessId,1536);
        view=file.CreateViewAccessor(0,1536);
        // A fault-disabled instance can leave its mapping alive until GC.
        // Discard pending requests and key overrides before the new handshake.
        view.WriteArray(0,new byte[1536],0,1536);
        if(last[0]==0) view.Write(132,1);
        Context.Tick.Pre+=Tick;
    }

    void ShowSwitch(bool enabled)
    {
        if(displayed==enabled)return;
        string text=(enabled?"Disable ":"Enable ")+"Town Portals";
        Action click=()=>System.Threading.Interlocked.Exchange(ref requested,enabled?1:2);
        if(button==null)button=Ui.Menus.Add(MenuLocation.PauseMenu,text,click);
        else {button.Text=text;button.OnClick=click;}
        displayed=enabled;
    }

    internal static string DefaultKey(int k)
    {
        // Kiln reserves primary mouse clicks for its UI. An empty Kiln
        // binding inherits the native gesture until a replacement is chosen.
        if (k == 0 || (k & 255) is 1 or 2) return "None";
        uint vk = (uint)(k & 255);
        int mods = k >> 8;
        if (vk == 0) {
            int bit = mods & -mods;
            vk = bit == 1 ? 17u : bit == 2 ? 16u : 18u;
            mods &= ~bit;
        }
        string text=new KeyChord(vk,(KeyMods)mods).ToString();
        try { KeyChord.Parse(text); return text; }
        catch(FormatException){ return "None"; }
    }

    internal static int Keyboard(KeyChord c)
    {
        if (c.VirtualKey > 255) return 0; // wheel events belong to map zoom
        int mod = c.VirtualKey switch { 16 => 2, 17 => 1, 18 => 4, _ => 0 };
        return 1 + ((mod == 0 ? (int)c.VirtualKey : 0) | (((int)c.Mods | mod) << 8));
    }

    internal static int Pad(KeyChord c)
    {
        if (!c.IsPad) return 0;
        int bits = 1 << ((int)c.VirtualKey-0x200);
        if ((c.Mods & KeyMods.PadLB)!=0) bits |= 0x100;
        if ((c.Mods & KeyMods.PadRB)!=0) bits |= 0x200;
        if ((c.Mods & KeyMods.PadLT)!=0) bits |= 0x10000;
        if ((c.Mods & KeyMods.PadRT)!=0) bits |= 0x20000;
        return bits;
    }

    internal static bool Sync(MemoryMappedViewAccessor view, Preferences prefs, int[] last, bool initial, bool separateColor=false)
    {
        bool dirty=false;
        for(int i=0;i<Fields.Length;i++){
            if(separateColor && i>=6 && i<=8)continue;
            var f=Fields[i];
            int want=f.Read(prefs), offset=4*(i+1);
            if(want!=last[i] || (initial && i==0 && want==0) ||
               (initial && Id=="continue" && i==1 && want==1)){ // a hidden address stays hidden
                view.Write(128+offset,Math.Clamp(want,f.Min,f.Max)-f.Min+1);
                last[i]=want;
            } else if(view.ReadInt32(128+offset)==0){
                int got=view.ReadInt32(offset);
                if(got==want || got<f.Min || got>f.Max)continue;
                f.Write(prefs,got);
                last[i]=got;
                dirty=true;
            }
        }
        return dirty;
    }

    void Tick(in TickInfo tick)
    {
        long now=Environment.TickCount64;
        if(now<next)return;
        next=now+150;
        if(view.ReadInt32(0)!=1)return;
        int change=System.Threading.Interlocked.Exchange(ref requested,0);
        if(change!=0) Fields[0].Write(config.Value,change-1);
        bool dirty=Sync(view,config.Value,last,initial,Id=="radiance");
        
        initial=false;
        if(view.ReadInt32(132)==0)ShowSwitch(view.ReadInt32(4)!=0);
        if(dirty || change!=0)config.Save();
        while(keys.Count<Actions.Length){
            int i=keys.Count;
            var a=Actions[i];
            int code=view.ReadInt32(256+i*4);
            var bytes=new byte[128];
            view.ReadArray(1024+i*128,bytes,0,128);
            string extra=System.Text.Encoding.UTF8.GetString(bytes).TrimEnd('\0');
            string primary=DefaultKey(code);
            extra=extra.Replace("Pad:","").Replace("NoPad","").TrimEnd(',', ' ');
            if(primary=="None" && code!=0){
                string native=(code==513?"Shift+Mouse1":"native key");
                extra=native+(extra.Length>0?", "+extra:"");
            }
            string label=a.label+(extra.Length>0?" ("+extra+")":"");
            var key=KeyBindings.Register(Id+"."+a.id,primary,null,label,Title);
            if(Id=="find")key.Consume=false;
            keys.Add(key);
            defaults.Add(primary=="None"?0:code);
        }
        for(int i=0;i<keys.Count;i++){
            var key=keys[i];
            int k=Keyboard(key.KeyboardKey);
            view.Write(512+i*4,k==defaults[i]+1?0:k);
            view.Write(768+i*4,Pad(key.PadKey));
        }
    }

    public override void OnUnload()
    {
        Context.Tick.Pre-=Tick;
        button?.Dispose();
        foreach(var key in keys)key.Dispose();
        keys.Clear();
        defaults.Clear();
        view?.Dispose();
        file?.Dispose();
        button=null;
        displayed=null;
        requested=0;
        initial=true;
    }
}


