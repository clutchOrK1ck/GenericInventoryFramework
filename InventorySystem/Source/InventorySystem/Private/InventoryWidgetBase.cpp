// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryWidgetBase.h"
#include "InventoryComponent.h"

#include "Storage.h"

void UInventoryWidgetBase::BindToStorage(UStorage* Storage)
{
	UInventoryComponent* Inventory = Storage->GetOwningInventory();
	check(Inventory);
	
	OwningStorage = Storage;
	OwningInventory = Inventory;
	
	// initialize items
	for (const auto& ItemId : Storage->GetItemIds())
	{
		this->OnStackAdded(FInventoryItemHandle{ItemId, Inventory});
	}
	
	// bind to storage update events
	Storage->OnStackAdded.AddDynamic(this, &UInventoryWidgetBase::OnStackAdded);
	Storage->OnStackMoved.AddDynamic(this, &UInventoryWidgetBase::OnStackMoved);
	Storage->OnStackRemoved.AddDynamic(this, &UInventoryWidgetBase::OnStackRemoved);
	
	OnBoundToStorage(Storage);
}
