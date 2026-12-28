#include "InventorySystemEd.h"

#include "InventoryItemBase.h"
#include "InventoryItemBlueprint.h"
#include "ItemThumbnailRenderer.h"
#include "KismetCompilerModule.h"
#include "ThumbnailRendering/ThumbnailManager.h"

#define LOCTEXT_NAMESPACE "FInventorySystemEdModule"

void FInventorySystemEdModule::AddRendererMixin(const TSubclassOf<UItemThumbnailRendererMixin>& MixinClass)
{
    if (!UItemThumbnailRenderer::Mixins.ContainsByPredicate([&MixinClass](const TStrongObjectPtr<UItemThumbnailRendererMixin>& Mixin)
    {
        return Mixin->GetClass() == MixinClass;
    }))
    {
        UItemThumbnailRendererMixin* Mixin = NewObject<UItemThumbnailRendererMixin>(GetTransientPackage(), MixinClass);
		
        UItemThumbnailRenderer::Mixins.Add(TStrongObjectPtr(Mixin));
    }
}

void FInventorySystemEdModule::RemoveRendererMixin(const TSubclassOf<UItemThumbnailRendererMixin>& MixinClass)
{
    if (const auto Idx = UItemThumbnailRenderer::Mixins.IndexOfByPredicate([&MixinClass](const TStrongObjectPtr<UItemThumbnailRendererMixin>& Mixin)
    {
        return Mixin->GetClass() == MixinClass;
    }))
    {
        UItemThumbnailRenderer::Mixins.RemoveAt(Idx);
    }
}

void FInventorySystemEdModule::StartupModule()
{
    UThumbnailManager::Get().RegisterCustomRenderer(UInventoryItemBlueprint::StaticClass(), UItemThumbnailRenderer::StaticClass());

    IKismetCompilerInterface& BlueprintCompilerInterface =
        FModuleManager::LoadModuleChecked<IKismetCompilerInterface>("KismetCompiler");
    
    BlueprintCompilerInterface.OverrideBPTypeForClass(UInventoryItemBase::StaticClass(), 
        UInventoryItemBlueprint::StaticClass());
}

void FInventorySystemEdModule::ShutdownModule()
{
    // UThumbnailManager::Get().UnregisterCustomRenderer(UInventoryItemBase::StaticClass());
}

#undef LOCTEXT_NAMESPACE
    
IMPLEMENT_MODULE(FInventorySystemEdModule, InventorySystemEd)