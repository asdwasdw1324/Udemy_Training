// Copyright by MF


#include "BaseGameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "BaseAbilitySystemComponent.h"
#include "Combat/PawnCombatComponent.h"
#include "AbilitySystemBlueprintLibrary.h"

void UBaseGameplayAbility::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);

	if (AbilityActivationPolicy == EWarriorAbilityActivationPolicy::OnGiven)
	{
		if (ActorInfo && !Spec.IsActive())
		{
			//Active Ability
			ActorInfo->AbilitySystemComponent->TryActivateAbility(Spec.Handle);
		}
	}
}

void UBaseGameplayAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	if (AbilityActivationPolicy == EWarriorAbilityActivationPolicy::OnGiven)
	{
		if (ActorInfo)
		{
			//End Ability
			ActorInfo->AbilitySystemComponent->ClearAbility(Handle);
		}
	}
	
}

UPawnCombatComponent* UBaseGameplayAbility::GetPawnCombatComponentFromActorInfo() const
{
	AActor* AvatarActor = GetAvatarActorFromActorInfo();

	return AvatarActor ? AvatarActor->FindComponentByClass<UPawnCombatComponent>() : nullptr;
}


UBaseAbilitySystemComponent* UBaseGameplayAbility::GetBaseAbilitySystemComponentFromActorInfo() const
{
	return CurrentActorInfo ? Cast<UBaseAbilitySystemComponent>(CurrentActorInfo->AbilitySystemComponent) : nullptr;
}

FActiveGameplayEffectHandle UBaseGameplayAbility::NativeApplyEffectSpecHandleToTarget(AActor* TargetActor, const FGameplayEffectSpecHandle& InSpecHandle)
{
	UAbilitySystemComponent* TargetAsc = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
	UBaseAbilitySystemComponent* SourceAsc = GetBaseAbilitySystemComponentFromActorInfo();

	// The blueprint facing version reports the outcome through its success type,
	// so an invalid input must not take the whole game down with an assertion.
	if (!TargetAsc || !SourceAsc || !InSpecHandle.IsValid())
	{
		return FActiveGameplayEffectHandle();
	}

	return SourceAsc->ApplyGameplayEffectSpecToTarget(*InSpecHandle.Data, TargetAsc);
}

FActiveGameplayEffectHandle UBaseGameplayAbility::BP_ApplyEffectSpecHandleToTarget(AActor* TargetActor, const FGameplayEffectSpecHandle& InSpecHandle, EWarriorSuccessType& OutSuccessType)
{
	FActiveGameplayEffectHandle ActiveGameplayEffectHandle = NativeApplyEffectSpecHandleToTarget(TargetActor, InSpecHandle);

	OutSuccessType = ActiveGameplayEffectHandle.WasSuccessfullyApplied() ? EWarriorSuccessType::Successful : EWarriorSuccessType::Failed;

	return ActiveGameplayEffectHandle;
}
