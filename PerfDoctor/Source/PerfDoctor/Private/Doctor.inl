// Avoid embedding the build machine's absolute path in the public DLL.
#line 3 "Doctor.inl"
#include "Tuning.h"
#include "Analysis.h"
#include "Misc/MessageDialog.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

namespace PD
{
static const FName Id(TEXT("MMPerfDoctor"));
static FText Txt(const FString& S){return FText::FromString(S);}

class FDoctor : public IModuleInterface
{
    TArray<FOption> Options={
        {TEXT("r.ScreenPercentage"),TEXT("85"),TEXT("Résolution interne · netteté réduite / Internal resolution · softer image"),false,{}},
        {TEXT("r.Shadow.MaxResolution"),TEXT("1024"),TEXT("Ombres classiques · contours adoucis / Conventional shadows · softer edges"),false,{}},
        {TEXT("r.Lumen.Reflections.Allow"),TEXT("0"),TEXT("Couper les réflexions Lumen / Disable Lumen reflections"),false,{}},
        {TEXT("r.VolumetricFog"),TEXT("0"),TEXT("Couper le brouillard volumétrique / Disable volumetric fog"),false,{}},
        {TEXT("r.BloomQuality"),TEXT("3"),TEXT("Réduire le halo lumineux / Reduce bloom quality"),false,{}}
    };
    FTrial Trial;
    FResult A, Current;
    TArray<FSample> Samples;
    FString Scene, Delta, Output, Settings, BaselineSettings;
    TWeakPtr<SDockTab> Tab;
    double Target=50, Last=0;
    int32 Warmup=0;
    bool Running=false, Second=false;
    FDelegateHandle TickHandle, RenderHandle;
    FDelegateHandle StartHandle, PreGC, PostGC;
    double FrameStart=0, DrawEnd=0, GCStart=0, GCSeconds=0, ExplicitDraw=0;
    int32 Cycles=0;
    bool Drew=false, Changed=false, AutoRestore=false;
    bool CanRecheck=false, CleanRestore=false;
    FResult LastTrial;
    FString LastSettings;
    FString Notice, ViewInfo;
    FIntPoint Size=FIntPoint::ZeroValue, ReferenceSize=FIntPoint::ZeroValue;
    TWeakObjectPtr<UWorld> StartWorld, ReferenceWorld;
    FViewport* StartView=nullptr;
    TArray<FTransform> Path, ReferencePath;
    IConsoleObject* TestCommand=nullptr;
    IConsoleObject* BenchCommand=nullptr;
    IConsoleObject* DrawCommand=nullptr;
    IConsoleObject* Command=nullptr;

    static UWorld* World()
    {
        return GEditor->PlayWorld ? GEditor->PlayWorld.Get() : GEditor->GetEditorWorldContext().World();
    }
    static FViewport* View()
    {
        if (GEditor->PlayWorld && GEditor->GameViewport) return GEditor->GameViewport->Viewport;
        if (GCurrentLevelEditingViewportClient) return GCurrentLevelEditingViewportClient->Viewport;
        for (auto* C:GEditor->GetLevelViewportClients())
            if (C && C->Viewport && C->IsPerspective()) return C->Viewport;
        return nullptr;
    }
    void Rendered(FViewport* V)
    {
        if (!V || V!=View()) return;
        const FIntPoint Dim=V->GetSizeXY();
        if (Dim.X<1 || Dim.Y<1) return;
        if (!StartView) { StartView=V; Size=Dim; }
        Changed |= StartView!=V || Dim!=Size;
        DrawEnd=FPlatformTime::Seconds();
        Drew=true;
    }
    void Register()
    {
        FToolMenuOwnerScoped Owner(this);
        auto& Section=UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools")->FindOrAddSection("PerfDoctor");
        Section.AddMenuEntry("OpenPerfDoctor",Txt(TEXT("mm. PerfDoctor")),Txt(TEXT("Diagnostic / Diagnostics")),
            FSlateIcon(),FUIAction(FExecuteAction::CreateLambda([]{FGlobalTabmanager::Get()->TryInvokeTab(Id);})));
    }
    void Begin(bool B)
    {
        if (Running || (B && !A.Fps)) return;
        Samples.Reset(600);
        Path.Reset(10);
        Running=true;
        Second=B;
        Notice.Empty();
        StartView=nullptr;
        StartWorld=World();
        Changed=Drew=false;
        Last=FPlatformTime::Seconds();
        FrameStart=DrawEnd=GCStart=GCSeconds=ExplicitDraw=0;
        Cycles=0;
        Warmup=30;
        Settings.Empty();
        for (auto& O:Options)
        {
            O.Cached=Var(O.Key);
            if (O.Cached) Settings+=(O.ViewClient() ? FString(TEXT("Viewport.ScreenPercentage")) : O.Key)+TEXT(" = ")+O.Read()+TEXT("\n");
        }
        RenderHandle=UGameViewportClient::OnViewportRendered().AddRaw(this,&FDoctor::Rendered);
        StartHandle=FCoreDelegates::OnBeginFrame.AddLambda([this]{FrameStart=FPlatformTime::Seconds(); ++Cycles;});
        PreGC=FCoreUObjectDelegates::GetPreGarbageCollectDelegate().AddLambda([this]{GCStart=FPlatformTime::Seconds();});
        PostGC=FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([this]{
            if (GCStart>0) GCSeconds+=FPlatformTime::Seconds()-GCStart;
            GCStart=0;
        });
        TickHandle=FCoreDelegates::OnEndFrame.AddRaw(this,&FDoctor::Tick);
    }
    void Stop()
    {
        if (Running)
        {
            FCoreDelegates::OnEndFrame.Remove(TickHandle);
            UGameViewportClient::OnViewportRendered().Remove(RenderHandle);
            FCoreDelegates::OnBeginFrame.Remove(StartHandle);
            FCoreUObjectDelegates::GetPreGarbageCollectDelegate().Remove(PreGC);
            FCoreUObjectDelegates::GetPostGarbageCollect().Remove(PostGC);
        }
        Running=false;
        if (AutoRestore)
        {
            AutoRestore=false;
            CleanRestore=Trial.Restore();
            UE_LOG(LogTemp,Display,TEXT("PerfDoctor %s"),*Trial.Status);
        }
    }
    void Tick()
    {
        const double Now=FPlatformTime::Seconds();
        const double Dt=(Now-Last)*1000.;
        if (!StartWorld.IsValid() || World()!=StartWorld.Get() || Changed ||
            (Second && (ReferenceWorld!=StartWorld || (StartView && ReferenceSize!=Size))) || (!Drew && Dt>5000))
        {
            Notice=!Drew && Dt>5000 ?
                TEXT("Capture annulée · afficher la vue 3D en temps réel / Capture cancelled · show the realtime viewport") :
                TEXT("Vue ou niveau modifié · refaire A / View or level changed · repeat A");
            UE_LOG(LogTemp,Warning,TEXT("PerfDoctor %s"),*Notice);
            Stop();
            return;
        }
        if (!Drew) return;
        Drew=false;
        const double Previous=Last;
        Last=Now;
        const double GCms=GCSeconds*1000., DrawMs=ExplicitDraw*1000.;
        const int32 Count=Cycles;
        Cycles=0;
        GCSeconds=ExplicitDraw=0;
        if (Warmup>0){--Warmup;return;}
        if (Dt<=0) return;
        TRACE_CPUPROFILER_EVENT_SCOPE(PerfDoctor_Sample);
        if (!GEditor->PlayWorld && GCurrentLevelEditingViewportClient && Samples.Num()%60==0)
        {
            const auto* Camera=GCurrentLevelEditingViewportClient;
            Path.Emplace(Camera->GetViewRotation(),Camera->GetViewLocation());
        }
        Samples.Add(FSample{{Dt,FPlatformTime::ToMilliseconds(GGameThreadTime),
            FPlatformTime::ToMilliseconds(GRenderThreadTime),GDynamicRHI ? FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()) : 0.,
            FPlatformTime::ToMilliseconds(GRHIThreadTime)},
            (FMath::Clamp(FrameStart,Previous,DrawEnd)-Previous)*1000.,
            (DrawEnd-FMath::Clamp(FrameStart,Previous,DrawEnd))*1000.,
            (Now-DrawEnd)*1000.,
#if ENGINE_MINOR_VERSION >= 3
            FPlatformTime::ToMilliseconds(GGameThreadWaitTime),
            FPlatformTime::ToMilliseconds(GRenderThreadWaitTime),
#else
            -1.,-1.,
#endif
            GCms,DrawMs,Count});
        if (Samples.Num()<600) return;
        const bool Restoring=AutoRestore;
        Scene=Inspect(World());
        Stop();
        Current.Analyze(Samples,Target);
        ViewInfo=FString::Printf(TEXT("Vue / Viewport  %d × %d px    •    %s"),Size.X,Size.Y,
            GEditor->PlayWorld ? TEXT("PIE") : TEXT("Éditeur / Editor"));
        const bool FollowUp=!Second && A.Fps && CanRecheck && StartWorld==ReferenceWorld &&
            Size==ReferenceSize && Settings==BaselineSettings;
        CanRecheck=false;
        Delta=Current.Compare(Second ? A : FResult());
        if (Second || FollowUp)
        {
            bool Matched=false;
            if (Path.Num()==10 && ReferencePath.Num()==10)
            {
                double Distance=0, Angle=0;
                for (int32 I=0;I<Path.Num();++I)
                {
                    Distance=FMath::Max(Distance,FVector::Dist(Path[I].GetLocation(),ReferencePath[I].GetLocation()));
                    Angle=FMath::Max(Angle,FMath::RadiansToDegrees(Path[I].GetRotation().AngularDistance(ReferencePath[I].GetRotation())));
                }
                Delta+=FString::Printf(TEXT("\nCaméra · écarts max sur 10 points / Camera · max differences over 10 samples    %.1f cm    %.2f°"),Distance,Angle);
                if (Distance>10 || Angle>1)
                    Delta+=TEXT("\nTrajets différents · comparaison fragile / Different paths · unreliable comparison");
                else Matched=true;
            }
            else Delta+=TEXT("\nTrajet non vérifié / Camera path unchecked");
            if (Second && Settings==BaselineSettings)
                Delta+=TEXT("\nRéglages suivis identiques / Tracked settings unchanged");
            if (Second)
                Delta+=TEXT("\nÉcart observé, à confirmer en répétant A / Observed difference, repeat A to confirm");
            if (Second && Matched && Restoring && CleanRestore && Settings!=BaselineSettings)
            {
                LastTrial=Current;
                LastSettings=Settings;
                CanRecheck=true;
                Delta+=TEXT("\nRelancer A pour contrôler la variation / Run A again to check baseline variation");
            }
            if (FollowUp && Matched)
                Delta+=TEXT("\n")+Current.Recheck(A,LastTrial)+TEXT("\nB · essai précédent / previous trial\n")+LastSettings;
        }
        if (Restoring) Delta+=TEXT("\n")+Trial.Status;
        if (!Second){ A=Current; BaselineSettings=Settings; ReferenceWorld=StartWorld; ReferenceSize=Size; ReferencePath=Path; }
        Export();
        UE_LOG(LogTemp,Display,TEXT("PerfDoctor %s %s %s"),*Current.Head,*Delta,*Output);
    }
    void Snapshot()
    {
        if (Running) return;
        Notice=TEXT("Échec PNG · vérifier la vue active / PNG failed · check active viewport");
        FViewport* V=View();
        if (!V || !GDynamicRHI) return;
        const FIntPoint Dim=V->GetSizeXY();
        TArray<FColor> Pixels;
        if (Dim.X<=0 || Dim.Y<=0 || !GetViewportScreenShot(V,Pixels) || Pixels.Num()!=int64(Dim.X)*Dim.Y) return;
        for (auto& P:Pixels) P.A=255;
        const FString Dir=Root()/TEXT("Images");
        IFileManager::Get().MakeDirectory(*Dir,true);
        const FString Filename=Dir/FString::Printf(TEXT("View-%dx%d-%s-%s.png"),Dim.X,Dim.Y,
            *FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")),*FGuid::NewGuid().ToString().Left(8));
#if ENGINE_MINOR_VERSION >= 1
        if (FImageUtils::SaveImageByExtension(*Filename,FImageView(Pixels.GetData(),Dim.X,Dim.Y)))
#else
        TArray<uint8> Encoded;
        FImageUtils::CompressImageArray(Dim.X,Dim.Y,Pixels,Encoded);
        if (Encoded.Num()>0 && FFileHelper::SaveArrayToFile(Encoded,*Filename))
#endif
        {
            Notice=TEXT("PNG · ")+Filename;
            UE_LOG(LogTemp,Display,TEXT("PerfDoctor PNG %s"),*Filename);
        }
    }
    void Export()
    {
        FString Report=FString::Printf(TEXT("%.3f fps · %.3f ms\n%s\n"),Target,1000./Target,*ViewInfo);
        if (Second) Report+=TEXT("A\n")+A.Head+TEXT("\n")+BaselineSettings+TEXT("\nB\n");
        Report+=Current.Head+TEXT("\n")+Delta+TEXT("\n\n")+Current.Detail+TEXT("\n")+Current.Advice+
            TEXT("\n")+Current.Overruns+TEXT("\n")+Current.WorstRows+TEXT("\n\n")+Settings+TEXT("\n")+Scene;
        Report=Report.Replace(TEXT("&"),TEXT("&amp;")).Replace(TEXT("<"),TEXT("&lt;")).Replace(TEXT(">"),TEXT("&gt;"));
        FString Points;
        double Peak=1000./Target;
        for (double Ms:Current.Times) Peak=FMath::Max(Ms,Peak);
        for (int32 I=0;I<Current.Times.Num();++I)
            Points+=FString::Printf(TEXT("%d,%.2f "),I,99-96*Current.Times[I]/Peak);
        const FString Doc=TEXT("<!doctype html><meta charset=utf-8><title>mm. PerfDoctor</title><style>body{background:#101821;color:#f5fbff;margin:4% auto;width:90%;max-width:950px;font:16px system-ui}h1{color:#32cfb2}pre{white-space:pre-wrap;overflow-wrap:anywhere;line-height:1.55}button{float:right;padding:10px}svg{width:100%}@media print{body, h1{background:white;color:black}button{display:none}pre{font-size:10pt}}</style><button onclick='window.print()'>Imprimer / Print PDF</button><h1>mm. PerfDoctor</h1><p>Temps image en ms · budget orange / Frame time in ms · orange budget</p>")+
            FString::Printf(TEXT("<svg viewBox='0 0 600 104'><polyline points='%s' stroke='#159e91' fill='none'/><path d='M0 %.2fh600' stroke='#e58726' stroke-dasharray='4 3'/></svg>"),*Points,99-96*1000./Target/Peak)+
            TEXT("<pre>")+Report+TEXT("</pre>");
        IFileManager::Get().MakeDirectory(*Root(),true);
        Output=Root()/(TEXT("PerfDoctor-")+FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S-"))+FGuid::NewGuid().ToString().Left(6)+TEXT(".html"));
        FString Rows=TEXT("Frame,ElapsedMs,FrameMs,GameMs,RenderMs,GPUMs,RHIMs,GameWaitMs,RenderWaitMs,PreBeginMs,BeginToViewMs,AfterViewMs,GCMs,Ticks,OverBudget,TestDrawMs\n");
        double Elapsed=0;
        int32 Index=0;
        for (const FSample& S:Samples)
        {
            Rows+=FString::Printf(TEXT("%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%.4f\n"),
                ++Index,Elapsed,S.Ms[0],S.Ms[1],S.Ms[2],S.Ms[3],S.Ms[4],S.GameWait,S.RenderWait,
                S.BeginGap,S.ToView,S.AfterView,S.GC,S.Cycles,int32(S.Ms[0]>1000./Target),S.Draw);
            Elapsed+=S.Ms[0];
        }
        if (!FFileHelper::SaveStringToFile(Rows,*FPaths::ChangeExtension(Output,TEXT("csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
            Notice=TEXT("Échec du CSV / CSV export failed");
        if (!FFileHelper::SaveStringToFile(Doc,*Output,FFileHelper::EEncodingOptions::ForceUTF8))
        {
            Output.Empty();
            Trial.Status=TEXT("Échec du rapport / Report failed");
        }
    }

    TSharedRef<SDockTab> Spawn(const FSpawnTabArgs&)
    {
        auto Box=SNew(SVerticalBox);
        const FLinearColor Mint(.13f,.87f,.68f), Amber(1.f,.63f,.19f);
        auto Line=[&](TFunction<FString()> Fn,FLinearColor Color=FLinearColor::White,int Size=10)
        {
            Box->AddSlot().AutoHeight().Padding(4,5)
            [SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(Color)
                .Font(FCoreStyle::GetDefaultFontStyle(Size>10 ? "Bold" : "Regular",Size))
                .Text_Lambda([Fn]{return Txt(Fn());})];
        };
        auto Button=[](const TCHAR* Label,TFunction<void()> Action,TFunction<bool()> Enabled)
        {
            return SNew(SButton).Text(Txt(Label)).ContentPadding(FMargin(9,7))
                .IsEnabled_Lambda([Enabled]{return Enabled();})
                .OnClicked_Lambda([Action]{Action();return FReply::Handled();});
        };
        Line([]{return TEXT("mm. PerfDoctor    /    Unreal    0.5.0");},Mint,17);
        Line([]{return TEXT("01    Cadence cible / Target frame rate");},Mint,12);
        Box->AddSlot().AutoHeight().Padding(4)[SNew(SSpinBox<double>).MinValue(1.).MaxValue(240.)
            .Value_Lambda([this]{return Target;}).IsEnabled_Lambda([this]{return !Running && Trial.Active.IsEmpty();})
            .OnValueChanged_Lambda([this](double V){if (V!=Target){Target=V; A={};Current={};Delta.Empty();Scene.Empty();Output.Empty();ViewInfo.Empty();Notice.Empty();}})];
        Line([this]{return FString::Printf(TEXT("%.3f fps   •   %.3f ms    /    %d images / frames"),Target,1000./Target,Running ? Samples.Num():600);});
        Box->AddSlot().AutoHeight().Padding(4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth()[Button(TEXT("A   Diagnostiquer / Diagnose"),[this]{Begin(false);},[this]{return !Running && Trial.Active.IsEmpty();})]
            +SHorizontalBox::Slot().AutoWidth().Padding(5,0)[Button(TEXT("B   Comparer / Compare"),[this]{Begin(true);},[this]{return !Running && A.Fps>0;})]
            +SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Stop"),[this]{Stop();},[this]{return Running;})]];
        Line([this]{return Notice;},Amber);
        Line([this]{return Running ? FString(TEXT("Capture en cours / Recording…")) : ViewInfo+TEXT("\n")+Current.Head;},Mint,13);
        Line([this]{return Delta;},Amber,11);
        Line([this]{return Current.Detail;});
        Line([this]{return Current.Overruns;},Amber);
        Line([]{return TEXT("02    Pistes et confiance / Checks and confidence");},Mint,12);
        Line([this]{return Current.Fps ? Current.Advice : FString(TEXT("Mesurer A avant les essais / Capture A before testing"));});
        Line([this]{
            if (Current.Advice.Contains(TEXT("ProfileGPU")))
                return FString(TEXT("GPU · tester une seule réduction à la fois / GPU · try one reduction at a time"));
            return Current.Fps ? FString(TEXT("Aucune surcharge GPU corrélée · essais visuels facultatifs / No correlated GPU overrun · optional visual trials")) : FString();
        },Mint);
        Line([]{return TEXT("Hors antenne · la résolution de prévisualisation vise la vue active. Les autres essais sont globaux.\nOff air · preview resolution affects the active view. Other trials are global.");},Amber);
        Line([]{
            static const auto* VSM=Var(TEXT("r.Shadow.Virtual.Enable"));
            return VSM && VSM->GetInt()!=0 ?
                FString(TEXT("Ombres virtuelles actives · la limite des ombres classiques peut être sans effet.\nVirtual shadows active · the conventional shadow limit may have no effect.")) : FString();
        },Amber);
        for (auto& O:Options)
        {
            O.Cached=Var(O.Key);
            Box->AddSlot().AutoHeight().Padding(4,5)[SNew(SCheckBox)
                .IsEnabled_Lambda([this,&O]{return !Running && A.Fps>0 && Trial.Active.IsEmpty() && O.Available();})
                .IsChecked_Lambda([&O]{return O.Checked ? ECheckBoxState::Checked:ECheckBoxState::Unchecked;})
                .OnCheckStateChanged_Lambda([&O](ECheckBoxState State){
                    O.Checked=State==ECheckBoxState::Checked;
                    O.Preview=O.Read();
                })
                [SNew(STextBlock).AutoWrapText(true).Text_Lambda([&O]{
                    return Txt(O.Caption+TEXT("\n")+(O.ViewClient() ? FString(TEXT("Viewport.ScreenPercentage")) : O.Key)+TEXT("    ")+O.Read()+
                        (O.Available() ? TEXT("  →  ")+O.Target : FString(TEXT("    —"))));
                })]];
        }
        Box->AddSlot().AutoHeight().Padding(4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Sauver et appliquer / Back up and apply"),[this]{
                if (FMessageDialog::Open(EAppMsgType::YesNo,Txt(TEXT("Sauvegarder et appliquer les essais cochés ? Les variables de console sont globales.\nBack up and apply selected trials? Console variables are global.")))==EAppReturnType::Yes)
                {
                    Trial.Apply(Options);
                    for (auto& O:Options) O.Checked=false;
                }
            },[this]{return A.Fps && !Running && Trial.Active.IsEmpty() && Options.ContainsByPredicate([](const FOption& O){return O.Checked;});})]
            +SHorizontalBox::Slot().AutoWidth().Padding(5,0)[Button(TEXT("Restaurer / Restore"),[this]{Trial.Restore();},[this]{return !Running && !Trial.Active.IsEmpty();})]];
        Box->AddSlot().AutoHeight().Padding(4)[Button(TEXT("Mesurer B puis restaurer / Measure B then restore"),[this]{
            AutoRestore=true;
            Begin(true);
        },[this]{return !Running && A.Fps>0 && !Trial.Active.IsEmpty();})];
        Line([this]{return Trial.Status;},Amber);
        Box->AddSlot().AutoHeight().Padding(4)[Button(TEXT("Enregistrer la vue PNG / Save viewport PNG"),
            [this]{Snapshot();},[this]{return !Running && View()!=nullptr;})];
        Line([]{return TEXT("03    Scène et mémoire / Scene and memory");},Mint,12);
        Line([this]{return Scene;});
        Box->AddSlot().AutoHeight().Padding(4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Rapport / Report PDF"),[this]{FPlatformProcess::LaunchFileInDefaultExternalApplication(*Output);},[this]{return !Output.IsEmpty();})]
            +SHorizontalBox::Slot().AutoWidth().Padding(5,0)[Button(TEXT("Dossier / Folder"),[]{FPlatformProcess::ExploreFolder(*Root());},[]{return IFileManager::Get().DirectoryExists(*Root());})]];
        auto Panel=SNew(SDockTab).TabRole(ETabRole::NomadTab)
            [SNew(SBorder).Padding(14)[SNew(SScrollBox)+SScrollBox::Slot()[Box]]];
        Panel->SetOnTabClosed(SDockTab::FOnTabClosedCallback::CreateLambda([this](TSharedRef<SDockTab>){Stop();Trial.Restore();}));
        Tab=Panel;
        return Panel;
    }
#if WITH_DEV_AUTOMATION_TESTS
#if ENGINE_MINOR_VERSION >= 3
    bool FixedQA=false, OldPreview=false;
    int32 OldPercent=0;
    void ResizeQA(const FString& Mode)
    {
        auto* C=GCurrentLevelEditingViewportClient;
        if (!C || !C->GetEditorViewportWidget()) return;
        auto V=C->GetEditorViewportWidget()->GetSceneViewport();
        if (!V || V.Get()!=View()) return;
        if (Mode==TEXT("Reset"))
        {
            if (!FixedQA) return;
            V->SetFixedViewportSize(0,0);
            C->SetPreviewScreenPercentage(OldPercent);
            C->SetPreviewingScreenPercentage(OldPreview);
            FixedQA=false;
        }
        else
        {
            if (!FixedQA)
            {
                OldPreview=C->IsPreviewingScreenPercentage();
                OldPercent=C->GetPreviewScreenPercentage();
                const FString Backup=Root()/TEXT("Backups")/(FGuid::NewGuid().ToString()+TEXT("-view.tsv"));
                const FString Body=FString::Printf(TEXT("Width\tHeight\tPreview\tPercent\n%d\t%d\t%d\t%d\n"),
                    V->GetSizeXY().X,V->GetSizeXY().Y,int32(OldPreview),OldPercent);
                FString Verify;
                IFileManager::Get().MakeDirectory(*FPaths::GetPath(Backup),true);
                if (!FFileHelper::SaveStringToFile(Body,*Backup) || !FFileHelper::LoadFileToString(Verify,*Backup) || Body!=Verify) return;
                FixedQA=true;
            }
            const int32 Scale=Mode==TEXT("HD") ? 1:2;
            V->SetFixedViewportSize(1920*Scale,1080*Scale);
            C->SetPreviewScreenPercentage(100);
            C->SetPreviewingScreenPercentage(true);
            A={};
        }
        UE_LOG(LogTemp,Display,TEXT("PerfDoctor QA %s %dx%d preview=%d percent=%d"),*Mode,
            V->GetSizeXY().X,V->GetSizeXY().Y,int32(C->IsPreviewingScreenPercentage()),C->GetPreviewScreenPercentage());
    }
#else
    void ResizeQA(const FString&) {}
#endif
    void TrialQA(int32 Index)
    {
        if (Running || !A.Fps || !Trial.Active.IsEmpty() || !Options.IsValidIndex(Index)) return;
        FOption O=Options[Index];
        O.Cached=Var(O.Key);
        if (!O.Available()) { UE_LOG(LogTemp,Warning,TEXT("PerfDoctor QA N/A %s"),*O.Key); return; }
        O.Preview=O.Read();
        O.Checked=true;
        if (!Trial.Apply({O})) { UE_LOG(LogTemp,Warning,TEXT("PerfDoctor QA %s"),*Trial.Status); return; }
        AutoRestore=true;
        Begin(true);
    }
#endif
public:
    void StartupModule() override
    {
        if (IsRunningCommandlet()) return;
        FGlobalTabmanager::Get()->RegisterNomadTabSpawner(Id,FOnSpawnTab::CreateRaw(this,&FDoctor::Spawn))
            .SetDisplayName(Txt(TEXT("mm. PerfDoctor"))).SetMenuType(ETabSpawnerMenuType::Hidden);
        Command=IConsoleManager::Get().RegisterConsoleCommand(TEXT("PerfDoctor.Capture"),TEXT("Mesurer A puis B / Capture A then B"),
            FConsoleCommandDelegate::CreateLambda([this]{
                if (!GEditor || Running) return;
                Begin(A.Fps>0);
            }),ECVF_Default);
#if WITH_DEV_AUTOMATION_TESTS
    // Test harness is only registered in explicitly opted-in, unattended, offscreen runs.
        if (FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
            FParse::Param(FCommandLine::Get(),TEXT("PerfDoctorTrialQA")))
        {
            DrawCommand=IConsoleManager::Get().RegisterConsoleCommand(TEXT("PerfDoctor.QA.Draw"),
                TEXT("Dessiner une vue hors écran / Draw one offscreen view"),FConsoleCommandDelegate::CreateLambda([this]{
                    if (!GEditor || GEditor->PlayWorld) return;
                    if (FViewport* V=View())
                    {
                        if (V->GetSizeXY()==FIntPoint::ZeroValue) V->SetInitialSize(FIntPoint(1280,720));
                        if (V->GetSizeXY().X>0 && V->GetSizeXY().Y>0)
                        {
                            TRACE_CPUPROFILER_EVENT_SCOPE(PerfDoctor_OffscreenDraw);
                            const double T=FPlatformTime::Seconds();
                            V->Draw(false);
                            if (Running) ExplicitDraw+=FPlatformTime::Seconds()-T;
                        }
                    }
                }),ECVF_Default);
            TestCommand=IConsoleManager::Get().RegisterConsoleCommand(TEXT("PerfDoctor.QA.Bloom"),
                TEXT("Essai hors écran / Offscreen trial"),FConsoleCommandDelegate::CreateLambda([this]{TrialQA(4);}),ECVF_Default);
            BenchCommand=IConsoleManager::Get().RegisterConsoleCommand(TEXT("PerfDoctor.QA.Run"),
                TEXT("Banc d’essai / Benchmark"),FConsoleCommandWithArgsDelegate::CreateLambda([this](const TArray<FString>& Args){
                    if (Args.Num()!=1 || Running) return;
                    if (Args[0]==TEXT("PNG")) { Snapshot(); return; }
                    if (Args[0]==TEXT("Restore")) { Trial.Restore(); return; }
                    if (!Trial.Active.IsEmpty()) return;
                    if (Args[0]==TEXT("Preview85"))
                    {
                        FOption O=Options[0];
                        O.Cached=Var(O.Key);
                        O.Preview=O.Read();
                        O.Checked=true;
                        if (!Trial.Apply({O})) UE_LOG(LogTemp,Warning,TEXT("PerfDoctor QA %s"),*Trial.Status);
                        return;
                    }
                    if (Args[0]==TEXT("HD") || Args[0]==TEXT("UHD") || Args[0]==TEXT("Reset")) ResizeQA(Args[0]);
                    else if (Args[0]==TEXT("A")) Begin(false);
                    else if (Args[0].IsNumeric()) TrialQA(FCString::Atoi(*Args[0]));
                }),ECVF_Default);
        }
#endif
        UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this,&FDoctor::Register));
    }
    void ShutdownModule() override
    {
        if (IsRunningCommandlet()) return;
        Stop();
        Trial.Restore();
        if (auto P=Tab.Pin()) P->RequestCloseTab();
        if (Command) IConsoleManager::Get().UnregisterConsoleObject(Command,false);
        if (TestCommand) IConsoleManager::Get().UnregisterConsoleObject(TestCommand,false);
        if (BenchCommand) IConsoleManager::Get().UnregisterConsoleObject(BenchCommand,false);
        if (DrawCommand) IConsoleManager::Get().UnregisterConsoleObject(DrawCommand,false);
        UToolMenus::UnRegisterStartupCallback(this);
        UToolMenus::UnregisterOwner(this);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(Id);
    }
};
}
IMPLEMENT_MODULE(PD::FDoctor, PerfDoctor)
