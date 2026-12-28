// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventoryActionsComponent.h"
#include "InventoryActionDrop.generated.h"

USTRUCT()
struct FInventoryActionDropPayload
{
	GENERATED_BODY()
	
	UPROPERTY()
	FInventoryItemHandle Item;
	
	UPROPERTY()
	int32 Num;
};

/**
 * allows players drop items from an inventory
 */
UCLASS()
class INVENTORYSYSTEM_API UInventoryActionDrop : public UInventoryActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ExposeOnSpawn))
	FInventoryItemHandle Item; // the item to drop
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ExposeOnSpawn))
	int32 Num; // number of items to drop
	
protected:
	virtual FInstancedStruct BuildPayload() const override;
	virtual bool ReadPayload(const FInstancedStruct& Payload) override;

public:
	virtual FInventoryActionResult Execute() override;
};
