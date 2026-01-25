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
	//~ End APawn Interface.
	
	//~ For binding input mapping context and input actions in it.
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;;
	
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
