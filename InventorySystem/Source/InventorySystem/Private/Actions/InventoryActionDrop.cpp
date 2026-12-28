// Fill out your copyright notice in the Description page of Project Settings.


#include "Actions/InventoryActionDrop.h"

FInstancedStruct UInventoryActionDrop::BuildPayload() const
{
	return FInstancedStruct::Make(FInventoryActionDropPayload(Item, Num));
}

bool UInventoryActionDrop::ReadPayload(const FInstancedStruct& InPayload)
{
	if (const FInventoryActionDropPayload* Payload = InPayload.GetPtr<FInventoryActionDropPayload>())
	{
		this->Item = Payload->Item;
		this->Num = Payload->Num;
		return true;
	}
	
	return false;
}

FInventoryActionResult UInventoryActionDrop::Execute()
{
	auto* Inventory = Item.Inventory.Get();
	if (!Inventory || !Inventory->CanPlayerModify(GetRequestingPlayer()))
	{
		return FInventoryActionResult::Failed(EInventoryErrorCode::InvalidOperation); // TODO error code?
	}
	
	if (EInventoryErrorCode ErrorCode; !Inventory->Drop(Item, Num, ErrorCode))
	{
		return FInventoryActionResult::Failed(ErrorCode);
	}
	
	return FInventoryActionResult::Successful();
}
