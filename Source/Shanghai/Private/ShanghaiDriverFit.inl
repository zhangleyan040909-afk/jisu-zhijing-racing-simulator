// The car's driver is hidden with the helmet in cockpit, clay and garage
// views. Keep the insert and head bolsters on the car when the driver exits.
// The animated forearms and gloves are attached by the driver rig elsewhere.
void DriverFit(FSurface& Padding,FSurface& Suit,FSurface& Tape,FSurface& Stitch,bool Rival)
{
    // Recessed nape roll below the cowl. Leave the helmet crown and airbox
    // clear, and taper the cheeks before the moving arms reach the rim.
    Loft(Padding,{{-.765,0,.773,.143,.071},{-.72,0,.790,.161,.078},
                  {-.681,0,.783,.149,.079},{-.662,0,.776,.105,.055}});
    Loft(Suit,{{-.582,0,.716,.055,.046},{-.535,0,.719,.091,.062},
               {-.487,0,.713,.101,.068},{-.427,0,.712,.087,.062},
               {-.398,0,.719,.057,.043}});
    // A sloping suit front tucked into the seat instead of helmet paint
    // continuing through the driver's shoulders.
    Loft(Suit,{{-.65,0,.628,.126,.062},{-.591,0,.634,.180,.078},
               {-.528,0,.633,.197,.083},{-.465,0,.622,.199,.084},
               {-.413,0,.591,.174,.090},{-.343,0,.526,.155,.093},
               {-.270,0,.446,.142,.077},{-.201,0,.401,.125,.045}});
    for(double S:{-1.,1.})
    {
        if(Rival)
        {
            Loft(Padding,{{-.727,S*.154,.759,.065,.073,.57},
                          {-.667,S*.182,.758,.054,.078,.47},
                          {-.585,S*.187,.749,.042,.070,.56},
                          {-.484,S*.187,.722,.031,.052,.68},
                          {-.432,S*.186,.693,.022,.031}});
            continue;
        }
        Loft(Suit,{{-.533,S*.149,.623,.043,.057},{-.456,S*.161,.606,.054,.066},
                   {-.367,S*.174,.564,.049,.057},{-.289,S*.182,.497,.042,.051}});
        // Shoulder harness follows the arched yoke, then falls away under
        // the steering column. Use millimetric contrasting piping on both
        // folded edges and twin keeper bands on the upper adjuster.
        const FVector Path[]={{-.602,S*.121,.685},{-.558,S*.119,.709},
            {-.499,S*.122,.713},{-.463,S*.123,.702},{-.423,S*.117,.679},
            {-.375,S*.103,.640},{-.347,S*.094,.608},{-.312,S*.085,.564},
            {-.279,S*.070,.522},{-.258,S*.058,.477}};
        auto Corner=[&](int32 J,double Offset,double Lift)
        {
            return Path[J]+FVector(Lift*.6,S*Offset,Lift-Offset*.24);
        };
        for(int32 K=0;K<static_cast<int32>(UE_ARRAY_COUNT(Path))-1;++K)
        {
            auto Strip=[&](FSurface& Pass,double A,double B,double H)
            {
                Pass.Quad(Corner(K,A,H),Corner(K,B,H),Corner(K+1,B,H),
                          Corner(K+1,A,H),{.6,S*.24,1.});
            };
            Strip(Suit,-.023,.023,0.);
            Strip(Tape,-.019,.019,.001);
            for(double U:{-.016,.015})Strip(Stitch,U,U+.001,.0015);
            if(K==4 || K==6)
            {
                const auto A=Corner(K,-.024,.004),B=Corner(K,.024,.004);
                Tube(Suit,A,B,.0048);
            }
        }
        for(double H:{.0,.009})
            Tube(Suit,{-.653,S*.135,.730+H},{-.535,S*.131,.727+H},.004);
    }
}
