// Copyright by MF

#pragma once

#include "CoreMinimal.h"
#include "InputActionValue.h"
#include "Udemy_Training/BaseCharacter.h"
#include "GameplayTagContainer.h"
#include "Interfaces/PawnUIInterface.h"
#include "BaseHeroCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UInputComponent;
class UCharacterMovementComponent;
class UDataAsset_InputConfig;
class UDataAsset_StartUpDataBase;
struct FInputActionValue;
class UHeroCombatComponent;
class UHeroUIComponent;
class AWarriorBaseWeapon;

//BaseHeroCharacter class to provide based hero functionality for all hero characters in the game.
//Include Camera, Movement and Combat components, provide input data asset for input configuration.

/**
 * 
 */
UCLASS()
class UDEMY_TRAINING_API ABaseHeroCharacter : public ABaseCharacter
{
	GENERATED_BODY()

public:
	ABaseHeroCharacter();

	//~ Begin IPawnCombatInterface Interface.
	virtual UPawnCombatComponent* GetPawnCombatComponent() const override;
	//~ End IPawnCombatInterface Interface.

	//~ Begin IPawnUIInterface Interface.
	virtual UPawnUIComponent* GetPawnUIComponent() const override;
	virtual UHeroUIComponent* GetHeroUIComponent() const override;
	//~ End IPawnUIInterface Interface.

protected:

	//~ Begin APawn Interface.
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;
	//~ End APawn Interface.
	
	//~ For binding input mapping context and input actions in it.
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	
	//~ Function to call back when game start.
	virtual void BeginPlay() override;

#pragma region Components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))	
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCharacterMovementComponent> HeroMovementComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHeroCombatComponent> HeroCombatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHeroUIComponent> HeroUIComponent;
	
#pragma endregion

	// Input configuration data asset for hero character
	UPROPERTY(EditDefaultsOnly, Category = "CharacterHeroData", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UDataAsset_InputConfig> InputConfigDataAsset;

#pragma region Input Functions
	void Input_Move(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	
	void Input_FreeLookStarted(const FInputActionValue& Value);
	void Input_FreeLookEnded(const FInputActionValue& Value);
	
	void Input_AbilityInputPressed(FGameplayTag InInputTag);
	void Input_AbilityInputReleased(FGameplayTag InInputTag);
	
#pragma endregion

	// 自由视角状态切换，由输入事件驱动，均为幂等实现。
	void EnterFreeLook();
	void ExitFreeLook();

	// 按当前状态刷新朝向模式：持斧且未自由视角 => 角色平滑跟随镜头；其余保持原有行为。
	// 只在武器变化、自由视角切换时调用，不再每帧调用。
	void ApplyFacingMode();

	// 当前是否持有武器（由战斗组件记录）。
	bool HasEquippedWeapon() const;

	// 战斗组件的装备武器变化回调，用于刷新朝向模式。
	void HandleCurrentEquippedWeaponChanged(AWarriorBaseWeapon* NewWeapon, AWarriorBaseWeapon* OldWeapon);

public:
	//Getters for HeroCombatComponent.
	FORCEINLINE UHeroCombatComponent* GetHeroCombatComponent() const { return HeroCombatComponent; }
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="FreeLook")
	bool bIsFreeLooking;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FreeLook")
	float CameraResetSpeed = 6.0f;
	
	FRotator FreeLookMovementRotation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="LockOn")
	float CameraRotationSpeed = 6.0f;
	
};
