# 相机 / 视角体系现状诊断与设计方案

> 范围：`Udemy_Training`（UE 5.5 + GAS + Enhanced Input）。本轮只做静态审阅与方案，不修改任何代码。
> 验证边界：云端无 UE 5.5 / MSVC，未编译、未运行 PIE；所有结论均来自源码阅读，落地后须在编辑器内编译 + PIE 手测确认。
> 契约边界：不改 `UDEMY_TRAINING_API`，不改 `WarriorGameplayTags` 既有标签名（只允许新增）。

---

## 0. 结论摘要

1. 现有代码里**只有“自由视角”的一次尝试，没有锁定（LockOn）**。`CameraRotationSpeed`、`CameraResetSpeed` 两个 `UProperty` 只有声明、全仓库零引用。
2. 这次尝试**根本没有改动相机**：SpringArm 全程 `bUsePawnControlRotation = true`，`Input_Look` 全程把鼠标写进 ControlRotation。所谓“自由视角”实际改的是**移动基准**和**身体朝向策略**，不是视角。
3. 真正的问题出在**方向所有权冲突**：`Input_Move` 里用“按下瞬间快照的 yaw”算移动方向，却又每帧 `SetActorRotation` 把身体转向移动方向。基准冻结、身体旋转 → 两套 yaw 立刻发散。按住 Alt 再按 S/A/D 时身体会原地掉头，松开 Alt 时相机又按身体 yaw 回正，于是出现经典的“镜头 180° 翻面”。
4. 回正用的是 `SetControlRotation` 瞬时赋值，`CameraResetSpeed` 没被使用；而且 `ABaseCharacter` 在构造里关掉了 Tick（`BaseCharacter.cpp:12-13`），英雄类也没有重新开启，所以**当前架构下没有任何地方可以做平滑插值**。
5. 状态机缺失：`bIsFreeLooking` 是唯一的模式标志，且只由一对输入回调维护，没有生命周期兜底（死亡、受击、技能、失去焦点都不会复位），也没有与瞄准/锁定共存时的优先级规则。
6. 建议方向：把 **ControlRotation 作为唯一“瞄准意图”真相**，把 **ActorRotation 的写入权完全交给 CharacterMovementComponent 的三个开关**（禁止业务代码 `SetActorRotation`），把 **SpringArm 降级为纯取景器**，状态机放进目前还是空壳的 `AHeroPlayerController`。

---

## 1. 现状盘点：相关代码到底写了什么

### 1.1 相机装配（`BaseHeroCharacter.cpp:24-49`）

| 项目 | 现值 | 位置 |
|---|---|---|
| `bUseControllerRotationPitch/Yaw/Roll` | 全 `false` | `BaseHeroCharacter.cpp:24-26` |
| `bOrientRotationToMovement` | `true` | `BaseHeroCharacter.cpp:32` |
| `RotationRate` | `(0, 540, 0)` | `BaseHeroCharacter.cpp:33` |
| SpringArm 挂点 | `GetRootComponent()`（胶囊体根） | `BaseHeroCharacter.cpp:40` |
| `TargetOffset` | `(5, 5, 0)` | `BaseHeroCharacter.cpp:41` |
| `TargetArmLength` | `300` | `BaseHeroCharacter.cpp:42` |
| `SocketOffset` | `(0, 55, 0)`（越肩偏移） | `BaseHeroCharacter.cpp:43` |
| `bUsePawnControlRotation` | `true`（**运行期从未改变**） | `BaseHeroCharacter.cpp:44` |
| Camera `bUsePawnControlRotation` | `false`（正确，旋转由臂负责） | `BaseHeroCharacter.cpp:49` |

即：标准第三人称跟随相机，相机方向 100% 等于 ControlRotation，**没有任何模式分支**。

### 1.2 输入层

- 绑定位置：`ABaseHeroCharacter::SetupPlayerInputComponent`（`BaseHeroCharacter.cpp:98-122`）。
- `Input.Look` → `Input_Look`，`ETriggerEvent::Triggered`（`BaseHeroCharacter.cpp:115`）。
- `Input.FreeLook` → `Input_FreeLookStarted` / `Input_FreeLookEnded`，`Started` / `Completed`（`BaseHeroCharacter.cpp:118-119`）。
- 其余为 Jump 与 GAS 技能输入（`BaseHeroCharacter.cpp:116-120`）。
- 标签定义：`InputTag_Look`、`InputTag_FreeLook`（`BaseGameTags.h:11-12`，`BaseGameTags.cpp:10-11`）。**没有** `InputTag_Aim`、`InputTag_LockOn`、`InputTag_SwitchTarget`。
- 输入资产：`UDataAsset_InputConfig`，`DefaultWarriorMappingContext` + `NativeInputActions` + `AbilityInputActions`（`DataAsset_InputConfig.h:42-55`）。
- 绑定实现：`UBaseHeroEnhancedInputComponent::BindNativeInputAction` 用 `FindNativeInputActionByTag` 查表，查不到就**静默不绑定**（`BaseHeroEnhancedInputComponent.h:22-30`）。
  而 `FindNativeInputActionByTag` 的“未找到”分支写的是 `bLogNotFound = true;`（`DataAsset_InputConfig.cpp:18`）——**把入参赋值为 true 而不是打日志**，于是 `Input.FreeLook` 忘记配到 DataAsset 时，按 Alt 完全没有反应且无任何报错。这是“我做了但没效果”的高概率来源之一。

### 1.3 “自由视角”的实际实现

```text
Input_FreeLookStarted   (BaseHeroCharacter.cpp:195-204)
    bIsFreeLooking = true
    bOrientRotationToMovement = false        // 关掉 CMC 自动转向
    FreeLookMovementRotation = GetActorRotation()   // 快照朝向

Input_Move              (BaseHeroCharacter.cpp:129-178)
    RotationContext = bIsFreeLooking ? FreeLookMovementRotation : ControlRotation
    用 RotationContext 的 yaw 算 Forward/Right → AddMovementInput
    若 bIsFreeLooking 且有输入：
        RInterpTo(当前 ActorRot, DesiredMovement.Rotation(), DeltaSeconds, 10)
        SetActorRotation(仅取 NewRot.Yaw)     // 手动转身体

Input_FreeLookEnded     (BaseHeroCharacter.cpp:206-222)
    bIsFreeLooking = false
    SetControlRotation(Pitch 保留, Yaw = Actor 的 Yaw)   // 瞬时对齐
    bOrientRotationToMovement = true
    bUseControllerRotationYaw = false
```

新增字段：`bIsFreeLooking`（`BaseHeroCharacter.h:95-96`，`BlueprintReadOnly`）、`CameraResetSpeed`（`.h:98-99`）、`FreeLookMovementRotation`（`.h:101`，非 UPROPERTY）、`CameraRotationSpeed`（`.h:103-104`，Category 写的 `LockOn`）。

### 1.4 缺失项（按“锁定”需求逐项核对）

| 需求 | 现状 |
|---|---|
| 相机模式状态机 | 无，只有一个 bool |
| 锁定目标选取（球形/屏幕空间/视线） | 无任何 `Sweep`/`Overlap`/`FindLookAtTarget` 代码 |
| 锁定目标持有与失效 | 无字段 |
| PlayerController 侧相机逻辑 | `AHeroPlayerController` 空类（`HeroPlayerController.h:12-16`，`.cpp` 只有 include） |
| `APlayerCameraManager` 子类 | 无（全仓库无引用），无 ViewPitch 定制、无相机混合通道 |
| ADS/举镜（FOV、臂长、肩位插值） | 无 |
| 瞄准/锁定相关 GAS 标签 | 无（`Shared_Status_Death` 已存在，`BaseGameTags.h:52`，可作为锁定打断条件） |
| 玩家侧感知/目标列表 | 无（`UAIPerceptionComponent` 只挂在敌人 `WarriorAIController.cpp:28-31`） |
| Tick 驱动的插值 | 不可用：`BaseCharacter.cpp:12-13` 关闭了 Tick，英雄类未重开 |
| 网络复制 | `bIsFreeLooking` 非 `Replicated`，且放在 Pawn 上 |

---

## 2. 现状诊断：问题清单

### P0-1　“自由视角”没有作用于相机
- 位置：`BaseHeroCharacter.cpp:44`（`bUsePawnControlRotation = true` 全程不变）、`:180-193`（`Input_Look` 无条件写 ControlRotation）。
- 根因：`Input_Look` 不分模式，SpringArm 永远吃 ControlRotation，所以无论是否按住 Alt，相机行为完全一致。
- 后果：玩家的主观体验是“按 Alt 什么都没发生（除了走位变怪）”，与“自由视角”预期完全错位。

### P0-2　移动基准与身体朝向双写，导致镜头翻面
- 位置：`BaseHeroCharacter.cpp:137-144`（用 `FreeLookMovementRotation` 快照做基准）、`:164-176`（每帧 `SetActorRotation` 把身体转向 `DesiredMovement.Rotation()`）。
- 根因：同一帧里“移动方向”按冻结 yaw 算，“身体朝向”却按输入方向转。二者只在“只按 W”时巧合一致。
- 后果：按住 Alt + S（后退），身体转身 180°；此时 W 仍沿旧 yaw 前进，身体却朝反方向；松开 Alt 后 `SetControlRotation` 把相机对齐到身体 yaw → 镜头瞬间翻面 180°。这正是用户感知到的“有问题”。
- 附带：`DesiredMovement` 由未归一化的 `Forward*Y + Right*X` 累加而成（`:153-162`），斜向时只用于 yaw 尚可，但它和真正的 `AddMovementInput` 是两条并行路径，后续任何改动都容易再次分叉。

### P0-3　身体朝向有两个写入者（CMC + 业务代码）
- 位置：`BaseHeroCharacter.cpp:32`（`bOrientRotationToMovement = true`）、`:175`（`SetActorRotation`）、`:200`/`:217`（运行期反复改 CMC 开关）。
- 根因：UE 的 `UCharacterMovementComponent::PhysicsRotation` 每帧按 `bOrientRotationToMovement` / `bUseControllerDesiredRotation` 决定 yaw；业务代码又直接 `SetActorRotation`。
- 后果：谁最后写谁生效，取决于 Tick/输入回调顺序，表现为偶发“转身卡顿/回弹”；并且输入回调里 `GetWorld()->GetDeltaSeconds()` 是帧 delta，但**轴输入的 `Triggered` 每帧可能触发多次**（多 Trigger 或多修饰器时），旋转速度会与触发次数相关，不是稳定的角速度。

### P0-4　没有 Tick，平滑回正在架构上无法实现
- 位置：`BaseCharacter.cpp:12-13` 关闭 Tick；`BaseHeroCharacter` 构造函数（`:20-56`）未重新开启；`CameraResetSpeed` 声明于 `BaseHeroCharacter.h:98-99`、零引用。
- 后果：`Input_FreeLookEnded` 只能用 `Controller->SetControlRotation`（`:215`）硬切。“回正”永远是瞬移，参数形同虚设。要么开 Tick，要么用 PlayerController/Component 的 Tick，要么用 Timer+Curve；当前三者都没有。

### P1-5　`FMath::RInterpTo` 被当作“平滑”，但语义是比例插值
- 位置：`BaseHeroCharacter.cpp:172`（`RInterpTo(..., DeltaTime, 10.0f)`）。
- 根因：`RInterpTo` 内部是 `DeltaRot * Min(1, DeltaTime*Speed)`，是**比例式**且角度越小越慢（永不到位），且随帧率变化；`CameraRotationSpeed/ResetSpeed = 6` 若直接给 `RInterpTo` 用，60fps 下每帧只有 10%。
- 后果：想“0.25 秒回正”就无法用参数表达。相机类旋转应采用 `FMath::RInterpConstantTo`（恒定 deg/s），或明确接受指数收敛并写清 settle 阈值。

### P1-6　模式状态无生命周期兜底，可能卡死在自由视角
- 位置：`BaseHeroCharacter.cpp:195-222`（只由 Started/Completed 维护 `bIsFreeLooking`）。
- 缺失场景：Pawn 死亡（`Shared_Status_Death`）、受击硬直、Montage 中 `DisableInput`、窗口失焦导致 `Completed` 丢失、控制器切换、`RemoveMappingContext`。
- 后果：`bIsFreeLooking` 卡在 true，`bOrientRotationToMovement` 永久为 false → 角色从此不再转向，且移动基准永久冻结。属于难复现但必现的“存档级”状态污染。

### P1-7　输入回调改 CMC 全局开关，会踩踏技能/动画
- 位置：`BaseHeroCharacter.cpp:200`、`:217`、`:219`。
- 根因：`bOrientRotationToMovement` / `bUseControllerRotationYaw` 是全局共享状态；攻击/翻滚 Montage、动画通知、根运动等在商业项目里普遍会临时改它们。
- 后果：`FreeLookEnded` 无条件 `bOrientRotationToMovement = true`、`bUseControllerRotationYaw = false`，会把“正在瞄准/正在受击”时别处设置的策略覆盖掉。`:219` 的 `bUseControllerRotationYaw = false` 在当前构造已是 false（`:25`），是历史实验残留，纯噪声。

### P1-8　状态放在 Pawn 上且不复制，网络语义错位
- 位置：`BaseHeroCharacter.h:95-96`（`bIsFreeLooking`，无 `Replicated`）。
- 根因：相机模式是**本地表现**，应属于 PlayerController；而这段代码把“影响身体旋转”的逻辑绑在一个不复制的 Pawn 字段上。
- 后果：客户端自由视角期间手动 `SetActorRotation`（`:175`）只在本地生效，服务器端 CMC 仍按自身 `bOrientRotationToMovement` 的副本旋转 → 双端朝向分叉，远端看到的是“原地打转/贴地滑行”的角色。这是把“表现”写进“权威状态”的典型后果。

### P1-9　输入初始化存在空指针风险
- 位置：`BaseHeroCharacter.cpp:105`：`GetController<APlayerController>()->GetLocalPlayer()` 未判空。
- 后果：被 AI 占有、或 `SetupPlayerInputComponent` 在非本地控制路径上被调用时直接崩。与本需求相邻但独立，属于 M0 阻塞项。

### P2-10　`FreeLook` 触发语义未确认
- 位置：`BaseHeroCharacter.cpp:118-119`。
- 说明：`Completed` 只在动作“曾经 Started”后才会来。若 IMC 里该 IA 用了 `Pressed` 触发器，`Completed` 会在按下当帧就触发，自由视角只闪一下；若用 `Hold`，`Started` 是按下、`Hold` 完成时还会有一次 `Triggered`。由于没有 Content，无法静态确认，必须作为验收项核对。

### P2-11　相机取景参数写死在构造函数里
- 位置：`BaseHeroCharacter.cpp:41-43`。
- 后果：ADS/锁定需要的臂长、肩位、FOV 差异只能改 C++ 重编译；与仓库既有的 `DataAsset` 驱动风格（`DataAsset_InputConfig`、`DataAsset_StartUpDataHero`）不一致。

### P2-12　职责过载
- `ABaseHeroCharacter` 同时承担：相机装配、输入绑定、移动、GAS 交互、UI 接口实现、战斗组件持有（`BaseHeroCharacter.h:57-104`）。相机状态机再塞进去会进一步抬高耦合；目前空着的 `AHeroPlayerController` 是更合适的落点。

---

## 3. 目标语义定义（先把“PUBG 式”说清楚）

PUBG 的实际行为要拆成三件事，本项目对应关系如下：

| PUBG 行为 | 本项目对应 | 说明 |
|---|---|---|
| TPP 默认：鼠标转镜头，角色朝移动方向转 | **Free** | 现有默认行为，保留 |
| 按住 Alt：镜头绕角色环顾，**身体朝向不动**，松手镜头平滑回到背后 | **FreeLook** | 现有尝试的目标，需重做 |
| 右键 ADS：FOV 收窄、越肩拉近、身体跟随镜头（横向移动） | **Aim** | 近战项目可选，建议做成“蓄力/瞄准” |
| （PUBG 无） | **LockOn** | 近战 ARPG 的锁定；方向由目标接管 |

`FreeLook` 的移动语义必须明确拍板，因为它决定了 bug 的形态。建议：

> **FreeLook = 冻结身体 yaw + 相机继续跟随 ControlRotation + 移动输入以“冻结的身体 yaw”为基准（等价于侧移/后退，不转身）。**

理由：
1. 完全满足用户描述的“角色朝向保持不变”；
2. 身体 yaw 不变 ⇒ 无需复制任何东西，服务器完全无感（见 §7）；
3. 不引入第二套移动基准快照：基准就是 `GetActorRotation().Yaw`，快照只在“身体可能旋转”时才需要，而该模式下身体本来不转，所以快照是冗余概念，应删除 `FreeLookMovementRotation`。

---

## 4. 设计方案：相机模式状态机

### 4.1 状态定义

```cpp
// 建议位置：Public/Camera/WarriorCameraTypes.h
UENUM(BlueprintType)
enum class EWarriorCameraMode : uint8
{
    Free,       // 默认跟随，身体朝移动方向
    FreeLook,   // 按住 Alt：冻结身体，镜头环顾
    Aim,        // 按住右键：越肩拉近，身体跟随镜头
    LockOn,     // 切换键：镜头与身体共同锁定目标
};
```

### 4.2 优先级与转换

优先级（高 → 低）：`LockOn > Aim > FreeLook > Free`。
**同一时刻只有一个“主模式”**，其余输入作为“请求（request）”压栈，由 `ResolveMode()` 统一裁决，避免目前这种“两个回调互相改布尔”的写法。

```text
                    ┌──────────── 请求解除 ────────────┐
                    v                                  │
   ┌────────┐  Alt按下  ┌──────────┐   Alt松开/被打断   │
   │  Free  │─────────> │ FreeLook │──────────────────┘
   └────────┘ <──────── └──────────┘
       │  ^
 RMB按下│  │RMB松开
       v  │
   ┌────────┐
   │  Aim   │
   └────────┘
       │  ^
  Q锁定 │  │解除(死亡/超距/遮挡/再按Q/右键ADS取消锁?)
       v  │
   ┌────────┐
   │ LockOn │
   └────────┘
```

裁决规则（写进 `ResolveMode()`，纯函数、可单测）：

```text
1. if (bLockRequested && bHasValidLockTarget) -> LockOn
2. else if (bAimHeld)                        -> Aim
3. else if (bFreeLookHeld)                   -> FreeLook
4. else                                      -> Free
```

- 进入 `Aim`/`LockOn` 时**强制清掉** `bFreeLookHeld`（自由视角在瞄准时无意义，避免“冻结身体 + 跟随镜头”这种自相矛盾的组合）。
- `LockOn` 期间按 Alt：忽略（不排队）。
- 状态切换统一走 `ApplyMode(EWarriorCameraMode NewMode, EWarriorCameraMode PrevMode)`，所有“开关 CMC 策略 / 起停插值 / 发 tag / 通知 UI”都只在这一个函数里做，天然幂等。

### 4.3 每个模式的完整参数表（建议默认值）

| 参数 | Free | FreeLook | Aim | LockOn |
|---|---|---|---|---|
| yaw 策略 | `OrientToMovement` | `Frozen` | `FaceControl` | `FaceTarget`（经 ControlRotation） |
| `bOrientRotationToMovement` | true | false | false | false |
| `bUseControllerRotationYaw` | false | false | true | false |
| `bUseControllerDesiredRotation` | false | false | false | true（配 `RotationRate.Yaw=540`） |
| 移动基准 yaw | ControlRotation | 冻结的 Actor yaw | ControlRotation | ControlRotation（已被目标接管） |
| 输入 Look yaw 权重 | 1.0 | 1.0 | `AimSensitivity`(0.7) | 0（可选 ±30° 手动环绕） |
| `TargetArmLength` | 300 | 300 | 180 | 420 |
| `SocketOffset` | (0, 55, 0) | (0, 55, 0) | (0, 70, 10) | (0, 60, 30) |
| `TargetOffset` | (5, 5, 0) | (5, 5, 0) | (5, 5, 10) | (5, 5, 20) |
| `FieldOfView` | 90 | 90 | 65 | 80 |
| Pitch 限制 | −70…60 | −70…60 | −60…45 | −55…45 |
| 取景插值速度 | — | — | 0.25s / 0.35s（进/出） | 0.3s / 0.35s |

> 关键：**模式差异只体现在“轴策略 + 取景参数 + 输入权重”三类数据上**，不体现为“谁去改 ControlRotation”的散落代码。

### 4.4 落地骨架（示意，未提交）

```cpp
// Public/HeroGameBase/HeroPlayerController.h（在现有空类上扩展，保留 ABasePlayerController 基类）
UCLASS()
class UDEMY_TRAINING_API AHeroPlayerController : public ABasePlayerController
{
    GENERATED_BODY()
public:
    virtual void PlayerTick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable) void RequestFreeLook(bool bPressed);
    UFUNCTION(BlueprintCallable) void RequestAim(bool bPressed);
    UFUNCTION(BlueprintCallable) void ToggleLockOn();

    UFUNCTION(BlueprintPure) EWarriorCameraMode GetCameraMode() const { return CameraMode; }
    UFUNCTION(BlueprintPure) AActor* GetLockOnTarget() const { return LockTarget.Get(); }

protected:
    void ResolveMode();
    void ApplyMode(EWarriorCameraMode NewMode, EWarriorCameraMode PrevMode);

    void UpdateLockTarget(float DeltaTime);     // 校验 + 打断
    void TickControlRotation(float DeltaTime);  // 锁定接管 / 回正混合
    void TickCameraFraming(float DeltaTime);    // FOV / 臂长 / 肩位插值

    bool AcquireLockTarget(AActor*& OutTarget) const;
    float ScoreTarget(const AActor* Candidate) const;

private:
    EWarriorCameraMode CameraMode = EWarriorCameraMode::Free;

    bool bFreeLookHeld = false;
    bool bAimHeld      = false;
    bool bLockRequested = false;

    TWeakObjectPtr<AActor> LockTarget;
    bool  bBlendingControlYaw = false;  // 自由视角松开后的回正
    float FreeLookExitYaw = 0.f;
};
```

`PlayerTick` 里顺序固定为：`UpdateLockTarget → TickControlRotation → TickCameraFraming`。**放在 PlayerController 而不是 Pawn**，原因见 §5、§7。

---

## 5. 职责划分（本次重构的核心）

| 数据 | 唯一所有者 | 允许的写入者 | 禁止 |
|---|---|---|---|
| `ControlRotation` | `APlayerController` | ① `Input_Look`（Free/FreeLook，按模式权重）② 锁定求解器（LockOn，插值到目标方向）③ 回正混合器（FreeLook 退出） | 技能、动画、Pawn 的 `Input_Move` 直接改 |
| `ActorRotation.Yaw`（胶囊） | `UCharacterMovementComponent` | 仅由三个开关间接决定：`bOrientRotationToMovement` / `bUseControllerRotationYaw` / `bUseControllerDesiredRotation` | 业务代码 `SetActorRotation`（删除 `BaseHeroCharacter.cpp:175`） |
| SpringArm 旋转 | `USpringArmComponent` | `bUsePawnControlRotation = true` 恒定，运行期不切换 | 用目标方向直接写臂的 `RelativeRotation`（会与 ControlRotation 抢权，产生抖动） |
| SpringArm 长度 / 偏移 / FOV | 取景插值器（PC 侧） | 每帧按模式参数插值写 `TargetArmLength/TargetOffset/SocketOffset/Camera.FieldOfView` | 构造函数硬编码后永不更新 |
| Pitch 限制 | `APlayerCameraManager`（`ViewPitchMin/Max`） | 切模式时设置一次 | 每个模式各自 `FMath::Clamp` 一遍（重复且易漏） |
| 锁定目标 | `AHeroPlayerController` | 目标选取器 + 打断校验 | 放在 Pawn / UI / 技能里 |
| 身体朝向策略 | 相机状态机（一个函数） | `ApplyBodyYawPolicy()` | 输入回调各改一个开关（现状 `:200`、`:217`、`:219`） |

三条“谁拥有 yaw”的判定，一句话总结：

- **Free**：身体跟随速度向量（`bOrientRotationToMovement = true`）→ ControlRotation 只影响移动基准。
- **FreeLook**：身体冻结（三个开关全 false）→ ControlRotation 只影响镜头，不影响身体。
- **Aim**：身体硬跟随镜头（`bUseControllerRotationYaw = true`）→ 横向移动即侧移。
- **LockOn**：镜头被目标接管（PC 写 ControlRotation），身体以 `RotationRate` 追随镜头（`bUseControllerDesiredRotation = true`）→ 天然的两段平滑，且不会打断移动组件。

> `bUseControllerDesiredRotation` 是本项目的关键开关：它让“身体平滑跟随镜头”由 CMC 完成，既不需要 `SetActorRotation`，也不需要在 Pawn 上写 Tick。

### 5.1 平滑切换的数学

- 相机类旋转（回正、锁定吸附）统一用**恒定角速度**：

```cpp
ControlRot = FMath::RInterpConstantTo(ControlRot, TargetRot, DeltaTime, ReturnDegPerSec); // 例如 540 °/s
if (FMath::Abs(FMath::FindDeltaAngleDegrees(ControlRot.Yaw, TargetRot.Yaw)) < 0.5f)
{
    ControlRot = TargetRot;
    bBlendingControlYaw = false;   // 必须显式收敛，否则永远在微调
}
```

- 回正目标在混合期间**每帧重采样** `GetActorRotation().Yaw`（而不是只在松开瞬间采样一次），这样混合过程中若角色因外力/碰撞转动，镜头也能跟上。
- 混合期间（≤0.35s）`Input_Look` 的 yaw 分量**丢弃**，仅保留 pitch，避免玩家输入与混合目标互相拉扯（现状没有这个规则，所以用鼠标会在松开瞬间“顶住”回正）。
- 取景参数用 `FMath::FInterpTo` + 显式 `settle` 阈值（FOV 差 <0.1、臂长差 <1 时直接赋值）。
- 不要在输入回调里做任何插值（删除 `BaseHeroCharacter.cpp:167-176` 的整块），全部搬到 `PlayerTick`。

### 5.2 关于 `APlayerCameraManager`

当前没有子类。第一阶段不必新建，用 PC 的 `ViewPitchMin/Max` + SpringArm 就够；第二阶段若要做“锁定时的相机偏移/受击震屏/处决特写”，再引入 `AWarriorPlayerCameraManager` 并注册到 `AHeroPlayerController::PlayerCameraManagerClass`。**本轮方案不引入**，只预留。

---

## 6. 输入映射设计

### 6.1 新增（只增不改）

`BaseGameTags.h` / `.cpp` 的 `WarriorGameplayTags` 命名空间内追加（既有标签一个都不动）：

```cpp
/* Input */
InputTag_Aim            "Input.Aim"
InputTag_LockOn         "Input.LockOn"
InputTag_SwitchTarget   "Input.SwitchTarget"

/* Status（表现态，见 §8 复制说明） */
Player_Status_Aiming    "Player.Status.Aiming"
Player_Status_LockOn    "Player.Status.LockOn"

/* Event（可选，供 BP/UI/音效） */
Player_Event_LockOnAcquired  "Player.Event.LockOnAcquired"
Player_Event_LockOnLost      "Player.Event.LockOnLost"
```

> 标签名一旦提交即成为蓝图契约，命名请一次定稿；不要改动 `InputTag_FreeLook` / `InputTag_Look`。

### 6.2 IA / IMC

| IA | 绑定 | TriggerEvent | 备注 |
|---|---|---|---|
| `IA_FreeLook` | 左 Alt（按住） | `Started` → `RequestFreeLook(true)`；`Completed` → `RequestFreeLook(false)` | 若 IMC 里加了 `Pressed` 触发器必须删除，否则 `Completed` 当帧就来（见 P2-10） |
| `IA_Aim` | 鼠标右键（按住） | `Started` / `Completed` | 用 `Hold`(0.1) 可过滤误触 |
| `IA_LockOn` | Q 或 中键 | `Started`（toggle） | 建议 `Pressed`，回调内自行 toggle |
| `IA_SwitchTarget` | 滚轮 / 右摇杆左右 | `Triggered` | 仅在 `LockOn` 下有效 |

- 全部加入 `UDataAsset_InputConfig::NativeInputActions`（`DataAsset_InputConfig.h:46-47`），**必须**在编辑器里补齐，否则 `BindNativeInputAction` 静默失败（P0 前置：先修 `DataAsset_InputConfig.cpp:18` 的 `bLogNotFound` 赋值 bug）。
- 武器相关（锁定、攻击）建议放进 `FWarriorHeroWeaponData::WeaponInputMappingContext`（`WarriorStructTypes.h:39`），用 `AddMappingContext(Ctx, 1)` 提高优先级，实现“空手不能锁敌”。
- 输入挂在谁身上：**第一阶段**保留 `ABaseHeroCharacter::SetupPlayerInputComponent` 现有绑定位置（少改动），回调里转调 `AHeroPlayerController` 的 `RequestXxx`；**第二阶段**再把 `Look/Aim/FreeLook/LockOn` 迁到 `AHeroPlayerController::SetupInputComponent`，与 UE 惯例一致。
- 灵敏度：不要用多个 IA，用一个 `Input.Look` + 模式权重乘法：

```cpp
const float YawWeight   = (Mode == EWarriorCameraMode::LockOn) ? 0.f : LookYawScale;
AddControllerYawInput(LookAxis.X * YawWeight * BaseSensitivity);
AddControllerPitchInput(LookAxis.Y * PitchScale * BaseSensitivity);
```

---

## 7. 锁定目标的选取与打断

### 7.1 选取（`AcquireLockTarget`）

1. **候选集**：以角色胶囊中心为球心，`LockAcquireRadius`（默认 1200）做 `OverlapMultiByObjectType`，只取 `APawn`。
2. **阵营过滤**：仓库已实现团队体系——英雄 `FGenericTeamId(0)`（`BasePlayerController.cpp:8`），敌人 `FGenericTeamId(1)`（`WarriorAIController.cpp:33`）。用 `FGenericTeamId::GetAttitude(*Hero, *Candidate) == ETeamAttitude::Hostile` 过滤，避免对友军/中立锁定。
3. **存活过滤**：候选 ASC 的 `HasMatchingGameplayTag(Shared_Status_Death)` 为 false（`BaseGameTags.h:52`）。
4. **视野过滤**：`LineTraceSingleByChannel(ECC_Visibility)`，起点为相机位置，终点为候选胶囊中心，忽略自身与候选自身；失败则剔除（防隔墙锁定）。
5. **角度过滤**：相对相机前向的水平夹角 ≤ `LockMaxAcquireAngle`（默认 70°）。
6. **打分取最优**：`Score = W_angle * (Angle / MaxAngle) + W_dist * (Dist / Radius)`，默认 `W_angle = 0.7, W_dist = 0.3`（“越靠近准心越优先”符合直觉）。取 `Score` 最小者。
7. 无候选 → 播放“锁定失败”反馈（音效/准心抖动），**不进入** LockOn。

**切换目标**：同一次打分中排除当前目标；若希望“左右切换”的手感，用 `UGameplayStatics::ProjectWorldToScreen` 把候选投到屏幕，只保留当前目标左/右侧的候选，再按屏幕 X 距离排序。

### 7.2 打断条件（`UpdateLockTarget` 每帧）

| 条件 | 阈值（建议） | 处理 |
|---|---|---|
| 目标 `IsValid()` 失败 / 已销毁 | — | 立即解除 |
| 目标获得 `Shared_Status_Death` | — | 立即解除，并在 ASC 上 `RegisterGameplayTagEvent(Shared_Status_Death, EGameplayTagEventType::NewOrRemoved)` 绑定回调（不用每帧查 tag） |
| 水平距离 > `LockBreakDistance` | 1600 | 立即解除 |
| 夹角 > `LockBreakAngle` | 100° | 持续 `LockBreakDelay`(0.3s) 后解除（滞回，防抖） |
| 视线被遮挡 | — | 持续 `LockLOSLostTimeout`(1.0s) 后解除 |
| 玩家再按 `IA_LockOn` | — | 立即解除 |
| 玩家死亡 / 进入 `Shared_Ability_Death` | — | 立即解除 + 清空模式 |
| 翻滚/位移类技能（如需强制自由视角） | — | 在技能里发事件，PC 主动解除 |

**不要**用“每帧重算最优目标”来做维护，否则会出现目标在两人之间跳变；重算只在 `IA_SwitchTarget` 或当前目标失效时发生。

---

## 8. 与 GAS 的衔接

### 8.1 锁定不应做成 GameplayAbility

理由：无消耗、无冷却、无 Montage、无伤害，却要每帧驱动相机平滑。做成 Ability 会引入 `ActivationBlockedTags`、`CancelAbility`、预测键等一堆与“相机模式”无关的复杂度，且 Ability 的 `EndAbility` 与相机回正时机难以对齐。

**推荐**：相机模式由 `AHeroPlayerController` 持有；GAS 只负责两件事——(a) 提供“能不能锁”的阻断，(b) 提供“锁定下的技能朝向”。

### 8.2 标签用法

- `Player.Status.LockOn` / `Player.Status.Aiming` 用 **replicated loose tag**：`AddReplicatedLooseGameplayTag`（不要用 `AddLooseGameplayTag`，后者不复制，服务器看不到，`ActivationBlockedTags` 判断会双端不一致）。
- 技能阻断：在具体技能（目前都是 BP 子类）里把 `Shared_Ability_Death`、`Shared_Ability_HitReact`、`Player_Ability_HitPause` 加进 `ActivationBlockedTags`；把“需要锁定才能放”的技能（处决、跳跃处决，对应已有 `Player_Status_JumpToFinisher`，`BaseGameTags.h:32`）加进 `ActivationRequiredTags: Player.Status.LockOn`。
- 现有 `Player_Ability_HitPause`（`BaseGameTags.h:24`）会通过 `Player_Event_HitPause`（`HeroCombatComponent.cpp:39,44`）触发顿帧；顿帧期间的 `DeltaTime` 变小，旋转插值会自然变慢，无需特殊处理，但不要用 `RealTime` 计时打断条件。

### 8.3 锁定下的攻击朝向

目前攻击的命中判定来自武器碰撞盒重叠（`HeroCombatComponent.cpp:24-40`），朝向只影响表现。要让锁定手感成立，需要在 Montage 起手时把身体对准目标：

- 方案 A（推荐，零插件）：技能起手调用新加的 `UFUNCTION(BlueprintCallable)` 辅助（如 `UHeroGameplayAbility::FaceLockTargetOrControlRotation()`），内部优先取 `GetHeroPlayerControllerFromActorInfo()->GetLockOnTarget()`，把 `DesiredFacing` 交给 CMC（`bUseControllerDesiredRotation` 已开）或直接 `SetActorRotation` 一次性对齐（此处允许写 ActorRotation，但必须放在技能里且只写一次）。
- 方案 B：MotionWarping。注意 `.uproject` 当前只启用了 `GameplayAbilities`（`Udemy_Training.uproject:20-32`），**MotionWarping 插件未启用**，`Build.cs`（`Udemy_Training.Build.cs:11`）也没有该模块。要走路 B 需同时改 `.uproject` 与 `Build.cs`，属于额外范围，建议二期。

`UHeroGameplayAbility` 已经提供 `GetHeroPlayerControllerFromActorInfo()`（`HeroGameplayAbility.cpp:20-27`），BP 侧可直接拿到 PC 再取目标，无需新增 C++ 也能先跑通（但注意该函数用的是 `CastChecked`，`CurrentActorInfo->PlayerController` 为空时会崩，属于既有问题）。

---

## 9. 网络复制注意点

1. **相机模式是本地表现，不要复制 `EWarriorCameraMode`**。远端玩家看到的是“你的角色在跑”，不需要知道你按着 Alt。
2. **FreeLook 天然零复制成本**——按 §3 的定义，它冻结身体 yaw，不改任何权威状态。这也正是要删掉现状 `SetActorRotation` 的原因：现状实现会改本地 yaw，服务器副本不动 → 双端不一致。
3. **ControlRotation 的复制是引擎内建的**：拥有客户端通过移动 RPC 把旋转送到服务器，服务器据此更新 `ControlRotation`，并向其他客户端广播 `RemoteViewPitch`。所以 LockOn 在客户端算 ControlRotation 是安全的；但**目标选取必须只在 `IsLocalController()` 上跑**，服务器若跑另一套求解会得到不同目标，进而导致朝向分叉。
4. **身体朝向策略必须由“可复制的输入态”推导**，而不是由本地枚举推导：服务器端需要能算出同样的 `bUseControllerRotationYaw / bOrientRotationToMovement / bUseControllerDesiredRotation`。做法：把 `bIsAiming`、`LockTarget` 作为复制字段（`AHeroPlayerController` 上 `UPROPERTY(ReplicatedUsing=OnRep_...)`），两端用同一个 `ApplyBodyYawPolicy(EWarriorCameraMode)` 纯函数推导。CMC 的这三个开关本身**不复制**。
5. **锁定目标复制**：PvE/单机可完全不复制；PvP 需要他人看到“被锁定的角色”，则复制 `LockTarget` 指针 + `ServerSetLockTarget` 做距离/阵营/casts 校验（服务器权威），避免作弊者锁定任意 Actor。
6. **预测**：本方案不涉及 Ability 预测键；若后续把锁定做成预测技能，需为 `Player.Status.LockOn` 的 GE 提供 `FGameplayEffectContext` 预测键，成本较高，不建议。
7. 相机 FOV/臂长是纯本地，**不要**放进 `Replicated` 结构体，否则会产生无意义的带宽与回滚。

---

## 10. 落地步骤（基于现有代码，按可验证的里程碑切分）

> 原则：先去掉“双写”这个错误结构，再加新功能；每一步都能单独 PIE 验证。

### M0 前置修复（不改相机行为）
1. `Udemy_Training.Build.cs:11` 补 `UMG`（否则 `UUserWidget` 相关编译失败，属已知 P0）。若走 MotionWarping 方案再补插件与模块。
2. `BaseHeroCharacter.cpp:105` 给 `GetController<APlayerController>()` 加判空。
3. `DataAsset_InputConfig.cpp:16-19` 修正 `bLogNotFound` 赋值 bug，改为 `UE_LOG(LogTemp, Error, TEXT("Native input action not found for tag %s"), *InputTag.ToString())`。**这一步是后续所有“按了没反应”问题的可见性基础。**

### M1 移除双写，恢复确定的 yaw 语义（最小可用修复）
1. 删除 `BaseHeroCharacter.cpp:164-176` 整块（手动 `SetActorRotation`）。
2. `Input_Move` 的 `RotationContext` 改为调用单一函数 `GetMovementBasisYaw()`（Free/Aim/LockOn → ControlRotation.Yaw；FreeLook → 冻结 yaw）。此时 `FreeLookMovementRotation` 的快照语义变为“身体不动 ⇒ 快照恒等于当前 yaw”，可保留字段但不再需要每帧修正。
3. `Input_FreeLookEnded` 去掉 `bUseControllerRotationYaw = false`（`:219` 冗余）。
4. 验证：按住 Alt + 各种移动键，身体不再掉头；松开 Alt 无 180° 翻面（此时回正仍是硬切，属预期）。

### M2 引入状态机骨架
1. `HeroPlayerController.h/.cpp` 增加 `EWarriorCameraMode`、`ResolveMode()`、`ApplyMode()`、`PlayerTick`。
2. 把自由视角的布尔迁到 PC（Pawn 侧保留一个 `BlueprintReadOnly` 只读镜像或 `BlueprintPure IsInFreeLook()`，因为 `bIsFreeLooking` 目前是蓝图可见的，直接删会断蓝图引用）。
3. `ApplyMode` 内集中调用新增的 `ABaseHeroCharacter::ApplyBodyYawPolicy(EYawPolicy)`，禁止其它地方改 CMC 三个开关。

### M3 平滑回正 + 帧率无关
1. 实现 `TickControlRotation`：`bBlendingControlYaw` + `RInterpConstantTo`，复用 `CameraResetSpeed`（把它换算成 `deg/s`，如 540，并改注释说明语义）。
2. 混合期间丢弃 Look 的 yaw 输入。
3. 验证：回正时间稳定、不同帧率下手感一致（用 `t.MaxFPS 30/120` 对比）。

### M4 输入与取景
1. 新增 `Input.Aim` / `Input.LockOn` / `Input.SwitchTarget` 标签（只增不改）。
2. 在编辑器补 `IA_*`、IMC 条目、`DataAsset_InputConfig.NativeInputActions`（**无 Content 仓库，这部分必须由用户在编辑器完成**，C++ 侧只做准备）。
3. 新增 `UDataAsset_CameraMode`（沿用仓库 DataAsset 风格）承载 §4.3 的参数表；`TickCameraFraming` 插值 FOV/臂长/肩位。
4. 切模式时设置 `ViewPitchMin/Max`。

### M5 锁定
1. `AcquireLockTarget` / `ScoreTarget`（§7.1）。
2. `UpdateLockTarget` + 打断条件 + 死亡 tag 事件绑定。
3. `SwitchTarget`。
4. UI：在 `UHeroUIComponent` 里新增 `FOnLockTargetChanged` 委托（沿用 `HeroUIComponent.h:18-19` 的既有委托风格），由 `UWarriorWidgetBase` 自行监听，**不要让 PC 直接引用 Widget**（保持现有的 `PawnUIInterface` 解耦方式）。

### M6 与 GAS / 表现收尾
1. `AddReplicatedLooseGameplayTag(Player_Status_LockOn)` 与技能阻断标签配置（BP 侧）。
2. 锁定时的攻击朝向辅助函数（§8.3 方案 A）。
3. 若要多端：按 §9 补复制字段与 `OnRep`，服务器端 `IsLocalController()` 门禁。

---

## 11. 影响面与风险清单

| 风险 | 等级 | 说明与对策 |
|---|---|---|
| 删除 `SetActorRotation` 后角色转向变“钝” | 中 | 原本手动插值速度是 10（比例式），CMC 的 `RotationRate.Yaw = 540` 语义不同；需 PIE 调参，必要时给 FreeLook 单独调 `RotationRate` |
| `bIsFreeLooking` 是蓝图可见字段，删除会断蓝图 | 中 | 保留并镜像，或改为 `BlueprintPure IsInFreeLook()` 并在蓝图侧改引用（需用户确认） |
| 新增标签需与蓝图/GE 对齐 | 中 | 只增不改；新增的 `Player.Status.*` 若被 GE 引用，需在编辑器内创建对应 GE（无 Content，无法静态校验） |
| 当前无 Content/Config，IMC/IA/DataAsset 无法在仓库内校验 | 高 | M4 的编辑器步骤必须由用户执行；C++ 侧要把“找不到输入”改成显式报错 |
| 输入资产缺失导致的静默失败 | 高 | 先修 `DataAsset_InputConfig.cpp:18`，否则所有新增输入都可能“无效果”而无日志 |
| Tick 位置选择 | 中 | 用 PC `PlayerTick` 而非给 Pawn 开 Tick；若团队更倾向组件化，可改为 `UActorComponent` 挂在 PC 上，接口不变 |
| 锁定 + ADS 同时激活时双写 yaw | 高 | 严格按 §4.2 优先级裁决，`ApplyMode` 单一入口；加 `check` 防止两个模式同时生效 |
| `RInterpTo` 误用导致手感帧率相关 | 中 | 统一改 `RInterpConstantTo` 或写清 settle 阈值 |
| 敌人 AI 朝向（`BaseEnemyCharacter.cpp:20-22`） | 低 | 敌人 `bOrientRotationToMovement=true` 会持续转身，锁定镜头跟随目标时会有“追尾”感，属预期；若要更稳可让敌人在战斗中改用 `bUseControllerDesiredRotation`（超出本轮范围） |
| MotionWarping 未启用 | 低 | 若选方案 B，需改 `.uproject` + `Build.cs`，列入二期 |
| 相机穿模 | 中 | `bDoCollisionTest` 默认开启；ADS 缩短臂长后需实测贴墙场景 |

**范围控制建议**：M0–M3 是“修掉现有尝试的错误结构”，风险最低、收益最大；M4–M6 是“新增锁定体系”，建议在 M3 验证通过后再排期。

---

## 12. 验收清单（编辑器内 PIE 手测，本环境无法执行）

自由视角：
- [ ] 按住 Alt：镜头可 360° 环绕，角色 yaw 不变（`DisplayAll CharacterMovement` 或 `stat` 观察）
- [ ] 按住 Alt 期间 W/A/S/D 均不改变身体 yaw，移动方向以身体为基准
- [ ] 松开 Alt：镜头在约 0.25–0.35s 内平滑回到背后，**无 180° 翻面**
- [ ] 按住 Alt 再按 S → 无翻面（复现原 bug 的用例）
- [ ] 1 秒内连按 Alt 10 次 → 状态不卡死，最终回到 Free
- [ ] Alt 期间死亡 / 被击飞 / 释放技能 → 自动退出 FreeLook，恢复 `bOrientRotationToMovement`
- [ ] 不同帧率（`t.MaxFPS 30/120`）下手感一致

瞄准/锁定：
- [ ] 右键：FOV 与臂长平滑过渡，身体跟随镜头，可横向移动
- [ ] Q：锁定视野内最靠近准心的敌人；无目标时有失败反馈且不进入锁定
- [ ] 锁定中滚轮切换目标，不跳回已死目标
- [ ] 目标死亡 / 超出 1600 / 遮挡 1s / 再按 Q → 正确解除并平滑归位
- [ ] 锁定中按 Alt → 被忽略且不污染状态
- [ ] 锁定 + 攻击：起手身体对齐目标，命中判定正常

输入健壮性：
- [ ] 把 `Input.FreeLook` 从 DataAsset 删除 → 控制台出现明确 Error，而不是静默无反应

---

## 13. 待用户确认的三个设计决策

1. **FreeLook 期间移动语义**：按本方案“冻结朝向 + 以身体为基准的侧移”，还是改成“身体仍朝移动方向（更像 Fortnite）”？两者实现差异在 §5 的 yaw 策略表，推荐前者（贴合用户原话“角色朝向保持不变”）。
2. **是否需要 Aim（ADS）模式**：近战项目里 ADS 意义有限，若不做，可只保留 Free/FreeLook/LockOn 三态，M4 的一半工作量可以省掉。
3. **是否要多端**：决定 §9 的复制字段是否落地；单机/PvE 可全部跳过，`Player.Status.*` 也可退化为普通 loose tag。
