using UnrealBuildTool;
public class MythTodoUE : ModuleRules {
 public MythTodoUE(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","Slate","SlateCore","Json"});
 }
}
