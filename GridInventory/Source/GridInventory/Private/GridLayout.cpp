// Fill out your copyright notice in the Description page of Project Settings.

#include "GridLayout.h"
#include "InventoryItemBase.h"


FGridLocation FGridLocation::Invalid = FGridLocation();

bool FGridLayoutImpl::IsFree(const FGridLocation& Coordinate) const
{
	check(IsValidCoordinate(Coordinate)); // callers must take care to supply a valid coordinate

	// we can always resize the item grid to a valid coordinate, and when resized it will be empty
	if (ItemGrid.IsOutOfBounds(Coordinate))
	{
		return true;
	}

	return !ItemGrid[Coordinate].IsValid();
}

bool FGridRegion::AllOf(const TFunction<bool(const FGridLocation&)>& Function) const
{
	bool Result = true;
	ForEachCell([&Result, &Function](const FGridLocation& Coordinate)
	{
		if (Function(Coordinate))
		{
			return true; // continue iteration
		}

		Result = false;
		return false;
	});

	return Result;
}

bool FGridLayoutImpl::FindNextAvailableLocation(UInventoryItemBase* Item, FGridLocation& OutLocation) const
{
	// which region the item is going to occupy, 0-based
	FGridLocation ItemRegionStart, ItemRegionOffset;
	GetTargetPlacementRegion(Item, FGridLocation(0, 0), ItemRegionStart, ItemRegionOffset);
	
	// is the item too large to fit at all?
	if (const int MaxRows = GetMaxRows(); MaxRows > 0 && ItemRegionOffset.GetRow() >= MaxRows)
	{
		return false;
	}
	
	if (const int MaxColumns = GetMaxColumns(); MaxColumns > 0 && ItemRegionOffset.GetColumn() >= MaxColumns)
	{
		return false;
	}
	
	// assign to an invalid location
	OutLocation = FGridLocation();
	
	// TODO this is a pretty inefficient algorithm, there must be a more efficient implementation
	FGridRegion(ItemGrid).ForEachCell([this, &OutLocation, &ItemRegionOffset, Item](const FGridLocation& Location)
	{
		if (ItemGrid[Location].IsValid()) // occupied
		{
			return true;
		}
		
		const auto RegionEnd = Location.Offset(ItemRegionOffset);
		
		// region end out of bounds
		if (ItemGrid.IsOutOfBounds(RegionEnd))
		{
			// can we auto-extend the grid to include region end?
			if (IsValidCoordinate(RegionEnd))
			{
				if (FGridRegion(Location, RegionEnd).AllOf([this](const FGridLocation& Location)
				{
					return ItemGrid.IsOutOfBounds(Location) || !ItemGrid[Location].IsValid();
				}))
				{
					OutLocation = Location;
					return false; // stop iteration
				}
			}

			return true;
		}

		// region end is within bounds and is empty -> check that the entire region is empty
		if (!ItemGrid[RegionEnd].IsValid() && FGridRegion(Location, RegionEnd).AllOf([this](const FGridLocation& Location)
		{
			return !ItemGrid[Location].IsValid();
		}))
		{
			OutLocation = Location;
			return false; // stop iteration
		}

		return true;
	});
	
	if (OutLocation.IsValid())
	{
		return true;
	}
	
	// extend vertically down?
	const FGridLocation BottomOutOfBounds = FGridLocation(ItemGrid.GetNumRows(), 0);
	if (IsValidCoordinate(BottomOutOfBounds.Offset(ItemRegionOffset)))
	{
		OutLocation = BottomOutOfBounds;
		return true;
	}
	
	// extend to the right?
	const FGridLocation OutOfBoundsOnTheRight = FGridLocation(0, ItemGrid.GetNumColumns());
	if (IsValidCoordinate(OutOfBoundsOnTheRight.Offset(ItemRegionOffset)))
	{
		OutLocation = OutOfBoundsOnTheRight;
		return true;
	}
	
	return false;
}

FGuid FGridLayoutImpl::GetItemAtLocation(const FGridLocation& Coordinate) const
{
	check(IsValidCoordinate(Coordinate));

	// not yet resized to this valid location - means is empty
	if (ItemGrid.IsOutOfBounds(Coordinate))
	{
		return FGuid();
	}
	
	return ItemGrid[Coordinate];
}

bool FGridLayoutImpl::LocateItem(const FGuid& Id, FGridLocation& OutLocation) const
{
	OutLocation = FGridLocation();
	
	FGridRegion(ItemGrid).ForEachCell([this, Id, &OutLocation](const FGridLocation& Location)
	{
		if (ItemGrid[Location] == Id)
		{
			OutLocation = Location;
			return false;
		}
		
		return true;
	});
	
	return OutLocation.IsValid();
}

void FItemGrid::SetRegion(const FGridLocation& RegionStart, const FGridLocation& RegionEnd,
                          const FGuid& Val)
{
	ForEachItemInRegion(RegionStart, RegionEnd, [Val](FGuid& Guid)
	{
		Guid = Val;
	});
}

void FItemGrid::ForEachItemInRegion(const FGridLocation& RegionStart, const FGridLocation& RegionEnd,
                                    const TFunction<void(FGuid&)>& Function)
{
	for (int Row = RegionStart.GetRow(); Row <= RegionEnd.GetRow(); Row++)
	{
		for (int Column = RegionStart.GetColumn(); Column <= RegionEnd.GetColumn(); Column++)
		{
			auto Loc = FGridLocation(Row, Column);
			Function((*this)[Loc]);
		}
	}
}

void FItemGrid::ForEachItemInRegion(const FGridLocation& RegionStart, const FGridLocation& RegionEnd,
                                    const TFunction<void(const FGuid&)>& Function) const
{
	for (int Row = RegionStart.GetRow(); Row <= RegionEnd.GetRow(); Row++)
	{
		for (int Column = RegionStart.GetColumn(); Column <= RegionEnd.GetColumn(); Column++)
		{
			auto Loc = FGridLocation(Row, Column);
			Function((*this)[Loc]);
		}
	}
}

void FGridRegion::ForEachCell(const TFunction<bool(const FGridLocation&)>& Function) const
{
	for (int Row = Start.GetRow(); Row <= End.GetRow(); Row++)
	{
		for (int Col = Start.GetColumn(); Col <= End.GetColumn(); Col++)
		{
			if (!Function(FGridLocation(Row, Col)))
			{
				return;
			}
		}
	}
}

void FGridLayoutImpl::GetTargetPlacementRegion(const UInventoryItemBase* Item, const FGridLocation& Location,
                                               FGridLocation& OutRegionStart, FGridLocation& OutRegionEnd)
{
	OutRegionStart = OutRegionEnd = Location;
	
	if (Item->Implements<UGridLayoutItem>())
	{
		const FGridLocation ItemDimensions = IGridLayoutItem::Execute_GetOutermostCell(Item);
		const bool bIsRotated = IGridLayoutItem::Execute_IsRotated(Item);
		
		checkf(ItemDimensions.GetRow() >= 0, TEXT("Invalid grid layout item dimensions"));
		checkf(ItemDimensions.GetColumn() >= 0, TEXT("Invalid grid layout item dimensions"));
		
		const FGridLocation EffectiveItemDimensions = bIsRotated ? ItemDimensions.Rotate90() : ItemDimensions;

		OutRegionEnd = Location.Offset(EffectiveItemDimensions);
		
		return;
	}
	
	UE_LOG(LogTemp, Error, TEXT("The supplied item does not implement grid layout interface, its dimensions will be silently set to 1x1"));
}

int FGridLayoutImpl::GetMaxColumns() const
{
	switch(Params.AutoExtendColumnsPolicy)
	{
	case EAutoExtendGridPolicy::NotAllowed:
		return Params.NumColumns;
	case EAutoExtendGridPolicy::Unbounded:
		return -1;
	case EAutoExtendGridPolicy::Ceiling:
		checkf(Params.MaxColumns >= Params.NumColumns, TEXT("Max columns bust be greater than the number of columns in the grid layout"));
		return Params.MaxColumns;
	default:
		check(false);
		return 0;
	}
}

int FGridLayoutImpl::GetMaxRows() const
{
	switch(Params.AutoExtendRowsPolicy)
	{
	case EAutoExtendGridPolicy::NotAllowed:
		return Params.NumRows;
	case EAutoExtendGridPolicy::Unbounded:
		return -1;
	case EAutoExtendGridPolicy::Ceiling:
		checkf(Params.MaxRows >= Params.NumRows, TEXT("Max columns bust be greater than the number of columns in the grid layout"));
		return Params.MaxRows;
	default:
		check(false);
		return 0;
	}
}

bool FGridLayoutImpl::CheckConflicts(const UInventoryItemBase* NewPlacement, const FGridLocation& Location,
                                     TArray<FGuid>& OutConflicts) const
{
	FGridLocation PlacementRegionStart, PlacementRegionEnd;
	GetTargetPlacementRegion(NewPlacement, Location, PlacementRegionStart, PlacementRegionEnd);
	
	FGridRegion(PlacementRegionStart, PlacementRegionEnd).ForEachCell([this, &OutConflicts](const FGridLocation& Loc)
	{
		if (!IsValidCoordinate(Loc) || ItemGrid.IsOutOfBounds(Loc))
		{
			return true;
		}
		
		if (const FGuid& ItemRef = ItemGrid[Loc]; ItemRef.IsValid())
		{
			OutConflicts.AddUnique(ItemRef);
		}
		
		return true;
	});
	
	return OutConflicts.Num() > 0;
}

bool FGridLayoutImpl::IsValidPlacement(const UInventoryItemBase* Item, const FGridLocation& Coordinate) const
{
	FGridLocation PlacementRegionStart, PlacementRegionEnd;
	GetTargetPlacementRegion(Item, Coordinate, PlacementRegionStart, PlacementRegionEnd);
	return IsValidCoordinate(PlacementRegionStart) && IsValidCoordinate(PlacementRegionEnd);
}

void FGridLayoutImpl::Update(const UInventoryItemBase* ItemTemplate, const FGuid& Id, const FGridLocation& Location)
{
	FGridLocation PlacementRegionStart, PlacementRegionEnd;
	GetTargetPlacementRegion(ItemTemplate, Location, PlacementRegionStart, PlacementRegionEnd);

	// callers must make sure to check beforehand with utility functions like 'IsValidPlacement' etc.
	check(IsValidCoordinate(PlacementRegionStart) && IsValidCoordinate(PlacementRegionEnd));

	ItemGrid.Resize(PlacementRegionEnd);
	ItemGrid.SetRegion(PlacementRegionStart, PlacementRegionEnd, Id);
}

bool FGridLayoutImpl::Remove(const FGuid& Id)
{
	// we cannot really rely on the item's spatial location because it could have been updated by the server
	// and this layout can be stale, so we have to literally find it on the grid

	// TODO maybe we should keep a flat array of item pointer to location to optimize this
	
	bool bRemovedAny = false;
	
	FGridRegion(ItemGrid).ForEachCell([this, &Id, &bRemovedAny](const FGridLocation& Loc)
	{
		if (ItemGrid[Loc] == Id)
		{
			ItemGrid[Loc] = FGuid();
			bRemovedAny = true;
		}
		
		return true;
	});
	
	return bRemovedAny;
}

bool FGridLayoutImpl::CanSafelySwap(const UInventoryItemBase* A, const UInventoryItemBase* B)
{
	// grid items can be safely swapped if they have the exact same width and height with account for rotation
	if (IsValid(A) &&
		IsValid(B) &&
		A->Implements<UGridLayoutItem>() &&
		B->Implements<UGridLayoutItem>())
	{
		const FGridLocation AOutermost = IGridLayoutItem::Execute_GetOutermostCell(A);
		const FGridLocation BOutermost = IGridLayoutItem::Execute_GetOutermostCell(B);
		
		return (IGridLayoutItem::Execute_IsRotated(A) ? AOutermost.Rotate90() : AOutermost) ==
			(IGridLayoutItem::Execute_IsRotated(B) ? BOutermost.Rotate90() : BOutermost);
	}
	
	return false;
}

TUniquePtr<ISpatialLayout> UGridLayoutFactory::MakeLayoutInstance() const
{
	FGridLayoutParameters DefaultParams = DefaultParameters;
	return MakeUnique<FGridLayout>(DefaultParams);
}

TUniquePtr<ISpatialLayout> UGridLayoutFactory::Construct(const FGridLayoutParameters& Parameters) const
{
	return MakeUnique<FGridLayout>(Parameters);
}

FIntVector2 UGridLayoutItemUtils::GetSize(const TScriptInterface<IGridLayoutItem>& Target)
{
	if (const auto Object = Target.GetObject())
	{
		const auto Outermost = IGridLayoutItem::Execute_GetOutermostCell(Object);
		
		// width (x) is columns, height (y) is rows!
		return {
			Outermost.GetColumn() + 1,
			Outermost.GetRow() + 1
		};
	}
	
	return {0, 0};
}

FGridLocation::FGridLocation(int32 Row, int32 Column)
{
	check(Row >= 0 && Column >= 0);
	this->Row = Row;
	this->Column = Column;
}

FString FGridLocation::ToString() const
{
	return FString::Printf(TEXT("[%i, %i]"), GetRow(), GetColumn());
}

void FItemGrid::Resize(int32 NewRows, int32 NewColumns, bool bAllowShrinking)
{
	if ((NewRows < CurrentNumRows || NewColumns < CurrentNumColumns) && !bAllowShrinking)
	{
		UE_LOG(LogTemp, Error, TEXT("Call to resize with bAllowShrinking = false but the operation will result in shrinking"));
		return;
	}
	
	ItemMatrix.SetNumZeroed(NewRows);
	for (auto& Row : ItemMatrix)
	{
		Row.SetNumZeroed(NewColumns);
	}

	CurrentNumRows = NewRows;
	CurrentNumColumns = NewColumns;
}

void FItemGrid::Resize(const FGridLocation& Location)
{
	if (!Contains(Location))
	{
		const int TargetRows = FMath::Max(CurrentNumRows, Location.GetRow() + 1);
		const int TargetColumns = FMath::Max(CurrentNumColumns, Location.GetColumn() + 1);
		
		Resize(TargetRows, TargetColumns, false);
	}
}

