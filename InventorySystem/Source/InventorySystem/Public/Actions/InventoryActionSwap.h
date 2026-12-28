// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventoryActionsComponent.h"
#include "InventoryActionSwap.generated.h"

USTRUCT()
struct FInventoryActionSwapPayload
{
	GENERATED_BODY()
	
	UPROPERTY()
	UInventoryComponent* Inventory;
	
	UPROPERTY()
	FInventoryItemHandle A;
	
	UPROPERTY()
	FInventoryItemHandle B;
};

/**
 * allows to swap two equivalent items in the inventory
 */
UCLASS()
class INVENTORYSYSTEM_API UInventoryActionSwap : public UInventoryActionBase
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, meta=(ExposeOnSpawn, AllowPrivateAccess))
	UInventoryComponent* Inventory;
	
	UPROPERTY(BlueprintReadWrite, meta=(ExposeOnSpawn, AllowPrivateAccess))
	FInventoryItemHandle A;
	
	UPROPERTY(BlueprintReadWrite, meta=(ExposeOnSpawn, AllowPrivateAccess))
	FInventoryItemHandle B;
	
protected:
	virtual FInstancedStruct BuildPayload() const override;
	virtual bool ReadPayload(const FInstancedStruct& Payload) override;

public:
	virtual FInventoryActionResult Execute() override;
};
