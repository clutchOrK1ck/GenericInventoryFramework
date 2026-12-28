// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemThumbnailRenderer.h"
#include "GridItemThumbnailRendererMixin.generated.h"

UCLASS(Config=Editor, meta=(DisplayName = "Grid Inventory"))
class GRIDINVENTORYED_API UGridThumbnailRenderingSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	UPROPERTY(Config, EditAnywhere, Category = "Thumbnails")
	FLinearColor CellVisualizationColor = FLinearColor(1., 1., 1., 0.3);
	
	UPROPERTY(Config, EditAnywhere, Category = "Thumbnails")
	float CellVisualizationStrokeWidth = 0.15;
	
	UPROPERTY(Config, EditAnywhere, Category = "Thumbnails")
	float CellVisualizationStrokeLength = 0.5;
};

/**
 * 
 */
UCLASS()
class GRIDINVENTORYED_API UGridItemThumbnailRendererMixin : public UItemThumbnailRendererMixin
{
	GENERATED_BODY()
	
	void DrawCellVis(const FVector2D& Position, float CellSize, FCanvas* Canvas);
	
public:
	virtual void Draw(const UInventoryItemBase* Item, int32 X, int32 Y, uint32 Width, uint32 Height,
	                  FCanvas* Canvas) override;
	virtual bool CanVisualizeItem(const UInventoryItemBase* Item) override;
};
