// Fill out your copyright notice in the Description page of Project Settings.


#include "Storage.h"
#include "InventoryItemBase.h"
#include "InventoryComponent.h"
#include "SpatialLayoutFactory.h"

const UStorageType* UStorage::GetStorageType() const
{
	return StorageType;
}

UInventoryComponent* UStorage::GetOwningInventory() const
{
	return Inventory;
}

void UStorage::NotifyAdded(const FInventoryItem& Item)
{
	Items.Add(Item.GetId());
	
	if (GetStorageType()->HasSpatialLayout())
	{
		GetSpatialLayout()->Update(*Item, Item.GetId(), Item.GetLocation());
	}
	
	OnStackAdded.Broadcast(FInventoryItemHandle{Item.GetId(), Item.GetOwningInventory()});
}

void UStorage::NotifyRemoved(const FInventoryItem& Item)
{
	Items.Remove(Item.GetId());
	
	if (GetStorageType()->HasSpatialLayout())
	{
		GetSpatialLayout()->Remove(Item.GetId());
	}
	
	OnStackRemoved.Broadcast(Item.GetId());
}

void UStorage::NotifyMoved(const FInventoryItem& Item, const FSpatialLocation& PreviousLocation,
	const FSpatialLocation& NewLocation) const
{
	if (GetStorageType()->HasSpatialLayout())
	{
		GetSpatialLayout()->Remove(Item.GetId());
		GetSpatialLayout()->Update(*Item, Item.GetId(), NewLocation);
		
		OnStackMoved.Broadcast(FInventoryItemHandle{Item.GetId(), Item.GetOwningInventory()}, PreviousLocation, NewLocation);
	}
}

UStorage::FItemAllocation UStorage::FItemAllocation::StackWithExisting(FInventoryItem* Existing, const int32 Num)
{
	return FItemAllocation(Existing->GetLocation(), Existing, Num);
}

UStorage::FItemAllocation UStorage::FItemAllocation::AtEmptyLocation(const FSpatialLocation& Location, const int32 Num)
{
	return FItemAllocation(Location, nullptr, Num);
}

bool UStorage::AllocateN(const TSubclassOf<UInventoryItemBase> ItemClass, const int32 N, bool bAvoidStackingWithExisting,
                         bool bAllowPartial, TArray<FItemAllocation>& OutAllocations, int32& OutNumAllocated)
{
	const auto ItemTemplate = ItemClass.GetDefaultObject();
	const auto OwningInventory = GetOwningInventory();
	
	int NumToAllocate = N;

	if (!bAvoidStackingWithExisting && ItemTemplate->IsStackable())
	{
		for (const FGuid& ItemId : Items)
		{
			check(ItemId.IsValid());
			
			FInventoryItem* Item = OwningInventory->FindItem(ItemId);
			
			check(Item);
			
			// TODO stacking must be allowed/denied on item instance (FInventoryItem) level, not item class level
			if (!Item->IsFullStack() && (*Item)->CanStackWith(ItemTemplate))
			{
				const int32 NumAddToStack = FMath::Min(Item->GetRemainingStackCapacity(), NumToAllocate);
				NumToAllocate -= NumAddToStack;
				
				OutAllocations.Add(FItemAllocation::StackWithExisting(Item, NumAddToStack));
				
				if (NumToAllocate <= 0)
				{
					break;
				}
			}
		}
	}

	if (NumToAllocate <= 0)
	{
		OutNumAllocated = N;
		return true;
	}

	// now look for more space
	if (GetStorageType()->HasSpatialLayout())
	{
		// a placeholder we will put into spatial layout to mark places reserved for allocations
		FGuid Placeholder = FGuid::NewGuid();
		
		FSpatialLocation NextAvailableLocation;
		
		while (NumToAllocate > 0 && SpatialLayout->FindNextAvailableLocation(ItemTemplate, NextAvailableLocation))
		{
			// we can place a full stack at this location
			const int NumInNewStack = FMath::Min(NumToAllocate, ItemTemplate->GetMaxStackNum());
			OutAllocations.Add(FItemAllocation::AtEmptyLocation(NextAvailableLocation, NumInNewStack));
			NumToAllocate -= NumInNewStack;

			// we also need to reserve space in the spatial layout so that the next searches do not reuse locations
			SpatialLayout->Update(ItemTemplate, Placeholder, NextAvailableLocation);
		}

		// remove the placeholder from the layout
		SpatialLayout->Remove(Placeholder);

		OutNumAllocated = N - NumToAllocate;
		
		if (NumToAllocate <= 0 || bAllowPartial)
		{
			return true;
		}

		return false;
	}
	
	// for non-spatial storage, create as many allocations as necessary to allocate the remainder
	while (NumToAllocate > 0)
	{
		const int AllocateToStack = FMath::Min(NumToAllocate, ItemTemplate->GetMaxStackNum());
		OutAllocations.Add(FItemAllocation::AtEmptyLocation(FSpatialLocation(), AllocateToStack));
		NumToAllocate -= AllocateToStack;
	}
	
	OutNumAllocated = N;
	return true;
}

void UStorage::Initialize(UInventoryComponent* Owner, const FInventoryItem& ContainerItem)
{
	Inventory = Owner;
	
	// resolve the storage type
	const UStorageType* ResolvedStorageType;
	TOptional<FInstancedStruct> SpatialProperties;
	
	if (ContainerItem.IsValid())
	{
		check(ContainerItem->IsContainer());
		
		ResolvedStorageType = ContainerItem->GetStorageType();
		OwningContainerId = ContainerItem.GetId();
		SpatialProperties = ContainerItem.GetSpatialProperties();
	} else
	{
		ResolvedStorageType = Owner->GetStorageType();
		SpatialProperties = Owner->GetSpatialParameters();
	}
	
	this->StorageType = ResolvedStorageType;
	
	if (ResolvedStorageType->HasSpatialLayout())
	{
		if (SpatialProperties.IsSet() && SpatialProperties.GetValue().IsValid())
		{
			this->SpatialLayout = ResolvedStorageType->GetLayoutFactory()->MakeLayoutInstance(*SpatialProperties);
		} else
		{
			this->SpatialLayout = ResolvedStorageType->GetLayoutFactory()->MakeLayoutInstance();
		}
	}
	
	GetOwningInventory()->PopulateStorage(this);
	
	bInitialized = true;
}

