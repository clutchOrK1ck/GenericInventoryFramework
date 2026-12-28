// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventoryItemBase.h"
#include "Blueprint/UserWidget.h"
#include "InventoryWidgetBase.generated.h"

/**
 * 
 */
UCLASS()
class INVENTORYSYSTEM_API UInventoryWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	
	UPROPERTY(BlueprintReadOnly)
	UInventoryComponent* OwningInventory;
	
	UPROPERTY(BlueprintReadOnly)
	UStorage* OwningStorage;
	
	/**
	 * handle the arrival of a new item stack - for example, add an item widget to the grid
	 * @param Item item that was added
	 */
	UFUNCTION(BlueprintImplementableEvent, DisplayName = "On Stack Added")
	void OnStackAdded(const FInventoryItemHandle& Item);

	/**
	 * handle removal of a stack - for example, remove related widgets or adjust lists
	 * @param ItemId 
	 */
	UFUNCTION(BlueprintImplementableEvent, DisplayName = "On Stack Removed")
	void OnStackRemoved(const FGuid& ItemId);

	/**
	 * handle a change in the stack location
	 * @param Item
	 * @param OldLocation
	 * @param NewLocation
	 */
	UFUNCTION(BlueprintImplementableEvent, DisplayName = "On Stack Moved")
	void OnStackMoved(const FInventoryItemHandle& Item, const FSpatialLocation& OldLocation, const FSpatialLocation& NewLocation);
	
	UFUNCTION(BlueprintCallable)
	void BindToStorage(UStorage* Storage);
	
	// lets blueprints react when this widget had been bound to a storage
	UFUNCTION(BlueprintImplementableEvent, DisplayName = "On Bound to Storage")
	void OnBoundToStorage(UStorage* Storage);
};
