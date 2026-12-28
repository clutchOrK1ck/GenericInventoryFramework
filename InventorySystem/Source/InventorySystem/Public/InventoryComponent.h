// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "InventoryItemBase.h"
#include "InventoryWidgetBase.h"
#include "Storage.h"
#include "Components/ActorComponent.h"
#include "Serialization.h"
#include "InventoryComponent.generated.h"

/**
 * is a predefined set of inventory operations going to be a restrictive mechanic?
 *
 * to think of it, there are several common types:
 * - move items (within the inventory (?))
 * - add new items to the inventory
 * - move items from an inventory to another inventory
 * - drop items into the world
 */


class UStorage;

UENUM(BlueprintType)
enum class EInventoryErrorCode : uint8
{
	None,						// default value, no error
	InvalidOperation,			// miscellaneous invalid operations
	InvalidStackSize,			// operation will result in creating a stack of an invalid size
	IncompatibleWithStorage,	// cannot store items of this class in this storage
	RejectedByInventory,		// inventory rejected the operation. this will usually have something to do with inventory constraints like weight etc.
	Occupied,					// occurs when trying to put something to a spatial location that is occupied or the placement will otherwise result in overlaps with other items
	NoSpace,					// occurs when trying to add an item to inventory without a specified target location but no free space exists
};

USTRUCT()
struct FFastReplicatedItemsArray : public FFastArraySerializer
{
	GENERATED_BODY()
	
	UPROPERTY()
	TArray<FInventoryItem> Items;

	UPROPERTY()
	UInventoryComponent* InventoryComponent;

	FFastReplicatedItemsArray() : InventoryComponent(nullptr) {}

	explicit FFastReplicatedItemsArray(UInventoryComponent* Inventory) : InventoryComponent(Inventory) {}
	
	bool NetDeltaSerialize(FNetDeltaSerializeInfo& Params)
	{
		return FastArrayDeltaSerialize<
			FInventoryItem,
			FFastReplicatedItemsArray>(Items, Params, *this);
	}

	int Add(const FInventoryItem& Item, bool bMarkArrayDirty = true)
	{
		const auto Idx = Items.Add(Item);
		
		if (bMarkArrayDirty)
		{
			MarkArrayDirty();
		}
		
		return Idx;
	}

	void Remove(const FInventoryItem& Item)
	{
		Items.Remove(Item);
		MarkArrayDirty();
	}

	void UpdateLocationAndStorage(const FInventoryItem& Item, const FSpatialLocation& NewLocation, const UStorage* NewStorage);

	void UpdateQuantity(const FInventoryItem& Item, const int32 NewQuantity);

	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);

	void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);

	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
};

template<>
struct TStructOpsTypeTraits<FFastReplicatedItemsArray> : TStructOpsTypeTraitsBase2<FFastReplicatedItemsArray>
{
	enum
	{
		WithNetDeltaSerializer = true
	};
};

UCLASS(Config = Game, meta=(DisplayName = "Inventory System"))
class INVENTORYSYSTEM_API UInventorySystemSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	/**
	 * whether several players at once can access and edit object inventories
	 */
	UPROPERTY(EditAnywhere, Category = "Object inventory")
	bool bAllowMultiplePlayerAccessObjectInventories;

	/**
	 * a player or NPC must be explicitly added as the object inventory user in order to be able to modify it
	 */
	UPROPERTY(EditAnywhere, Category = "Object inventory")
	bool bPlayerMustBeUsingToModify;
};

UINTERFACE()
class UItemDropper : public UInterface
{
	GENERATED_BODY()
};

class IItemDropper
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintImplementableEvent)
	void Drop(AActor* DropActor);
};

/**
 * objects of this class implement dropping items
 */
UCLASS(Blueprintable)
class UItemDropImpl : public UObject
{
	GENERATED_BODY()

public:
	virtual UWorld* GetWorld() const override;
	
	UFUNCTION(BlueprintImplementableEvent, meta=(ForceAsFunction))
	void Drop(AActor* DropActor, UInventoryComponent* Inventory);
};

UENUM()
enum class EItemDropImplementation : uint8 {
	ItemDropperInterface UMETA(ToolTip = "Dropping will be performed by an object implementing the 'ItemDropper' interface. This interface can be implemented by the inventory itself (has priority) or by the actor owning the inventory"),
	DropImpl UMETA(ToolTip = "Supply an item drop implementation class")
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class INVENTORYSYSTEM_API UInventoryComponent : public UActorComponent, public IStorageOwner
{
	GENERATED_BODY()
	
	
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemsAdded, const FInventoryItemHandle&, Item, int32, NumAdded);

	/**
	 * notifies that items had been removed. Runs on both client and server.
	 *
	 * This can mean an entire stack had been removed or removing items only result in stack number diminished.
	 *
	 * You can use this event to show pop-ups, advance quests, or update inventory values (total weight and such)
	 *
	 * @param Template template of the item that had been removed
	 * @param NumRemoved number of items that had been removed
	 * @param bRemovedEntireStack whether an entire stack of items had been removed as a result
	 */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnItemRemoved,
		const UInventoryItemBase*, Template,
		int32, NumRemoved,
		bool, bRemovedEntireStack);
	
	/**
	 * all items within this inventory
	 *
	 * the inventory component acts as the single item register across any number of nested storages
	 * and performs ticking etc. on the items
	 */
	UPROPERTY(Replicated)
	FFastReplicatedItemsArray FastReplItemArray;
	
	/**
	 * this inventory's storage
	 *
	 * NOTE: this object is created at runtime using the replicated items and other persisted data
	 */
	UPROPERTY(BlueprintGetter = GetOrCreateStorage, meta=(AllowPrivateAccess))
	UStorage* Storage = nullptr;

	/**
	 * storage objects for storage owned by container items
	 */
	UPROPERTY()
	TMap<FGuid, TObjectPtr<UStorage>> ContainerStorage;

	/**
	 * spatial properties of this inventory's root storage, if it is spatial
	 */
	UPROPERTY()
	FInstancedStruct SpatialProperties;
	
	// TODO spatial properties probably need to be replicated and possess over corresponding callbacks
	
	/**
	 * whether we should broadcast gameplay events on item addition or removal
	 */
	bool bBroadcastGameplayEvents;
	
	/**
	 * checks whether adding the specified item to this inventory in the specified storage
	 * at the specified location is OK
	 *
	 * this will check if the storage type is compatible with the item and whether spatial location is valid
	 * and does not result in overlaps
	 * 
	 * @param Item 
	 * @param TargetStorage
	 * @param TargetLocation
	 * @param OutError 
	 * @return 
	 */
	bool CanSafelyPlaceItem(const FInventoryItem& Item,
	                        const UStorage* TargetStorage,
	                        const FSpatialLocation& TargetLocation,
	                        EInventoryErrorCode& OutError) const;

	bool InternalMoveToInventoryComponent(const FInventoryItem& ItemToMove,
		UInventoryComponent* TargetComponent,
		UStorage* TargetStorage,
		const FSpatialLocation& SpatialLocation,
		EInventoryErrorCode& OutError);
	
	void InternalSetQuantity(const FInventoryItem& Item, const int32 NewQuantity);

	FInventoryItem& InternalCreateItem(UInventoryItemBase* Instance, int Num, const FSpatialLocation& Location, UStorage* TargetStorage);
	
	// transfers another inventory's item to this inventory component
	FInventoryItem& InternalAddItem(const FInventoryItem& Item, UStorage* InStorage, const FSpatialLocation& NewLocation);

public:

	/**
	 * notifies that items had been added to the inventory. Fires on both client and server.
	 *
	 * This can mean items had been added to an existing stack or a completely new stack had been created as a result
	 *
	 * You can use this event to show pop-ups, advance quests, or update inventory values (total weight and such)
	 */
	UPROPERTY(BlueprintAssignable)
	FOnItemsAdded OnItemsAdded;

	UPROPERTY(BlueprintAssignable)
	FOnItemRemoved OnItemRemoved;
	
	UPROPERTY(EditAnywhere)
	TSubclassOf<UStorageType> StorageType;
	
	void SetBroadcastGameplayEvents(const bool BroadcastEvents)
	{
		bBroadcastGameplayEvents = BroadcastEvents;
	}
	
	UFUNCTION(BlueprintGetter)
	UStorage* GetOrCreateStorage();
	
	// returns the item's internal storage, if the item is a valid container
	UStorage* GetInternalStorage(const FInventoryItem& InventoryItem);
	
	// returns the items' owning storage, this is never null
	UStorage* GetOwningStorage(const FInventoryItem& InventoryItem);

	// Sets default values for this component's properties
	UInventoryComponent();

private:
	/**
	 * loads an item from save data (this will add the item to the replicated array and call inventory component addition callbacks)
	 * 
	 * @param ItemSaveData 
	 * @return 
	 */
	bool LoadItemFromSaveData(const FInventoryItemSaveData& ItemSaveData);
	
public:
	/**
	 * loads items from a save data
	 * @param SaveData
	 * @param bMerciful continue loading even if loading certain items had failed
	 * @return 
	 */
	bool LoadFromSaveData(const FInventorySaveData& SaveData, bool bMerciful = false);

	/**
	 * creates save data associated with this inventory component
	 * @return 
	 */
	FInventorySaveData MakeSaveData() const;
	
	/**
	 * populates the storage with items that belong there
	 * @param InStorage 
	 */
	void PopulateStorage(UStorage* InStorage) const;

	/**
	 * binds a widget to this inventory component's storage so it stays in sync with it
	 * 
	 * @param Widget the widget to bind
	 * @param TargetStorage the storage to bind the widget to
	 */
	UFUNCTION(BlueprintCallable)
	void BindWidget(UInventoryWidgetBase* Widget, UStorage* TargetStorage) const;

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	/**
	 * sets item's location and storage to new ones
	 * 
	 * NOTE: this does not check for correctness of placement or conflicts, so use this if you know what you are doing
	 * @param Item an item to set location for that MUST belong to this inventory
	 * @param TargetStorage target storage, is not allowed to be nullptr and MUST belong to this inventory
	 * @param SpatialLocation
	 * @param bBroadcast whether 'OnItemMoved' event should be broadcast
	 */
	void InternalSetLocationAndStorage(const FInventoryItem& Item,
	                                   UStorage* TargetStorage,
	                                   const FSpatialLocation& SpatialLocation,
	                                   bool bBroadcast = true);
	
public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * returns a pointer to the inventory item in the fast replication array
	 * @param Id 
	 * @return 
	 */
	FInventoryItem* FindItem(const FGuid& Id);
	const FInventoryItem* FindItem(const FGuid& Id) const;
	
	void GetItems(TArray<FInventoryItem>& OutItems) const;
	
	UFUNCTION(BlueprintPure)
	void GetItems2(TArray<FInventoryItemHandle>& Items) const;
	
	UFUNCTION(BlueprintPure)
	FInventoryItemHandle FindById(const FGuid& Id, bool& Success) const;
	
	/**
	 * changes the quantity of the storage item. this operation might fail if it results in an invalid stack size
	 * @param Item item whose quantity to increase
	 * @param Delta by how many to increase the quantity of this item, must not result in a negative number or a number > max stack size
	 * @param OutErrorCode contains the error code in case this operation fails
	 * @return
	 */
	bool UpdateQuantity(const FInventoryItem& Item, int32 Delta, EInventoryErrorCode& OutErrorCode);

	/**
	 * create N items of the given class
	 * 
	 * @param ItemClass 
	 * @param Num 
	 * @param OutItem
	 * @param OutErrorCode
	 * @param SpatialLocation 
	 * @param InStorage 
	 * @return 
	 */
	bool Create(const TSubclassOf<UInventoryItemBase>& ItemClass,
	            int32 Num,
	            FInventoryItem& OutItem,
	            EInventoryErrorCode& OutErrorCode,
	            const FSpatialLocation& SpatialLocation = FSpatialLocation(),
	            UStorage* InStorage = nullptr);
	
	/**
	 * moves an item to a storage and a spatial location (must be set to empty for non-spatial inventories)
	 * @param Item the inventory item to move
	 * @param TargetStorage storage to put the item to, this can belong to another inventory component. if set to nullptr, this will internally default to inventory component's root storage
	 * @param TargetLocation spatial location, can be set to an empty location for non-spatial inventories
	 * @return 
	 */
	bool Move(const FInventoryItem& Item,
	          UStorage* TargetStorage,
	          const FSpatialLocation& TargetLocation,
	          EInventoryErrorCode& OutErrorCode);

	/**
	 * swaps spatial locations of the two items, both of which must belong to this inventory AND the same storage
	 * 
	 * @param A 
	 * @param B 
	 * @param OutErrorCode 
	 * @return 
	 */
	bool Swap(const FInventoryItem& A,
	          const FInventoryItem& B,
	          EInventoryErrorCode& OutErrorCode);

	bool Remove(const FInventoryItem& ItemToRemove);

	
	// marks this item dirty for replication and returns its mutable dynamic attributes
	FDynamicAttributes& GetMutableAttributes(const FInventoryItem& Item);
	
	// returns the item's read-only dynamic attributes
	const FDynamicAttributes& GetAttributes(const FInventoryItem& Item) const;
	
	/**
	 * whether the inventory belongs to AI
	 */
	UFUNCTION(BlueprintPure)
	virtual bool IsAIInventory() const
	{
		return GetOwningAI() != nullptr;
	}

	/**
	 * whether this inventory should be logically treated as player's inventory
	 *
	 * or a pawn controlled by a player controller
	 */
	UFUNCTION(BlueprintPure)
	bool IsPlayerInventory() const
	{
		return GetOwningPlayer() != nullptr;
	}

	/**
	 * whether this inventory belongs to a game character
	 *
	 * default implementation returns true if the inventory exists on a controller or a pawn
	 * controlled by a controller
	 */
	UFUNCTION(BlueprintPure)
	bool IsCharacterInventory() const
	{
		return GetOwningController() != nullptr;
	}

	/**
	 * whether this inventory belongs to an object as opposed to characters
	 *
	 * default implementation returns true when the inventory is not a character inventory
	 */
	UFUNCTION(BlueprintPure)
	bool IsObjectInventory() const
	{
		return !IsCharacterInventory();
	}

	/**
	 * default implementation checks inventory owner first and then the owner's player controller if any
	 * @return player controller that owns this inventory or else nullptr
	 */
	UFUNCTION(BlueprintPure)
	virtual APlayerController* GetOwningPlayer() const
	{
		return Cast<APlayerController>(GetOwningController());
	}

	/**
	 * 
	 * @return owning ai controller or else nullptr
	 */
	UFUNCTION(BlueprintPure)
	virtual AAIController* GetOwningAI() const
	{
		return Cast<AAIController>(GetOwningController());
	}

	/**
	 * returns a controller associated with the inventory
	 * @return 
	 */
	UFUNCTION(BlueprintPure)
	virtual AController* GetOwningController() const;
	
	/**
	 * each inventory component must have the persistent identity (for save-game purposes and beyond)
	 * @return
	 */
	FGuid GetGUID() const;
	
	/**
	 * when set to true, this inventory can drop its items into world
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = ItemDrop)
	bool bCanDropItems = true;
	
	UPROPERTY(EditDefaultsOnly, 
		Category = ItemDrop, 
		DisplayName = Implementation, 
		meta=(EditCondition = bCanDropItems, EditConditionHides))
	EItemDropImplementation DropItemImplementation;

	/**
	 * a UItemDropImpl subclass
	 */
	UPROPERTY(EditDefaultsOnly, 
		Category = ItemDrop,
		meta=(
			EditCondition = "bCanDropItems && DropItemImplementation == EItemDropImplementation::DropImpl", 
			EditConditionHides))
	TSubclassOf<UItemDropImpl> DropImplClass;
	
private:
	UPROPERTY()
	UItemDropImpl* DropImplObject = nullptr;
	
	UItemDropImpl* GetOrCreateDropImpl(); // TODO creating a copy of drop impl per inventory?..
	
protected:
	TFunction<void(AActor*)> FindDropImplementation(bool& Success);
	
public:
	/**
	 * drops items into the world, must have a valid ItemDropper configured
	 * 
	 * this should only ever be called on the server
	 * @return 
	 */
	UFUNCTION(BlueprintCallable)
	bool Drop(const FInventoryItemHandle& Item, const int Num, EInventoryErrorCode& ErrorCode);
	
	/**
	 * implement this in child classes to let the inventory component decide whether it can accept N more items
	 * 
	 * in this function, you should check, for example, weight constraints or other game-specific logic
	 * 
	 * NOTE: spatial location and item class compatibility have already been checked for at this stage, so you shouldn't
	 * perform these checks
	 * @param ItemTemplate item template to check against
	 * @param Num number of this item that is going to be added and needs to be checked for
	 * @param ErrorMessage error message to be populated in case this operation is not possible
	 * @return 
	 */
	UFUNCTION(BlueprintNativeEvent)
	bool CanAddN(const UInventoryItemBase* ItemTemplate, int32 Num, FText& ErrorMessage) const;
	
	virtual bool CanPlayerModify(const AController* RequestingPlayer) const;
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	//~ begin StorageOwner Interface
	virtual UStorageType* GetStorageType() const override;
	//~

	/**
	 * returns the type of storage of this inventory component
	 * @return 
	 */
	UFUNCTION(BlueprintPure, Category = Inventory, DisplayName = "Get Storage Type")
	UStorageType* GetStorageType_BP() const;
};

/**
 * an inventory that belongs to players or NPCs
 */
UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class INVENTORYSYSTEM_API UCharacterInventory : public UInventoryComponent
{
	GENERATED_BODY()
	
public:
	virtual bool CanPlayerModify(const AController* RequestingPlayer) const override;
};

UENUM(BlueprintType)
enum class EMultipleUsersResolutionPolicy : uint8 
{
	UseProjectDefaults,
	Allow,
	Deny
};

/**
 * an inventory that belongs to world objects (chests etc.)
 */
UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class INVENTORYSYSTEM_API UObjectInventory : public UInventoryComponent
{
	GENERATED_BODY()

	/**
	 * an array of 'users', meaning AI or players who are currently using this inventory
	 *
	 * it is a game responsibility to implement the concrete logic and adding/removal of users.
	 * ServerOnly
	 */
	UPROPERTY()
	TArray<const AController*> Users;
	
	UPROPERTY(Replicated)
	bool bIsInUse;
	
	UPROPERTY(Replicated)
	TArray<APlayerState*> PlayerUsers;
	
	UPROPERTY(Replicated)
	TArray<APawn*> CharacterUsers;
	
	UPROPERTY(Replicated)
	int32 NumUsers;
	
	void OnUsersUpdated();

public:
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	/**
	 * whether players can put items into this object inventory or only take from it
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Replicated)
	bool bCanPlayersStoreItems;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Replicated)
	EMultipleUsersResolutionPolicy MultipleUsersPolicy = EMultipleUsersResolutionPolicy::UseProjectDefaults;
	
	/**
	 * add a user of this inventory, server-only
	 * @param User 
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory Component")
	void AddUser(const AController* User);

	/**
	 * remove a user of this inventory, server-only
	 * @param User 
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory Component")
	void RemoveUser(const AController* User);

	UFUNCTION(BlueprintPure, Category = "Inventory Component")
	bool IsCurrentlyInUse() const
	{
		return bIsInUse;
	}
	
	UFUNCTION(BlueprintPure, Category = "Inventory Component")
	int GetNumUsers() const
	{
		return NumUsers;
	}

	bool IsCurrentlyUsedBy(const AController* Controller) const
	{
		return Users.Contains(Controller);
	}
	
	UFUNCTION(BlueprintPure, Category = "Inventory Component")
	bool IsCurrentlyUsedByPlayer(const APlayerState* Player) const
	{
		return PlayerUsers.Contains(Player);
	}
	
	UFUNCTION(BlueprintPure, Category = "Inventory Component")
	bool IsCurrentlyUsedByAICharacter(const APawn* Character) const
	{
		return CharacterUsers.Contains(Character);
	}
	
	bool AllowsMultipleUsers() const
	{
		switch (MultipleUsersPolicy)
		{
		case EMultipleUsersResolutionPolicy::UseProjectDefaults:
			return GetDefault<UInventorySystemSettings>()->bAllowMultiplePlayerAccessObjectInventories;
		case EMultipleUsersResolutionPolicy::Allow:
			return true;
		case EMultipleUsersResolutionPolicy::Deny:
			return false;
		default:
			return false;
		}
	}
	
	virtual bool CanPlayerModify(const AController* RequestingPlayer) const override
	{
		return (!GetDefault<UInventorySystemSettings>()->bPlayerMustBeUsingToModify
				|| IsCurrentlyUsedBy(RequestingPlayer))
			&&
			(!bIsInUse || AllowsMultipleUsers());
	}
};