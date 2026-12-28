// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/Object.h"
#include "SpatialLayoutFactory.generated.h"

class UInventoryItemBase;

/**
 * a wrapper around the instanced struct that can hold locations of arbitrary types
 */
USTRUCT(BlueprintType)
struct FSpatialLocation
{
	GENERATED_BODY()

	template<typename T>
	const T& Get() const
	{
		return Pickle.Get<T>();
	}

	template<typename T>
	bool IsType() const
	{
		return Pickle.GetPtr<T>() != nullptr;
	}

	template<typename T>
	static FSpatialLocation Make(const T& Value)
	{
		FSpatialLocation SpatialLocation;
		SpatialLocation.Pickle = FInstancedStruct::Make(Value);

		return SpatialLocation;
	}

	bool IsValid() const
	{
		return Pickle.IsValid();
	}

	FInstancedStruct& operator->()
	{
		return Pickle;
	}

private:

	UPROPERTY()
	FInstancedStruct Pickle; 
};

/**
 * inventory spatial layout, responsible for spatial arrangement of the items
 * @tparam CoordinateType 
 */
template<typename CoordinateType>
class TSpatialLayout
{
public:
	/**
	 * puts the item at the specified location in the layout
	 *
	 * note: this does NOT check if the placement is valid
	 * 
	 * @param Item item to assign
	 * @param Location where to put the item
	 */
	virtual void Update(const UInventoryItemBase* ItemTemplate, const FGuid& Id, const CoordinateType& Location) = 0;
	
	/**
	 * if the coordinate is valid within this spatial layout
	 * @param Coordinate 
	 * @return 
	 */
	virtual bool IsValidCoordinate(const CoordinateType& Coordinate) const = 0;
	
	/**
	 * check if the location at the specified coordinate is unoccupied
	 * @param Coordinate
	 * @return 
	 */
	virtual bool IsFree(const CoordinateType& Coordinate) const = 0;

	/**
	 * get an item at the specified location
	 * @param Coordinate 
	 * @return 
	 */
	virtual FGuid GetItemAtLocation(const CoordinateType& Coordinate) const = 0;

	/**
	 * finds the item's location in the spatial layout
	 * @param Item 
	 * @return 
	 */
	virtual bool LocateItem(const FGuid& Id, CoordinateType& OutLocation) const = 0;
	
	/**
	 * whether space in this spatial layout is limited
	 * @return 
	 */
	virtual bool IsFinite() const = 0;

	/**
	 * check if the new item placements results in conflicts
	 * 
	 * @param NewPlacement the item to place
	 * @param Location where to place it
	 * @param OutConflicts an array of conflicting items
	 * @return true if there are any conflicts
	 */
	virtual bool CheckConflicts(const UInventoryItemBase* NewPlacement,
	                            const CoordinateType& Location,
	                            TArray<FGuid>& OutConflicts) const = 0;

	/**
	 * try to find a location to place this item, accounting for stacking possibilities
	 * @param Item 
	 * @param OutLocation location to place the item, if any
	 * @return whether a suitable location has been found
	 */
	virtual bool FindNextAvailableLocation(UInventoryItemBase* Item, CoordinateType& OutLocation) const = 0;

	/**
	 * whether the item can be legally placed at this location
	 * note that this only relates to spatial properties, conflicting items are resolved in 'CheckConflicts'
	 * @param Item 
	 * @param Coordinate 
	 * @return 
	 */
	virtual bool IsValidPlacement(const UInventoryItemBase* Item, const CoordinateType& Coordinate) const = 0;

	/**
	 * removes an item from the layout
	 * @param Id id of the item to remove 
	 * @return true if anything has been removed
	 */
	virtual bool Remove(const FGuid& Id) = 0;

	/**
	 * whether the two items can be safely swapped in the spatial layout without checking placement and spatial constraints
	 * this usually implies that the two items have the exact same spatial dimensions
	 * @param A 
	 * @param B 
	 * @return 
	 */
	virtual bool CanSafelySwap(const UInventoryItemBase* A, const UInventoryItemBase* B) PURE_VIRTUAL(TSpatialLayout, return false;);
	
	virtual ~TSpatialLayout() = default;
};

/**
 * a coordinate type-agnostic layout that works with the instanced structs
 *
 * instanced struct holds the actual coordinate and its value type is resolved dynamically
 */
class ISpatialLayout : public TSpatialLayout<FSpatialLocation>
{
public:
	/**
	 * initialize the layout from an array of stored inventory items
	 *
	 * note: layouts are neither replicated nor serialized. they are reconstructed from the replicated array of
	 * stored inventory items which maintain their spatial locations
	 */
	virtual void Initialize(const TArray<UInventoryItemBase*>& Items) = 0;
};

/**
 * a proxy around the spatial layout that accepts coordinates as FSpatialLocation (hence type erasure),
 * converts them to the concrete coordinate type and passes them to the inner layout
 *
 * example usage:
 *
 * class FGridLayout : public TSpatialLayoutTypeErasureProxy<FGridLocation>
 * 
 * @tparam T underlying coordinate type
 */
template<typename T>
class TSpatialLayoutTypeErasureProxy : public ISpatialLayout
{
	TSharedRef<TSpatialLayout<T>> Inner;
	
public:

	explicit TSpatialLayoutTypeErasureProxy(const TSharedRef<TSpatialLayout<T>>& Inner) : Inner(Inner)
	{
	}
	
	virtual bool IsValidCoordinate(const FSpatialLocation& Coordinate) const override
	{
		check(Coordinate.IsType<T>());
		return Inner->IsValidCoordinate(Coordinate.Get<T>());
	}

	virtual bool IsFree(const FSpatialLocation& Coordinate) const override
	{
		check(Coordinate.IsType<T>());
		return Inner->IsFree(Coordinate.Get<T>());
	}
	
	virtual FGuid GetItemAtLocation(const FSpatialLocation& Coordinate) const override
	{
		check(Coordinate.IsType<T>());
		return Inner->GetItemAtLocation(Coordinate.Get<T>());
	}
	
	virtual bool LocateItem(const FGuid& Id, FSpatialLocation& OutLocation) const override
	{
		if (T OutInnerLocation; Inner->LocateItem(Id, OutInnerLocation))
		{
			OutLocation = FSpatialLocation::Make(OutInnerLocation);
			return true;
		}
		
		OutLocation = FSpatialLocation();
		return false;
	}

	virtual void Update(const UInventoryItemBase* ItemTemplate, const FGuid& Id, const FSpatialLocation& Location) override
	{
		check(Location.IsType<T>());
		return Inner->Update(ItemTemplate, Id, Location.Get<T>());
	}

	virtual bool CheckConflicts(const UInventoryItemBase* NewPlacement,
		const FSpatialLocation& Location,
		TArray<FGuid>& OutConflicts) const override
	{
		check(Location.IsType<T>());
		return Inner->CheckConflicts(NewPlacement, Location.Get<T>(), OutConflicts);
	}

	virtual bool FindNextAvailableLocation(UInventoryItemBase* Item, FSpatialLocation& OutLocation) const override
	{
		T OutUnderlyingLoc;
		if (!Inner->FindNextAvailableLocation(Item, OutUnderlyingLoc))
		{
			OutLocation = FSpatialLocation();
			return false;
		}

		OutLocation = FSpatialLocation::Make<T>(OutUnderlyingLoc);
		return true;
	}

	virtual bool IsValidPlacement(const UInventoryItemBase* Item, const FSpatialLocation& Location) const override
	{
		check(Location.IsType<T>());
		return Inner->IsValidPlacement(Item, Location.Get<T>());
	}

	virtual bool Remove(const FGuid& Id) override
	{
		return Inner->Remove(Id);
	}
	
	virtual bool IsFinite() const override
	{
		return Inner->IsFinite();
	}
	
	virtual bool CanSafelySwap(const UInventoryItemBase* A, const UInventoryItemBase* B) override
	{
		return Inner->CanSafelySwap(A, B);
	}
};

/**
 * a base struct for spatial parameters (such as rows and columns of a grid etc.)
 */
USTRUCT()
struct FSpatialParameters
{
	GENERATED_BODY()
	
	FInstancedStruct GetInstanced() const
	{
		return FInstancedStruct::Make(*this);
	}
	
	template<typename T>
	static T FromInstanced(const FInstancedStruct& InInstanced)
	{
		checkf(InInstanced.GetPtr<T>() != nullptr, TEXT("Incompatible FSpatialParameters type"));
		return InInstanced.Get<T>();
	}
};

/**
 * a spatial layout type base class
 *
 * a spatial layout definition is responsible for defining the spatial layout properties and creating spatial layout
 * instances. See the grid layout definition as an example
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced)
class INVENTORYSYSTEM_API USpatialLayoutFactory : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * construct a default spatial layout instance
	 * @return 
	 */
	virtual TUniquePtr<ISpatialLayout> MakeLayoutInstance() const PURE_VIRTUAL(USpatialLayout, return nullptr;)

	/**
	 * whether this spatial location has a type compatible with the spatial layout
	 * @param TargetLocation 
	 * @return 
	 */
	virtual bool IsValidLocationType(const FSpatialLocation& TargetLocation) const PURE_VIRTUAL(USpatialLayout, return false;);

	/**
	 * construct a layout with given properties. since the layout type is unknown yet, the properties are an instanced struct
	 * @param Properties 
	 * @return 
	 */
	virtual TUniquePtr<ISpatialLayout> MakeLayoutInstance(const FInstancedStruct& Properties)
	const PURE_VIRTUAL(USpatialLayout, return nullptr;);
};
