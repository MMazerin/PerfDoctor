#pragma once

namespace PD
{
inline FString Root()
{
    return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("PerfDoctor"));
}

inline IConsoleVariable* Var(const FString& Key)
{
    return IConsoleManager::Get().FindConsoleVariable(*Key);
}

struct FOption
{
    FString Key, Target, Caption;
    bool Checked = false;
    FString Preview;
    IConsoleVariable* Cached = nullptr;

    FLevelEditorViewportClient* ViewClient() const
    {
#if ENGINE_MINOR_VERSION < 3
        return nullptr;
#else
        return Key==TEXT("r.ScreenPercentage") && GEditor && !GEditor->PlayWorld ?
            GCurrentLevelEditingViewportClient : nullptr;
#endif
    }

    FString Read() const
    {
#if ENGINE_MINOR_VERSION >= 3
        if (auto* V=ViewClient())
            return FString::FromInt(V->IsPreviewingScreenPercentage() ? V->GetPreviewScreenPercentage() :
                FMath::RoundToInt(100.f*V->GetDefaultPrimaryResolutionFractionTarget()));
#endif
        return Cached ? Cached->GetString() : FString(TEXT("—"));
    }

    bool Available() const
    {
#if ENGINE_MINOR_VERSION >= 3
        if (auto* V=ViewClient())
            return V->SupportsPreviewResolutionFraction() && FCString::Atoi(*Read())>FCString::Atoi(*Target);
#endif
        if (Key==TEXT("r.ScreenPercentage") && GEditor && !GEditor->PlayWorld) return false;
        IConsoleVariable* C = Cached;
        return C && !C->TestFlags(ECVF_ReadOnly) && !C->TestFlags(ECVF_Cheat) &&
#if ENGINE_MINOR_VERSION >= 4
               (uint32(C->GetFlags()) & uint32(ECVF_SetByMask)) < uint32(ECVF_SetByPreview) &&
#else
               (uint32(C->GetFlags()) & uint32(ECVF_SetByMask)) < uint32(ECVF_SetByCode) &&
#endif
               C->GetFloat() > FCString::Atof(*Target);
    }
};

struct FChange
{
    FString Key, Before, After;
    uint32 Priority;
};

// A restore can only target the in-memory transaction. Files are never executed.
struct FTrial
{
    TArray<FChange> Active;
    FString File, Status;
    FName Tag;
    TWeakPtr<SEditorViewport> ScreenWidget;
    bool WasPreview=false;
    int32 StoredPercent=0;
    static constexpr uint32 ViewPriority=0xffffffff;

    static uint32 Priority(IConsoleVariable* C)
    {
        return uint32(C->GetFlags()) & uint32(ECVF_SetByMask);
    }

    bool Restore()
    {
        if (Active.IsEmpty()) return false;
        bool Clean=true;
        for (int32 I=Active.Num()-1; I>=0; --I)
        {
            const FChange& Item = Active[I];
            if (Item.Priority==ViewPriority)
            {
#if ENGINE_MINOR_VERSION >= 3
                auto Widget=ScreenWidget.Pin();
                auto V=Widget ? Widget->GetViewportClient() : nullptr;
                if (V && V->IsPreviewingScreenPercentage() && V->GetPreviewScreenPercentage()==FCString::Atoi(*Item.After))
                {
                    V->SetPreviewScreenPercentage(StoredPercent);
                    V->SetPreviewingScreenPercentage(WasPreview);
                    Clean &= V->GetPreviewScreenPercentage()==StoredPercent && V->IsPreviewingScreenPercentage()==WasPreview;
                }
                else Clean=false;
#endif
                Active.RemoveAt(I);
                continue;
            }
            IConsoleVariable* C = Var(Item.Key);
            if (!C) { Clean=false; continue; }
#if ENGINE_MINOR_VERSION >= 4
            C->Unset(ECVF_SetByPreview,Tag);
#else
            if (Priority(C)==Item.Priority && C->GetString()==Item.After)
                C->SetWithCurrentPriority(*Item.Before);
            else Clean=false;
#endif
            Clean &= C->GetString()==Item.Before && Priority(C)==Item.Priority;
            Active.RemoveAt(I);
        }
        Status = Clean ? TEXT("Valeurs restaurées et vérifiées / Values restored and verified")
            : TEXT("Conflit · modification externe préservée / Conflict · external change preserved");
        return Clean;
    }

    bool Apply(const TArray<FOption>& Options)
    {
        if (!Active.IsEmpty()) return false;
        FString Body = TEXT("Variable\tAvant / Before\tEssai / Trial\tPriorité / Priority\n");
        TArray<FChange> Plan;
        for (const FOption& O : Options)
        {
            if (!O.Checked) continue;
            IConsoleVariable* C = Var(O.Key);
            if (!C || C!=O.Cached || !O.Available() || O.Read() != O.Preview)
            {
                Status = TEXT("Valeurs modifiées, resélectionner / Values changed, select again");
                return false;
            }
#if ENGINE_MINOR_VERSION >= 3
            if (auto* V=O.ViewClient())
            {
                ScreenWidget=V->GetEditorViewportWidget();
                if (!ScreenWidget.IsValid()) { Status=TEXT("Vue indisponible / View unavailable"); return false; }
                StoredPercent=V->GetPreviewScreenPercentage();
                WasPreview=V->IsPreviewingScreenPercentage();
                Body+=FString::Printf(TEXT("Viewport.ScreenPercentage\t%s\t%s\tpreview=%d stored=%d\n"),
                    *O.Preview,*O.Target,int32(WasPreview),StoredPercent);
                Plan.Add({O.Key,O.Preview,O.Target,ViewPriority});
                continue;
            }
#endif
            Plan.Add({O.Key, O.Preview, O.Target, Priority(C)});
            Body += FString::Printf(TEXT("%s\t%s\t%s\t%u\n"), *O.Key, *O.Preview, *O.Target, Priority(C));
        }
        if (Plan.IsEmpty())
        {
            Status = TEXT("Cocher une piste disponible / Select an available option");
            return false;
        }
        const FString Dir = Root() / TEXT("Backups");
        File = Dir / (FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S-")) + FGuid::NewGuid().ToString() + TEXT(".tsv"));
        FString Check;
        if (!IFileManager::Get().MakeDirectory(*Dir,true) ||
            !FFileHelper::SaveStringToFile(Body,*File,FFileHelper::EEncodingOptions::ForceUTF8,
                                          &IFileManager::Get(),FILEWRITE_NoReplaceExisting) ||
            !FFileHelper::LoadFileToString(Check,*File) || Check != Body)
        {
            Status = TEXT("Sauvegarde impossible · aucun changement / Backup failed · no changes");
            return false;
        }
        Tag=FName(*FPaths::GetBaseFilename(File));
        for (const FChange& Item : Plan)
        {
            if (Item.Priority==ViewPriority)
            {
#if ENGINE_MINOR_VERSION >= 3
                auto Widget=ScreenWidget.Pin();
                auto V=Widget ? Widget->GetViewportClient() : nullptr;
                if (V && V.Get()==GCurrentLevelEditingViewportClient)
                {
                    V->SetPreviewScreenPercentage(FCString::Atoi(*Item.After));
                    V->SetPreviewingScreenPercentage(true);
                    Active.Add(Item);
                    if (V->IsPreviewingScreenPercentage() && V->GetPreviewScreenPercentage()==FCString::Atoi(*Item.After)) continue;
                }
#endif
                Restore();
                Status=TEXT("Échec de prévisualisation / Preview failed · ")+Status;
                return false;
            }
            IConsoleVariable* C = Var(Item.Key);
            if (C && Priority(C) == Item.Priority && C->GetString() == Item.Before)
            {
#if ENGINE_MINOR_VERSION >= 4
                C->Set(*Item.After,ECVF_SetByPreview,Tag);
                const uint32 Expected=uint32(ECVF_SetByPreview);
#else
                C->SetWithCurrentPriority(*Item.After);
                const uint32 Expected=Item.Priority;
#endif
                FChange Actual = Item;
                Actual.After = C->GetString();
                Active.Add(Actual);
                if (C->GetFloat() == FCString::Atof(*Item.After) && Priority(C)==Expected) continue;
            }
            Restore();
            Status = TEXT("Échec d’application / Apply failed · ") + Status;
            return false;
        }
        Status = TEXT("Essai actif · sauvegarde vérifiée / Trial active · verified backup\n") + File;
        return true;
    }
};
}
