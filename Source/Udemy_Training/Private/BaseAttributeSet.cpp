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

	// REPNOTIFY_Always 保证客户端即使数值没变也会收到回调，UI 聚合器不会漏刷新。
	DOREPLIFETIME_CONDITION_NOTIFY(UBaseAttributeSet, CurrentHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBaseAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBaseAttributeSet, CurrentRage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBaseAttributeSet, MaxRage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBaseAttributeSet, AttackPower, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBaseAttributeSet, DefensePower, COND_None, REPNOTIFY_Always);
}

IPawnUIInterface* UBaseAttributeSet::GetCachedPawnUIInterface()
{
	if (!CachedPawnUIInterface.IsValid())
	{
		// 属性集挂在 ASC 上，Avatar 才是实现了 IPawnUIInterface 的 Pawn。
		const UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
		AActor* AvatarActor = ASC ? ASC->GetAvatarActor() : nullptr;

		if (!AvatarActor)
		{
			return nullptr;
		}

		CachedPawnUIInterface = TWeakInterfacePtr<IPawnUIInterface>(AvatarActor);
	}

	return CachedPawnUIInterface.Get();
}

void UBaseAttributeSet::BroadcastHealthChanged()
{
	IPawnUIInterface* PawnUIInterface = GetCachedPawnUIInterface();

	if (!PawnUIInterface)
	{
		return;
	}

	const float MaxHealthValue = GetMaxHealth();

	if (UPawnUIComponent* PawnUIComponent = PawnUIInterface->GetPawnUIComponent())
	{
		PawnUIComponent->OnCurrentHealthChanged.Broadcast(MaxHealthValue > 0.f ? GetCurrentHealth() / MaxHealthValue : 0.f);
	}
}

void UBaseAttributeSet::BroadcastRageChanged()
{
	IPawnUIInterface* PawnUIInterface = GetCachedPawnUIInterface();

	if (!PawnUIInterface)
	{
		return;
	}

	const float MaxRageValue = GetMaxRage();

	if (UHeroUIComponent* HeroUIComponent = PawnUIInterface->GetHeroUIComponent())
	{
		HeroUIComponent->OnCurrentRageChanged.Broadcast(MaxRageValue > 0.f ? GetCurrentRage() / MaxRageValue : 0.f);
	}
}

void UBaseAttributeSet::OnRep_CurrentHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UBaseAttributeSet, CurrentHealth, OldValue);

	BroadcastHealthChanged();
}

void UBaseAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UBaseAttributeSet, MaxHealth, OldValue);

	// 最大生命变化会影响血量百分比，需要重新广播一次。
	BroadcastHealthChanged();
}

void UBaseAttributeSet::OnRep_CurrentRage(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UBaseAttributeSet, CurrentRage, OldValue);

	BroadcastRageChanged();
}

void UBaseAttributeSet::OnRep_MaxRage(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UBaseAttributeSet, MaxRage, OldValue);

	BroadcastRageChanged();
}

void UBaseAttributeSet::PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data)
{
	AActor* TargetAvatarActor = Data.Target.GetAvatarActor();

	if (!TargetAvatarActor)
	{
		return;
	}

	// 没有 UI 接口也是合法情况（例如 ASC 挂在非 Pawn 的 Actor 上）：
	// 属性照常结算，只跳过 UI 广播。
	if (Data.EvaluatedData.Attribute == GetCurrentHealthAttribute())
	{
		SetCurrentHealth(FMath::Clamp(GetCurrentHealth(), 0.f, GetMaxHealth()));

		BroadcastHealthChanged();
	}

	if (Data.EvaluatedData.Attribute == GetCurrentRageAttribute())
	{
		SetCurrentRage(FMath::Clamp(GetCurrentRage(), 0.f, GetMaxRage()));

		BroadcastRageChanged();
	}

	if (Data.EvaluatedData.Attribute == GetDamageTakenAttribute())
	{
		const float OldHealth = GetCurrentHealth();
		const float DamageDone = GetDamageTaken();
		const float NewCurrentHealth = FMath::Clamp(OldHealth - DamageDone, 0.f, GetMaxHealth());
		SetCurrentHealth(NewCurrentHealth);

		const FString DebugString = FString::Printf(TEXT("Guardian: OldHealth: %f, DamageDone: %f, NewHealth: %f"), OldHealth, DamageDone, NewCurrentHealth);
		Debug::Print(DebugString, FColor::Green);

		BroadcastHealthChanged();
		
		if (GetCurrentHealth() <= 0.f)
		{
	        UWarriorBlueprintFunctionLibrary::AddGameplayTagToActorIfNone(TargetAvatarActor,WarriorGameplayTags::Shared_Status_Death);
		}
	}
	
}
