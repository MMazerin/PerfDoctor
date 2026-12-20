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
    FDelegateHandle TickHandle;
    IConsoleObject* Command=nullptr;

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
        Running=true;
        Second=B;
        Warmup=30;
        Settings.Empty();
        for (auto& O:Options)
            if (auto* C=Var(O.Key)) Settings+=O.Key+TEXT(" = ")+C->GetString()+TEXT("\n");
        TickHandle=FCoreDelegates::OnEndFrame.AddRaw(this,&FDoctor::Tick);
    }
    void Stop()
    {
        if (Running) FCoreDelegates::OnEndFrame.Remove(TickHandle);
        Running=false;
    }
    void Tick()
    {
        const double Now=FPlatformTime::Seconds();
        const double Dt=(Now-Last)*1000.;
        Last=Now;
        if (Warmup>0){--Warmup;return;}
        if (Dt<=0) return;
        Samples.Add(FSample{{Dt,FPlatformTime::ToMilliseconds(GGameThreadTime),
            FPlatformTime::ToMilliseconds(GRenderThreadTime),GDynamicRHI ? FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()) : 0.,
            FPlatformTime::ToMilliseconds(GRHIThreadTime)}});
        if (Samples.Num()<600) return;
        Stop();
        Current.Analyze(Samples,Target);
        Delta=Current.Compare(Second ? A : FResult());
        if (Second)
        {
            if (Settings==BaselineSettings)
                Delta+=TEXT("\nRéglages suivis identiques / Tracked settings unchanged");
            Delta+=TEXT("\nÉcart observé, à confirmer en répétant A / Observed difference, repeat A to confirm");
        }
        if (!Second){ A=Current; BaselineSettings=Settings; }
        Scene=Inspect(GEditor->PlayWorld ? GEditor->PlayWorld.Get() : GEditor->GetEditorWorldContext().World());
        Export();
        UE_LOG(LogTemp,Display,TEXT("PerfDoctor %s %s %s"),*Current.Head,*Delta,*Output);
    }
    void Export()
    {
        FString Report=FString::Printf(TEXT("%.3f fps · %.3f ms\n"),Target,1000./Target);
        if (Second) Report+=TEXT("A\n")+A.Head+TEXT("\n")+BaselineSettings+TEXT("\nB\n");
        Report+=Current.Head+TEXT("\n")+Delta+TEXT("\n\n")+Current.Detail+TEXT("\n")+Current.Advice+
            TEXT("\n\n")+Settings+TEXT("\n")+Scene;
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
        Line([]{return TEXT("mm. PerfDoctor    /    Unreal    0.2");},Mint,17);
        Line([]{return TEXT("01    Cadence cible / Target frame rate");},Mint,12);
        Box->AddSlot().AutoHeight().Padding(4)[SNew(SSpinBox<double>).MinValue(1.).MaxValue(240.)
            .Value_Lambda([this]{return Target;}).IsEnabled_Lambda([this]{return !Running && Trial.Active.IsEmpty();})
            .OnValueChanged_Lambda([this](double V){if (V!=Target){Target=V; A={};Current={};Delta.Empty();Scene.Empty();Output.Empty();}})];
        Line([this]{return FString::Printf(TEXT("%.3f fps   •   %.3f ms    /    %d images / frames"),Target,1000./Target,Running ? Samples.Num():600);});
        Box->AddSlot().AutoHeight().Padding(4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth()[Button(TEXT("A   Diagnostiquer / Diagnose"),[this]{Begin(false);},[this]{return !Running && Trial.Active.IsEmpty();})]
            +SHorizontalBox::Slot().AutoWidth().Padding(5,0)[Button(TEXT("B   Comparer / Compare"),[this]{Begin(true);},[this]{return !Running && A.Fps>0;})]
            +SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Stop"),[this]{Stop();},[this]{return Running;})]];
        Line([this]{return Running ? FString(TEXT("Capture en cours / Recording…")) : Current.Head;},Mint,13);
        Line([this]{return Delta;},Amber,11);
        Line([this]{return Current.Detail;});
        Line([]{return TEXT("02    Pistes et confiance / Checks and confidence");},Mint,12);
        Line([this]{return Current.Fps ? Current.Advice : FString(TEXT("Mesurer A avant les essais / Capture A before testing"));});
        Line([this]{
            if (Current.Advice.Contains(TEXT("ProfileGPU")))
                return FString(TEXT("GPU · tester une seule réduction à la fois / GPU · try one reduction at a time"));
            return Current.Fps ? FString(TEXT("Aucune surcharge GPU corrélée · essais visuels facultatifs / No correlated GPU overrun · optional visual trials")) : FString();
        },Mint);
        Line([]{return TEXT("Hors antenne · cocher les essais souhaités. Les réglages sont globaux à l’éditeur.\nOff air · select trials. Settings affect the entire editor.");},Amber);
        for (auto& O:Options)
        {
            O.Cached=Var(O.Key);
            Box->AddSlot().AutoHeight().Padding(4,5)[SNew(SCheckBox)
                .IsEnabled_Lambda([this,&O]{return !Running && A.Fps>0 && Trial.Active.IsEmpty() && O.Available();})
                .IsChecked_Lambda([&O]{return O.Checked ? ECheckBoxState::Checked:ECheckBoxState::Unchecked;})
                .OnCheckStateChanged_Lambda([&O](ECheckBoxState State){
                    O.Checked=State==ECheckBoxState::Checked;
                    if (auto* C=Var(O.Key)) O.Preview=C->GetString();
                })
                [SNew(STextBlock).AutoWrapText(true).Text_Lambda([&O]{
                    auto* C=O.Cached;
                    return Txt(O.Caption+TEXT("\n")+O.Key+TEXT("    ")+(C ? C->GetString():FString(TEXT("—")))+
                        (O.Available() ? TEXT("  →  ")+O.Target : FString(TEXT("    —"))));
                })]];
        }
        Box->AddSlot().AutoHeight().Padding(4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Sauver et appliquer / Back up and apply"),[this]{
                if (FMessageDialog::Open(EAppMsgType::YesNo,Txt(TEXT("Appliquer les essais cochés à tout l’éditeur après sauvegarde ?\nApply checked trials across the editor after backup?")))==EAppReturnType::Yes)
                {
                    Trial.Apply(Options);
                    for (auto& O:Options) O.Checked=false;
                }
            },[this]{return A.Fps && !Running && Trial.Active.IsEmpty() && Options.ContainsByPredicate([](const FOption& O){return O.Checked;});})]
            +SHorizontalBox::Slot().AutoWidth().Padding(5,0)[Button(TEXT("Restaurer / Restore"),[this]{Trial.Restore();},[this]{return !Running && !Trial.Active.IsEmpty();})]];
        Line([this]{return Trial.Status;},Amber);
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
public:
    void StartupModule() override
    {
        if (IsRunningCommandlet()) return;
        FGlobalTabmanager::Get()->RegisterNomadTabSpawner(Id,FOnSpawnTab::CreateRaw(this,&FDoctor::Spawn))
            .SetDisplayName(Txt(TEXT("mm. PerfDoctor"))).SetMenuType(ETabSpawnerMenuType::Hidden);
        Command=IConsoleManager::Get().RegisterConsoleCommand(TEXT("PerfDoctor.Capture"),TEXT("Mesurer A puis B / Capture A then B"),
            FConsoleCommandDelegate::CreateLambda([this]{
                if (!GEditor || Running) return;
                FGlobalTabmanager::Get()->TryInvokeTab(Id);
                Begin(A.Fps>0);
            }),ECVF_Default);
        UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this,&FDoctor::Register));
    }
    void ShutdownModule() override
    {
        if (IsRunningCommandlet()) return;
        Stop();
        Trial.Restore();
        if (auto P=Tab.Pin()) P->RequestCloseTab();
        if (Command) IConsoleManager::Get().UnregisterConsoleObject(Command,false);
        UToolMenus::UnRegisterStartupCallback(this);
        UToolMenus::UnregisterOwner(this);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(Id);
    }
};
}
IMPLEMENT_MODULE(PD::FDoctor, PerfDoctor)
