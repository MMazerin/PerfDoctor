#pragma once
namespace PD
{
struct FSample
{
    double Ms[5];
};
struct FResult
{
    double Fps=0, P95=0, Low=0, GPU50=0, GPU95=0;
    int32 Miss=0, Spike=0;
    FString Head, Detail, Advice;
    TArray<double> Times;

    void Analyze(const TArray<FSample>& Frames, double Target)
    {
        *this = FResult();
        if (Frames.IsEmpty() || Target<=0) return;
        const double Budget=1000./Target;
        double Sum=0, Tail=0;
        for (const auto& S: Frames)
        {
            Times.Add(S.Ms[0]);
            Sum+=S.Ms[0];
            Miss+=S.Ms[0]>Budget;
        }
        if (Sum<=0) return;
        TArray<double> Sorted=Times;
        Sorted.Sort();
        const int32 N=Sorted.Num(), K=FMath::DivideAndRoundUp(N,100);
        for (int32 I=0;I<K;++I) Tail+=Sorted[N-1-I];
        Low=1000.*K/Tail;
        Fps=1000.*N/Sum;
        P95=Sorted[FMath::CeilToInt(N*.95)-1];
        const double Threshold=FMath::Max(Budget*1.5, Sorted[(N-1)/2]+Sorted[N/2]);
        for (double T:Times) Spike+=T>Threshold;
        Head=FString::Printf(TEXT("%.1f fps    •    1%% low  %.1f fps    •    P95  %.2f ms\n%d / %d hors budget / over budget     •     %d pics / spikes > %.2f ms"),
            Fps,Low,P95,Miss,N,Spike,Threshold);
        const TCHAR* Names[]={TEXT("Image / Frame"),TEXT("Jeu / Game"),TEXT("Rendu / Render"),TEXT("GPU"),TEXT("RHI")};
        const TCHAR* Tips[]={TEXT(""),TEXT("Inspecter les ticks avec Insights / Inspect ticks with Insights"),
            TEXT("Contrôler les appels de dessin / Check draw calls"),
            TEXT("Isoler ombres et réflexions avec ProfileGPU / Isolate shadows and reflections with ProfileGPU"),
            TEXT("Vérifier les attentes RHI / Check RHI waits")};
        TArray<TPair<int32,FString>> Ranked;
        for (int32 J=0; J<5; ++J)
        {
            TArray<double> V;
            int32 Hits=0;
            for (const auto& S:Frames)
            {
                if (S.Ms[J]>0) V.Add(S.Ms[J]);
                Hits+=(S.Ms[0]>Budget && S.Ms[J]>Budget);
            }
            V.Sort();
            Detail+=FString(Names[J])+TEXT("   ");
            if (V.IsEmpty() || (J && V.Num()>=30 && V[0]==V.Last() && V[0]>Sorted.Last()))
            {
                Detail+=TEXT("— indisponible ou figé / unavailable or frozen\n");
                continue;
            }
            const double Median=(V[(V.Num()-1)/2]+V[V.Num()/2])*.5;
            const double Percentile=V[FMath::CeilToInt(.95*V.Num())-1];
            if (J==3 && V.Num()>=N*.9) { GPU50=Median; GPU95=Percentile; }
            Detail+=FString::Printf(TEXT("P50  %.2f    P95  %.2f    Max  %.2f ms    ·    n=%d\n"),
                Median,Percentile,V.Last(),V.Num());
            if (J && Hits)
            {
                const TCHAR* Confidence=(Hits>=10 && Hits*2>=Miss && V.Num()>=N*.9)
                    ? TEXT("modérée / moderate") : TEXT("faible / low");
                Ranked.Emplace(Hits,FString::Printf(TEXT("%s   %d/%d   ·   %s\n%s\n"),Names[J],Hits,Miss,Confidence,Tips[J]));
            }
        }
        Ranked.Sort([](const auto& A,const auto& B){return A.Key>B.Key;});
        for (const auto& R:Ranked) Advice+=R.Value;
        if (Advice.IsEmpty()) Advice=Miss ? TEXT("Inspecter les attentes et le streaming / Inspect waits and streaming") :
            TEXT("Budget tenu sur cet échantillon / Within budget for this sample");
    }

    FString Compare(const FResult& A) const
    {
        if (!A.Fps) return TEXT("Référence A / Baseline A");
        FString Summary=FString::Printf(TEXT("B − A    %+.1f fps    •    P95 %+.2f ms    •    1%% low %+.1f fps    •    pics / spikes %+d"),
            Fps-A.Fps,P95-A.P95,Low-A.Low,Spike-A.Spike);
        if (GPU50>0 && A.GPU50>0)
            Summary+=FString::Printf(TEXT("\nGPU P50  %.2f → %.2f ms  (%+.2f ms)    •    GPU P95  %.2f → %.2f ms"),
                A.GPU50,GPU50,GPU50-A.GPU50,A.GPU95,GPU95);
        else Summary+=TEXT("\nGPU · données insuffisantes / insufficient data");
        return Summary;
    }

    FString Recheck(const FResult& A,const FResult& B) const
    {
        if (GPU50<=0 || A.GPU50<=0 || B.GPU50<=0) return TEXT("GPU · données insuffisantes / insufficient data");
        const double Change=B.GPU50-(GPU50+A.GPU50)*.5;
        const double Drift=FMath::Abs(GPU50-A.GPU50);
        FString Summary=FString::Printf(TEXT("GPU P50 · A / B / A′    %.2f / %.2f / %.2f ms\nB − moyenne des témoins / mean baseline    %+.2f ms    •    écart des témoins / baseline spread    %.2f ms"),
            A.GPU50,B.GPU50,GPU50,Change,Drift);
        if (FMath::Abs(Change)<=Drift)
            Summary+=TEXT("\nÉcart couvert par la variation des témoins / Difference within baseline variation");
        else
            Summary+=TEXT("\nÉcart à confirmer sur un autre passage / Repeat the trial to confirm");
        return Summary;
    }
};

inline FString Inspect(UWorld* World)
{
    FString Info;
    if (GDynamicRHI)
    {
        FTextureMemoryStats M;
        RHIGetTextureMemoryStats(M);
        Info=FString::Printf(TEXT("VRAM dédiée / dedicated  %lld MiB    •    Textures  %llu MiB\nStreaming  %llu MiB    •    Pool  %lld MiB   (0 = inconnu / unknown)\n"),
            (long long)(M.DedicatedVideoMemory/1048576),(unsigned long long)((M.StreamingMemorySize+M.NonStreamingMemorySize)/1048576),
            (unsigned long long)(M.StreamingMemorySize/1048576),(long long)(M.TexturePoolSize/1048576));
        if (M.TexturePoolSize>0 && double(M.StreamingMemorySize)>.9*M.TexturePoolSize)
            Info+=TEXT("Vérifier le pool avec stat streaming / Check pool with stat streaming\n");
    }
    for (const TCHAR* Key:{TEXT("r.Nanite"),TEXT("r.DynamicGlobalIlluminationMethod"),TEXT("r.ReflectionMethod"),TEXT("r.Shadow.Virtual.Enable")})
        if (auto* C=Var(Key)) Info+=FString(Key)+TEXT(" = ")+C->GetString()+TEXT("\n");
    if (!World) return Info;
    TMap<FString,int64> Meshes,Materials;
    int32 Count=0,Nanite=0,Shadows=0;
    for (TActorIterator<AActor> It(World);It;++It)
    {
        TInlineComponentArray<UStaticMeshComponent*> Components(*It);
        for (auto* C:Components)
        {
            UStaticMesh* M=C->GetStaticMesh();
            if (!M || !C->IsRegistered() || M->IsCompiling() || !M->GetRenderData() || !M->GetNumLODs()) continue;
            auto* ISM=Cast<UInstancedStaticMeshComponent>(C);
            int32 Mult=ISM ? ISM->GetInstanceCount() : 1;
            if (Mult<=0) continue;
            ++Count;
            Nanite+=M->IsNaniteEnabled();
            Shadows+=C->CastShadow;
            Meshes.FindOrAdd(It->GetActorLabel()+TEXT(" / ")+M->GetName())+=int64(Mult)*M->GetNumTriangles(0);
            for (int32 I=0;I<C->GetNumMaterials();++I)
                if (auto* Mat=C->GetMaterial(I)) Materials.FindOrAdd(Mat->GetName())+=Mult;
        }
    }
    Info+=FString::Printf(TEXT("%d composants / components    •    Nanite %d    •    Ombres / shadows %d\n"),Count,Nanite,Shadows);
    auto Top=[&Info](TMap<FString,int64>& Map,const TCHAR* Caption)
    {
        Info+=Caption;
        Map.ValueSort([](int64 A,int64 B){return A>B;});
        int32 I=0;
        for (const auto& Item:Map)
        {
            Info+=FString::Printf(TEXT("\n  %lld    %s"),(long long)Item.Value,*Item.Key);
            if (++I==5) break;
        }
        Info+=TEXT("\n");
    };
    Top(Meshes,TEXT("Triangles LOD0 × instances"));
    Top(Materials,TEXT("Matériaux · emplacements × instances / Materials · slots × instances"));
    return Info+TEXT("Indices de complexité, coût GPU à vérifier / Complexity indicators, verify GPU cost");
}
}
