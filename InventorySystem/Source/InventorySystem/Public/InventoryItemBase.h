// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DynamicProperties.h"
#include "SpatialLayoutFactory.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "UObject/Object.h"
#include "InventoryItemBase.generated.h"

class UStorage;

/**
 * a static item template. Each item instance (represented by FInventoryItem, see below) references its item template.
 * In item templates, you can define any (static) item properties. Examples could include description, icon etc.
 * 
 * you can create blueprint inheritors of this class or extend it in cpp. 
 */
UCLASS(Blueprintable)
class INVENTORYSYSTEM_API UInventoryItemBase : public UObject
{
	GENERATED_BODY()

	friend struct FInventoryItem;

protected:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = ItemClass, meta=(AllowPrivateAccess, DisplayPriority = -1, 
		ToolTip = "Unique identifier of this item class, used by item subsystem to uniquely identify item classes and allow access to them by id. You should assign this class id manually, the editor will check ids for uniqueness"))
	FName ItemClassId;

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = Stacking, meta=(AllowPrivateAccess, DisplayPriority = -1,
		ToolTip = "Maximum number of items of this class in a stack"))
	int32 MaxStackNum = 1;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta=(AllowPrivateAccess,
		ToolTip = "Instances of this item class can contain items"), Category = "Container Properties")
	bool bIsContainer = false;
	
	/**
	 * storage type for this container item class
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
		meta=(AllowPrivateAccess, EditCondition = bIsContainer, EditConditionHides), Category = "Container Properties")
	TSubclassOf<UStorageType> StorageType;
	
public:
	
	static FPrimaryAssetType PrimaryAssetType;
	
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
	
	UFUNCTION(BlueprintPure)
	virtual UStorageType* GetStorageType() const;
	
	bool IsContainer() const
	{
		return bIsContainer;
	}
	
	FName GetClassId() const
	{
		return ItemClassId;
	}

	//~ stacking
	
	virtual int32 GetMaxStackNum() const
	{
		return MaxStackNum;
	}
	
	/**
	 * whether items of this class can be in stacks of more than one
	 * 
	 * default implementation simply checks that the max stack number is > 1 but can be overridden
	 */
	UFUNCTION(BlueprintPure, meta = (ToolTip = "Whether this item can have quantity > 1"))
	virtual bool IsStackable() const
	{
		return MaxStackNum > 1;
	}
	
	/**
	 * whether this item can be combined into one stack with the other item
	 *
	 * implementations can check for stack sizes, compare item properties etc.
	 *
	 * by default checks that the class itself is stackable and the other item's class is the same as this class
	 * TODO reflected property comparison util and whether two items are stackable should really be defined on FInventoryItems
	 * @param Other 
	 * @return 
	 */
	virtual bool CanStackWith(const UInventoryItemBase* Other) const
	{
		if (!this->IsStackable())
		{
			return false;
		}

		if (Other != nullptr && GetClass() == Other->GetClass())
		{
			return true;
		}

		return false;
	}
	//~

	/**
	 * implement this in your root item class to decide whether the item can be dropped
	 */
	virtual bool CanBeDropped() const PURE_VIRTUAL(UInventoryItemBase::CanBeDropped, return true;);
	
#if WITH_EDITOR
	// returns a texture 2d that can be used to draw this item's thumbnail in the asset browser
	virtual UTexture2D* GetThumbnailTexture() const
	{
		return nullptr;
	}
#endif
};

/**
 * this interface must be implemented by inventory item classes that can be dropped into the world as an AActor
 */
UINTERFACE()
class UWorldDroppable : public UInterface
{
	GENERATED_BODY()
};

class IWorldDroppable
{
	GENERATED_BODY()

public:
	/**
	 * Class of the AActor that must be spawned when this item is dropped
	 * @return 
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	TSubclassOf<AActor> GetActorClass() const;
	
	/**
	 * Allows to set properties on the dropped AActor instance.
	 * @param WorldInstance the item's AActor instance
	 * @param NumDropped the number of this item that was dropped
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, meta=(
		ToolTip = "Lets the inventory item configure an instance of AActor that represents it. Here you can for example transfer item properties to AActor properties"))
	void Configure(AActor* WorldInstance, const int NumDropped) const;
};

/**
 * an item in the storage, with a unique id and quantity
 *
 * the inventory component exclusively owns the authority to create and modify objects of this class.
 * for any other code, this is read-only
 */
USTRUCT()
struct FInventoryItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	friend class UInventoryComponent;
	friend struct FFastReplicatedItemsArray;

	bool operator==(const FInventoryItem& Other) const
	{
		return this->Id == Other.Id;
	}

	// creates an invalid inventory item (inventory items can only be created by the inventory component)
	FInventoryItem() = default;

	/**
	 * the two overloads below allow smart pointer syntax:
	 * FStorageItem StorageItem(ItemInstance);
	 * StorageItem->InstanceMethod();
	 * @return 
	 */
	UInventoryItemBase* operator->() const
	{
		return Item;
	}

	UInventoryItemBase* operator*() const
	{
		return Item;
	}

	/**
	 * this does multiple validity checks including valid stack sizes, valid item template etc.
	 * @return 
	 */
	bool IsValid() const
	{
		return Id.IsValid()
			&& Item != nullptr
			&& Quantity > 0
			&& Quantity <= Item->GetMaxStackNum();	
	}

	FGuid GetId() const
	{
		return Id;
	}
	
	FGuid GetContainingItemId() const
	{
		return ContainingItemId;
	}
	
	UInventoryComponent* GetOwningInventory() const
	{
		return Inventory;
	}

	UStorage* GetOwningStorage() const;
	
	/**
	 * returns this item's internal storage
	 * 
	 * this can be null if the item is not a container
	 * @return 
	 */
	UStorage* GetInternalStorage() const;

	const FDynamicAttributes& GetDynamicAttributes() const
	{
		return DynamicAttributes;
	}
	
	FInstancedStruct GetSpatialProperties() const
	{
		return SpatialProperties;
	}
	
	int32 Num() const
	{
		return Quantity;
	}

	int32 GetRemainingStackCapacity() const
	{
		return (*this)->GetMaxStackNum() - Quantity;
	}
	
	bool IsFullStack() const
	{
		return Quantity == (*this)->GetMaxStackNum();
	}

	FSpatialLocation GetLocation() const
	{
		return Location;
	}
	
private:
	UPROPERTY()
	FGuid Id;

	UPROPERTY()
	UInventoryItemBase* Item = nullptr;

	UPROPERTY()
	UInventoryComponent* Inventory; // the inventory component which manages this inventory item

	UPROPERTY()
	FSpatialLocation Location;
	
	UPROPERTY()
	int32 Quantity = 0;

	UPROPERTY()
	FGuid ContainingItemId;
	
	UPROPERTY()
	FDynamicAttributes DynamicAttributes;

	/**
	 * if this item has internal storage, this variable contains its spatial properties
	 * 
	 * we keep this as a feature, although you would rarely want to change container's spatial properties. for example,
	 * a game could implement expanding character's pouch, but it's unlikely you'll want to expand storage for a crate
	 * inside player's inventory
	 */
	UPROPERTY()
	FInstancedStruct SpatialProperties;

	// all-args constructor
	FInventoryItem(UInventoryComponent* Inventory, const FGuid& Id, UInventoryItemBase* Item, int32 Num, const FGuid& ContainerId,
				 const FSpatialLocation& SpatialLocation) :
		Inventory(Inventory), Id(Id), Item(Item), Quantity(Num), ContainingItemId(ContainerId), Location(SpatialLocation)
	{
		check(Inventory);
		check(Id.IsValid());
		check(Item);
		check(Num > 0 && Num <= (*this)->GetMaxStackNum());
	}

	// create with random id, with specified number and at the specified location
	FInventoryItem(UInventoryComponent* Inventory, UInventoryItemBase* Item, int32 Num, const FSpatialLocation& SpatialLocation)
		: FInventoryItem(Inventory, FGuid::NewGuid(), Item, Num, FGuid(), SpatialLocation)
	{
	}
};

/** Lightweight Blueprint reference to an inventory item. */
USTRUCT(BlueprintType)
struct INVENTORYSYSTEM_API FInventoryItemHandle
{
	GENERATED_BODY()
	
	UPROPERTY()
	FGuid Id;
	
	UPROPERTY()
	TWeakObjectPtr<UInventoryComponent> Inventory;
	
	// Returns nullptr for stale handles.
	// Structural changes to the inventory array may invalidate the returned pointer.
	const FInventoryItem* GetPtr() const;

	// Requires a valid handle.
	// Structural changes to the inventory array may invalidate the returned reference.
	const FInventoryItem& Get() const;
	
	bool IsValid() const;
};

UCLASS()
class UInventoryItemUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintPure, Category = "Inventory|Item")
	static FGuid GetId(const FInventoryItemHandle& Handle)
	{
		return Handle.Id;
	}

	/**
	 * 
	 * @param Handle handle to the item instance
	 * @param Class return as this class. Will return nullptr in case of a mismatch
	 * @return 
	 */
	UFUNCTION(BlueprintPure, Category = "Inventory|Item", meta=(DeterminesOutputType = Class, AdvancedDisplay = Class))
	static UInventoryItemBase* GetItemTemplate(const FInventoryItemHandle& Handle, 
		TSubclassOf<UInventoryItemBase> Class = nullptr)
	{
		const FInventoryItem* Item = Handle.GetPtr();
		
		if (!Item)
		{
			return nullptr;
		}
		
		if (Class.Get() && !(*Item)->GetClass()->IsChildOf(Class))
		{
			return nullptr;
		}
		
		return **Item;
	}

	UFUNCTION(BlueprintPure, Category = "Inventory|Item")
	static UInventoryComponent* GetInventory(const FInventoryItemHandle& Handle)
	{
		return Handle.Inventory.Get();
	}

	UFUNCTION(BlueprintPure, Category = "Inventory|Item")
	static FSpatialLocation GetLocation(const FInventoryItemHandle& Handle)
	{
		const FInventoryItem* Item = Handle.GetPtr();
		return Item ? Item->GetLocation() : FSpatialLocation{};
	}

	UFUNCTION(BlueprintPure, Category = "Inventory|Item")
	static int32 GetNum(const FInventoryItemHandle& Handle)
	{
		const FInventoryItem* Item = Handle.GetPtr();
		return Item ? Item->Num() : 0;
	}

	UFUNCTION(BlueprintPure, Category = "Inventory|Item")
	static bool IsValid(const FInventoryItemHandle& Handle)
	{
		return Handle.IsValid();
	}

	UFUNCTION(BlueprintPure, Category = "Inventory|Item")
	static UStorage* GetOwningStorage(const FInventoryItemHandle& Handle)
	{
		const FInventoryItem* Item = Handle.GetPtr();
		return Item ? Item->GetOwningStorage() : nullptr;
	}

	UFUNCTION(BlueprintPure, Category = "Inventory|Item")
	static UStorage* GetInternalStorage(const FInventoryItemHandle& Handle)
	{
		const FInventoryItem* Item = Handle.GetPtr();
		return Item ? Item->GetInternalStorage() : nullptr;
	}

	UFUNCTION(BlueprintPure, Category = "Inventory|Item",
		meta=(
			DisplayName = "Equal (Inventory Item Handle)",
			CompactNodeTitle = "==",
			Keywords = "== equal"))
	static bool EqualItemHandle(const FInventoryItemHandle& Left, const FInventoryItemHandle& Right)
	{
		return Left.Id == Right.Id && Left.Inventory.HasSameIndexAndSerialNumber(Right.Inventory);
	}

	UFUNCTION(BlueprintPure, Category = "Inventory|Item",
		meta=(
			DisplayName = "Not Equal (Inventory Item Handle)",
			CompactNodeTitle = "!=",
			Keywords = "!= not equal"))
	static bool NotEqualItemHandle(const FInventoryItemHandle& Left, const FInventoryItemHandle& Right)
	{
		return !EqualItemHandle(Left, Right);
	}
};
