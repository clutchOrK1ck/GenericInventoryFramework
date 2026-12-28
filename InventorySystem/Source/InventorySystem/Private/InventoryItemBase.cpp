// Fill out your copyright notice in the Description page of Project Settings.

#include "InventoryItemBase.h"
#include "InventoryComponent.h"
#include "Storage.h"

const FInventoryItem* FInventoryItemHandle::GetPtr() const
{
	const UInventoryComponent* Owner = Inventory.Get();
	return Owner && Id.IsValid() ? Owner->FindItem(Id) : nullptr;
}

const FInventoryItem& FInventoryItemHandle::Get() const
{
	const FInventoryItem* Item = GetPtr();
	check(Item);
	return *Item;
}

bool FInventoryItemHandle::IsValid() const
{
	return GetPtr() != nullptr;
}

FPrimaryAssetType UInventoryItemBase::PrimaryAssetType {FName("InventoryItem")};

FPrimaryAssetId UInventoryItemBase::GetPrimaryAssetId() const
{
	if (ItemClassId.IsValid() && !ItemClassId.IsNone())
	{
		return FPrimaryAssetId(
			this->PrimaryAssetType,
			ItemClassId);
	}
	
	UE_LOG(LogTemp, Error, TEXT("Found an inventory item of class '%s' with no class id assigned"), *GetClass()->GetName())
	return FPrimaryAssetId();
}

UStorageType* UInventoryItemBase::GetStorageType() const
{
	return StorageType.GetDefaultObject();
}

UStorage* FInventoryItem::GetOwningStorage() const
{
	return Inventory->GetOwningStorage(*this);
}

UStorage* FInventoryItem::GetInternalStorage() const
{
	return Inventory->GetInternalStorage(*this);
}

