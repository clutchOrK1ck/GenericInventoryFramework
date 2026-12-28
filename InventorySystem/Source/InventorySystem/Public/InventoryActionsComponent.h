// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventoryComponent.h"
#include "Components/ActorComponent.h"
#include "InventoryActionsComponent.generated.h"

USTRUCT()
struct FInventoryActionResult
{
	GENERATED_BODY()
	
	UPROPERTY()
	bool Result;
	
	UPROPERTY()
	EInventoryErrorCode InventoryErrorCode;
	
	static FInventoryActionResult Successful()
	{
		return FInventoryActionResult(true, EInventoryErrorCode::None);
	}
	
	static FInventoryActionResult Failed(const EInventoryErrorCode ErrorCode)
	{
		return FInventoryActionResult(false, ErrorCode);
	}
};

UCLASS(BlueprintType)
class INVENTORYSYSTEM_API UInventoryActionBase : public UObject
{
	GENERATED_BODY()
	
	friend class UInventoryActionsComponent;
	
	UPROPERTY()
	APlayerController* RequestingPlayer;
	
protected:
	APlayerController* GetRequestingPlayer() const
	{
		return RequestingPlayer;
	}
	
	virtual FInstancedStruct BuildPayload() const PURE_VIRTUAL(UInventoryActionBase, return FInstancedStruct(););
	virtual bool ReadPayload(const FInstancedStruct& Payload) PURE_VIRTUAL(UInventoryActionBase, return false;);
	
public:
	virtual FInventoryActionResult Execute() PURE_VIRTUAL(UInventoryActionBase, return FInventoryActionResult(););
};

USTRUCT()
struct INVENTORYSYSTEM_API FInventoryActionNetTransport
{
	GENERATED_BODY()
	
	UPROPERTY()
	TSubclassOf<UInventoryActionBase> ActionClass;
	
	UPROPERTY()
	APlayerController* RequestingPlayer;
	
	UPROPERTY()
	FInstancedStruct Payload;
};

/**
 * the inventory component being server-only by design, this component allows characters perform different actions
 * on inventories. This includes moving items within an inventory and between inventories, dropping and picking up, etc.
 *
 * every operation is checked with respect to possessed rights and whether the character actually can perform the operation
 */
UCLASS(Blueprintable, BlueprintType, meta=(BlueprintSpawnableComponent))
class INVENTORYSYSTEM_API UInventoryActionsComponent : public UActorComponent
{
	GENERATED_BODY()
	
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnActionFailed, EInventoryErrorCode, Reason);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnActionSuccessful);

	APlayerController* GetPlayerController() const; // TODO should we allow NPCs inventory access? then we should return AController
	
public:
	UPROPERTY(BlueprintAssignable)
	FOnActionFailed OnActionFailed;
	
	UPROPERTY(BlueprintAssignable)
	FOnActionSuccessful OnActionSuccessful;
	
	/**
	 * actions supported by this component
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<TSubclassOf<UInventoryActionBase>> Actions;
	
	UFUNCTION(BlueprintCallable, meta=(HidePinAssetPicker=Action))
	void ExecuteAction(UInventoryActionBase* Action);
	
	UFUNCTION(Server, Reliable)
	void ServerExecuteAction(const FInventoryActionNetTransport& InventoryAction); // TODO payload logic is something to think about
	
	UFUNCTION(Client, Reliable)
	void ClientProcessInventoryActionResult(const FInventoryActionResult& Result);
};
