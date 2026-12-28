// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "SpatialLayoutFactory.h"
#include "InventoryComponent.h"
#include "GridLayout.generated.h"

USTRUCT(BlueprintType)
struct GRIDINVENTORY_API FGridLocation
{
	GENERATED_BODY()

private:
	
	UPROPERTY(BlueprintReadWrite, meta=(AllowPrivateAccess))
	int32 Row;

	UPROPERTY(BlueprintReadWrite, meta=(AllowPrivateAccess))
	int32 Column;

public:
	static FGridLocation Invalid;
	
	// produces an invalid location
	FGridLocation() : Row(-1), Column(-1) {}
	
	// construct a location from positive row and column
	FGridLocation(int32 Row, int32 Column);

	bool IsValid() const
	{
		return Row >= 0 && Column >= 0;
	}

	int32 GetRow() const
	{
		return Row;
	}

	int32 GetColumn() const
	{
		return Column;
	}

	// creates a grid location at the given offset (can result in an invalid location)
	FGridLocation Offset(int32 Rows, int32 Columns) const
	{
		return FGridLocation(this->Row + Rows, this->Column + Columns);
	}

	FGridLocation Offset(const FGridLocation& Offset) const
	{
		return this->Offset(Offset.Row, Offset.Column);
	}

	// TODO
	FGridLocation Rotate90() const
	{
		return FGridLocation(this->Column, this->Row);
	}
	
	bool operator==(const FGridLocation& Other) const
	{
		return Row == Other.Row && Column == Other.Column;
	}
	
	FString ToString() const;
};

UINTERFACE(BlueprintType)
class GRIDINVENTORY_API UGridLayoutItem : public UInterface
{
	GENERATED_BODY()
};

class GRIDINVENTORY_API IGridLayoutItem
{
	GENERATED_BODY()

public:
	/**
	 * get the 'outermost' cell of this item's rectangle when not rotated 90 degrees
	 *
	 * for example, for an item with width 3 and height 2 the outermost cell would be row = 1, col = 2
	 * 
	 * @return 
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	FGridLocation GetOutermostCell() const;

	/**
	 * whether this item is allowed to be rotated 90 degrees (effectively transposed) on the grid
	 * @return 
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	bool IsRotationAllowed() const;

	/**
	 * whether this inventory item is rotated 90 degrees
	 * @return
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	bool IsRotated() const;

	/**
	 * set whether this item is rotated
	 * @return 
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	bool SetRotated();
};

/**
 * a helper class managing a matrix of item FGuids
 *
 * contains a fixed number of rows/columns but supports resizing
 */
class FItemGrid
{
	int32 CurrentNumRows;
	int32 CurrentNumColumns;
	TArray<TArray<FGuid>> ItemMatrix;

public:
	FItemGrid(int32 Rows, int32 Columns)
		: CurrentNumRows(Rows), CurrentNumColumns(Columns)
	{
		check(CurrentNumRows > 0 && CurrentNumColumns > 0); // do not allow empty grids
		Resize(Rows, Columns, true);
	}

	int32 GetNumRows() const
	{
		return CurrentNumRows;
	}

	int32 GetNumColumns() const
	{
		return CurrentNumColumns;
	}

	FGridLocation GetOutermost() const
	{
		return FGridLocation(CurrentNumRows - 1, CurrentNumColumns - 1);
	}

	/**
	 * resizes the grid to the number of rows and columns
	 * @param NewRows 
	 * @param NewColumns 
	 * @param bAllowShrinking whether the grid can shrink along any of its dimensions as a result of this action
	 */
	void Resize(int32 NewRows, int32 NewColumns, bool bAllowShrinking);

	/**
	 * resize the grid in such a way that the new location is included
	 * @param Location location to be included
	 */
	void Resize(const FGridLocation& Location);

	bool Contains(const FGridLocation& Location) const
	{
		return !IsOutOfBounds(Location);
	}
	
	bool IsOutOfBounds(const FGridLocation& Location) const
	{
		return Location.GetRow() >= CurrentNumRows || Location.GetColumn() >= CurrentNumColumns;
	}

	/**
	 * read/write []
	 * @param Location 
	 * @return 
	 */
	FGuid& operator[](const FGridLocation& Location)
	{
		return ItemMatrix[Location.GetRow()][Location.GetColumn()];
	}

	/**
	 * read-only []
	 * @param Location
	 * @return 
	 */
	FGuid operator[](const FGridLocation& Location) const
	{
		return ItemMatrix[Location.GetRow()][Location.GetColumn()];
	}

	// writes a new Guid into the region of cells
	void SetRegion(const FGridLocation& RegionStart, const FGridLocation& RegionEnd, const FGuid& Val);
	
	// executes a function for each mutable Guid in cell region
	void ForEachItemInRegion(const FGridLocation& RegionStart, const FGridLocation& RegionEnd,
		const TFunction<void(FGuid&)>& Function);
	
	// executes a function for each immuntable Guid in cell region
	void ForEachItemInRegion(const FGridLocation& RegionStart, const FGridLocation& RegionEnd,
		const TFunction<void(const FGuid&)>& Function) const;
};

struct FGridRegion
{
private:
	FGridLocation Start;
	FGridLocation End;

public:
	FGridRegion(const FGridLocation& Start, const FGridLocation& End) : Start(Start), End(End) {}
	explicit FGridRegion(const FItemGrid& ItemGrid) : Start(FGridLocation(0, 0)), End(ItemGrid.GetOutermost()) {}

	void ForEachCell(const TFunction<bool(const FGridLocation&)>& Function) const;
	bool AllOf(const TFunction<bool(const FGridLocation&)>& Function) const;
};

/**
 * allows to auto-extend the grid when new items are added for which there is no space otherwise
 */
UENUM(BlueprintType)
enum class EAutoExtendGridPolicy : uint8 {
	NotAllowed UMETA(ToolTip = "The grid is fixed along the given axis"),
	Unbounded UMETA(ToolTip = "The grid can be extended infinitely along the given axis"),
	Ceiling UMETA(ToolTip = "The grid can be extended along the given axis but up to the specified ceiling")
};

USTRUCT(BlueprintType)
struct FGridLayoutParameters
{
	GENERATED_BODY()
	
	// number of rows in the grid layout
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	int32 NumRows;

	// number of columns in the grid layout
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	int32 NumColumns;

	// automatically add new rows when items want to be added and there's no space
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category="AutoExtend|Rows")
	EAutoExtendGridPolicy AutoExtendRowsPolicy = EAutoExtendGridPolicy::NotAllowed;
	
	// automatically add new columns when items want to be added and there's no space
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category="AutoExtend|Columns")
	EAutoExtendGridPolicy AutoExtendColumnsPolicy = EAutoExtendGridPolicy::NotAllowed;
	
	// allow extending the number of rows as the need arises (for example, adding items out of bounds)
	UPROPERTY(BlueprintReadOnly, EditAnywhere, 
		Category="AutoExtend|Rows", 
		meta=(EditCondition="AutoExtendRowsPolicy==EAutoExtendGridPolicy::Ceiling", EditConditionHides))
	int32 MaxRows;

	// allow extending the number of columns as the need arises (for example, adding items out of bounds)
	UPROPERTY(BlueprintReadOnly, EditAnywhere, 
		Category="AutoExtend|Columns", 
		meta=(EditCondition="AutoExtendColumnsPolicy==EAutoExtendGridPolicy::Ceiling", EditConditionHides))
	int32 MaxColumns;
};

/**
 * grid layout implementation that supports resizable grid layouts
 *
 * this layout is initialized with the given starting rows and columns but optionally allows resizing to implement
 * grid inventories that expand infinitely when new items are added
 */
class FGridLayoutImpl : public TSpatialLayout<FGridLocation>
{
	FGridLayoutParameters Params;
	FItemGrid ItemGrid; // TODO what is more efficient? storing occupied regions? or a grid of pointers?

	static void GetTargetPlacementRegion(const UInventoryItemBase* Item, const FGridLocation& Location,
		FGridLocation& OutRegionStart, FGridLocation& OutRegionEnd);
	
	int GetMaxColumns() const; // return the maximum number of columns (-1 for unbounded)
	int GetMaxRows() const; // return the maximum number of rows (-1 for unbounded)
	
public:
	explicit FGridLayoutImpl(const FGridLayoutParameters& Params) :
		Params(Params),
		ItemGrid(FItemGrid(Params.NumRows, Params.NumColumns))
	{
	}

	// note: grid inventory that is infinite along a dimension will return true for a cell that is out-of-bounds along this dimension
	virtual bool IsValidCoordinate(const FGridLocation& Coordinate) const override
	{
		const int MaxRows = GetMaxRows();
		const int MaxColumns = GetMaxColumns();
		
		return Coordinate.IsValid() &&
			(MaxRows < 0 || Coordinate.GetRow() < MaxRows) &&
			(MaxColumns < 0 || Coordinate.GetColumn() < MaxColumns);
	}

	/**
	 * checks if the specified location contains no item
	 * @param Coordinate a valid coordinate
	 * @return 
	 */
	virtual bool IsFree(const FGridLocation& Coordinate) const override;

	/**
	 * available locations in the grid layout include empty locations and locations where possible to stack together
	 * @param Item 
	 * @param OutLocation 
	 * @return 
	 */
	virtual bool FindNextAvailableLocation(UInventoryItemBase* Item, FGridLocation& OutLocation) const override;
	
	/**
	 * returns the item pointer at the specified location
	 * @param Coordinate valid coordinate
	 * @return 
	 */
	virtual FGuid GetItemAtLocation(const FGridLocation& Coordinate) const override;
	
	virtual bool LocateItem(const FGuid& Id, FGridLocation& OutLocation) const override;

	virtual bool CheckConflicts(const UInventoryItemBase* NewPlacement,
		const FGridLocation& Location,
		TArray<FGuid>& OutConflicts) const override;

	// returns true if the inventory is finite along BOTH dimensions
	virtual bool IsFinite() const override
	{
		return GetMaxColumns() > 0 && GetMaxRows() > 0;
	}

	virtual bool IsValidPlacement(const UInventoryItemBase* Item, const FGridLocation& Coordinate) const override;

	virtual void Update(const UInventoryItemBase* ItemTemplate, const FGuid& Id, const FGridLocation& Location) override;

	virtual bool Remove(const FGuid& Id) override;
	
	virtual bool CanSafelySwap(const UInventoryItemBase* A, const UInventoryItemBase* B) override;
};

class FGridLayout : public TSpatialLayoutTypeErasureProxy<FGridLocation>
{
public:
	FGridLayout(const FGridLayoutParameters& Parameters)
		: TSpatialLayoutTypeErasureProxy<FGridLocation>(MakeShared<FGridLayoutImpl>(Parameters))
	{
	}
	
	FGridLayout(const TSharedRef<TSpatialLayout<FGridLocation>>& Inner) : TSpatialLayoutTypeErasureProxy<FGridLocation>(Inner)
	{
	}

	virtual void Initialize(const TArray<UInventoryItemBase*>& Items) override
	{
		//TODO
	}
};

/**
 * 
 */
UCLASS(BlueprintType)
class GRIDINVENTORY_API UGridLayoutFactory : public USpatialLayoutFactory
{
	GENERATED_BODY()

public:
	// default grid parameters to use when the inventory or container items do not supply their own params
	UPROPERTY(BlueprintReadOnly, EditAnywhere, meta=(ShowOnlyInnerProperties))
	FGridLayoutParameters DefaultParameters;
	
	virtual TUniquePtr<ISpatialLayout> MakeLayoutInstance() const override;

	TUniquePtr<ISpatialLayout> Construct(const FGridLayoutParameters& Parameters) const;

	virtual TUniquePtr<ISpatialLayout> MakeLayoutInstance(const FInstancedStruct& Params) const override
	{
		const FGridLayoutParameters* LayoutParameters = Params.GetPtr<FGridLayoutParameters>();
		check(LayoutParameters);

		return Construct(*LayoutParameters);
	}
	
	virtual bool IsValidLocationType(const FSpatialLocation& TargetLocation) const override
	{
		return TargetLocation.IsType<FGridLocation>();
	}
};

UCLASS()
class UGridLayoutItemUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	
	UFUNCTION(BlueprintPure, Category=GridLayout)
	static FIntVector2 GetSize(const TScriptInterface<IGridLayoutItem>& Target);
};
