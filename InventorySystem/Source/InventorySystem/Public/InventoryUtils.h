// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventoryComponent.h"
#include "InventoryItemBase.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "InventoryUtils.generated.h"

/**
 * transaction which records item additions to the inventory and allows to roll back
 * 
 * we need this for cases when all items must be added together or otherwise fail
 * 
 * this transaction implementation follows the undo pattern: in case of a rollback added items will be removed
 */
class FAddItemsTransaction
{
	struct FAddItemsTransactionOperation
	{
		FInventoryItem AffectedItem;			// the item where addition (or creation) happened
		int32 NumAdded;							// number of items created or added to stack
	};
	
	UInventoryComponent* TransactingComponent;
	TArray<FAddItemsTransactionOperation> Log;
	EInventoryErrorCode ErrorCode = EInventoryErrorCode::None; // addition operation error code, if any
	
	explicit FAddItemsTransaction(UInventoryComponent* TransactingComponent) : TransactingComponent(TransactingComponent)
	{
		check(TransactingComponent != nullptr);
	}
	
public:
	static FAddItemsTransaction New(UInventoryComponent* Inventory)
	{
		// we do not broadcast gameplay events while in a transaction because this can still be rolled back
		Inventory->SetBroadcastGameplayEvents(false);
		return FAddItemsTransaction(Inventory);
	}
	
	bool IsFailing() const
	{
		return ErrorCode != EInventoryErrorCode::None;
	}
	
	bool UpdateQuantity(const FInventoryItem& Item, const int32 Delta);
	
	bool Create(const TSubclassOf<UInventoryItemBase>& ItemClass,
				int32 Num,
				FInventoryItem& OutItem,
				const FSpatialLocation& SpatialLocation = FSpatialLocation(),
				UStorage* InStorage = nullptr);
	
	void Commit();
	
	void Rollback();
	
	EInventoryErrorCode GetErrorCode() const
	{
		return ErrorCode;
	}
};

USTRUCT(BlueprintType)
struct FAddNPreferences
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, meta=(
		ToolTip = "Whether storing only part of requested item number is allowed"))
	bool bAllowPartialResult = false;

	UPROPERTY(BlueprintReadWrite, meta=(
		ToolTip = "Avoid stacking items and look for an empty location instead"))
	bool bAvoidStacking = true;
};

UENUM()
enum class EAffectedItemType : uint8 {
	QuantityChanged		UMETA(ToolTip = "This item's quantity was changed as the result of the operation"),
	Created				UMETA(ToolTip = "This item was created as the result of the operation")
};

USTRUCT(BlueprintType)
struct FAffectedItem
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly)
	FInventoryItemHandle Item;
	
	UPROPERTY(BlueprintReadOnly)
	EAffectedItemType Type;
};

USTRUCT(BlueprintType)
struct FAddNResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	bool Success;

	/**
	 * number of items added. this can be less than the number requested if partial results are allowed
	 */
	UPROPERTY(BlueprintReadOnly)
	int NumAdded;

	/**
	 * an array of inventory items affected by the operation
	 */
	UPROPERTY(BlueprintReadOnly)
	TArray<FAffectedItem> OutItems;

	/**
	 * error, if any
	 */
	UPROPERTY(BlueprintReadOnly)
	EInventoryErrorCode ErrorCode;

	static FAddNResult Successful(int NumAdded, const TArray<FAffectedItem>& AddedItems)
	{
		return FAddNResult(true, NumAdded, AddedItems, EInventoryErrorCode::None);
	}

	static FAddNResult Failed(EInventoryErrorCode ErrorCode)
	{
		return FAddNResult(false, 0, {}, ErrorCode);
	}
};

namespace InventoryHelpers
{
	namespace Spatial
	{
		template<typename T>
		bool Move(const FInventoryItem& Item, UStorage* TargetStorage, const T& TargetLocation, EInventoryErrorCode& OutErrorCode)
		{
			return Item.GetOwningInventory()->Move(Item, TargetStorage, FSpatialLocation::Make<T>(TargetLocation), OutErrorCode);
		}
	}
}

/**
 * 
 */
UCLASS()
class INVENTORYSYSTEM_API UInventoryHelpers : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * this is an API that allows adding n items of a specific item class
	 * the instances added will be the default object/objects of the specified item class
	 *
	 * use this for things like 'put 10 wolf skins to this inventory'
	 * 
	 * if you want to add a specific item instance instead, use the AddInstance API
	 * @param InventoryComponent
	 * @param ItemClass 
	 * @param Num 
	 * @param Preferences 
	 * @return 
	 */
	UFUNCTION(BlueprintCallable, Category="Inventory", meta=(
		ToolTip = "Add N items of the specified item class to the inventory"))
	static FAddNResult AddN(UInventoryComponent* InventoryComponent,
	                        TSubclassOf<UInventoryItemBase> ItemClass,
	                        int32 Num,
	                        FAddNPreferences Preferences = FAddNPreferences());

	/**
	 * returns local player's inventory. will find inventory components on the local player controller or controlled pawn
	 * @return local player's inventory component, can be null
	 */
	UFUNCTION(BlueprintPure, Category="Inventory", meta=(WorldContext = "WorldContextObject"))
	static UInventoryComponent* GetLocalPlayerInventory(const UObject* WorldContextObject);
	
	UFUNCTION(BlueprintPure, Category="Inventory")
	static bool IsValidItem(const FInventoryItemHandle& Item)
	{
		return Item.IsValid();
	}
};
