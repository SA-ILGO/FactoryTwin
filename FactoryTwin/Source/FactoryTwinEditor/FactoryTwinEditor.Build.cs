using UnrealBuildTool;

public class FactoryTwinEditor : ModuleRules
{
    public FactoryTwinEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "FactoryTwin", "UMG" });
        PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "UMGEditor", "Kismet", "KismetCompiler", "BlueprintGraph", "Slate", "SlateCore", "AssetTools", "AssetRegistry", "MaterialEditor", "Projects" });
    }
}
