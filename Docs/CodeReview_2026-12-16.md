# Udemy_Training 代码审查与完成度评估（2026-12-16）

## 0. 审阅范围与方法

- 对象：`Source/` 下 81 个文件（40 `.h` + 38 `.cpp` + 3 `.cs`，共 2961 行）、`Udemy_Training.uproject`、`.gitignore`、`.vsconfig`。
- 方法：**纯静态审阅**（逐文件阅读 + 交叉引用与标签使用统计）。
- 限制：仓库无 `Content/`、无 `Config/`；云端 Linux 沙箱无 UE 5.5 与 MSVC，**未编译、未运行**。下文所有"会导致编译失败/崩溃"的判断均为静态推断，需在 UE 5.5 编辑器中编译 + PIE 手测确认。
- 契约边界：`UDEMY_TRAINING_API` 导出宏、`WarriorGameplayTags` 内的标签字符串（如 `"Input.Move"`、`"Shared.Event.MeleeHit"`）视为跨蓝图契约，本报告**不建议改字符串值**；仅指出 C++ 变量名与声明不一致的问题。

## 1. 结论摘要

| 维度 | 判断 |
| --- | --- |
| 作为"C++ 框架层" | 约 **55%**：分层清晰、命名一致、GAS 主干完整，但存在 1 个确定的编译阻塞与 11 处高危逻辑/生命周期缺陷 |
| 作为"可玩的动作游戏" | 约 **25–30%**：核心玩法（连招、装备、受击、死亡、敌人 AI 行为、HUD）几乎全部依赖尚不存在的 `Content/` |
| 仓库当前可用性 | **可审阅、不可编译、不可运行**：缺 `UMG` 模块依赖；缺 `Config/` 与 `Content/`，且 `.gitignore` 把 `*.ini` 全部排除，工程配置无法复现 |

一句话判断：这是一套**结构规范但"半成品"的教学向骨架**。C++ 侧把"容器与管线"搭好了（角色、ASC、属性、武器注册、输入、感知、UI 事件桥），但"内容与行为"（技能资产、GE、动画蒙太奇、行为树、界面）整层缺失，且已有少量接线错误会让关键子系统静默失效。

## 2. 分功能域完成度

### 2.1 GAS 技能（约 60%）

已实现：
- `UBaseAbilitySystemComponent`：按输入标签遍历 `GetActivatableAbilities()` 激活、武器技能批量授予/移除。
- `UBaseAttributeSet`：Health / MaxHealth / Rage / MaxRage / AttackPower / DefensePower / DamageTaken 六组属性 + `PostGameplayEffectExecute`（钳制、死亡标签、UI 广播）。
- `UBaseGameplayAbility`（`OnTriggered` / `OnGiven` 激活策略、ApplyEffectSpec 到目标的原生 + 蓝图双入口）、`UHeroGameplayAbility`（角色/PC/战斗组件取用、伤害 Spec 构造）、`UEnemyGameplayAbility`。
- `UGEExecutionCalc_DamageTaken`：攻击力/防御力捕获、SetByCaller 基础伤害、轻/重连招加成、最终伤害输出。

缺失：
- Cost / Cooldown / GameplayCue / 属性初始化 GE / 死亡与受击 GE **一个都没有**（全部应在 `Content`）。
- 技能实例化策略、网络激活策略、`InputPressed/Released` 语义（`OnAbilityInputReleased` 是空函数）。
- 属性复制（`UBaseAttributeSet` 无任何 `Replicated` 标记与 `GetLifetimeReplicatedProps`）。
- 图标/描述/预览等编辑器元数据（`UGameplayAbility` 常用字段）。
- **标签空洞**：28 个原生标签中 18 个在 C++ 内零引用（`InputTag_EquipAxe/UnEquipAxe/LightAttack_Axe/HeavyAttack_Axe`、`Player_Ability_*`、`Player_Weapon_Axe`、`Enemy_*`、`Shared_Ability_HitReact/Death`、`Shared_Event_HitReact` 等），说明对应玩法只存在于（缺失的）蓝图里。

### 2.2 战斗 / 武器（约 40%）

已实现：武器按标签注册/查询/当前装备、碰撞盒开关、`OnWeaponHitTarget`/`OnWeaponPulledFromTarget` 委托、英雄命中后发送 `Shared.Event.MeleeHit` 与 `Player.Event.HitPause`、武器基类 Box Overlap 过滤自身。

缺失：
- 装备/卸下与武器生成、Attach 到插槽的完整流程（`InputTag_EquipAxe`、`WarriorGameplayTags::Player_Weapon_Axe` 无消费者）。
- 伤害落地（依赖蓝图 GA 调用 `MakeHeroDamageEffectSpecHandle`）。
- 敌人攻击链路：`UEnemyCombatComponent` 是空类，基类 `OnHitTargetActor` / `OnWeaponPulledFromTargetActor` 是空函数。
- 连招窗口、ComboCount 递进、武器互斥（Equip 时未做重复装备校验）、受击硬直/击退、格挡与闪避。
- `EToggleDamageType::LeftHandWeapon / RightHandWeapon` 两个枚举值无任何实现。

### 2.3 角色与动画（约 30%）

已实现：`ABaseCharacter`（ASC/AttributeSet/StartUpData + 三个接口）、`ABaseHeroCharacter`（相机臂、相机、移动参数、战斗/UI 组件、输入绑定、自由视角）、`ABaseEnemyCharacter`（自动占有 AI、移动参数、异步加载启动数据）、`UWarriorBaseAnimInstance` / `UWarriorCharacterAnimInstance` / `UWarriorHeroAnimInstance`（地面速度、加速度、Idle 进入 Relax 状态）、`UWarriorHeroLinkedAnimLayer`（取 AnimInstance）。

缺失：
- 蒙太奇播放/动画通知（Montage、AnimNotify）在 C++ 中**完全没有**。
- 动画层 Link/Unlink：`FWarriorHeroWeaponData::WeaponAnimLayerToLink` 零引用，装备后换动画层只能靠蓝图。
- `bArmedAxeSwitch` 是死变量，装备态未同步到动画层。
- 英雄 AnimInstance 的 `OwningHeroCharacter` 因自赋值 bug 恒为空（见 D-3），Relax 状态逻辑实际不生效。
- 无 PlayerState / GameState，无死亡、重生、受击的表现层钩子。

### 2.4 AI（约 25%）

已实现：`AWarriorAIController` 的 AIPerception 视觉配置、队伍 ID（敌人 1 / 英雄 0）、`GetTeamAttitudeTowards`、感知回调写入黑板 `TargetActor`；CrowdFollowing 的替换意图。

缺失：
- 行为树/黑板资产与 `RunBehaviorTree` 调用（C++ 内没有），黑板键名 `"TargetActor"` 为字符串硬编码。
- 目标丢失处理（`WasSuccessfullySensed() == false` 时不清空黑板）。
- 听觉/伤害感知、巡逻/追击/攻击 Task、EQS、AI 攻击技能（`Enemy_Ability_Melee/Ranged` 零引用）。
- 感知配置本身有 2 处缺陷（见 D-4、D-5），当前大概率拿不到目标。

### 2.5 UI（约 35%）

已实现：`UPawnUIComponent`（血量百分比委托）、`UHeroUIComponent`（怒气委托）、`UEnemyUIComponent`（空壳）、`UWarriorWidgetBase`（英雄/敌人两条初始化路径 + 蓝图事件）。

缺失：
- 任何具体控件（HUD、血条、伤害数字、Boss 血条）——均应在 `Content`。
- 敌人血条的实际创建调用方（`InitEnemyCreateWidget` 在 C++ 内无调用者）。
- 怒气/血量的全量同步：只在属性被 GE 修改时广播，MaxHealth 变化、初始值、UI 后绑定都不会刷新。
- 数值变化无差值/来源信息（只有百分比 float），无法做伤害数字或治疗提示。

### 2.6 输入（约 60%）

已实现：`UDataAsset_InputConfig`（MappingContext + 原生/技能两组 Action 配置）、`UBaseHeroEnhancedInputComponent` 两个绑定模板、Move/Look/Jump/FreeLook 绑定、技能按下/释放绑定、自由视角（按住时以按下瞬间朝向为移动基准 + 手动转向）。

缺失：
- `Config/DefaultInput.ini` 中的 `DefaultInputComponentClass` 未入库 → `CastChecked<UBaseHeroEnhancedInputComponent>` 会失败（见 D-2）。
- 释放语义空实现（长按/蓄力类技能不可用）。
- 装备武器后切换 `WeaponInputMappingContext`（该字段零引用）。
- 键位重绑定与存档、手柄/触屏适配、输入缓冲（Input Buffer）。

### 2.7 数据与配置（约 40%）

已实现：`UDataAsset_InputConfig`、`UDataAsset_StartUpDataBase` + Hero/Enemy 两个派生、`FWarriorHeroWeaponData`（动画层/IMC/技能集/`FScalableFloat` 伤害）、`FWarriorHeroAbilitySet`。

缺失：
- `DataTable` / `CurveTable` / `GameplayTag` 列表配置 / GE 与 GA 资产全部缺失。
- `Config/` 目录完全不存在，且 `.gitignore` 第 83 行 `*.ini` 把所有配置排除 —— 团队无法复现同一运行环境。
- 无 SaveGame、无难度/数值平衡表、无本地化。

### 2.8 构建与工程（约 50%）

已实现：`Build.cs` 声明 Core/CoreUObject/Engine/InputCore/GameplayTags/EnhancedInput/GameplayTasks/GameplayAbilities/AIModule；两个 Target 使用 `BuildSettingsVersion.V5`；uproject 关联 5.5 并启用 GameplayAbilities 插件。

缺失/问题：
- **`UMG` 模块依赖缺失**（确定的编译阻塞，见 D-1）。
- 无自动化测试、无 CI、无 `Log` 类别、无 `AssetManager` 主资产清单配置。
- `.gitignore` 内容冗余（`*.uasset`/`*.umap` 重复 4 次）且把 `*.ini` 全局忽略。

## 3. 缺陷清单

严重度：**P0** 阻塞编译/运行；**P1** 崩溃或核心功能失效；**P2** 逻辑/架构缺陷；**P3** 规范与可维护性。

### P0

| ID | 问题 | 位置 | 说明 |
| --- | --- | --- | --- |
| D-1 | `Build.cs` 未声明 `UMG` 模块，但公共头引用了 `Blueprint/UserWidget.h` | [Udemy_Training.Build.cs](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Udemy_Training.Build.cs#L11)、[WarriorWidgetBase.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/Widgets/WarriorWidgetBase.h#L6) | `PublicDependencyModuleNames` 无 `UMG`；`uproject` 的 `AdditionalDependencies` 里写了 `UMG` 但那里不是模块依赖，不能替代。预期 UHT/编译报找不到 `UserWidget.h`。修复：在 `Build.cs` 增加 `"UMG"`（必要时补 `"Slate"`/`"SlateCore"`）。 |
| D-2 | 无 `Config/` 且 `.gitignore` 忽略 `*.ini`，自定义输入组件无法生效 | [.gitignore](file:///workspace/Udemy_Training-gjt6h94s/.gitignore#L83)、[BaseHeroCharacter.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseHeroCharacter.cpp#L112) | `CastChecked<UBaseHeroEnhancedInputComponent>` 要求 `DefaultInput.ini` 中 `DefaultInputComponentClass` 指向该类；配置不入库则默认回落到 `UInputComponent`，启动即断言崩溃。同时缺 DefaultMap/GameMode 配置，工程不可复现。修复：把 `Config/` 纳入版本管理（用白名单方式而非 `*.ini` 全忽略），并补 `DefaultEngine.ini`/`DefaultInput.ini`/`DefaultGame.ini`。 |

### P1

| ID | 问题 | 位置 | 说明 |
| --- | --- | --- | --- |
| D-3 | 标签声明与定义变量名不一致 | [BaseGameTags.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/BaseGameTags.h#L22-L23)、[BaseGameTags.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseGameTags.cpp#L31-L32) | 头文件声明 `Player_Ability_Attack_Light_Axe` / `..._Heavy_...`，实现却定义 `Player_Ability_LightAttack_Axe` / `..._HeavyAttack_Axe`。当前无人引用故不报链接错；一旦 C++ 引用即 `unresolved external`，且同一标签出现两套 C++ 名字。修复：统一变量名（**保持字符串 `"Player.Ability.Attack.Light.Axe"` 不变**）。 |
| D-4 | 遍历中清空同一个 `TArray` | [BaseAbilitySystemComponent.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseAbilitySystemComponent.cpp#L53-L61) | `for (const auto& SpecHandle : InSpecHandlesToRemove)` 循环体内 `InSpecHandlesToRemove.Empty()` → 迭代器失效（UB），实际最多只移除第一个技能，武器卸下后残留技能。修复：循环后统一 `Empty()`。 |
| D-5 | 英雄 AnimInstance 自赋值 | [WarriorHeroAnimInstance.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/Animation/WarriorHeroAnimInstance.cpp#L13) | `OwningHeroCharacter = Cast<ABaseHeroCharacter>(OwningHeroCharacter);` 把自身赋给自身；基类只赋了 `OwningCharacter`，因此 `OwningHeroCharacter` 永远为空。修复：改为 `Cast<ABaseHeroCharacter>(OwningCharacter)`（并保留判空）。 |
| D-6 | CrowdFollowing 子对象名写错 | [WarriorAIController.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/HeroGameBase/WarriorAIController.cpp#L13) | `AAIController` 中该可选子对象名为 `"PathFollowingComponent"`；写成 `"CrowdFollowingComponent"` 时类替换不生效，后续 `Cast<UCrowdFollowingComponent>(GetPathFollowingComponent())` 恒失败，群体避让不工作。修复：改成正确子对象名（需在编辑器验证）。 |
| D-7 | `LoseSightRadius = 0` 与 `SightRadius = 5000` 冲突 | [WarriorAIController.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/HeroGameBase/WarriorAIController.cpp#L25) | 丢失视野半径小于（或等于 0）获取半径，感知会立刻丢失目标或行为异常。修复：设为大于 `SightRadius` 的值。 |
| D-8 | 非 Pawn 目标空指针解引用 | [WarriorAIController.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/HeroGameBase/WarriorAIController.cpp#L38-L40) | `Cast<const APawn>(&Other)` 可为空，随后直接 `PawnToCheck->GetController()`。感知系统会对任意 Actor 调用该函数。修复：判空后返回 `Neutral`。 |
| D-9 | 属性系统强制依赖 UI 接口（`checkf`） | [BaseAttributeSet.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseAttributeSet.cpp#L25-L32) | 任何不带 `IPawnUIInterface`（或 UI 组件为空）的目标受到伤害即断言崩溃；测试假人、可破坏物、无 UI 的敌人蓝图都会触发。且 `CachedPawnUIInterface` 只赋值不失效，重生/换 Avatar 后指向旧对象。修复：降级为可空分支 + 在 Avatar 变化时刷新/清理缓存。 |
| D-10 | 血量百分比除零 | [BaseAttributeSet.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseAttributeSet.cpp#L40)（同类：L50、L64） | `GetCurrentHealth()/GetMaxHealth()` 与 `GetCurrentRage()/GetMaxRage()` 未防 `Max*<=0`，得到 `inf/NaN` 后进入 UI 与插值。 |
| D-11 | 伤害计算除零与隐式截断 | [GEExecutionCalc_DamageTaken.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/GameplayAbility/GEExecutionCalc_DamageTaken.cpp#L113)（截断在 L82、L88） | `SourceAttackPower * BaseDamage / TargetDefensePower`，防御为 0 时输出 `inf`（随后 `DamageTaken` 变成非法值）。另 `int32 = TagMagnitude.Value`（float）隐式截断，连招计数语义错误。修复：钳制防御下限、显式 `FMath::RoundToInt`。 |
| D-12 | 敌人启动数据异步加载持有裸 `this` | [BaseEnemyCharacter.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseEnemyCharacter.cpp#L60-L73) | 未保存 `TSharedPtr<FStreamableHandle>`（无法取消）、lambda 捕获裸指针（加载期间 Pawn 被销毁即野指针）、`Get()` 为空时静默失败。此外英雄侧同步加载、敌人侧异步加载，两条初始化策略不一致。修复：改用 `TWeakObjectPtr` 捕获并保存句柄，失败时回退。 |
| D-13 | 英雄技能取 PC / 取武器未判空 | [HeroGameplayAbility.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/GameplayAbility/HeroGameplayAbility.cpp#L24)（另 L38-L52）、[HeroCombatComponent.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/Combat/HeroCombatComponent.cpp#L19-L22) | `CastChecked` 于可能为空的 `CurrentActorInfo->PlayerController`；`MakeOutgoingSpec` 结果未校验 `Data` 即解引用；`GetHeroCurrentEquippedWeapon()->HeroWeaponData` 空指针。 |
| D-14 | 技能"释放"语义完全缺失 | [BaseAbilitySystemComponent.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseAbilitySystemComponent.cpp#L7-L24) | `OnAbilityInputReleased` 空实现；`OnAbilityInputPressed` 直接 `TryActivateAbility` 而非走 `AbilitySpecInputPressed` → `WaitInputRelease` 类任务、蓄力/长按技能不可用，且不具备多人输入复制语义。 |
| D-15 | 敌人战斗链路空心 | [EnemyCombatComponent.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/Combat/EnemyCombatComponent.h)、[PawnCombatComponent.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/Combat/PawnCombatComponent.cpp#L73-L83)、[BaseEnemyCharacter.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseEnemyCharacter.cpp) | 敌人没有武器生成/装备，基类命中回调为空实现，`Shared.Event.MeleeHit` 只由英雄发出 → 当前 C++ 侧敌人无法造成伤害。 |

### P2

| ID | 问题 | 位置 | 说明 |
| --- | --- | --- | --- |
| D-16 | `LeftHandWeapon`/`RightHandWeapon` 分支未实现，且用 `check` 而非容错 | [PawnCombatComponent.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/Combat/PawnCombatComponent.cpp#L49-L71) | 枚举承诺了三种模式，代码只处理当前装备武器；`check(WeaponToToggle)` 在未装备武器时直接崩。碰撞只开 `QueryOnly`、不设响应通道，完全依赖蓝图碰撞配置。 |
| D-17 | `OverlappedActors` 生命周期不完整 | [PawnCombatComponent.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/Combat/PawnCombatComponent.cpp#L66) | 仅在关闭碰撞且 `CurrentEquippedWeapon` 分支下清空；切换武器/技能中断/目标销毁时残留，导致后续命中被去重逻辑吞掉（"打不到第二次"）。 |
| D-18 | 武器命中只接受 `APawn`，并要求 Instigator 已设置 | [WarriorBaseWeapon.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/WarriorBaseWeapon.cpp#L28-L38) | 非 Pawn 的受击目标（可破坏物）被忽略；`checkf(WeaponOwningPawn)` 在蓝图生成武器未设 Instigator 时崩溃。 |
| D-19 | 敌人 Widget 也会走英雄初始化路径 | [WarriorWidgetBase.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/Widgets/WarriorWidgetBase.cpp#L12-L19) | `NativeOnInitialized` 无条件用 `GetOwningPlayerPawn()` 取英雄 UI；敌人头顶血条实例化时也会触发英雄分支，造成 UI 绑定错乱。 |
| D-20 | `bLogNotFound` 形参被忽略 | [DataAsset_InputConfig.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/DataAsset/DataAsset_InputConfig.cpp#L18) | 函数内硬写 `bLogNotFound = true` 却没有任何日志输出；输入标签配错时完全静默。 |
| D-21 | 启动数据缺失的处理策略自相矛盾 | [BaseCharacter.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/BaseCharacter.cpp#L48)、[BaseEnemyCharacter.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseEnemyCharacter.cpp#L55-L58) | 基类 `ensureMsgf`（开发构建会中断调试器），英雄侧继续执行，敌人侧直接 return；同一契约在两条继承线上行为不同。 |
| D-22 | 重复 Possess 会重复授予技能 | [BaseHeroCharacter.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseHeroCharacter.cpp#L88-L95) | 每次 `PossessedBy` 都同步加载并 `GiveAbility`，无去重/回收；重生或 Possess 切换后技能叠加、StartUp GE 重复施加。 |
| D-23 | `OnGiven` 策略在 `EndAbility` 内 `ClearAbility` | [BaseGameplayAbility.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseGameplayAbility.cpp#L24-L37) | 在 ASC 的激活回调栈内清除自身 Spec 存在重入风险；建议改为延迟清除或标记待清理。 |
| D-24 | 纯单机假设，无复制设计 | [BaseCharacter.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/BaseCharacter.cpp#L46)、[BaseAttributeSet.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/BaseAttributeSet.h) | `InitAbilityActorInfo` 仅在 `PossessedBy` 调用（客户端不会执行），无 PlayerState 承载 ASC、属性无 `Replicated`、无 `OnRep`。作为单机骨架可接受，但需在路线图中显式声明"不做多人"，否则后续改动成本很高。 |
| D-25 | 分层倒置：数据层依赖 UI 层 | [BaseAttributeSet.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseAttributeSet.cpp#L8-L11) | `AttributeSet` 直接 include `UI/HeroUIComponent.h`，属性系统同时承担表现职责；新增 UI 类型需要改属性层。建议改为通用委托/事件总线，UI 侧订阅。 |
| D-26 | `ExpandEnumAsExecs` 拼写错误 | [WarriorBlueprintFunctionLibrary.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/WarriorBlueprintFunctionLibrary.h#L37) | 写成 `ExpandenEnumAsExecs`，UHT 会当作未知 specifier 忽略 → 蓝图节点没有枚举执行引脚。同文件 `NativeGetWarriorASCFromActor` 用 `CastChecked`，对无 ASC 的目标直接崩。 |
| D-27 | 蓝图枚举缺少 `BlueprintType` | [WarriorEnumTypes.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/WarriorEnumTypes.h) | `EWarriorConfirmType` / `EWarriorValidType` / `EWarriorSuccessType` 仅 `UENUM()`，却用于 `BlueprintCallable` 参数与 `ExpandEnumAsExecs`，存在 UHT 报错或蓝图侧不可用风险（需编辑器校验）。 |
| D-28 | 大量"已声明未接线"的字段 | [BaseHeroCharacter.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/BaseHeroCharacter.h#L96)、[WarriorHeroAnimInstance.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/Animation/WarriorHeroAnimInstance.h#L35)、[WarriorStructTypes.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/WarriorStructTypes.h#L35-L39)、[WarriorHeroWeapon.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/Items/WarriorHeroWeapon.h#L30) | `CameraResetSpeed`、`bArmedAxeSwitch`、`WeaponAnimLayerToLink`、`WeaponInputMappingContext`、`GrantedAbilitySpecHandles` 在 C++ 内零消费，装备/动画层/键位切换链路是"空壳"，只在蓝图里可能被使用。 |
| D-29 | 游戏流程层为空 | [BaseGameModeBase.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/BaseGameModeBase.h) | `ABaseGameModeBase` 无任何实现；无 PlayerState/GameState/HUD/SaveGame/关卡流转/胜负判定。 |
| D-30 | 18/28 原生标签零引用 | [BaseGameTags.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/BaseGameTags.h) | 见 2.1 末段列表。标签是"预留契约"，但配套行为不存在，属于**功能空洞**而不是单纯无用代码。 |
| D-31 | 日志/调试无治理 | [DebugHelper.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/DebugHelper.h)、[BaseEnemyCharacter.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseEnemyCharacter.cpp#L69) | 全部走 `LogTemp` + 屏幕输出 + 随机颜色 + 固定 7 秒，无自定义 `DECLARE_LOG_CATEGORY`、无编译期开关；玩法路径里保留 `Debug::Print`。 |

### P3

| ID | 问题 | 位置 |
| --- | --- | --- |
| D-32 | 裸 `UObject*` 代替 `TObjectPtr`（UE5 GC/增量 GC 规范） | [WarriorAIController.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/HeroGameBase/WarriorAIController.h#L29-L32)、[PawnCombatComponent.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/Combat/PawnCombatComponent.h#L61) |
| D-33 | 无意义/错误元数据与拼写 | `ApplyLevel` meta（[BaseAbilitySystemComponent.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/BaseAbilitySystemComponent.h#L26)）、`"Abiliytysystem"`（[BaseCharacter.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/BaseCharacter.h#L49)）、`AISenseConfig_SIght` 大小写、函数声明尾部 `;;`（[BaseHeroCharacter.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/BaseHeroCharacter.h#L52)） |
| D-34 | 注释掉的调试块与超长空白行 | [BaseHeroCharacter.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseHeroCharacter.cpp#L77-L86)、[BaseAttributeSet.h](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Public/BaseAttributeSet.h#L36) |
| D-35 | 自由视角实现冗余/语义不明 | [BaseHeroCharacter.cpp](file:///workspace/Udemy_Training-gjt6h94s/Source/Udemy_Training/Private/BaseHeroCharacter.cpp#L151-L176)（`AddMovementInput` 与手动 `SetActorRotation` 并存；`bUseControllerRotationYaw` 只在与 `Input_FreeLookEnded` 中置 false，从未置 true） |
| D-36 | `.gitignore` 冗余 | `*.uasset` / `*.umap` 重复 4 次，混入具体资产路径白名单，语义混乱 |

## 4. 架构层面的观察（非缺陷，但影响"持续更新"）

1. **分包方向是对的**：`GameplayAbility/`、`Combat/`、`UI/`、`Animation/`、`DataAsset/`、`Interfaces/` 与根目录基类分工清晰，`PawnExtensionComponentBase` 有效避免了组件直接依赖具体角色类。多数类通过接口（`IPawnCombatInterface` / `IPawnUIInterface`）解耦，方向正确。
2. **基类职责偏重**：`ABaseCharacter` 同时承担 ASC 容器、启动数据加载、三个接口实现。后续加 PlayerState 时需要考虑把 ASC 所有者迁到 PlayerState，否则会二次改动所有派生类。
3. **启动数据加载策略分叉**：英雄同步、敌人异步、基类仅断言。建议统一到 `UDataAsset_StartUpDataBase` 的一个"加载并授予"入口（异步 + 弱引用 + 句柄）。
4. **表现层订阅方式**：UI 通过 `PawnUIComponent` 的蓝图委托订阅是可行的，但属性层直接引用 UI 类型（D-25）会让后续新增 UI 需改 GAS 代码。建议属性层只广播通用事件（Attribute/Magnitude/Old/New），UI 自行映射。
5. **跨蓝图契约要显式化**：标签名、`UDEMY_TRAINING_API` 类名、蓝图可覆写的 `BlueprintImplementableEvent`（`BP_OnOwningHeroUIComponentInitialized` 等）建议集中登记成一份"契约清单"，避免后续重命名。当前 `BaseGameTags` 的 C++ 变量名已经出现过一次不一致（D-3）。
6. **可测试性为零**：没有任何自动化测试或命令let，GAS 的伤害公式（唯一可纯逻辑验证的部分）没有单测覆盖。

## 5. 建议的修复优先级（供确认，不在本次改动内）

- **M0 让工程可编译可启动**：D-1（补 `UMG`）、D-2（`Config/` 入库 + `DefaultInputComponentClass` + DefaultMap/GameMode）。
- **M1 消除崩溃与静默失效**：D-3 ~ D-15。其中 D-4、D-5、D-6、D-7 是"改了立刻见效"的一行级修复，建议先做。
- **M2 补齐战斗闭环**：武器生成/装备/卸下 → 伤害 GE → 敌人攻击 → 受击/死亡表现。此阶段必须引入 `Content`（GE/GA/Montage/BT/Widget），C++ 侧只提供接口与默认实现。
- **M3 架构收敛**：启动数据加载统一入口、属性层与 UI 解耦、ASC 所有权与复制策略决策（明确单机或迁 PlayerState）、日志类别、伤害公式单测、契约清单文档化。

## 6. 验证前提

- 本次结论全部来自静态阅读，**没有编译、没有 PIE、没有任何运行结果**。
- 建议在 UE 5.5 + VS2022 环境按以下顺序验证：① 编译（确认 D-1、D-26、D-27 的真实报错形态）→ ② 空场景 PIE 启动（确认 D-2 的输入组件断言）→ ③ 英雄攻击敌人（确认 D-9、D-10、D-11 是否触发）→ ④ 敌人 AI 索敌（确认 D-6、D-7、D-8）→ ⑤ 换装/卸装（确认 D-4、D-22、D-28）。
- `Content/` 与 `Config/` 不在仓库内，任何"游戏可玩性"的判断都只能在补齐这两层后重新评估。
