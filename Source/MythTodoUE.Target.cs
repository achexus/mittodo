using UnrealBuildTool;
public class MythTodoUETarget : TargetRules {
 public MythTodoUETarget(TargetInfo Target) : base(Target) {
  Type = TargetType.Game;
  DefaultBuildSettings = BuildSettingsVersion.Latest;
  IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
  ExtraModuleNames.Add("MythTodoUE");
 }
}
