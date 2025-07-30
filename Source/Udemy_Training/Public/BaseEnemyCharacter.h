// Copyright by MF

#pragma once

#include "CoreMinimal.h"
#include "Udemy_Training/BaseCharacter.h"
#include "BaseEnemyCharacter.generated.h"

class UEnemyCombatComponent;
class UEnemyUIComponent;

/**
 * 
 */
UCLASS()
class UDEMY_TRAINING_API ABaseEnemyCharacter : public ABaseCharacter
{
	GENERATED_BODY()

public:
	ABaseEnemyCharacter();
	
	FORCEINLINE UEnemyCombatComponent* GetEnemyCombatComponent() const { return EnemyCombatComponent; }

	//~ Begin IPawnCombatInterface Interface.
	virtual UPawnCombatComponent* GetPawnCombatComponent() const override;
	//~ End IPawnCombatInterface Interface.

	//~ Begin IPawnUIInterface Interface.
	virtual UPawnUIComponent* GetPawnUIComponent() const override;
	virtual UEnemyUIComponent* GetEnemyUIComponent() const override;
	//~ End IPawnUIInterface Interface.

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CombatComponents")
	TObjectPtr<UEnemyCombatComponent> EnemyCombatComponent;

	// UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	// TObjectPtr<UEnemyUIComponent> EnemyUIComponent;

	//~ Begin APawn Interface.
	virtual void PossessedBy(AController* NewController) override;
	//~ End APawn Interface.

private:
	void InitialEnemyStartUpData();
};
