// Avoid embedding the build machine's absolute path in the public DLL.
#line 3 "Checks.inl"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPerfDoctorChecks,"PerfDoctor.Regression",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPerfDoctorChecks::RunTest(const FString&)
{
    TArray<PD::FSample> Frames;
    Frames.Init(PD::FSample{{10,2008,2,6,0}},600);
    Frames[599]=PD::FSample{{100,2008,3,80,0}};
    PD::FResult R;
    R.Analyze(Frames,50);
    TestEqual(TEXT("P95"),R.P95,10.);
    TestEqual(TEXT("1% low"),R.Low,40.);
    TestEqual(TEXT("Pics / Spikes"),R.Spike,1);
    TestTrue(TEXT("GPU"),R.Advice.Contains(TEXT("GPU")));
    TestFalse(TEXT("Compteur figé / Frozen counter"),R.Advice.Contains(TEXT("ticks")));
    const TCHAR* Key=TEXT("PerfDoctor.QA.Mock");
    auto& Manager=IConsoleManager::Get();
    if (Manager.FindConsoleVariable(Key)) return false;
    auto* C=Manager.RegisterConsoleVariable(Key,5,TEXT("Essai / Test"),ECVF_Default);
    PD::FTrial T;
    TArray<PD::FOption> O={{Key,TEXT("3"),TEXT("Essai / Test"),true,TEXT("5"),C}};
    TestTrue(TEXT("Sauvegarde / Backup"),T.Apply(O));
    TestEqual(TEXT("Valeur / Value"),C->GetInt(),3);
    TestFalse(TEXT("Doublon / Duplicate"),T.Apply(O));
    FString Data;
    TestTrue(TEXT("Relecture / Read back"),FFileHelper::LoadFileToString(Data,*T.File) && Data.Contains(TEXT("Mock\t5\t3")));
    C->Set(4,ECVF_SetByConsole);
    TestFalse(TEXT("Conflit / Conflict"),T.Restore());
    TestEqual(TEXT("Préservation / Preservation"),C->GetInt(),4);
    C->Unset(ECVF_SetByConsole);
    TestEqual(TEXT("Retrait / Unset"),C->GetInt(),5);
    TestTrue(TEXT("Nouvel essai / New trial"),T.Apply(O));
    TestTrue(TEXT("Restauration / Restore"),T.Restore());
    TestEqual(TEXT("Origine / Original"),C->GetInt(),5);
    Manager.UnregisterConsoleObject(Key,false);
    if (FParse::Param(FCommandLine::Get(),TEXT("PerfDoctorTrialQA")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) && FApp::IsUnattended())
    {
        const TCHAR* Bloom=TEXT("r.BloomQuality");
        auto* B=PD::Var(Bloom);
        if (!B) return false;
        const FString Initial=B->GetString();
        const uint32 Prev=PD::FTrial::Priority(B);
        TArray<PD::FOption> Real={{Bloom,TEXT("3"),TEXT("Bloom"),true,Initial,B}};
        TestTrue(TEXT("Bloom · application / apply"),T.Apply(Real));
        TestEqual(TEXT("Bloom · essai / trial"),B->GetInt(),3);
        TestTrue(TEXT("Bloom · restauration / restore"),T.Restore());
        TestEqual(TEXT("Bloom · valeur / value"),B->GetString(),Initial);
        TestEqual(TEXT("Bloom · priorité / priority"),PD::FTrial::Priority(B),Prev);
    }
    return true;
}
#endif
