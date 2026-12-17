// Copyright by MF

#pragma once

//Base Character Attribute Set

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "BaseAttributeSet.generated.h"

class IPawnUIInterface;
class UPawnUIComponent;

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * 
 */
UCLASS()
class UDEMY_TRAINING_API UBaseAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UBaseAttributeSet();

	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;

	// The ability system component registers every UAttributeSet found under its owner as a
	// replicated sub object, so the attributes only need to declare themselves here.
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 复制回调只在客户端执行：服务端刷新 UI 走 PostGameplayEffectExecute，
	// 客户端没有 PostGameplayEffectExecute，必须在这里复用现有的 UI 委托补广播。
	UFUNCTION()
	void OnRep_CurrentHealth(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_CurrentRage(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxRage(const FGameplayAttributeData& OldValue);

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Health")
	FGameplayAttributeData CurrentHealth;
	ATTRIBUTE_ACCESSORS(UBaseAttributeSet, CurrentHealth)
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Health")
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UBaseAttributeSet, MaxHealth)

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Rage")
	FGameplayAttributeData CurrentRage;
	ATTRIBUTE_ACCESSORS(UBaseAttributeSet, CurrentRage)

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Rage")
	FGameplayAttributeData MaxRage;
	ATTRIBUTE_ACCESSORS(UBaseAttributeSet, MaxRage)

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Damage")
	FGameplayAttributeData AttackPower;
	ATTRIBUTE_ACCESSORS(UBaseAttributeSet, AttackPower)

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Damage")
	FGameplayAttributeData DefensePower;
	ATTRIBUTE_ACCESSORS(UBaseAttributeSet, DefensePower)

	// Meta attribute: filled in by the damage execution calculation and consumed right away in
	// PostGameplayEffectExecute, so it is deliberately not replicated.
	UPROPERTY(BlueprintReadOnly, Category = "DamageTaken")
	FGameplayAttributeData DamageTaken;
	ATTRIBUTE_ACCESSORS(UBaseAttributeSet, DamageTaken)

private:
	// 惰性解析并缓存 Avatar 上的 UI 接口，供服务端（PostGameplayEffectExecute）与客户端（OnRep_*）共用。
	IPawnUIInterface* GetCachedPawnUIInterface();

	void BroadcastHealthChanged();
	void BroadcastRageChanged();

	TWeakInterfacePtr<IPawnUIInterface> CachedPawnUIInterface;
};
