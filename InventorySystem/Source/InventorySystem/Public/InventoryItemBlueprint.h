// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/Blueprint.h"
#include "InventoryItemBlueprint.generated.h"

/**
 * Keep in a runtime module so UE does not classify item Blueprints as editor utilities.
 */
UCLASS()
class INVENTORYSYSTEM_API UInventoryItemBlueprint : public UBlueprint
{
	GENERATED_BODY()

#if WITH_EDITOR
public:
	virtual void GetReparentingRules(TSet<const UClass*>& AllowedChildrenOfClasses,
		TSet<const UClass*>& DisallowedChildrenOfClasses) const override;
#endif
};
