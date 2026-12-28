if(Car->bReplaying && Car->Tape){
    const auto& Film=*Car->Tape;
    const double Start=Film.At(0).Time,End=Film.At(Film.Count-1).Time;
    int32 Id=0;
    while(Id+1<Film.Count && Film.At(Id+1).Time<=Film.Play)++Id;
    const auto& Sample=Film.At(Id);
    const float Along=(Film.Play-Start)/FMath::Max(.001,End-Start);
    Box(46,39,193,42,Base);Box(46,39,4,42,Red);
    Label(TEXT("即时回看"),63,48,18,White);
    Text(FString::Printf(TEXT("%+.1f s"),Film.Play-End),222,48,18,Mint,1,true);
    Box(1003,39,228,73,Base);
    Text(Sample.Gear<0?FString(TEXT("R")):FString::FromInt(Sample.Gear),1035,47,36,White,.5f,true);
    Text(FString::Printf(TEXT("%.0f KM/H"),FMath::Abs(Sample.Speed)*3.6),1206,48,26,White,1,true);
    Box(1022,93,91,4,Muted);Box(1120,93,91,4,Muted);
    Box(1022,93,91*Sample.Brake,4,Red);Box(1120,93,91*Sample.Throttle,4,Mint);
    Box(80,577,1120,113,Base);
    Box(112,601,1056,3,Muted);Box(112,601,1056*Along,3,Red);
    Box(109+1056*Along,594,6,17,White);
    Keycap(TEXT("SPACE"),115,638,62,1);
    Label(Film.Still?(Film.Play>=End?TEXT("从头播放"):TEXT("继续")):TEXT("暂停"),196,639,17,White);
    Keycap(TEXT("TAB"),366,638,42,1);
    Text(Film.Half?TEXT("0.5×"):TEXT("1.0×"),431,637,20,White);
    Keycap(TEXT("C"),561,638,27,1);
    const TCHAR* Names[]={TEXT("T-Cam"),TEXT("追车"),TEXT("赛道旁")};
    Label(FString(TEXT("机位    /    "))+Names[Film.View],610,639,17,White);
    Keycap(TEXT("ESC"),973,638,45,1);
    Label(TEXT("退出回看"),1043,639,17,White);
    return;
}
