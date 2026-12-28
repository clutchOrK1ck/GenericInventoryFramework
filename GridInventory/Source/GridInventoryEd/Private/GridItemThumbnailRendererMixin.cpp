// Fill out your copyright notice in the Description page of Project Settings.


#include "GridItemThumbnailRendererMixin.h"

#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "InventoryItemBase.h"
#include "GridLayout.h"

void UGridItemThumbnailRendererMixin::DrawCellVis(const FVector2D& Position, float CellSize, FCanvas* Canvas)
{
	// draw a semi-transparent plus to designate inventory cell center
	float StrokeWidthFrac = GetDefault<UGridThumbnailRenderingSettings>()->CellVisualizationStrokeWidth;
	float StrokeLengthFrac = GetDefault<UGridThumbnailRenderingSettings>()->CellVisualizationStrokeLength;
	FLinearColor Color = GetDefault<UGridThumbnailRenderingSettings>()->CellVisualizationColor;
	
	FVector2D CellCenter = FVector2D(CellSize / 2., CellSize / 2.);
	
	FCanvasTileItem VerticalDash(
		Position + CellCenter - FVector2D(StrokeWidthFrac * CellSize / 2., StrokeLengthFrac * CellSize / 2.),
		FVector2D(StrokeWidthFrac * CellSize, StrokeLengthFrac * CellSize),
		Color);
	
	FCanvasTileItem HorizontalDashLeft(
		Position + CellCenter - FVector2D(StrokeLengthFrac * CellSize / 2., StrokeWidthFrac * CellSize / 2.),
		FVector2D((StrokeLengthFrac * CellSize - StrokeWidthFrac * CellSize) / 2., StrokeWidthFrac * CellSize),
		Color);
	
	FCanvasTileItem HorizontalDashRight(
		Position + CellCenter + FVector2D(StrokeWidthFrac * CellSize * 0.5, - StrokeWidthFrac * CellSize * 0.5),
		FVector2D((StrokeLengthFrac * CellSize - StrokeWidthFrac * CellSize) / 2., StrokeWidthFrac * CellSize),
		Color);
	
	VerticalDash.BlendMode = SE_BLEND_Translucent;
	HorizontalDashLeft.BlendMode = SE_BLEND_Translucent;
	HorizontalDashRight.BlendMode = SE_BLEND_Translucent;
	
	Canvas->DrawItem(VerticalDash);
	Canvas->DrawItem(HorizontalDashLeft);
	Canvas->DrawItem(HorizontalDashRight);
}

void UGridItemThumbnailRendererMixin::Draw(const UInventoryItemBase* Item, int32 X, int32 Y, uint32 Width,
                                           uint32 Height, FCanvas* Canvas)
{
	if (Item->GetClass()->ImplementsInterface(UGridLayoutItem::StaticClass()))
	{
		FGridLocation Dimensions = IGridLayoutItem::Execute_GetOutermostCell(Item);
		
		const int ItemWidth = Dimensions.GetColumn() + 1;
		const int ItemHeight = Dimensions.GetRow() + 1;
		
		// find a correct cell size to fit the grid visualization into the thumbnail
		auto CellSize = Width * 1. / ItemWidth;
		
		if (CellSize * ItemHeight > Height)
		{
			CellSize = Height * 1. / ItemHeight;
		}
		
		for (int Row = 0; Row < ItemHeight; Row++)
		{
			for (int Column = 0; Column < ItemWidth; Column++)
			{
				FVector2D CellPos(
					X + Width / 2. - CellSize * (ItemWidth / 2. - Column),
					Y + Height / 2. - CellSize * (ItemHeight / 2. - Row));
				
				DrawCellVis(CellPos, CellSize, Canvas);
			}
		}
	}
}

bool UGridItemThumbnailRendererMixin::CanVisualizeItem(const UInventoryItemBase* Item)
{
	return Item->GetClass()->ImplementsInterface(UGridLayoutItem::StaticClass());
}
