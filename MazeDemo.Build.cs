// MazeDemo.Build.cs
// Файл сборки модуля Unreal Engine. Поместите его в Source/MazeDemo/.
// Если хотите подключить полноценный State Tree-ассет, добавьте в
// PublicDependencyModuleNames модули "StateTreeModule" и "GameplayStateTreeModule".

using UnrealBuildTool;

public class MazeDemo : ModuleRules
{
    public MazeDemo(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore"
        });

        PrivateDependencyModuleNames.AddRange(new string[] { });
    }
}
