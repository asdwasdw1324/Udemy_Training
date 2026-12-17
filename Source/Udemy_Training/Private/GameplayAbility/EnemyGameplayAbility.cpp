// Copyright by MF


#include "GameplayAbility/EnemyGameplayAbility.h"
#include "BaseEnemyCharacter.h"

ABaseEnemyCharacter* UEnemyGameplayAbility::GetBaseEnemyCharacterFromActorInfo()
{
	if (!CachedBaseEnemyCharacter.IsValid())
	{
		CachedBaseEnemyCharacter = Cast<ABaseEnemyCharacter>(GetAvatarActorFromActorInfo());
	} 
	return CachedBaseEnemyCharacter.IsValid()? CachedBaseEnemyCharacter.Get() : nullptr;
}

UEnemyCombatComponent* UEnemyGameplayAbility::GetEnemyCombatComponentFromActorInfo()
{
	ABaseEnemyCharacter* EnemyCharacter = GetBaseEnemyCharacterFromActorInfo();

	return EnemyCharacter ? EnemyCharacter->GetEnemyCombatComponent() : nullptr;
}
