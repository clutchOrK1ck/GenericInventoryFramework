// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemThumbnailRenderer.h"

#include "CanvasTypes.h"
#include "CanvasItem.h"
#include "InventoryItemBase.h"
#include "InventoryItemBlueprint.h"

TArray<TStrongObjectPtr<UItemThumbnailRendererMixin>> UItemThumbnailRenderer::Mixins;

bool UItemThumbnailRenderer::DrawMixins(const UInventoryItemBase* Item, int32 X, int32 Y, uint32 Width, uint32 Height,
	FCanvas* Canvas)
{
	bool bAnyApplied = false;
	
	for (const auto Mixin : Mixins)
	{
		if (Mixin->CanVisualizeItem(Item))
		{
			bAnyApplied = true;
			Mixin->Draw(Item, X, Y, Width, Height, Canvas);
		}
	}
	
	return bAnyApplied;
}

bool UItemThumbnailRenderer::CanVisualizeAsset(UObject* Object)
{
	if (const UInventoryItemBlueprint* BlueprintAsset = Cast<UInventoryItemBlueprint>(Object); BlueprintAsset->GeneratedClass && BlueprintAsset->GeneratedClass->IsChildOf(UInventoryItemBase::StaticClass()))
	{
		return true;
	}
	
	return false;
}

void UItemThumbnailRenderer::Draw(UObject* Object, int32 X, int32 Y, uint32 Width, uint32 Height,
	FRenderTarget* Viewport, FCanvas* Canvas, bool bAdditionalViewFamily)
{
	UE_LOG(LogTemp, Display, TEXT("%f"), Canvas->GetDPIScale());
	
	if (const UInventoryItemBlueprint* BlueprintAsset = Cast<UInventoryItemBlueprint>(Object); 
		BlueprintAsset->GeneratedClass && BlueprintAsset->GeneratedClass->IsChildOf(UInventoryItemBase::StaticClass()))
	{
		// dark grey background
		FCanvasTileItem Background(FVector2D(X, Y), FVector2D(Width, Height), GetDefault<UThumbnailRendererSettings>()->BackgroundColor);
		Canvas->DrawItem(Background);
		
		// see if the item actually provides a non-null thumbnail texture
		const UInventoryItemBase* CDO = BlueprintAsset->GeneratedClass->GetDefaultObject<UInventoryItemBase>();
		
		bool bHasDrawnThumbnailTexture = false;
		bool bHasDrawnAnyMixins = false;
		
		if (const UTexture2D* ThumbnailTexture = CDO->GetThumbnailTexture())
		{
			// preserve the aspect ratio and fit into the canvas
			float AspectRatio = ThumbnailTexture->GetSizeX() * 1. / ThumbnailTexture->GetSizeY();
			
			uint32 UseWidth = Width;
			uint32 UseHeight = UseWidth / AspectRatio;
			
			if (UseHeight > Height)
			{
				UseHeight = Height;
				UseWidth = UseHeight * AspectRatio;
			}
			
			// put in the center
			FVector2D Pos = FVector2D(
				Width / 2. - UseWidth / 2.,
				Height / 2. - UseHeight / 2.);
			
			FCanvasTileItem ItemIcon(Pos, ThumbnailTexture->GetResource(), FVector2D(UseWidth, UseHeight), FLinearColor::White);
			
			// respect item icon opacity
			ItemIcon.BlendMode = SE_BLEND_Translucent;
			
			Canvas->DrawItem(ItemIcon);
			bHasDrawnThumbnailTexture = true;
		}
		
		bHasDrawnAnyMixins = DrawMixins(CDO, X, Y, Width, Height, Canvas);
	}
	
	// TODO implement rendering for items where no mixins or thumbnail texture are available
}
