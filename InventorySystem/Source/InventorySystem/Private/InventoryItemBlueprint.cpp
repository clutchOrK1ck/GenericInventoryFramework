// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryItemBlueprint.h"

#if WITH_EDITOR
#include "InventoryItemBase.h"

void UInventoryItemBlueprint::GetReparentingRules(TSet<const UClass*>& AllowedChildrenOfClasses,
	TSet<const UClass*>& DisallowedChildrenOfClasses) const
{
	Super::GetReparentingRules(AllowedChildrenOfClasses, DisallowedChildrenOfClasses);
	AllowedChildrenOfClasses.Add(UInventoryItemBase::StaticClass());
}
#endif
