// Copyright by MF


#include "BaseEnemyCharacter.h"
#include "UI/EnemyUIComponent.h"
#include "DataAsset_StartUpDataBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Combat/EnemyCombatComponent.h"
#include "Engine/AssetManager.h"
#include "DebugHelper.h"

ABaseEnemyCharacter::ABaseEnemyCharacter()
{
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bUseControllerDesiredRotation = false;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 180.0f, 0.0f);
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->MaxWalkSpeed = 300.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1000.0f;

	EnemyCombatComponent = CreateDefaultSubobject<UEnemyCombatComponent>("EnemyCombatComponent");

	EnemyUIComponent = CreateDefaultSubobject<UEnemyUIComponent>("EnemyUIComponent");
}

UPawnCombatComponent* ABaseEnemyCharacter::GetPawnCombatComponent() const
{
	return EnemyCombatComponent;
}

UPawnUIComponent* ABaseEnemyCharacter::GetPawnUIComponent() const
{
	return GetEnemyUIComponent();
}

UEnemyUIComponent* ABaseEnemyCharacter::GetEnemyUIComponent() const
{ 
	return EnemyUIComponent;
}

void ABaseEnemyCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	InitialEnemyStartUpData();
}

void ABaseEnemyCharacter::InitialEnemyStartUpData()
{
	if (CharacterStartUpData.IsNull())
	{
		return;
	}

	// The enemy can be destroyed while the startup data is still loading, so the
	// callback must not dereference a raw this pointer.
	TWeakObjectPtr<ABaseEnemyCharacter> WeakThis(this);

	UAssetManager::GetStreamableManager().RequestAsyncLoad(
		CharacterStartUpData.ToSoftObjectPath(),
		FStreamableDelegate::CreateLambda(
			[WeakThis]()
			{
				ABaseEnemyCharacter* EnemyCharacter = WeakThis.Get();

				if (!EnemyCharacter)
				{
					return;
				}

				if (UDataAsset_StartUpDataBase* LoadedData = EnemyCharacter->CharacterStartUpData.Get())
				{
					LoadedData->GiveToAbilitySystemComponent(EnemyCharacter->CharacterBaseAbilitySystemComponent, 1);

					Debug::Print(TEXT("Enemy StartUpData Loaded"), FColor::Green);
				}
			}
		)
	);
}
