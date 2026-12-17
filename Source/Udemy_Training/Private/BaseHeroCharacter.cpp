// Copyright by MF


#include "BaseHeroCharacter.h"
#include "BaseAbilitySystemComponent.h"
#include "BaseGameTags.h"
#include "BaseHeroEnhancedInputComponent.h"
#include "DataAsset_StartUpDataBase.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputSubsystems.h"
#include "DataAsset/DataAsset_InputConfig.h"
#include "Combat/HeroCombatComponent.h"
#include "UI/HeroUIComponent.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"


ABaseHeroCharacter::ABaseHeroCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	bIsFreeLooking = false;

	// Configure character movement
	HeroMovementComponent = GetCharacterMovement();
	HeroMovementComponent->bOrientRotationToMovement = true;
	HeroMovementComponent->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	HeroMovementComponent->JumpZVelocity = 600.f;
	HeroMovementComponent->MaxWalkSpeed = 600.f;
	HeroMovementComponent->BrakingDecelerationWalking = 2000.f;

	// Create a camera boom...
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->TargetOffset = FVector(5.0f, 5.0f, 0.0f);
	SpringArm->TargetArmLength = 300.0f;
	SpringArm->SocketOffset = FVector(0.0f, 55.0f, 0.0f);
	SpringArm->bUsePawnControlRotation = true;

	// Create a camera...
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	FollowCamera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Create Hero Combat Component
	HeroCombatComponent = CreateDefaultSubobject<UHeroCombatComponent>(TEXT("HeroCombatComponent"));

	// Create Hero UI Component
	HeroUIComponent = CreateDefaultSubobject<UHeroUIComponent>(TEXT("HeroUIComponent"));
}

UPawnCombatComponent* ABaseHeroCharacter::GetPawnCombatComponent() const
{
	return HeroCombatComponent;
}

UPawnUIComponent* ABaseHeroCharacter::GetPawnUIComponent() const
{
	return HeroUIComponent;
}

UHeroUIComponent* ABaseHeroCharacter::GetHeroUIComponent() const
{
	return HeroUIComponent;
}

void ABaseHeroCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

#pragma region test
	// if (WarriorAbilitySystemComponent && WarriorAttributeSet)
	// {
	// 	GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Orange, FString::Printf(TEXT("WarriorAbilitySystemComponent is valid! OwnerActor: %s, AvatarActor: %s"), *GetNameSafe(WarriorAbilitySystemComponent->GetOwnerActor()), *GetNameSafe(WarriorAbilitySystemComponent->GetAvatarActor())));
	// 	UE_LOG(LogTemp, Warning, TEXT("WarriorAbilitySystemComponent is valid! OwnerActor: %s, AvatarActor: %s"), *GetNameSafe(WarriorAbilitySystemComponent->GetOwnerActor()), *GetNameSafe(WarriorAbilitySystemComponent->GetAvatarActor()));
	// 	GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Orange, FString::Printf(TEXT("WarriorAttributeSet is valid! OwnerActor: %s, AvatarActor: %s"), *GetNameSafe(WarriorAbilitySystemComponent->GetOwnerActor()), *GetNameSafe(WarriorAbilitySystemComponent->GetAvatarActor())));
	// 	UE_LOG(LogTemp, Warning, TEXT("WarriorAttributeSet is valid! OwnerActor: %s, AvatarActor: %s"), *GetNameSafe(WarriorAbilitySystemComponent->GetOwnerActor()), *GetNameSafe(WarriorAbilitySystemComponent->GetAvatarActor()));
	// 	Debug::Print(FString::Printf(TEXT("WarriorAbilitySystemComponent and warriorAttributeSet are valid!")));
	// }
#pragma endregion
	
	// Give start up data to ability system component, then give startup ability to the warrior ability system component
	if (! CharacterStartUpData.IsNull())
	{
		if (UDataAsset_StartUpDataBase* LoadedData = CharacterStartUpData.LoadSynchronous())
		{
			LoadedData->GiveToAbilitySystemComponent(CharacterBaseAbilitySystemComponent);
		}
	}
}

void ABaseHeroCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	
	if (!InputConfigDataAsset)
	{
		UE_LOG(LogTemp, Error, TEXT("%s has no InputConfigDataAsset assigned, input bindings are skipped."), *GetName());
		return;
	}

	// Binding input actions to customized base hero input component
	UBaseHeroEnhancedInputComponent* BaseHeroEnhancedInputComponent = Cast<UBaseHeroEnhancedInputComponent>(PlayerInputComponent);
	if (!BaseHeroEnhancedInputComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("%s requires a UBaseHeroEnhancedInputComponent, check DefaultInputComponentClass in the project settings."), *GetName());
		return;
	}

	//Binding mapping context to local player
	APlayerController* PlayerController = GetController<APlayerController>();
	ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	if (LocalPlayer)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
		{
			if (InputConfigDataAsset->DefaultWarriorMappingContext)
			{
				Subsystem->AddMappingContext(InputConfigDataAsset->DefaultWarriorMappingContext, 0);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("%s has no DefaultWarriorMappingContext in its input config data asset."), *GetName());
			}
		}
	}

	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Move, ETriggerEvent::Triggered, this, &ABaseHeroCharacter::Input_Move);
	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Look, ETriggerEvent::Triggered, this, &ABaseHeroCharacter::Input_Look);
	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Jump, ETriggerEvent::Started, this, &ACharacter::Jump);
	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_FreeLook, ETriggerEvent::Started,  this, &ABaseHeroCharacter::Input_FreeLookStarted);
	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_FreeLook, ETriggerEvent::Completed, this, &ABaseHeroCharacter::Input_FreeLookEnded);
	// 输入被取消（切换映射上下文、输入被屏蔽等）时不会触发 Completed，必须同样退出自由视角。
	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_FreeLook, ETriggerEvent::Canceled, this, &ABaseHeroCharacter::Input_FreeLookEnded);
	BaseHeroEnhancedInputComponent->BindAbilityInputAction(InputConfigDataAsset, this, &ThisClass::Input_AbilityInputPressed, &ABaseHeroCharacter::Input_AbilityInputReleased);
}

void ABaseHeroCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 装备武器变化时刷新朝向模式：订阅事件而不是每帧轮询。
	if (HeroCombatComponent)
	{
		HeroCombatComponent->OnCurrentEquippedWeaponChanged.AddUObject(this, &ABaseHeroCharacter::HandleCurrentEquippedWeaponChanged);
	}

	ApplyFacingMode();
}

void ABaseHeroCharacter::UnPossessed()
{
	Super::UnPossessed();

	// 控制器离开后不会再收到按键的 Completed/Canceled 事件，这里复位自由视角，
	// 避免下次 Possess 时角色卡在自由视角状态。
	ExitFreeLook();
}

void ABaseHeroCharacter::Input_Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		FRotator RotationContext;

		if (bIsFreeLooking)
		{
			RotationContext = FreeLookMovementRotation;
		}
		else
		{
			RotationContext = Controller->GetControlRotation();
		}

		const FRotator YawRotation(0, RotationContext.Yaw, 0);
		
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection   = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// 移动输入始终以 RotationContext 为基准：锁定时是镜头朝向，自由视角时是按下那一刻的朝向。
		// 自由视角期间角色身体不转（PUBG 行为），所以这里不再手动改角色朝向。
		if (MovementVector.Y != 0.f)
		{
			AddMovementInput(ForwardDirection, MovementVector.Y);
		}
		if (MovementVector.X != 0.f)
		{
			AddMovementInput(RightDirection, MovementVector.X);
		}
	}	
}

void ABaseHeroCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	
	if (LookAxisVector.X != 0.f)
	{
		AddControllerYawInput(LookAxisVector.X);
	}

	if (LookAxisVector.Y != 0.f)
	{
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void ABaseHeroCharacter::Input_FreeLookStarted(const FInputActionValue& Value)
{
	EnterFreeLook();
}

void ABaseHeroCharacter::Input_FreeLookEnded(const FInputActionValue& Value)
{
	ExitFreeLook();
}

void ABaseHeroCharacter::EnterFreeLook()
{
	if (bIsFreeLooking)
	{
		return;
	}
	
	bIsFreeLooking = true;
	
	// 记录按下这一刻的镜头朝向：自由视角期间的移动基准和松开时的回正目标都用它，
	// 这样 ControlRotation 不会从角色朝向读任何东西，转圈的闭环彻底断开。
	FreeLookMovementRotation = Controller ? Controller->GetControlRotation() : GetActorRotation();
	
	ApplyFacingMode();
}

void ABaseHeroCharacter::ExitFreeLook()
{
	if (!bIsFreeLooking)
	{
		return;
	}
	
	bIsFreeLooking = false;
	
	if (Controller)
	{
		// PUBG 式回正：松开瞬间把镜头 yaw 对齐到按下那一刻的镜头朝向，pitch 保持不变。
		const FRotator CurrentControlRot = Controller->GetControlRotation();
		Controller->SetControlRotation(FRotator(CurrentControlRot.Pitch, FreeLookMovementRotation.Yaw, CurrentControlRot.Roll));
	}
	
	ApplyFacingMode();
}

void ABaseHeroCharacter::ApplyFacingMode()
{
	if (!HeroMovementComponent)
	{
		return;
	}
	
	// 自由视角：身体朝向冻结，既不跟镜头也不跟移动方向。
	// 持斧且未自由视角：角色以 RotationRate 平滑跟随镜头，A/D 变成横移（PUBG 默认态）。
	// 徒手且未自由视角：保持课程原有行为，角色转向移动方向。
	const bool bHasWeapon = HasEquippedWeapon();
	
	HeroMovementComponent->bUseControllerDesiredRotation = bHasWeapon && !bIsFreeLooking;
	HeroMovementComponent->bOrientRotationToMovement = !bHasWeapon && !bIsFreeLooking;
}

bool ABaseHeroCharacter::HasEquippedWeapon() const
{
	return HeroCombatComponent && HeroCombatComponent->GetCharacterCurrentEquippedWeapon() != nullptr;
}

void ABaseHeroCharacter::HandleCurrentEquippedWeaponChanged(AWarriorBaseWeapon* /*NewWeapon*/, AWarriorBaseWeapon* /*OldWeapon*/)
{
	ApplyFacingMode();
}

void ABaseHeroCharacter::Input_AbilityInputPressed(FGameplayTag InInputTag)
{
	CharacterBaseAbilitySystemComponent->OnAbilityInputPressed(InInputTag);
}

void ABaseHeroCharacter::Input_AbilityInputReleased(FGameplayTag InInputTag)
{
	CharacterBaseAbilitySystemComponent->OnAbilityInputReleased(InInputTag);
}
