using UnrealBuildTool;

public class InventorySystemEd : ModuleRules
{
    public InventorySystemEd(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "CoreUObject",
                "Engine",
                "Slate",
                "SlateCore", 
                "InventorySystem",
                "DeveloperSettings",
                "UnrealEd"
            }
        );
    }
}