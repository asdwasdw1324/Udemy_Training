// Copyright by MF


#include "DataAsset/DataAsset_InputConfig.h"
#include "InputAction.h"

UInputAction* UDataAsset_InputConfig::FindNativeInputActionByTag(const FGameplayTag& InputTag, bool bLogNotFound) const
{
	for (const auto& NativeInputAction : NativeInputActions)
	{
		if (NativeInputAction.IsValid() && NativeInputAction.InputTag == InputTag)
		{
			return NativeInputAction.InputAction;
		}
	}

	if (bLogNotFound)
	{
		UE_LOG(LogTemp, Warning, TEXT("Could not find a native input action bound to the input tag: %s"), *InputTag.ToString());
	}

	return nullptr;
}

