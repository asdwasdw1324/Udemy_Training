# Udemy_Training 改动汇总（由 MCode 完成）

| 项 | 值 |
|---|---|
| 生成时间 | 2026-12-17 |
| 工程 | `C:\Users\Frank\Documents\Unreal Projects\Udemy_Training` |
| 当前引擎 | UE 5.8（`EngineAssociation = 5.8`，由编辑器从 5.5 升级） |
| 改动规模 | 20 个受 git 跟踪文件，+315 / −100 行（其中 19 个是我改的，`.vsconfig` 是工具链自动改的） |
| 提交状态 | **全部未提交**（`master` 工作区改动） |
| 不在 git 里的改动 | `Config/*.ini`、`Content/**/*.uasset` 被 `.gitignore` 排除，改了也不会入库 |

---

## 1. 改动文件总表（git 可见部分）

| 文件 | 增 / 删 | 阶段 | 说明 |
|---|---|---|---|
| `Source/Udemy_Training/Private/BaseAbilitySystemComponent.cpp` | +2 / −2 | A 缺陷修复 | 武器能力只清第一个 |
| `Source/Udemy_Training/Private/Animation/WarriorHeroAnimInstance.cpp` | +1 / −1 | A 缺陷修复 | 动画实例自我赋值导致 `OwningHeroCharacter` 永远为空 |
| `Source/Udemy_Training/Private/HeroGameBase/WarriorAIController.cpp` | +5 / −0 | A 缺陷修复 | AI 队伍判定空指针 |
| `Source/Udemy_Training/Private/DataAsset/DataAsset_InputConfig.cpp` | +6 / −3 | A 缺陷修复 | `bLogNotFound` 参数被覆盖成常量 |
| `Source/Udemy_Training/Private/BaseAttributeSet.cpp` | +47 / −13 | A + B | 血量除零保护、属性回调断言加固、属性复制 |
| `Source/Udemy_Training/Public/BaseAttributeSet.h` | +13 / −6 | B 属性复制 | 6 个属性加 `Replicated` 与复制注册声明 |
| `Source/Udemy_Training/Private/BaseHeroCharacter.cpp` | +116 / −42 | A + D | 输入绑定断言加固 + PUBG 自由视角重写 |
| `Source/Udemy_Training/Public/BaseHeroCharacter.h` | +14 / −1 | A + D | 多余分号 + Tick / 自由视角函数声明 |
| `Source/Udemy_Training/Private/WarriorBlueprintFunctionLibrary.cpp` | +21 / −3 | A 缺陷修复 | 4 处 `CastChecked` + 空指针 |
| `Source/Udemy_Training/Private/GameplayAbility/HeroGameplayAbility.cpp` | +4 / −2 | A 缺陷修复 | 英雄技能控制器断言 |
| `Source/Udemy_Training/Private/BaseGameplayAbility.cpp` | +13 / −7 | A 缺陷修复 | ActorInfo 判空 + 效果应用 assert 与失败语义矛盾 |
| `Source/Udemy_Training/Private/BaseEnemyCharacter.cpp` | +16 / −6 | A 缺陷修复 | 异步加载回调裸捕获 `this` |
| `Source/Udemy_Training/Private/Combat/PawnCombatComponent.cpp` | +16 / −5 | A 缺陷修复 | 重复注册断言、无武器断言 |
| `Source/Udemy_Training/Private/WarriorBaseWeapon.cpp` | +10 / −2 | A 缺陷修复 | 武器 overlap 回调无 instigator 断言 |
| `Source/Udemy_Training/Private/Animation/WarriorCharacterAnimInstance.cpp` | +12 / −1 | D 自由视角 | 新增 `Direction` 计算 |
| `Source/Udemy_Training/Public/Animation/WarriorCharacterAnimInstance.h` | +3 / −0 | D 自由视角 | 新增 `Direction` 声明 |
| `Source/Udemy_Training.Target.cs` | +1 / −1 | C 构建 | `BuildSettingsVersion` V5 → V7 |
| `Source/Udemy_TrainingEditor.Target.cs` | +1 / −1 | C 构建 | 同上 |
| `Udemy_Training.uproject` | +9 / −1 | C 构建 | 加 `ModelContextProtocol` + `AllToolsets`；`EngineAssociation` 5.5→5.8 是编辑器改的 |
| `.vsconfig` | +5 / −3 | — | **工具链自动改的，不是我**（VS 组件 14.38→14.44 等） |

---

## 2. 阶段 A：源码缺陷修复（13 个文件 / 20 处）

审查范围：`Source/Udemy_Training`（46 个类、92 个文件、约 2,900 行）+ `Config/*.ini` + `.uproject`。

### P0 — 功能性错误（7 处）

1. **武器能力只清掉第一个** — `BaseAbilitySystemComponent.cpp` · `RemovedGrantedHeroWeaponAbilities`
   `InSpecHandlesToRemove.Empty()` 写在 for 循环体内，第一次迭代就清空数组，之后的能力全部残留。→ `Empty()` 移到循环之后。
2. **动画实例自我赋值** — `WarriorHeroAnimInstance.cpp` · `NativeInitializeAnimation`
   `OwningHeroCharacter = Cast<ABaseHeroCharacter>(OwningHeroCharacter);` 拿自己转自己，永远为空，放松状态动画分支不生效。→ 改为转换 `OwningCharacter`。
3. **AI 队伍判定空指针** — `WarriorAIController.cpp` · `GetTeamAttitudeTowards`
   `Cast<const APawn>(&Other)` 失败返回 null 后立刻解引用。→ 非 Pawn 返回 `ETeamAttitude::Neutral`。
4. **`bLogNotFound` 被覆盖成常量** — `DataAsset_InputConfig.cpp` · `FindNativeInputActionByTag`
   写的是 `bLogNotFound = true;`，把调用方传进来的开关覆盖掉。→ 改为真正的条件日志。
5. **退出自由视角后角色不再转向** — `BaseHeroCharacter.cpp` · `Input_FreeLookEnded`
   `bOrientRotationToMovement = true;` 被关在 `if (Controller)` 里，Controller 为空就永久失去转向能力。→ 移到 if 块外。
   *注：阶段 D 重写了自由视角逻辑，该分支已由 `Tick()` 里每帧调用的 `ApplyFacingMode()` 取代。*
6. **血量百分比可能除零** — `BaseAttributeSet.cpp` · `PostGameplayEffectExecute`
   `GetCurrentHealth()/GetMaxHealth()` 未防 `MaxHealth == 0`。→ 加保护，并保证广播的是钳制后的新值。
7. **头文件多余分号** — `BaseHeroCharacter.h` · `override;;` → `override;`。

### P1 — 崩溃加固（13 处，编号 8–17，部分条目同一文件多处）

8. `BaseHeroCharacter.cpp` · `SetupPlayerInputComponent`：`GetController<APlayerController>()->GetLocalPlayer()` 未判空、`checkf(InputConfigDataAsset)`、`CastChecked<UBaseHeroEnhancedInputComponent>`、`AddMappingContext` 前未判空。→ 全部改为判空 + 明确错误日志。
9. `BaseAttributeSet.cpp` · `PostGameplayEffectExecute`：`checkf(CachedPawnUIInterface.IsValid())` 且断言消息自身解引用 avatar。→ avatar 为空直接返回；无 UI 接口时照常结算属性，只跳过 UI 广播。
10. `WarriorBlueprintFunctionLibrary.cpp`（4 处）：`CastChecked<UBaseAbilitySystemComponent>` 与 ASC 为空后的解引用。→ 改 `Cast` + 判空返回。
11. `HeroGameplayAbility.cpp` · `GetHeroPlayerControllerFromActorInfo`：`CastChecked<AHeroPlayerController>`。→ 改 `Cast`；`GetHeroCombatComponentFromActorInfo` 补判空。
12. `BaseGameplayAbility.cpp`（3 处）：`CurrentActorInfo->AbilitySystemComponent`、`GetAvatarActorFromActorInfo()->FindComponentByClass` 未判空，且两个孪生方法风格不统一。→ 统一判空。
13. `BaseGameplayAbility.cpp` · `NativeApplyEffectSpecHandleToTarget`：`check(TargetAsc && InSpecHandle.IsValid())` 与 `BP_ApplyEffectSpecHandleToTarget` 的 `OutSuccessType` 失败语义矛盾。→ 改为返回无效句柄。
14. `BaseEnemyCharacter.cpp` · `InitialEnemyStartUpData`：`RequestAsyncLoad` 的 lambda 裸捕获 `this`。→ 改 `TWeakObjectPtr` 守卫。
15. `PawnCombatComponent.cpp` · `RegisterSpawnedWeapon`：重复注册 `checkf`。→ 告警并保留首次注册。
16. `PawnCombatComponent.cpp` · `ToggleWeaponCollision`：无装备武器时 `check(WeaponToToggle)`。→ 告警并返回。
17. `WarriorBaseWeapon.cpp`（2 处 overlap 回调）：`checkf(WeaponOwningPawn)`。→ 告警并返回。

---

## 3. 阶段 B：属性复制

- `Public/BaseAttributeSet.h`：`CurrentHealth` / `MaxHealth` / `CurrentRage` / `MaxRage` / `AttackPower` / `DefensePower` 6 个属性加 `Replicated`，声明 `GetLifetimeReplicatedProps`。
- `Private/BaseAttributeSet.cpp`：实现 `GetLifetimeReplicatedProps`，用 `DOREPLIFETIME_CONDITION_NOTIFY(..., COND_None, REPNOTIFY_Always)` 注册。
- `DamageTaken` 是元属性（伤害计算当场消费），**刻意不复制**。
- 联机 HUD 同步按你的决定**没有做**（单机链路已经是正确的）。

---

## 4. 阶段 C：配置与工程文件

| 文件 | 改动 |
|---|---|
| `Config/DefaultGame.ini` | `GameplayCueNotifyPaths`：`/Game/GameplayCues` → `/Game/GamePlayCues`（实际目录大写 P） |
| `Config/DefaultGame.ini` | `ProjectName`：模板名 → `Udemy_Training` |
| `Config/DefaultEngine.ini` | `GlobalDefaultGameMode`：模板 `BP_ThirdPersonGameMode` → `/Game/HeroGameBase/HeroBase/BP_BaseGameModeBase.BP_BaseGameModeBase_C` |
| `Config/DefaultEngine.ini` | 删除重复的 `DefaultGraphicsRHI=DefaultGraphicsRHI_DX12` 行 |
| `Source/Udemy_Training.Target.cs`、`Source/Udemy_TrainingEditor.Target.cs` | `DefaultBuildSettings` V5 → V7（UE 5.8 拒绝 V5 构建） |
| `Udemy_Training.uproject` | `Plugins` 数组加入 `ModelContextProtocol`、`AllToolsets` |

> ⚠️ `*.ini` 被 `.gitignore` 第 83 行排除，`git ls-files Config` 为空 —— 这 4 项配置**只存在于本机**，换机器/重装会丢，也不会被提交。

---

## 5. 阶段 D：PUBG 自由视角 C++

### `Public/BaseHeroCharacter.h`
- 新增 `Tick` 声明；新增 `EnterFreeLook()` / `ExitFreeLook()` / `ApplyFacingMode()` / `HasEquippedWeapon()`。

### `Private/BaseHeroCharacter.cpp`
- 新增 include：`GameFramework/PlayerController.h`、`InputCoreTypes.h`。
- 构造函数打开 Tick：`PrimaryActorTick.bCanEverTick = true; bStartWithTickEnabled = true;`。
- `Input_Move`：删除自由视角下手动 `RInterpTo` + `SetActorRotation`（身体不再转）；移动基准保留 `bIsFreeLooking ? FreeLookMovementRotation : Controller->GetControlRotation()`。
- `Input_FreeLookStarted` / `Input_FreeLookEnded`：只调用 `EnterFreeLook()` / `ExitFreeLook()`。
- `EnterFreeLook()`（幂等）：`FreeLookMovementRotation = Controller ? Controller->GetControlRotation() : GetActorRotation();` 快照按下那一刻的镜头朝向。
- `ExitFreeLook()`（幂等）：`Controller->SetControlRotation(FRotator(CurrentControlRot.Pitch, FreeLookMovementRotation.Yaw, CurrentControlRot.Roll));` 硬切回按下时的 Yaw。
- `ApplyFacingMode()`：`bUseControllerDesiredRotation = bHasWeapon && !bIsFreeLooking;` `bOrientRotationToMovement = !bHasWeapon && !bIsFreeLooking;`。
- `HasEquippedWeapon()`：`HeroCombatComponent && HeroCombatComponent->GetCharacterCurrentEquippedWeapon() != nullptr`（不用 ASC 标签，因为没人往 ASC 加 `Player.Weapon.Axe`）。
- `Tick()`：用 `IsInputKeyDown(EKeys::LeftControl)` 校正 `bIsFreeLooking`，再每帧 `ApplyFacingMode()`。

### `Public/Animation/WarriorCharacterAnimInstance.h` + `Private/Animation/WarriorCharacterAnimInstance.cpp`
- 新增 `Direction`（-180~180）：`UnrotateVector` + `atan2(LocalVelocity.Y, LocalVelocity.X)`，手写不引入 `AnimGraphRuntime`。

### 设计要点（为什么这么写）
- 原问题：移动基准←朝向、角色朝向←移动方向、镜头←角色朝向 三环闭环导致转圈。
- 引擎 `CharacterMovementComponent.cpp:6649-6656` 中 `bOrientRotationToMovement` 优先于 `bUseControllerDesiredRotation`，两个都开会掉进「跟随镜头不生效」的坑。
- 现在以 `ControlRotation` 为唯一真值源，移动基准 / 角色朝向 / 相机都只读它，闭环断开。
- 回正与快照统一用**按下那一刻的镜头朝向**（不是角色朝向）。
- 兜底硬编码 `EKeys::LeftControl`，改键位必须同步改 `Tick` 里那一行。

### 编译
- UE 5.8 + `-NoUBA`，两次均 `Result: Succeeded`，exit 0，0 error 0 warning。

---

## 6. 阶段 E：动画资产接线（`.uasset`，不在 git 里）

- **`/Game/Animation/BS/BS_AxeLocomotion_2D`**（你手动创建，我写入数据并保存）
  - 两条轴：X = `GroundSpeed` 0→400；Y = `Direction` -180→180，`bWrapInput = true`。
  - 8 个采样点：`Hero_Idle_Axe`(0,0)、`Hero_Axe_Walk_Fwd`(200,0)、`Hero_Axe_JogFwd_Loop`(400,0)、`Hero_Axe_Walk_FwdLeft`(400,-45)、`Hero_Axe_Walk_Left`(400,-90)、`Hero_Axe_Walk_Right`(400,90)、`Hero_Axe_Walk_BwdRight`(400,135)、`Hero_Axe_Walk_Bwd`(400,180)。
  - 骨架 `SK_Hero`，8 个采样点经编辑器校验未被剔除。
- **`/Game/Animation/MasterAnimLayer_Hero` 与 `/Game/Animation/AnimLayer/AnimLayer_HeroAxe`**
  - 两个 CDO 的 `default Locomotion Blend Space` 从 `BS_DefautLocomotion_Axe` 改指向 `BS_AxeLocomotion_2D`。原 1D 资产保留未删，回退只需指回去。
- **`MasterAnimLayer_Hero:ArmedLocomotionState` 图**
  - 混合空间节点：打开 `ShowPinForProperties` 里 Y 的 `bShowPin`（历史上被关成 false，所以一直没有 Y 引脚），并设节点自身 `Node.BlendSpace` 为 2D 资产（让 Y 引脚不被 1D 逻辑隐藏）；运行时仍由变量驱动。
  - 新增节点 `K2Node_CallFunction_0`（`GetWarriorHeroAnimInstance()`）→ `K2Node_VariableGet_1`（`GetDirection`，取 `Direction`），输出接到混合空间节点 Y 引脚。
  - 原有连线保持：X ← `K2Node_PropertyAccess_0`，BlendSpace ← `K2Node_VariableGet_0`，Pose → Root。
  - 打开混合空间编辑器触发 `ResampleData()` 重建三角剖分后保存（`BlendSpaceData` 会序列化，不重建的话剖分为空、运行时没有动画）。
- **未替换 PropertyAccess 的原因**：`UK2Node_PropertyAccess` 的路径存在隐藏的 `Path` 属性里，MCP 属性工具读不到也写不了（非可编辑属性），所以改用两个普通 K2 节点，效果等价。

---

## 7. 文档（`Docs/`，未跟踪）

| 文件 | 内容 |
|---|---|
| `Docs/SourceAndConfigAudit.md` | 源码与配置审查报告：缺陷清单、属性复制说明、验证与回滚方式 |
| `Docs/FreeLookPubgCamera.md` | 自由视角设计与实现说明，12 章节（13,399 bytes） |
| `Docs/cylinder_spawned.png` | 验证 MCP 连通性时生成的截图 |
| `Docs/ChangesSummary.md` | 本文件 |

---

## 8. 验证状态

| 项 | 状态 |
|---|---|
| 阶段 A 缺陷修复（UE 5.5 增量编译） | ✅ 16/16 action，0 error 0 warning |
| 阶段 B/C 属性复制与配置（UE 5.8） | ✅ 模块在 5.8 下编译链接通过（`BuildId` 变化，编辑器成功加载）；那次构建未保留完整日志，**无法确认 0 warning** |
| 阶段 D 自由视角 C++（UE 5.8，两次 `-NoUBA`） | ✅ `Result: Succeeded`，0 error 0 warning |
| 阶段 E 两个动画层蓝图编译 | ✅ 编译通过，编辑器日志无编译错误 |
| 阶段 E 2D 混合空间数据 | ✅ 采样点/轴范围读回核对；剖分由编辑器打开时重建（未直接读 `BlendSpaceData`） |
| **运行时行为（PIE 横移动画、镜头回正、转身手感）** | ❌ **全部未验证** —— 需进 PIE 实测 |

---

## 9. 回滚

整体回退源码改动：

```powershell
git -C "C:\Users\Frank\Documents\Unreal Projects\Udemy_Training" checkout -- Source/
```

逐文件回退：`git checkout -- <文件路径>`（例如 `Source/Udemy_Training/Private/BaseHeroCharacter.cpp`）。

注意：
- `git checkout -- Source/` **不会**撤销 `Config/*.ini` 和 `Content/*.uasset` 的改动（它们不在版本控制里）。
- 撤 `BaseAttributeSet.cpp` 会连带撤掉阶段 A 的属性回调加固，所以更干净的做法是只删 `BaseAttributeSet.h` 里的 `Replicated` 标记和 `GetLifetimeReplicatedProps` 实现。
- 还原 `Target.cs` 的 V7→V5 会让 UE 5.8 重新拒绝构建。
- 动画资产回退：把 `MasterAnimLayer_Hero` 与 `AnimLayer_HeroAxe` 的 `default Locomotion Blend Space` 指回 `BS_DefautLocomotion_Axe`，并删掉 `ArmedLocomotionState` 里新增的两个节点与 Y 连线。

---

## 10. 已知局限 / 待办

- 缺 `Hero_Axe_Walk_BwdLeft` 动画，方向 -135° 附近由「左移」和「后退」混合；工程里也没有 `MirrorDataTable` 可镜像。
- 左 Ctrl 硬编码在 `Tick()` 里，改键需同步。
- 右键肩射不在本次范围。
- 徒手状态保持原样（无方向动画）。
- MCP 服务（`127.0.0.1:8000`，无认证）如需关闭，在编辑器控制台执行 `ModelContextProtocol.StopServer`。
