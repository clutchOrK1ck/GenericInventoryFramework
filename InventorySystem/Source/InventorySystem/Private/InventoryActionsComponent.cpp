// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryActionsComponent.h"

#include "InventoryComponent.h"

APlayerController* UInventoryActionsComponent::GetPlayerController() const
{
	if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
	{
		return PC;
	}

	if (GetOwner() && GetOwner()->GetOwner() && GetOwner()->GetOwner()->IsA<APlayerController>())
	{
		return Cast<APlayerController>(GetOwner()->GetOwner());
	}

	return nullptr;
}

void UInventoryActionsComponent::ExecuteAction(UInventoryActionBase* Action)
{
	// check on client at once to avoid sending unnecessary packets
	if (!Actions.Contains(Action->GetClass()))
	{
		UE_LOG(LogTemp, Error, TEXT("This action is not supported"));
		return; // TODO how exactly should we fail here?
	}
	
	// TODO validate on client and fail fast instead of introducing network latency?
	
	// send to server
	FInventoryActionNetTransport ActionTransport;
	
	ActionTransport.ActionClass = Action->GetClass();
	ActionTransport.RequestingPlayer = GetPlayerController();
	ActionTransport.Payload = Action->BuildPayload();
	
	ServerExecuteAction(ActionTransport);
}

void UInventoryActionsComponent::ServerExecuteAction_Implementation(const FInventoryActionNetTransport& Action)
{
	if (Action.ActionClass.Get() != nullptr && Action.ActionClass->IsChildOf<UInventoryActionBase>())
	{
		// TODO check that this action is actually allowed
		UInventoryActionBase* InventoryAction = NewObject<UInventoryActionBase>(this, Action.ActionClass);
		
		if (!IsValid(Action.RequestingPlayer))
		{
			return;
		}
		
		InventoryAction->RequestingPlayer = Action.RequestingPlayer;
		InventoryAction->ReadPayload(Action.Payload);
		
		const FInventoryActionResult Result = InventoryAction->Execute();
		ClientProcessInventoryActionResult(Result);
	}
}

void UInventoryActionsComponent::ClientProcessInventoryActionResult_Implementation(const FInventoryActionResult& Result)
{
	if (Result.Result)
	{
		OnActionSuccessful.Broadcast();
	} else
	{
		OnActionFailed.Broadcast(Result.InventoryErrorCode);
	}
}