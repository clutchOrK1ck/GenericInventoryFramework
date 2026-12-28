#include "GridInventoryEd.h"

#include "GridItemThumbnailRendererMixin.h"
#include "InventorySystemEd.h"

#define LOCTEXT_NAMESPACE "FGridInventoryEdModule"

void FGridInventoryEdModule::StartupModule()
{
	FInventorySystemEdModule& InventorySystemEdModule = 
		FModuleManager::LoadModuleChecked<FInventorySystemEdModule>("InventorySystemEd");
	
	InventorySystemEdModule.AddRendererMixin(UGridItemThumbnailRendererMixin::StaticClass());
}

void FGridInventoryEdModule::ShutdownModule()
{
    
}

#undef LOCTEXT_NAMESPACE
    
IMPLEMENT_MODULE(FGridInventoryEdModule, GridInventoryEd)
