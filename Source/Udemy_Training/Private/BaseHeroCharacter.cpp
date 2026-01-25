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

		// 先添加移动输入（始终以 RotationContext 为基准）
		FVector DesiredMovement = FVector::ZeroVector;
		if (MovementVector.Y != 0.f)
		{
			DesiredMovement += ForwardDirection * MovementVector.Y;
			AddMovementInput(ForwardDirection, MovementVector.Y);
		}
		if (MovementVector.X != 0.f)
		{
			DesiredMovement += RightDirection * MovementVector.X;
			AddMovementInput(RightDirection, MovementVector.X);
		}
		
		// 自由视角下手动让角色朝向移动方向（只在有输入时）
		if (bIsFreeLooking && DesiredMovement.SizeSquared() > KINDA_SMALL_NUMBER)
		{
			const float DeltaTime = GetWorld() ? GetWorld()->GetDeltaSeconds() : (1.0f / 60.0f);
			const float RotationInterpSpeed = 10.0f; // 可调，越大转向越快

			FRotator CurrentRot = GetActorRotation();
			FRotator TargetRot = DesiredMovement.Rotation();
			FRotator NewRot = FMath::RInterpTo(CurrentRot, TargetRot, DeltaTime, RotationInterpSpeed);

			// 仅插值并设置 yaw，保持 pitch/roll 不变
			SetActorRotation(FRotator(CurrentRot.Pitch, NewRot.Yaw, CurrentRot.Roll));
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
	bIsFreeLooking = true;
	
	// 自由视角时，角色不随 movement 朝向旋转
	HeroMovementComponent->bOrientRotationToMovement = false;

	// 记录当前的朝向，作为后续移动的基准
	FreeLookMovementRotation = GetActorRotation();
}

void ABaseHeroCharacter::Input_FreeLookEnded(const FInputActionValue& Value)
{
	bIsFreeLooking = false;

	if (Controller)
	{
		// Reverted: immediately snap the controller rotation back to match the actor's yaw
		FRotator CurrentControlRot = Controller->GetControlRotation();
		FRotator TargetRot = FRotator(CurrentControlRot.Pitch, GetActorRotation().Yaw, CurrentControlRot.Roll);
		Controller->SetControlRotation(TargetRot);
		
		HeroMovementComponent->bOrientRotationToMovement = true;
		
		bUseControllerRotationYaw = false;
		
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
