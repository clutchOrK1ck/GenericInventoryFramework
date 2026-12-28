// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryUtils.h"
#include "Kismet/GameplayStatics.h"

bool FAddItemsTransaction::UpdateQuantity(const FInventoryItem& Item, const int32 Delta)
{
	EInventoryErrorCode OutError;
	
	if (TransactingComponent->UpdateQuantity(Item, Delta, OutError))
	{
		Log.Add(FAddItemsTransactionOperation(Item, Delta));
		return true;
	}
	
	ErrorCode = OutError;
	return false;
}

bool FAddItemsTransaction::Create(const TSubclassOf<UInventoryItemBase>& ItemClass, int32 Num, FInventoryItem& OutItem,
	const FSpatialLocation& SpatialLocation, UStorage* InStorage)
{
	EInventoryErrorCode OutError;
	
	if (TransactingComponent->Create(ItemClass, Num, OutItem, OutError, SpatialLocation, InStorage))
	{
		Log.Add(FAddItemsTransactionOperation(OutItem, Num));
		return true;
	}
	
	this->ErrorCode = OutError;
	return false;
}

void FAddItemsTransaction::Commit()
{
	check(!IsFailing());
	
	for (const auto& Op : Log)
	{
		TransactingComponent->OnItemsAdded.Broadcast(FInventoryItemHandle{Op.AffectedItem.GetId(), Op.AffectedItem.GetOwningInventory()}, Op.NumAdded);
	}
	
	TransactingComponent->SetBroadcastGameplayEvents(true);
}

void FAddItemsTransaction::Rollback()
{
	// roll back starting from the end
	for (int i = Log.Num() - 1; i >= 0; --i)
	{
		const FAddItemsTransactionOperation& Op = Log[i];
		
		EInventoryErrorCode OutError;
		TransactingComponent->UpdateQuantity(Op.AffectedItem, -Op.NumAdded, OutError);
	}
	
	TransactingComponent->SetBroadcastGameplayEvents(true);
}

FAddNResult UInventoryHelpers::AddN(UInventoryComponent* InventoryComponent,
                                    TSubclassOf<UInventoryItemBase> ItemClass, int32 Num, FAddNPreferences Preferences)
{
	if (Num <= 0 || InventoryComponent == nullptr || ItemClass.Get() == nullptr)
	{
		return FAddNResult::Failed(EInventoryErrorCode::InvalidOperation);
	}

	TArray<UStorage::FItemAllocation> Allocations;
	int NumAllocated;

	if (!InventoryComponent->GetOrCreateStorage()->AllocateN(ItemClass,
							Num,
							Preferences.bAvoidStacking,
							Preferences.bAllowPartialResult,
							Allocations,
							NumAllocated))
	{
		return FAddNResult::Failed(EInventoryErrorCode::NoSpace);
	}
	
	FAddItemsTransaction Transaction = FAddItemsTransaction::New(InventoryComponent);
	
	TArray<FAffectedItem> AffectedItems;
	for (const auto& Allocation : Allocations)
	{
		if (Allocation.StackWith) // simply add to the existing stack
		{
			FInventoryItem& Stack = *Allocation.StackWith;
			
			if (!Transaction.UpdateQuantity(Stack, Allocation.Num))
			{
				Transaction.Rollback();
				return FAddNResult::Failed(Transaction.GetErrorCode());
			}
			
			AffectedItems.Add(FAffectedItem(FInventoryItemHandle{Stack.GetId(), Stack.GetOwningInventory()}, EAffectedItemType::QuantityChanged));
		} else // create a new stack
		{
			FInventoryItem Result;
			
			if (!Transaction.Create(ItemClass, Allocation.Num, Result, Allocation.Location))
			{
				Transaction.Rollback();
				return FAddNResult::Failed(Transaction.GetErrorCode());
			}
			
			AffectedItems.Add(FAffectedItem(FInventoryItemHandle{Result.GetId(), Result.GetOwningInventory()}, EAffectedItemType::Created));
		}
	}

	Transaction.Commit();
	return FAddNResult::Successful(NumAllocated, AffectedItems);
}

UInventoryComponent* UInventoryHelpers::GetLocalPlayerInventory(const UObject* WorldContextObject)
{
	if (const auto PC = UGameplayStatics::GetPlayerController(WorldContextObject, 0))
	{
		if (UInventoryComponent* Inventory = PC->GetComponentByClass<UInventoryComponent>())
		{
			return Inventory;
		}
		
		if (PC->GetPawn())
		{
			if (UInventoryComponent* Inventory = PC->GetPawn()->GetComponentByClass<UInventoryComponent>())
			{
				return Inventory;
			}
		}
	}
	
	return nullptr;
}
