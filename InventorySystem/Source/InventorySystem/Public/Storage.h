// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "SpatialLayoutFactory.h"
#include "UObject/Object.h"
#include "InventoryItemBase.h"
#include "Storage.generated.h"

class UInventoryComponent;

/**
 * defines a storage type (for example: alchemy pouch) and its properties:
 * - spatial layout
 * - which items are allowed in this storage
 * etc.
 */
UCLASS(Abstract, Blueprintable)
class INVENTORYSYSTEM_API UStorageType : public UObject
{
	GENERATED_BODY()
	
public:
	
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly)
	USpatialLayoutFactory* SpatialLayoutFactory = nullptr;
	
	UFUNCTION(BlueprintPure, BlueprintImplementableEvent, meta=(
		ToolTip = "Override this in storage type implementations to allow or reject certain item types"))
	bool IsItemAllowed(const UInventoryItemBase* Item) const;

	USpatialLayoutFactory* GetLayoutFactory() const
	{
		return SpatialLayoutFactory;
	}

	UFUNCTION(BlueprintPure, Category = Inventory)
	bool HasSpatialLayout() const
	{
		return SpatialLayoutFactory != nullptr;
	}
};

/**
 * interface that must be implemented by objects that can own a storage
 *
 * in our case it is inventory items (if they are of container type) and the inventory component
 */
class IStorageOwner
{
public:
	virtual UStorageType* GetStorageType() const = 0;
	
	virtual TOptional<FInstancedStruct> GetSpatialParameters() const
	{
		// returns spatial parameters (if any), such as the number of rows and columns in a grid
		return {};
	}
	
	virtual ~IStorageOwner() = default;
};

/**
 * storage is an object that contains items. it can optionally have a spatial layout (for example, for grid inventories)
 *
 * storage mainly acts as a helper tree-structure of items and container items. it does not participate in serialization and replication
 */
UCLASS(BlueprintType)
class INVENTORYSYSTEM_API UStorage : public UObject
{
	GENERATED_BODY()

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStackAdded, const FInventoryItemHandle&, AddedItem);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStackRemoved, const FGuid&, RemovedItemId);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnStackMoved, 
		const FInventoryItemHandle&, MovedItem,
		const FSpatialLocation&, FromLocation, 
		const FSpatialLocation&, ToLocation);
	
	/**
	 * whether this storage has been initialized (see Storage::Initialize)
	 */
	bool bInitialized = false;
	
	/**
	 * ids of items stored in this storage, this does NOT include items stored recursively in container items' sub-storage
	 */
	TArray<FGuid> Items;

	TUniquePtr<ISpatialLayout> SpatialLayout = nullptr; // a pointer to a spatial layout instance, must be created by the respective spatial layout definition object

	FGuid OwningContainerId; // id of the inventory item that owns this storage (can be invalid if the storage belongs directly to the inventory component)

	UPROPERTY()
	const UStorageType* StorageType;
	
	UPROPERTY()
	UInventoryComponent* Inventory; // the inventory that owns this storage
	
public:
	/**
	 * fires when a new stack is added to this storage.
	 */
	UPROPERTY(BlueprintAssignable)
	FOnStackAdded OnStackAdded;

	/**
	 * fires when a complete stack is removed from this storage.
	 */
	UPROPERTY(BlueprintAssignable)
	FOnStackRemoved OnStackRemoved;

	/**
	 * is fired only by spatial storage types when an item is moved from one spatial location to another.
	 */
	UPROPERTY(BlueprintAssignable)
	FOnStackMoved OnStackMoved;
	
	// notifies this storage that an item has been added to the inventory, allowing it to sync
	void NotifyAdded(const FInventoryItem& Item);
	
	// notifies this storage that an item has been removed from the inventory, allowing it to sync
	void NotifyRemoved(const FInventoryItem& Item);
	
	// notifies this storage that an item has been moved to a new spatial location (only spatial storage types)
	void NotifyMoved(const FInventoryItem& Item, const FSpatialLocation& PreviousLocation,
		const FSpatialLocation& NewLocation) const;
	
	const UStorageType* GetStorageType() const;

	UFUNCTION(BlueprintPure)
	UInventoryComponent* GetOwningInventory() const;
	
	// returns id of the item that owns this storage. can be invalid if the storage belongs to the inventory component
	FGuid GetContainerId() const
	{
		return OwningContainerId;
	}
	
	ISpatialLayout* GetSpatialLayout() const
	{
		return SpatialLayout.Get();
	}
	
	void Initialize(UInventoryComponent* Owner, const FInventoryItem& ContainerItem = FInventoryItem());
	
	bool IsInitialized() const
	{
		return bInitialized;
	}
	
	TArray<FGuid> GetItemIds() const
	{
		return Items;
	}

	// a helper struct containing information on how many pieces of an item should be placed and where
	struct FItemAllocation
	{
		FSpatialLocation Location;				// items should be added at this location (for spatial layouts)
		FInventoryItem* StackWith;				// items should be merged with this existing stack
		int Num;								// add this many items
		
		static FItemAllocation StackWithExisting(FInventoryItem* Existing, const int32 Num);
		static FItemAllocation AtEmptyLocation(const FSpatialLocation& Location, const int32 Num);
	};

	/**
	 * tries to allocate N items of the given class in the storage
	 *
	 * this is useful for cases when a number of items must be all added to the inventory
	 * for such cases, we might attempt allocating first and fail the entire bunch if allocation is not possible
	 * if the items will 'fit'
	 *
	 * for non-spatial inventories, this function will always return true
	 * @param ItemClass class of the item to allocate
	 * @param N number of items to allocate
	 * @param bAvoidStackingWithExisting do not put to the existing stacks of items of this class
	 * @param bAllowPartial return true if at least something has been allocated
	 * @param OutAllocations an array of allocations
	 * @param OutNumAllocated number of items actually allocated
	 * @return 
	 */
	bool AllocateN(const TSubclassOf<UInventoryItemBase> ItemClass,
				   const int32 N,
				   bool bAvoidStackingWithExisting,
				   bool bAllowPartial,
				   TArray<FItemAllocation>& OutAllocations,
				   int32& OutNumAllocated);
};
