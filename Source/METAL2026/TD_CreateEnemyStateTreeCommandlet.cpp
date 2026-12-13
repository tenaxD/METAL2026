#include "TD_CreateEnemyStateTreeCommandlet.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/StateTreeAIComponentSchema.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"
#include "StateTree.h"
#include "StateTreeCompilerLog.h"
#include "StateTreeEditingSubsystem.h"
#include "StateTreeEditorData.h"
#include "StateTreeEditorModule.h"
#include "StateTreeEditorSchema.h"
#include "StateTreeState.h"
#include "TD_EnemyStateTreeTasks.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#endif

UTD_CreateEnemyStateTreeCommandlet::UTD_CreateEnemyStateTreeCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
}

int32 UTD_CreateEnemyStateTreeCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	const FString PackageName = TEXT("/Game/TowerDefense/AI/ST_TD_Enemy");
	if (FPackageName::DoesPackageExist(PackageName))
	{
		UE_LOG(LogTemp, Error, TEXT("%s already exists. Delete it first to regenerate it."), *PackageName);
		return 1;
	}

	// Same setup as the editor's "New StateTree" factory, with the AI component schema.
	FStateTreeEditorModule& EditorModule = FModuleManager::LoadModuleChecked<FStateTreeEditorModule>(TEXT("StateTreeEditorModule"));
	const TSubclassOf<UStateTreeSchema> SchemaClass = UStateTreeAIComponentSchema::StaticClass();

	UPackage* Package = CreatePackage(*PackageName);
	UStateTree* Tree = NewObject<UStateTree>(Package, TEXT("ST_TD_Enemy"), RF_Public | RF_Standalone | RF_Transactional);

	UStateTreeEditorData* EditorData = NewObject<UStateTreeEditorData>(Tree, EditorModule.GetEditorDataClass(SchemaClass), NAME_None, RF_Transactional);
	Tree->EditorData = EditorData;
	EditorData->Schema = NewObject<UStateTreeSchema>(EditorData, SchemaClass, NAME_None, RF_Transactional);
	EditorData->EditorSchema = NewObject<UStateTreeEditorSchema>(EditorData, EditorModule.GetEditorSchemaClass(SchemaClass), NAME_None, RF_Transactional);

	UStateTreeState& Root = EditorData->AddRootState();
	UStateTreeState& FollowPath = Root.AddChildState(TEXT("FollowPath"));
	UStateTreeState& WalkToCore = Root.AddChildState(TEXT("WalkToCore"));
	UStateTreeState& AttackCore = Root.AddChildState(TEXT("AttackCore"));

	FollowPath.AddTask<FTD_FollowPathTask>();
	FollowPath.AddTransition(EStateTreeTransitionTrigger::OnStateSucceeded, EStateTreeTransitionType::GotoState, &AttackCore);
	FollowPath.AddTransition(EStateTreeTransitionTrigger::OnStateFailed, EStateTreeTransitionType::GotoState, &WalkToCore);

	WalkToCore.AddTask<FTD_MoveToCoreTask>();
	WalkToCore.AddTransition(EStateTreeTransitionTrigger::OnStateSucceeded, EStateTreeTransitionType::GotoState, &AttackCore);

	AttackCore.AddTask<FTD_AttackCoreTask>();

	FStateTreeCompilerLog Log;
	const bool bCompiled = UStateTreeEditingSubsystem::CompileStateTree(Tree, Log);
	Log.DumpToLog(Tree, LogTemp);
	if (!bCompiled)
	{
		UE_LOG(LogTemp, Error, TEXT("%s failed to compile, not saved."), *PackageName);
		return 1;
	}

	FAssetRegistryModule::AssetCreated(Tree);

	const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	if (!UPackage::SavePackage(Package, Tree, *Filename, SaveArgs))
	{
		UE_LOG(LogTemp, Error, TEXT("Could not save %s."), *Filename);
		return 1;
	}

	UE_LOG(LogTemp, Display, TEXT("Created %s."), *PackageName);
	return 0;
#else
	return 1;
#endif
}
