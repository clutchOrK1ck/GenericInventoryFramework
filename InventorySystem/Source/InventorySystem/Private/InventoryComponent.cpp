// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryComponent.h"

#include "InventoryItemDatabase.h"
#include "SpatialLayoutFactory.h"
#include "Serialization.h"

void FFastReplicatedItemsArray::UpdateLocationAndStorage(const FInventoryItem& Item,
	const FSpatialLocation& NewLocation, const UStorage* NewStorage)
{
	check(Items.Contains(Item));
		
	if (const int32 Idx = Items.Find(Item); Idx != INDEX_NONE)
	{
		Items[Idx].Location = NewLocation;

		if (NewStorage->GetContainerId().IsValid())
		{
			Items[Idx].ContainingItemId = NewStorage->GetContainerId();
		} else
		{
			Items[Idx].ContainingItemId = FGuid();
		}

		MarkItemDirty(Items[Idx]);
	}
}

void FFastReplicatedItemsArray::UpdateQuantity(const FInventoryItem& Item, const int32 NewQuantity)
{
	const int32 Idx = Items.Find(Item);
	
	check(Idx != INDEX_NONE);
	
	Items[Idx].Quantity = NewQuantity;
	MarkItemDirty(Items[Idx]);
}

void FFastReplicatedItemsArray::PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
{
	// when items are added, we want to notify their respective storages on clients
	for (const int32 Idx : AddedIndices)
	{
		const FInventoryItem& AddedItem = Items[Idx];
		
		InventoryComponent->GetOwningStorage(AddedItem)->NotifyAdded(AddedItem);
		InventoryComponent->OnItemsAdded.Broadcast(FInventoryItemHandle{AddedItem.GetId(), AddedItem.GetOwningInventory()}, AddedItem.Num()); // TODO
	}
}

void FFastReplicatedItemsArray::PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize)
{
	// when item are removed, we want to notify their respective storages on clients
	for (const int32 Idx : RemovedIndices)
	{
		const FInventoryItem& ToBeRemoved = Items[Idx];
		
		InventoryComponent->GetOwningStorage(ToBeRemoved)->NotifyRemoved(ToBeRemoved);
		InventoryComponent->OnItemRemoved.Broadcast(*ToBeRemoved, ToBeRemoved.Num(), true);
	}
}

void FFastReplicatedItemsArray::PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize)
{
	// we cannot know what exactly has changed, so we assume location did change
	for (const int32 Idx : ChangedIndices)
	{
		const FInventoryItem& Changed = Items[Idx];
		
		// TODO it could be actually that it was moved to another storage in which case the below will break down
		InventoryComponent->GetOwningStorage(Changed)->NotifyRemoved(Changed);
		InventoryComponent->GetOwningStorage(Changed)->NotifyAdded(Changed);
	}
}

UWorld* UItemDropImpl::GetWorld() const
{
	if (IsTemplate() || !GetOuter())
	{
		return nullptr;
	}
	
	// returns the world of its owning inventory
	return GetOuter()->GetWorld();
}

bool UInventoryComponent::CanSafelyPlaceItem(const FInventoryItem& Item,
                                             const UStorage* TargetStorage,
                                             const FSpatialLocation& TargetLocation,
                                             EInventoryErrorCode& OutError) const
{
	check(TargetStorage->GetOwningInventory() == this);

	if (!TargetStorage->GetStorageType()->IsItemAllowed(*Item))
	{
		OutError = EInventoryErrorCode::IncompatibleWithStorage;
		return false;
	}
	
	if (const auto StorageType_ = TargetStorage->GetStorageType(); StorageType_->HasSpatialLayout())
	{
		check(TargetLocation.IsValid() && StorageType_->GetLayoutFactory()->IsValidLocationType(TargetLocation));

		if (!TargetStorage->GetSpatialLayout()->IsValidPlacement(*Item, TargetLocation))
		{
			OutError = EInventoryErrorCode::InvalidOperation;
			return false;
		}

		if (TArray<FGuid> PlacementConflicts;
			TargetStorage->GetSpatialLayout()->CheckConflicts(*Item, TargetLocation, PlacementConflicts))
		{
			// this could happen, for example, if we move a 2x3 grid item one cell down
			if (PlacementConflicts.Num() == 1 && PlacementConflicts[0] == Item.GetId())
			{
				
			} else
			{
				OutError = EInventoryErrorCode::Occupied;
				return false;
			}
		}
	}

	return true;
}

bool UInventoryComponent::InternalMoveToInventoryComponent(const FInventoryItem& ItemToMove,
	UInventoryComponent* TargetComponent, UStorage* TargetStorage, const FSpatialLocation& TargetLocation,
	EInventoryErrorCode& OutError)
{
	// before removing the item from this component, we need to check if the target is valid
	if (!TargetComponent->CanSafelyPlaceItem(ItemToMove, TargetStorage, TargetLocation, OutError))
	{
		return false;
	}

	// add to the target inventory
	TargetComponent->InternalAddItem(ItemToMove, TargetStorage, TargetLocation);
	this->Remove(ItemToMove);

	return true;
}

UStorage* UInventoryComponent::GetOrCreateStorage()
{
	if (Storage == nullptr)
	{
		Storage = NewObject<UStorage>(this, UStorage::StaticClass());
		Storage->Initialize(this);
	} else if (!Storage->IsInitialized())
	{
		Storage->Initialize(this);
	}

	return Storage;
}

UStorage* UInventoryComponent::GetInternalStorage(const FInventoryItem& InventoryItem)
{
	check(FindItem(InventoryItem.GetId())); // ensure we contain this item
	
	if (!InventoryItem->IsContainer())
	{
		return nullptr;
	}
	
	if (ContainerStorage.Contains(InventoryItem.GetId()))
	{
		return ContainerStorage[InventoryItem.GetId()];
	}
	
	UStorage* InternalStorage = NewObject<UStorage>(this, UStorage::StaticClass());
	InternalStorage->Initialize(this, InventoryItem);
	ContainerStorage.Add(InventoryItem.GetId(), InternalStorage);
	
	return InternalStorage;
}

UStorage* UInventoryComponent::GetOwningStorage(const FInventoryItem& InventoryItem)
{
	check(FindItem(InventoryItem.GetId())); // make sure we contain this item
	
	if (!InventoryItem.GetContainingItemId().IsValid())
	{
		return this->GetOrCreateStorage();
	}
	
	const auto Container = FindItem(InventoryItem.GetContainingItemId());
	return GetInternalStorage(*Container);
}

// Sets default values for this component's properties
UInventoryComponent::UInventoryComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}

void UInventoryComponent::PopulateStorage(UStorage* InStorage) const
{
	check(InStorage->GetOwningInventory() == this); // should not attempt populating other components' storage
	
	if (const FGuid& ContainerId = InStorage->GetContainerId(); ContainerId.IsValid())
	{
		for (const auto& Item : FastReplItemArray.Items)
		{
			if (Item.GetContainingItemId() == ContainerId)
			{
				InStorage->NotifyAdded(Item);
			}
		}
	} else
	{
		for (const auto& Item : FastReplItemArray.Items)
		{
			if (!Item.GetContainingItemId().IsValid())
			{
				InStorage->NotifyAdded(Item);
			}
		}
	}
}

void UInventoryComponent::BindWidget(UInventoryWidgetBase* Widget, UStorage* TargetStorage) const
{
	check(TargetStorage->GetOwningInventory() == this);
	
	TargetStorage->OnStackAdded.AddDynamic(Widget, &UInventoryWidgetBase::OnStackAdded);
	TargetStorage->OnStackRemoved.AddDynamic(Widget, &UInventoryWidgetBase::OnStackRemoved);
	TargetStorage->OnStackMoved.AddDynamic(Widget, &UInventoryWidgetBase::OnStackMoved);
}

void UInventoryComponent::InternalSetQuantity(const FInventoryItem& Item, const int32 NewQuantity)
{
	const int32 Delta = NewQuantity - Item.Num();
	
	// let listeners jump in just before the item is removed
	if (Delta < 0 && bBroadcastGameplayEvents)
	{
		OnItemRemoved.Broadcast(*Item, FMath::Abs(Delta), FMath::Abs(Delta) == Item.Num());
	}
	
	if (NewQuantity == 0)
	{
		GetOwningStorage(Item)->NotifyRemoved(Item);
		FastReplItemArray.Remove(Item);
	} else
	{
		FastReplItemArray.UpdateQuantity(Item, NewQuantity);
	}
	
	if (Delta > 0 && bBroadcastGameplayEvents)
	{
		OnItemsAdded.Broadcast(FInventoryItemHandle{Item.GetId(), Item.GetOwningInventory()}, Delta);
	}
}

FInventoryItem& UInventoryComponent::InternalCreateItem(UInventoryItemBase* Instance, int Num, const FSpatialLocation& Location, UStorage* TargetStorage)
{
	const auto Idx = FastReplItemArray.Add(FInventoryItem(this, Instance, Num, Location));
	FInventoryItem& AddedItem = FastReplItemArray.Items[Idx];
	
	TargetStorage->NotifyAdded(AddedItem);
	
	if (bBroadcastGameplayEvents)
	{
		OnItemsAdded.Broadcast(FInventoryItemHandle{AddedItem.GetId(), AddedItem.GetOwningInventory()}, AddedItem.Num());
	}
	
	return AddedItem;
}

FInventoryItem& UInventoryComponent::InternalAddItem(const FInventoryItem& Item, UStorage* InStorage, const FSpatialLocation& NewLocation)
{
	FInventoryItem NewItemCopy = Item;
	
	NewItemCopy.Inventory = this;
	NewItemCopy.Location = NewLocation;
	NewItemCopy.ContainingItemId = FGuid(); // TODO container-stored items
	
	const auto Idx = FastReplItemArray.Add(NewItemCopy);
	FInventoryItem& AddedItem = FastReplItemArray.Items[Idx];
	
	InStorage->NotifyAdded(AddedItem);
	
	if (bBroadcastGameplayEvents)
	{
		OnItemsAdded.Broadcast(FInventoryItemHandle{AddedItem.GetId(), AddedItem.GetOwningInventory()}, AddedItem.Num());
	}
	
	return AddedItem;
}

bool UInventoryComponent::Remove(const FInventoryItem& ItemToRemove)
{
	EInventoryErrorCode OutError; // no error should ever happen in this case so we simply swallow it
	return UpdateQuantity(ItemToRemove, -ItemToRemove.Num(), OutError);
}

FDynamicAttributes& UInventoryComponent::GetMutableAttributes(const FInventoryItem& Item)
{
	auto* Existing = FindItem(Item.GetId());
	check(Existing);
	
	FastReplItemArray.MarkItemDirty(*Existing);
	return Existing->DynamicAttributes;
}

const FDynamicAttributes& UInventoryComponent::GetAttributes(const FInventoryItem& Item) const
{
	const auto* Existing = FindItem(Item.GetId());
	check(Existing);
	return Existing->DynamicAttributes;
}

bool UInventoryComponent::LoadItemFromSaveData(const FInventoryItemSaveData& ItemSaveData)
{
	if (!ItemSaveData.ItemId.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("Encountered an item save data with an invalid Id, cannot proceed"));
		return false;
	}

	if (!ItemSaveData.ItemClassId.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("Encountered an item save data with an invalid class name, cannot proceed"));
		return false;
	}
	
	UInventoryItemDatabase* ItemDb = GetWorld()->GetSubsystem<UInventoryItemDatabase>();
	
	if (const auto ItemClass = ItemDb->FindItemClass(ItemSaveData.ItemClassId))
	{
		UInventoryItemBase* ItemTemplate = ItemDb->GetOrCreateStaticTemplate(*ItemClass);

		FastReplItemArray.Add(
			FInventoryItem(this,
			               ItemSaveData.ItemId,
			               ItemTemplate,
			               ItemSaveData.Quantity,
			               ItemSaveData.ParentContainerId,
			               ItemSaveData.Location,
			               ItemSaveData.DynamicAttributes,
			               ItemSaveData.SpatialProperties),
			false
		);
	} else
	{
		UE_LOG(LogTemp, Error, TEXT("Could not find item class with id = '%s', could be that it got renamed"),
			*ItemSaveData.ItemClassId.ToString());
		return false;
	}

	return true;
}

bool UInventoryComponent::LoadFromSaveData(const FInventorySaveData& SaveData, bool bMerciful)
{
	for (const FInventoryItemSaveData& ItemSaveData : SaveData.Items)
	{
		if (!LoadItemFromSaveData(ItemSaveData) && !bMerciful)
		{
			return false;
		}
	}
	
	if (GetStorageType()->HasSpatialLayout())
	{
		SpatialProperties = SaveData.SpatialProperties;
	}

	FastReplItemArray.MarkArrayDirty();

	return true;
}

FInventorySaveData UInventoryComponent::MakeSaveData() const
{
	FInventorySaveData SaveData;
	
	if (this->GetStorageType()->HasSpatialLayout())
	{
		SaveData.SpatialProperties = this->SpatialProperties;
	}
	
	for (const auto& It : FastReplItemArray.Items)
	{
		SaveData.Items.Add(FInventoryItemSaveData::Create(It));
	}
	
	return SaveData;
}

// Called when the game starts
void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


void UInventoryComponent::InternalSetLocationAndStorage(const FInventoryItem& Item, UStorage* TargetStorage,
	const FSpatialLocation& SpatialLocation, bool bBroadcast)
{
	check(FastReplItemArray.Items.Contains(Item));
	check(TargetStorage && TargetStorage->GetOwningInventory() == this);
	
	UStorage* PreviousStorage = GetOwningStorage(Item);
	const FSpatialLocation PreviousLocation = Item.GetLocation();
	
	FastReplItemArray.UpdateLocationAndStorage(Item, SpatialLocation, TargetStorage);
	
	// broadcasting is done on the copy of the updated item
	const FInventoryItem UpdatedItem = *FindItem(Item.GetId());
	
	if (TargetStorage == PreviousStorage)
	{
		TargetStorage->NotifyMoved(Item, PreviousLocation, SpatialLocation);
	} else
	{
		PreviousStorage->NotifyRemoved(Item);
		TargetStorage->NotifyAdded(UpdatedItem); // TODO this is on server though - what will happen on clients?
	}
}

// Called every frame
void UInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                        FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

FInventoryItem* UInventoryComponent::FindItem(const FGuid& Id)
{
	return FastReplItemArray.Items.FindByPredicate([&Id](const FInventoryItem& Item)
	{
		return Item.Id == Id;
	});
}

const FInventoryItem* UInventoryComponent::FindItem(const FGuid& Id) const
{
	return FastReplItemArray.Items.FindByPredicate([&Id](const FInventoryItem& Item)
	{
		return Item.Id == Id;
	});
}

void UInventoryComponent::GetItems(TArray<FInventoryItem>& OutItems) const
{
	for (const auto& Item : FastReplItemArray.Items)
	{
		OutItems.Add(Item);
	}
}

void UInventoryComponent::GetItems2(TArray<FInventoryItemHandle>& Items) const
{
	Items.Reserve(Items.Num() + FastReplItemArray.Items.Num());
	for (const FInventoryItem& Item : FastReplItemArray.Items)
	{
		FInventoryItemHandle& Handle = Items.AddDefaulted_GetRef();
		Handle.Id = Item.GetId();
		Handle.Inventory = Item.GetOwningInventory();
	}
}

FInventoryItemHandle UInventoryComponent::FindById(const FGuid& Id, bool& Success) const
{
	const FInventoryItem* Item = FindItem(Id);
	
	if (!Item)
	{
		Success = false;
		return FInventoryItemHandle();
	}
	
	Success = true;
	return FInventoryItemHandle(Item->GetId(), Item->GetOwningInventory());
}

bool UInventoryComponent::UpdateQuantity(const FInventoryItem& Item, int32 Delta, EInventoryErrorCode& OutErrorCode)
{
	if (!FastReplItemArray.Items.Contains(Item))
	{
		OutErrorCode = EInventoryErrorCode::InvalidOperation;
		return false;
	}

	const int32 QuantityAfterChange = Item.Num() + Delta;
	
	if (QuantityAfterChange < 0 || QuantityAfterChange > Item->GetMaxStackNum())
	{
		OutErrorCode = EInventoryErrorCode::InvalidStackSize;
		return false;
	}
	
	// let the inventory check if it agrees to adding N items
	FText ErrorText; // TODO at the moment we simply swallow this but should find a way to return it to the caller
	if (Delta > 0 && !CanAddN(Item->GetClass()->GetDefaultObject<UInventoryItemBase>(), Delta, ErrorText))
	{
		return false;
	}
	
	InternalSetQuantity(Item, QuantityAfterChange);
	return true;
}

bool UInventoryComponent::Create(const TSubclassOf<UInventoryItemBase>& ItemClass, int32 Num, 
                                 FInventoryItem& OutItem, EInventoryErrorCode& OutErrorCode,
                                 const FSpatialLocation& SpatialLocation, UStorage* InStorage)
{
	UInventoryItemBase* ItemTemplate = 
		GetWorld()->GetSubsystem<UInventoryItemDatabase>()->GetOrCreateStaticTemplate(ItemClass);
	
	checkf(ItemTemplate, TEXT("Attempting to create an item of an unknown item class"));
	
	if (Num < 1 || Num > ItemTemplate->GetMaxStackNum())
	{
		UE_LOG(LogTemp, Error, TEXT("Attempting to create a storage item with an invalid stack size"));
		OutErrorCode = EInventoryErrorCode::InvalidStackSize;
		return false;
	}

	if (InStorage == nullptr)
	{
		InStorage = this->Storage;
	}
	
	FText OutError; // TODO currently swallowing
	if (!CanAddN(ItemTemplate, Num, OutError))
	{
		return false;
	}

	if (!CanSafelyPlaceItem(FInventoryItem(this, ItemTemplate, Num, SpatialLocation), InStorage, SpatialLocation, OutErrorCode))
	{
		return false;
	}
	
	OutItem = InternalCreateItem(ItemTemplate, Num, SpatialLocation, InStorage);
	return true;
}

bool UInventoryComponent::Move(const FInventoryItem& Item, UStorage* TargetStorage, const FSpatialLocation& TargetLocation,
	EInventoryErrorCode& OutErrorCode)
{
	if (!(Item.IsValid() && FastReplItemArray.Items.Contains(Item)))
	{
		OutErrorCode = EInventoryErrorCode::InvalidOperation;
		return false;
	}

	if (TargetStorage && TargetStorage->GetOwningInventory() != this)
	{
		return InternalMoveToInventoryComponent(
			Item, TargetStorage->GetOwningInventory(), TargetStorage, TargetLocation, OutErrorCode);
	}

	if (TargetStorage == nullptr)
	{
		TargetStorage = this->Storage;
	}

	if (!CanSafelyPlaceItem(Item, TargetStorage, TargetLocation, OutErrorCode))
	{
		return false;
	}
	
	InternalSetLocationAndStorage(Item, TargetStorage, TargetLocation);
	return true;
}

bool UInventoryComponent::Swap(const FInventoryItem& A, const FInventoryItem& B, EInventoryErrorCode& OutErrorCode)
{
	if (!(FastReplItemArray.Items.Contains(A) && FastReplItemArray.Items.Contains(B)))
	{
		OutErrorCode = EInventoryErrorCode::InvalidOperation;
		return false;
	}
	
	const UStorage* Storage_ = GetOwningStorage(A);
	
	if (Storage_ != GetOwningStorage(B))
	{
		OutErrorCode = EInventoryErrorCode::InvalidOperation;
		return false;
	}
	
	if (!Storage_->GetStorageType()->HasSpatialLayout())
	{
		OutErrorCode = EInventoryErrorCode::InvalidOperation;
		return false;
	}
	
	// since this storage and inventory already contains these items, 
	// we only need to check that they may be swapped spatially
	
	if (Storage->GetSpatialLayout()->CanSafelySwap(*A, *B))
	{
		const FSpatialLocation ALocation = A.GetLocation();
		InternalSetLocationAndStorage(A, Storage, B.GetLocation());
		InternalSetLocationAndStorage(B, Storage, ALocation);
		
		return true;
	}
	
	return false;
}

AController* UInventoryComponent::GetOwningController() const
{
	if (AController* Controller = Cast<AController>(GetOwner()))
	{
		return Controller;
	}

	if (GetOwner()->GetOwner())
	{
		return Cast<AController>(GetOwner()->GetOwner());
	}

	return nullptr;
}

FGuid UInventoryComponent::GetGUID() const
{
	return FGuid::NewGuid(); // TODO of course, this can be authored in editor, so this won't strictly work
}

UItemDropImpl* UInventoryComponent::GetOrCreateDropImpl()
{
	if (DropImplObject == nullptr)
	{
		DropImplObject = NewObject<UItemDropImpl>(this, DropImplClass.Get());
	}
	
	return DropImplObject;
}

TFunction<void(AActor*)> UInventoryComponent::FindDropImplementation(bool& Success)
{
	switch (DropItemImplementation)
	{
	case EItemDropImplementation::ItemDropperInterface:
		if (this->Implements<UItemDropper>())
		{
			Success = true;
			return [this](AActor* Actor)
			{
				return IItemDropper::Execute_Drop(this, Actor);
			};
		}
		
		if (this->GetOwner()->Implements<UItemDropper>())
		{
			Success = true;
			return [this](AActor* Actor)
			{
				return IItemDropper::Execute_Drop(GetOwner(), Actor);
			};
		}
		
		break;
	case EItemDropImplementation::DropImpl:
		if (IsValid(DropImplClass.Get()))
		{
			Success = true;
			return [this](AActor* Actor)
			{
				return GetOrCreateDropImpl()->Drop(Actor, this);
			};
		}
		
		break;
	default:
		break;
	}
	
	Success = false;
	return [](AActor* Actor) {};
}

bool UInventoryComponent::Drop(const FInventoryItemHandle& Item, const int Num, EInventoryErrorCode& ErrorCode)
{
	if (!this->GetOwner()->HasAuthority())
	{
		UE_LOG(LogTemp, Error, TEXT("Items should only be dropped on server"));
		ErrorCode = EInventoryErrorCode::InvalidOperation;
		return false;
	}
	
	if (!bCanDropItems || Item.Inventory.Get() != this)
	{
		UE_LOG(LogTemp, Error, TEXT("This inventory cannot drop items or the item to be dropped does not belong to the inventory"));
		ErrorCode = EInventoryErrorCode::InvalidOperation;
		return false;
	}
	
	bool bFoundDropImpl;
	const auto DropImpl = FindDropImplementation(bFoundDropImpl);
	
	if (!bFoundDropImpl)
	{
		UE_LOG(LogTemp, Error, TEXT("Could not find item drop implementation"));
		ErrorCode = EInventoryErrorCode::InvalidOperation;
		return false;
	}
	
	if (const FInventoryItem* ExistingItem = Item.GetPtr())
	{
		UInventoryItemBase* const ItemTemplate = **ExistingItem;
		const int32 StackQuantity = ExistingItem->Num();
		
		// the item has a chance to refuse being dropped (quest items and the like)
		if (!ItemTemplate->CanBeDropped())
		{
			ErrorCode = EInventoryErrorCode::InvalidOperation; // TODO another error code?
			return false;
		}
		
		if (!ItemTemplate->Implements<UDroppableInventoryItem>())
		{
			UE_LOG(LogTemp, Error, TEXT("Item to drop does not implement the DroppableInventoryItem interface"));
			ErrorCode = EInventoryErrorCode::InvalidOperation;
			return false;
		}
		
		if (StackQuantity < Num) // cannot drop more items than stored in the inventory
		{
			ErrorCode = EInventoryErrorCode::InvalidOperation;
			return false;
		}
		
		const TSubclassOf<AActor> DropActorClass =
			IDroppableInventoryItem::Execute_GetDropActorClass(ItemTemplate, Item);
		if (DropActorClass.Get() == nullptr)
		{
			UE_LOG(LogTemp, Error, TEXT("Item to drop has returned a null AActor class"));
			ErrorCode = EInventoryErrorCode::InvalidOperation;
			return false;
		}
		
		// spawn the actor into the world
		
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		
		const FVector SpawnLocation = FVector::ZeroVector;
		const FRotator SpawnRotation = FRotator::ZeroRotator;
		
		AActor* DropActor = GetWorld()->SpawnActor(DropActorClass, &SpawnLocation, &SpawnRotation, SpawnParams);
		
		if (!DropActor)
		{
			UE_LOG(LogTemp, Error, TEXT("Could not spawn the item drop actor"));
			return false;
		}
		
		// TODO pick-ups are not yet implemented
		
		if (!Item.IsValid())
		{
			DropActor->Destroy();
			ErrorCode = EInventoryErrorCode::InvalidOperation;
			return false;
		}

		IDroppableInventoryItem::Execute_OnDropped(ItemTemplate, DropActor, Item, Num);

		// Drop hooks can run Blueprint code that changes the inventory array.
		const FInventoryItem* CurrentItem = Item.GetPtr();
		if (!CurrentItem)
		{
			DropActor->Destroy();
			ErrorCode = EInventoryErrorCode::InvalidOperation;
			return false;
		}
		if (!UpdateQuantity(*CurrentItem, -Num, ErrorCode))
		{
			DropActor->Destroy();
			return false;
		}
		
		// execute dropping gameplay logic (see the interface documentation)
		DropImpl(DropActor);
		return true;
	}
	
	ErrorCode = EInventoryErrorCode::InvalidOperation;
	return false;
}

bool UInventoryComponent::CanPlayerModify(const AController* RequestingPlayer) const
{
	return true;
}

UStorageType* UInventoryComponent::GetStorageType() const
{
	return StorageType.GetDefaultObject();
}

UStorageType* UInventoryComponent::GetStorageType_BP() const
{
	return StorageType.GetDefaultObject(); // TODO we are returning the default object to blueprints - can it backfire?
}

void UObjectInventory::OnUsersUpdated()
{
	bIsInUse = !Users.IsEmpty();
	NumUsers = Users.Num();
}

void UObjectInventory::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

void UObjectInventory::AddUser(const AController* User)
{
	if (GetOwner()->HasAuthority())
	{
		Users.Add(User);
		
		if (User->IsA<APlayerController>())
		{
			PlayerUsers.Add(User->PlayerState);
		}
		
		if (User->IsA<AAIController>())
		{
			CharacterUsers.Add(User->GetPawn());
		}
		
		OnUsersUpdated();
	}
}

void UObjectInventory::RemoveUser(const AController* User)
{
	if (GetOwner()->HasAuthority())
	{
		if (User->IsA<APlayerController>())
		{
			PlayerUsers.Remove(User->PlayerState);
		}
		
		if (User->IsA<AAIController>())
		{
			CharacterUsers.Remove(User->GetPawn());
		}
		
		Users.Remove(User);
		
		OnUsersUpdated();
	}
}

bool UCharacterInventory::CanPlayerModify(const AController* RequestingPlayer) const
{
	return RequestingPlayer == GetOwningPlayer();
}

void UInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

bool UInventoryComponent::CanAddN_Implementation(const UInventoryItemBase* ItemTemplate, int32 Num, FText& ErrorMessage) const
{
	return true;
}

