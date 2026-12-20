using UnrealBuildTool;

public class Japow : ModuleRules
{
    public Japow(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "ProceduralMeshComponent", "ApplicationCore" });
        RuntimeDependencies.Add("$(ProjectDir)/Content/Mountain/WinterCanopy.bin", StagedFileType.UFS);
        RuntimeDependencies.Add("$(ProjectDir)/Content/Mountain/Hokkaido.bin", StagedFileType.UFS);
    }
}
