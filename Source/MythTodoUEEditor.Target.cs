using UnrealBuildTool;
public class MythTodoUEEditorTarget : TargetRules {
 public MythTodoUEEditorTarget(TargetInfo Target) : base(Target) {
  Type = TargetType.Editor;
  DefaultBuildSettings = BuildSettingsVersion.Latest;
  IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
  ExtraModuleNames.Add("MythTodoUE");
 }
}
