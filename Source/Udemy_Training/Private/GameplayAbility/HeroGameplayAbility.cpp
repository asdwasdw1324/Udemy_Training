// Copyright by MF


#include "GameplayAbility/HeroGameplayAbility.h"
#include "BaseHeroCharacter.h"
#include "HeroGameBase/HeroPlayerController.h"
#include "BaseAbilitySystemComponent.h"
#include "BaseGameTags.h"

ABaseHeroCharacter* UHeroGameplayAbility::GetHeroCharacterFromActorInfo()
{
	if (!CachedHeroCharacter.IsValid())
	{
		CachedHeroCharacter = Cast<ABaseHeroCharacter>(GetAvatarActorFromActorInfo());
	}

	return CachedHeroCharacter.IsValid() ? CachedHeroCharacter.Get() : nullptr;
}

AHeroPlayerController* UHeroGameplayAbility::GetHeroPlayerControllerFromActorInfo()
{
	if (!CachedHeroPlayerController.IsValid())
	{
		CachedHeroPlayerController = CurrentActorInfo ? Cast<AHeroPlayerController>(CurrentActorInfo->PlayerController) : nullptr;
	}
	return CachedHeroPlayerController.IsValid() ? CachedHeroPlayerController.Get() : nullptr;
}

UHeroCombatComponent* UHeroGameplayAbility::GetHeroCombatComponentFromActorInfo()
{
	ABaseHeroCharacter* HeroCharacter = GetHeroCharacterFromActorInfo();

	return HeroCharacter ? HeroCharacter->GetHeroCombatComponent() : nullptr;
}

FGameplayEffectSpecHandle UHeroGameplayAbility::MakeHeroDamageEffectSpecHandle(TSubclassOf<UGameplayEffect> EffectClass, float InWeaponBaseDamage, FGameplayTag InCurrentAttackTypeTag, int32 InUsedComboCount)
{
	UBaseAbilitySystemComponent* SourceASC = GetBaseAbilitySystemComponentFromActorInfo();

	// 蓝图侧漏配 EffectClass 或 ASC 尚未初始化属于内容配置错误：
	// 返回无效 handle，由 BP_ApplyEffectSpecHandleToTarget 走 Failed 分支，而不是断言崩溃。
	if (!EffectClass || !SourceASC)
	{
		ensureMsgf(EffectClass && SourceASC, TEXT("%s could not make a damage effect spec handle (EffectClass: %s, ASC: %s)."),
			*GetNameSafe(this), *GetNameSafe(EffectClass), *GetNameSafe(SourceASC));
		return FGameplayEffectSpecHandle();
	}

	FGameplayEffectContextHandle ContextHandle = SourceASC->MakeEffectContext();
	ContextHandle.SetAbility(this);
	ContextHandle.AddSourceObject(GetAvatarActorFromActorInfo());
	ContextHandle.AddInstigator(GetAvatarActorFromActorInfo(),GetAvatarActorFromActorInfo());

	FGameplayEffectSpecHandle EffectSpecHandle = SourceASC->MakeOutgoingSpec(EffectClass, GetAbilityLevel(),ContextHandle);

	if (!EffectSpecHandle.IsValid())
	{
		return FGameplayEffectSpecHandle();
	}

	EffectSpecHandle.Data->SetSetByCallerMagnitude(WarriorGameplayTags::Shared_SetByCaller_BaseDamage, InWeaponBaseDamage);

	if (InCurrentAttackTypeTag.IsValid())
	{
		EffectSpecHandle.Data->SetSetByCallerMagnitude(InCurrentAttackTypeTag,InUsedComboCount);
	}

	return EffectSpecHandle;
}

