#include "Serialization.h"

#include "InventoryComponent.h"

FInventoryItemSaveData FInventoryItemSaveData::Create(const FInventoryItem& Item)
{
	FInventoryItemSaveData SaveData;
	
	SaveData.ItemId = Item.GetId();
	SaveData.ItemClassId = Item->GetClassId();
	SaveData.ParentContainerId = Item.GetContainingItemId();
	SaveData.Location = Item.GetLocation();
	SaveData.Quantity = Item.Num();
	SaveData.DynamicAttributes = Item.GetDynamicAttributes();
	SaveData.SpatialProperties = Item.GetSpatialProperties();
	
	return SaveData;
}

FInventorySaveData MakeInventorySaveData(const UInventoryComponent* Inventory)
{
	FInventorySaveData SaveData;
	
	TArray<FInventoryItem> Items;
	Inventory->GetItems(Items);

	for (const auto& Item : Items)
	{
		SaveData.Items.Add(FInventoryItemSaveData::Create(Item));
	}

	return SaveData;
}
