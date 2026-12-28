// Fill out your copyright notice in the Description page of Project Settings.


#include "Actions/InventoryActionSwap.h"

FInstancedStruct UInventoryActionSwap::BuildPayload() const
{
	return FInstancedStruct::Make(FInventoryActionSwapPayload(Inventory, A, B));
}

bool UInventoryActionSwap::ReadPayload(const FInstancedStruct& InPayload)
{
	if (const FInventoryActionSwapPayload* Payload = InPayload.GetPtr<FInventoryActionSwapPayload>())
	{
		this->Inventory = Payload->Inventory;
		this->A = Payload->A;
		this->B = Payload->B;
		
		return true;
	}
	
	return false;
}

FInventoryActionResult UInventoryActionSwap::Execute()
{
	if (!Inventory || A.Inventory.Get() != Inventory || B.Inventory.Get() != Inventory
		|| !Inventory->CanPlayerModify(GetRequestingPlayer()))
	{
		return FInventoryActionResult::Failed(EInventoryErrorCode::InvalidOperation);
	}
	
	const auto* First = A.GetPtr();
	const auto* Second = B.GetPtr();
	if (!First || !Second)
	{
		return FInventoryActionResult::Failed(EInventoryErrorCode::InvalidOperation);
	}

	if (EInventoryErrorCode ErrorCode; !Inventory->Swap(FInventoryItem(*First), FInventoryItem(*Second), ErrorCode))
	{
		return FInventoryActionResult::Failed(ErrorCode);
	}
	
	return FInventoryActionResult::Successful();
}
