# Progress Log

Newest entries first. Each entry: date, task, what was built, which acceptance criteria pass, what's left, editor work needed from me.

---

## 2026-12-01: Task 00 Project setup

**Built**
- Enabled the `GameplayAbilities` plugin in `ActionGameTesting.uproject`.
- Added `GameplayAbilities`, `GameplayTags` and `GameplayTasks` to `PublicDependencyModuleNames`. All existing deps are kept.
- Created `Core/`, `Input/`, `Abilities/`, `Attributes/`, `Combat/`, `Characters/`, `Data/` and `Tests/` under `Source/ActionGameTesting/`, and added each one to `PublicIncludePaths`. The folders that have no code yet hold a `.gitkeep` so Git keeps them.
- Added `Core/NenGameplayTags.h/.cpp` with all 34 starting tags from the spec, declared as native tags in `namespace NenGameplayTags` (for example `NenGameplayTags::Input_Hand_Right`).
- Added the automation test `Tests/NenGameplayTagsTest.cpp` (`ActionGameTesting.GameplayTags.StartingTagsExist`).

**GAS global data:** no manual `InitGlobalData()` call is needed in UE 5.8. `IGameplayAbilitiesModule::GetAbilitySystemGlobals()` creates the globals the first time anything asks for them and calls `InitGlobalData()` itself (engine `GameplayAbilitiesModule.cpp`). So none was added.

**Acceptance criteria**
- Project compiles clean with the new modules: **pass** (Build.bat succeeded with no warnings or errors).
- All starting tags exist as native tags: **pass**. The automation test checks that each native tag is valid and resolves to the exact spec string through `UGameplayTagsManager`.
- Tags appear in the editor's tag picker: **needs your check** (see below).

**Left:** nothing in code.

**Editor work for you**
- Open Project Settings > Gameplay Tags (or any tag picker) and confirm the `Input`, `Action`, `Hands`, `Status`, `Limb`, `Event`, `SetByCaller` and `Element` tags are listed. No assets are needed for this task.