using UnrealBuildTool;

public class GridInventoryEd : ModuleRules
{
    public GridInventoryEd(ReadOnlyTargetRules Target) : base(Target)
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
                "InventorySystemEd", 
                "GridInventory",
                "DeveloperSettings",
            }
        );
    }
}