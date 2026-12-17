// Copyright by MF


#include "BaseAttributeSet.h"
#include "Net/UnrealNetwork.h"
#include "GameplayEffectExtension.h"
#include "DebugHelper.h"
#include "WarriorBlueprintFunctionLibrary.h"
#include "BaseGameTags.h"
#include "Interfaces/PawnUIInterface.h"
#include "UI/PawnUIComponent.h"
#include "UI/HeroUIComponent.h"

UBaseAttributeSet::UBaseAttributeSet()
{
	InitCurrentHealth(100.f);
	InitMaxHealth(100.f);
	InitCurrentRage(100.f);
	InitMaxRage(100.f);
	InitAttackPower(1.f);
	InitDefensePower(1.f);
}

void UBaseAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// REPNOTIFY_Always keeps the client side aggregators in sync even when the value did not change.
	DOREPLIFETIME_CONDITION_NOTIFY(UBaseAttributeSet, CurrentHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBaseAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBaseAttributeSet, CurrentRage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBaseAttributeSet, MaxRage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBaseAttributeSet, AttackPower, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBaseAttributeSet, DefensePower, COND_None, REPNOTIFY_Always);
}

void UBaseAttributeSet::PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data)
{
	AActor* TargetAvatarActor = Data.Target.GetAvatarActor();

	if (!TargetAvatarActor)
	{
		return;
	}

	if (!CachedPawnUIInterface.IsValid())
	{
		CachedPawnUIInterface = TWeakInterfacePtr<IPawnUIInterface>(TargetAvatarActor);
	}

	// The avatar is not required to expose a UI interface, for instance when the
	// ability system component lives on a non pawn actor. In that case the
	// attribute changes still apply and only the UI broadcast is skipped.
	IPawnUIInterface* PawnUIInterface = CachedPawnUIInterface.Get();
	UPawnUIComponent* PawnUIComponent = PawnUIInterface ? PawnUIInterface->GetPawnUIComponent() : nullptr;

	const float MaxHealthValue = GetMaxHealth();

	if (Data.EvaluatedData.Attribute == GetCurrentHealthAttribute())
	{
		const float NewCurrentHealth = FMath::Clamp(GetCurrentHealth(), 0.f, MaxHealthValue);
		SetCurrentHealth(NewCurrentHealth);

		if (PawnUIComponent)
		{
			PawnUIComponent->OnCurrentHealthChanged.Broadcast(MaxHealthValue > 0.f ? GetCurrentHealth() / MaxHealthValue : 0.f);
		}
	}

	if (Data.EvaluatedData.Attribute == GetCurrentRageAttribute())
	{
		const float MaxRageValue = GetMaxRage();
		const float NewCurrentRage = FMath::Clamp(GetCurrentRage(), 0.f, MaxRageValue);
		SetCurrentRage(NewCurrentRage);

		if (PawnUIComponent && PawnUIInterface)
		{
			if (UHeroUIComponent* HeroUIComponent = PawnUIInterface->GetHeroUIComponent())
			{
				HeroUIComponent->OnCurrentRageChanged.Broadcast(MaxRageValue > 0.f ? GetCurrentRage() / MaxRageValue : 0.f);
			}
		}
	}

	if (Data.EvaluatedData.Attribute == GetDamageTakenAttribute())
	{
		const float OldHealth = GetCurrentHealth();
		const float DamageDone = GetDamageTaken();
		const float NewCurrentHealth = FMath::Clamp(OldHealth - DamageDone, 0.f, MaxHealthValue);
		SetCurrentHealth(NewCurrentHealth);

		const FString DebugString = FString::Printf(TEXT("Guardian: OldHealth: %f, DamageDone: %f, NewHealth: %f"), OldHealth, DamageDone, NewCurrentHealth);
		Debug::Print(DebugString, FColor::Green);

		if (PawnUIComponent)
		{
			PawnUIComponent->OnCurrentHealthChanged.Broadcast(MaxHealthValue > 0.f ? GetCurrentHealth() / MaxHealthValue : 0.f);
		}
		
		if (GetCurrentHealth() == 0.f)
		{
	        UWarriorBlueprintFunctionLibrary::AddGameplayTagToActorIfNone(TargetAvatarActor,WarriorGameplayTags::Shared_Status_Death);
		}
	}
	
}
