// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventoryItemBase.h"
#include "ThumbnailRendering/DefaultSizedThumbnailRenderer.h"
#include "ItemThumbnailRenderer.generated.h"

UCLASS(Config = Editor, DefaultConfig, meta=(DisplayName = "Inventory System"))
class INVENTORYSYSTEMED_API UThumbnailRendererSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	UPROPERTY(Config, EditAnywhere, Category = "Thumbnails")
	FLinearColor BackgroundColor;
};

/**
 * a class that allows thumbnail rendering modifications for certain item types (for example, rendering grid dimensions for spatial grid items)
 */
UCLASS()
class INVENTORYSYSTEMED_API UItemThumbnailRendererMixin : public UObject
{
	GENERATED_BODY()
	
public:
	virtual void Draw(const UInventoryItemBase* Item, int32 X, int32 Y, uint32 Width, uint32 Height, FCanvas* Canvas) {}
	virtual bool CanVisualizeItem(const UInventoryItemBase* Item) {return false;}
};

/**
 * 
 */
UCLASS()
class INVENTORYSYSTEMED_API UItemThumbnailRenderer : public UDefaultSizedThumbnailRenderer
{
	GENERATED_BODY()
	
	friend class FInventorySystemEdModule;
	
	static TArray<TStrongObjectPtr<UItemThumbnailRendererMixin>> Mixins;
	
	/**
	 *  
	 * @return whether any of the mixins was drawn
	 */
	bool DrawMixins(const UInventoryItemBase* Item, int32 X, int32 Y, uint32 Width, uint32 Height, FCanvas* Canvas);
	
public:
	virtual bool CanVisualizeAsset(UObject* Object) override;
	
	virtual void Draw(UObject* Object, int32 X, int32 Y, uint32 Width, uint32 Height, FRenderTarget* Viewport,
		FCanvas* Canvas, bool bAdditionalViewFamily) override;
};
