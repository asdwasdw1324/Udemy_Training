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
	
	bLogNotFound = true;
	return nullptr;
}

