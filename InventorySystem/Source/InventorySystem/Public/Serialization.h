#pragma once
#include "Storage.h"
#include "InventoryItemBase.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "Serialization.generated.h"

USTRUCT()
struct FInventoryItemSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid ItemId;

	UPROPERTY()
	FName ItemClassId;
	
	UPROPERTY()
	FGuid ParentContainerId;

	UPROPERTY()
	int Quantity;

	UPROPERTY()
	FSpatialLocation Location;

	UPROPERTY()
	FDynamicAttributes DynamicAttributes;
	
	UPROPERTY()
	FInstancedStruct SpatialProperties;
	
	static FInventoryItemSaveData Create(const FInventoryItem& Item);
};

USTRUCT()
struct FInventorySaveData
{
	GENERATED_BODY()

	/**
	 * spatial properties of this inventory's root storage. invalid if inventory has no spatial layout
	 */
	UPROPERTY()
	FInstancedStruct SpatialProperties;
	
	UPROPERTY()
	TArray<FInventoryItemSaveData> Items;
};

FInventorySaveData MakeInventorySaveData(const UInventoryComponent* Inventory);

/**
 * a proxy archive for handling UObject-properties (in particular, UStorage) of InventoryItemBase items
 */
class FInventoryItemProxyArchive : public FObjectAndNameAsStringProxyArchive
{
	UInventoryItemBase* Scope; // inventory item that this archive is currently serializing
	
public:
	FInventoryItemProxyArchive(UInventoryItemBase* Scope, FArchive& InnerArchive, bool bInLoadIfFindFails)
		: FObjectAndNameAsStringProxyArchive(InnerArchive, bInLoadIfFindFails), Scope(Scope)
	{
	}
	
	virtual FArchive& operator<<(UObject*& Object) override
	{
		if (Object->IsA<UStorage>())
		{
			if (IsLoading())
			{
				// archive does not know how to serialize the pointer to UStorage for the inventory item
				// we need to create a storage instance (which is doable) and attach this storage to the inventory item
				// which is why we must supply this item for the proxy to work with
				UStorage* Storage = NewObject<UStorage>(Scope, UStorage::StaticClass());
				Storage->Serialize(*this);
				Object = Storage;
			} else if (IsSaving())
			{
				// when saving, we can simply serialize the storage into the archive
				Cast<UStorage>(Object)->Serialize(*this);
			}
		} else
		{
			FObjectAndNameAsStringProxyArchive::operator<<(Object); // serialize normally
		}
		
		return *this;
	}
};
