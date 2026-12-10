#include "TwinLightThemeCommandlet.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetTree.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanelSlot.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"
#include "EngineUtils.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "TwinThemeAssets.h"

UTwinLightThemeCommandlet::UTwinLightThemeCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

int32 UTwinLightThemeCommandlet::Main(const FString& Params)
{
    if (Params.Contains(TEXT("Apply"))) return ApplyTwinLightTheme() ? 0 : 3;
    FString Dump;
    const TCHAR* Names[] = { TEXT("WBP_TwinRoot"), TEXT("WBP_StatusBar"), TEXT("WBP_LapFlow"), TEXT("WBP_LapCell"), TEXT("WBP_EntityList"), TEXT("WBP_EntityRow"), TEXT("WBP_EntityDetail"), TEXT("WBP_BodyList"), TEXT("WBP_BodyRow"), TEXT("WBP_CommandBar"), TEXT("WBP_AlarmList"), TEXT("WBP_AlarmRow"), TEXT("WBP_EventTicker"), TEXT("WBP_EventRow"), TEXT("WBP_DetailRow") };
    for (const TCHAR* Name : Names)
    {
        UWidgetBlueprint* BP = LoadObject<UWidgetBlueprint>(nullptr, *FString::Printf(TEXT("/Game/UI/Twin/%s.%s"), Name, Name));
        if (!BP) return 1;
        Dump += FString::Printf(TEXT("\n=== %s parent=%s ===\n"), Name, *GetNameSafe(BP->ParentClass));
        BP->WidgetTree->ForEachWidget([&Dump](UWidget* W)
        {
            Dump += FString::Printf(TEXT("%s %s parent=%s"), *W->GetClass()->GetName(), *W->GetName(), *GetNameSafe(W->GetParent()));
            if (UTextBlock* T = Cast<UTextBlock>(W)) Dump += TEXT(" text=") + T->GetText().ToString();
            if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(W->Slot))
            {
                FMargin O = S->GetOffsets();
                Dump += FString::Printf(TEXT(" offsets=%.0f,%.0f,%.0f,%.0f anchors=%s/%s"), O.Left, O.Top, O.Right, O.Bottom, *S->GetAnchors().Minimum.ToString(), *S->GetAnchors().Maximum.ToString());
            }
            Dump += TEXT("\n");
        });
        if (BP->GeneratedClass)
        {
            UObject* CDO = BP->GeneratedClass->GetDefaultObject();
            for (TFieldIterator<FObjectProperty> It(BP->ParentClass); It; ++It)
            {
                if (It->HasAnyPropertyFlags(CPF_Edit)) Dump += It->GetName() + TEXT("=") + GetPathNameSafe(It->GetObjectPropertyValue_InContainer(CDO)) + TEXT("\n");
            }
        }
    }
    UWorld* World = UEditorLoadingAndSavingUtils::LoadMap(TEXT("/Game/Factory/Level/Factory"));
    if (!World) return 2;
    for (TActorIterator<AActor> It(World); It; ++It)
        Dump += FString::Printf(TEXT("ACTOR %s %s loc=%s rot=%s\n"), *It->GetClass()->GetName(), *It->GetActorLabel(), *It->GetActorLocation().ToString(), *It->GetActorRotation().ToString());
    FFileHelper::SaveStringToFile(Dump, *(FPaths::ProjectSavedDir() / TEXT("GT25-inspect.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    UE_LOG(LogTemp, Display, TEXT("GT25 inspection saved."));
    return 0;
}
