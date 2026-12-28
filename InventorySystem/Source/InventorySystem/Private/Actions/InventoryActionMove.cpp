// Fill out your copyright notice in the Description page of Project Settings.


#include "Actions/InventoryActionMove.h"

FInstancedStruct UInventoryActionMove::BuildPayload() const
{
	return FInstancedStruct::Make(
		FInventoryActionMovePayload(Item, TargetStorage, TargetLocation));
}

bool UInventoryActionMove::ReadPayload(const FInstancedStruct& InPayload)
{
	const FInventoryActionMovePayload* Payload = InPayload.GetPtr<FInventoryActionMovePayload>();
	
	if (!Payload)
	{
		return false;
	}
	
	this->Item = Payload->Item;
	this->TargetStorage = Payload->Storage;
	this->TargetLocation = Payload->Location;
	
	return true;
}

FInventoryActionResult UInventoryActionMove::Execute()
{
	const FInventoryItem* Entry = Item.GetPtr();
	auto* SourceInventory = Item.Inventory.Get();
	auto* TargetInventory = TargetStorage ? TargetStorage->GetOwningInventory() : nullptr;
	if (!Entry || !TargetInventory || !SourceInventory->CanPlayerModify(GetRequestingPlayer())
		|| !TargetInventory->CanPlayerModify(GetRequestingPlayer()))
	{
		return FInventoryActionResult::Failed(EInventoryErrorCode::InvalidOperation);
	}
	
	EInventoryErrorCode ErrorCode;
	
	if (!SourceInventory->Move(FInventoryItem(*Entry), TargetStorage, TargetLocation, ErrorCode))
	{
		return FInventoryActionResult::Failed(ErrorCode);
	}
	
	return FInventoryActionResult::Successful();
}
