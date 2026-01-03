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


ABaseHeroCharacter::ABaseHeroCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
	
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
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
	
	checkf(InputConfigDataAsset, TEXT("InputConfigDataAsset is nullptr to bind native input action"));

	//Binding mapping context to local player
	ULocalPlayer* LocalPlayer = GetController<APlayerController>()->GetLocalPlayer();
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
	{
		Subsystem->AddMappingContext(InputConfigDataAsset->DefaultWarriorMappingContext, 0);
	}

	// Binding input actions to customized base hero input component
	UBaseHeroEnhancedInputComponent* BaseHeroEnhancedInputComponent = CastChecked<UBaseHeroEnhancedInputComponent>(PlayerInputComponent);
	
	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Move, ETriggerEvent::Triggered, this, &ABaseHeroCharacter::Input_Move);
	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Look, ETriggerEvent::Triggered, this, &ABaseHeroCharacter::Input_Look);
	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Jump, ETriggerEvent::Started, this, &ACharacter::Jump);
	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_FreeLook, ETriggerEvent::Started,  this, &ABaseHeroCharacter::Input_FreeLookStarted);
	BaseHeroEnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_FreeLook, ETriggerEvent::Completed, this, &ABaseHeroCharacter::Input_FreeLookEnded);
	BaseHeroEnhancedInputComponent->BindAbilityInputAction(InputConfigDataAsset, this, &ThisClass::Input_AbilityInputPressed, &ABaseHeroCharacter::Input_AbilityInputReleased);

}

void ABaseHeroCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

void ABaseHeroCharacter::Input_Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();
	
	
	if (Controller != nullptr)
	{
		// 决定移动的方向基准
		FRotator RotationContext;

		if (bIsFreeLooking)
		{
			// 自由视角模式：基于【角色身体】的朝向移动
			// 即使我看后面，按W我也是相对于身体向前跑
			RotationContext = GetActorRotation();
			
		}
		else
		{
			// 锁定视角模式：基于【摄像机/控制器】的朝向移动
			// 我看哪里，按W就往哪里跑
			RotationContext = Controller->GetControlRotation();
			
		}

		// 提取 Yaw 进行平面移动
		const FRotator YawRotation(0, RotationContext.Yaw, 0);

		// 获取前向向量
		const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
        
		AddMovementInput(Direction, MovementVector.Y);
	}	
		
		if (Controller != nullptr)
		{
			FRotator RotationContext;

			if (bIsFreeLooking)
			{
				// 基于角色
				RotationContext = GetActorRotation();
				
			}
			else
			{
				// 基于摄像机
				RotationContext = Controller->GetControlRotation();
				
			}

			const FRotator YawRotation(0, RotationContext.Yaw, 0);
        
			// 获取右向向量
			const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
        
			AddMovementInput(Direction, MovementVector.X);
		}
	
	
	// const FVector2D MovementVector = Value.Get<FVector2D>();
	// if (Controller != nullptr)
	// {
	// 	if (MovementVector.Y != 0.0f)
	// 	{
	// 		AddMovementInput(GetActorForwardVector(), MovementVector.Y);
	// 	}
	// 	if (MovementVector.X != 0.0f)
	// 	{
	// 		AddMovementInput(GetActorRightVector(), MovementVector.X);
	// 	}
		
		
		// const FRotator MovementRotation(0, Controller->GetControlRotation().Yaw, 0);
		// if (MovementVector.Y != 0.0f)
		// {
		// 	const FVector ForwardDirection = FRotationMatrix(MovementRotation).GetUnitAxis(EAxis::X);
		// 	AddMovementInput(ForwardDirection, MovementVector.Y);
		// }
		//
		// if (MovementVector.X != 0.0f)
		// {
		// 	const FVector RightDirection = FRotationMatrix(MovementRotation).GetUnitAxis(EAxis::Y);
		// 	AddMovementInput(RightDirection, MovementVector.X);
		// }
		
	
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
	bIsFreeLooking = true;

	bUseControllerRotationYaw = false;
	
	HeroMovementComponent->bOrientRotationToMovement = false;
}

void ABaseHeroCharacter::Input_FreeLookEnded(const FInputActionValue& Value)
{
	bIsFreeLooking = false;
	
	bUseControllerRotationYaw = true;
	
	HeroMovementComponent->bOrientRotationToMovement = true;
	
	if (Controller)
	{
		FRotator CurrentControlRot = Controller->GetControlRotation();
		FRotator ActorRot = GetActorRotation();
		
		FRotator NewRot = FRotator(CurrentControlRot.Pitch, ActorRot.Yaw, 0.0f);
        
		Controller->SetControlRotation(NewRot);
	}
}

void ABaseHeroCharacter::Input_AbilityInputPressed(FGameplayTag InInputTag)
{
	CharacterBaseAbilitySystemComponent->OnAbilityInputPressed(InInputTag);
}

void ABaseHeroCharacter::Input_AbilityInputReleased(FGameplayTag InInputTag)
{
	CharacterBaseAbilitySystemComponent->OnAbilityInputReleased(InInputTag);
}