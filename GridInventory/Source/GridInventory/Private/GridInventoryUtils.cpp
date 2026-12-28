// Fill out your copyright notice in the Description page of Project Settings.


#include "GridInventoryUtils.h"

#include "InventoryUtils.h"

FGridLocation UGridInventoryUtils::GetLocation(const FInventoryItemHandle& Item)
{
	const FInventoryItem* Entry = Item.GetPtr();
	if (!Entry)
	{
		return FGridLocation();
	}
	if (Entry->GetLocation().IsType<FGridLocation>())
	{
		return Entry->GetLocation().Get<FGridLocation>();
	}

	UE_LOG(LogTemp, Error, TEXT("Item '%s''s location is not a grid location"), *(*Entry)->GetClassId().ToString());
	return FGridLocation();
}

bool UGridInventoryUtils::Move(FInventoryItemHandle& Item, UStorage* TargetStorage, const FGridLocation GridLocation)
{
	const auto* Entry = Item.GetPtr();
	if (!Entry)
	{
		UE_LOG(LogTemp, Error, TEXT("Supplied an invalid item for 'move' operation"));
		return false;
	}

	if (!GridLocation.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("Target grid location cannot be empty"));
		return false;
	}

	EInventoryErrorCode ErrorCode;
	return InventoryHelpers::Spatial::Move(FInventoryItem(*Entry), TargetStorage, GridLocation, ErrorCode);
}
