// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GridLayout.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GridInventoryUtils.generated.h"

/**
 * 
 */
UCLASS()
class GRIDINVENTORY_API UGridInventoryUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * allows to extract a grid location of an inventory item
	 * @param Item 
	 * @return 
	 */
	UFUNCTION(BlueprintPure, Category = "Grid Inventory")
	static FGridLocation GetLocation(const FInventoryItemHandle& Item);

	/**
	 * moves an item to the specified grid storage (possibly within another inventory)
	 * and the specified grid location
	 * @param Item the item to move
	 * @param TargetStorage storage where to move this item to
	 * @param GridLocation a valid grid location
	 * @return 
	 */
	UFUNCTION(BlueprintPure, Category = "Grid Inventory", meta=(HidePinAssetPicker = Inventory))
	static bool Move(FInventoryItemHandle& Item, UStorage* TargetStorage, const FGridLocation GridLocation);
	
	UFUNCTION(BlueprintPure, Category = "Grid Inventory",
		meta=(BlueprintAutocast,
			CompactNodeTitle = "->",
			DisplayName = "Grid Location To Spatial Location"))
	static FSpatialLocation PouchLocationToSpatialLocation(const FGridLocation& Location)
	{
		return FSpatialLocation::Make(Location);
	}
	
	UFUNCTION(BlueprintPure, Category = "Grid Inventory",
		meta=(BlueprintAutocast,
			CompactNodeTitle = "->",
			DisplayName = "Spatial Location To Grid Location"))
	static FGridLocation SpatialLocationToPouchLocation(const FSpatialLocation& Location)
	{
		if (Location.IsType<FGridLocation>())
		{
			return Location.Get<FGridLocation>();
		}
		
		UE_LOG(LogTemp, Error, TEXT("The supplied location is not of type 'Grid Location'"));
		return FGridLocation();
	}
	
	UFUNCTION(BlueprintPure, Category = "Grid Inventory",
		meta=(BlueprintAutocast,
			CompactNodeTitle = "->",
			DisplayName = "Grid Location To String"))
	static FString GridLocationToString(const FGridLocation& Location)
	{
		return Location.ToString();
	}
};
