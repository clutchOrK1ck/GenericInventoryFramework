// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventoryActionsComponent.h"
#include "InventoryActionMove.generated.h"

USTRUCT()
struct FInventoryActionMovePayload
{
	GENERATED_BODY()
	
	UPROPERTY()
	FInventoryItemHandle Item;
	
	UPROPERTY()
	UStorage* Storage;
	
	UPROPERTY()
	FSpatialLocation Location;
};

UCLASS(BlueprintType)
class INVENTORYSYSTEM_API UInventoryActionMove : public UInventoryActionBase
{
	GENERATED_BODY()

protected:
	virtual FInstancedStruct BuildPayload() const override;
	virtual bool ReadPayload(const FInstancedStruct& Payload) override;

public:
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta=(ExposeOnSpawn))
	FInventoryItemHandle Item; // the item which is moved
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta=(ExposeOnSpawn))
	UStorage* TargetStorage; // storage to which we move this item
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta=(ExposeOnSpawn))
	FSpatialLocation TargetLocation; // target location where to put the item
	
	virtual FInventoryActionResult Execute() override;
};