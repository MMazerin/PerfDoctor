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

    bool Available() const
    {
        IConsoleVariable* C = Cached;
        return C && !C->TestFlags(ECVF_ReadOnly) && !C->TestFlags(ECVF_Cheat) &&
               (uint32(C->GetFlags()) & uint32(ECVF_SetByMask)) < uint32(ECVF_SetByPreview) &&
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
            IConsoleVariable* C = Var(Item.Key);
            if (!C) { Clean=false; continue; }
            C->Unset(ECVF_SetByPreview,Tag);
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
            if (!C || C!=O.Cached || !O.Available() || C->GetString() != O.Preview)
            {
                Status = TEXT("Valeurs modifiées, resélectionner / Values changed, select again");
                return false;
            }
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
            IConsoleVariable* C = Var(Item.Key);
            if (C && Priority(C) == Item.Priority && C->GetString() == Item.Before)
            {
                C->Set(*Item.After,ECVF_SetByPreview,Tag);
                FChange Actual = Item;
                Actual.After = C->GetString();
                Active.Add(Actual);
                if (C->GetFloat() == FCString::Atof(*Item.After) && Priority(C)==uint32(ECVF_SetByPreview)) continue;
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
