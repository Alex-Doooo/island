#include "IslandSetupCommandlet.h"
#if WITH_EDITOR
#include "IslandCharacter.h"
#include "IslandAIController.h"
#include "WeaponAnimation.h"
#include "WeaponBase.h"
#include "ProjectileBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "Animation/Skeleton.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "AnimationBlueprintLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "AnimGraphNode_Slot.h"
#include "AnimGraphNode_LayeredBoneBlend.h"
#include "AnimGraphNode_LinkedAnimLayer.h"
#include "AnimGraphNode_SequencePlayer.h"
#include "AnimGraphNode_TwoWayBlend.h"
#include "AnimGraphNode_Root.h"
#include "AnimationGraph.h"
#include "AnimationGraphSchema.h"
#include "K2Node_VariableGet.h"
#include "Factories/AnimBlueprintFactory.h"
#include "UObject/SavePackage.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "StaticMeshAttributes.h"

static bool SaveGym(UObject* Obj)
{
    auto* P=Obj->GetOutermost();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    return UPackage::SavePackage(P,Obj,*FPackageName::LongPackageNameToFilename(P->GetName(),FPackageName::GetAssetPackageExtension()),Args);
}
static UPackage* Pack(FString Name){return CreatePackage(*(TEXT("/Game/Island/Combat/")+Name));}
template<class T> static T* MakeGym(FString Name){return NewObject<T>(Pack(Name),FName(*Name),RF_Public|RF_Standalone);}
template<class T> static T* LoadGym(FString Name){return LoadObject<T>(nullptr,*(TEXT("/Game/")+Name+TEXT(".")+FPaths::GetCleanFilename(Name)));}
#endif
int32 UIslandSetupCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
    if(!FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()).Contains(TEXT("/Saved/CombatGym/"))) return 1;
    auto* Idle=LoadGym<UAnimSequence>(TEXT("Characters/UEFN_Mannequin/Animations/Idle/M_Neutral_Stand_Idle_Loop"));
    if (!Idle || !Idle->GetSkeleton() || !Idle->GetDataModel())
    {
        UE_LOG(LogTemp, Error, TEXT("Missing UEFN idle animation, skeleton or animation data"));
        return 1;
    }
    auto* Sk=Idle->GetSkeleton();
    auto& Ref=Sk->GetReferenceSkeleton();
    TArray<FTransform> Pose;
    for(int i=0;i<Ref.GetRawBoneNum();i++)
    {
        auto Name=Ref.GetBoneName(i);
        auto T=Idle->GetDataModel()->IsValidBoneTrackName(Name)?Idle->GetDataModel()->GetBoneTrackTransform(Name,0):Ref.GetRefBonePose()[i];
        Pose.Add(i?T*Pose[Ref.GetParentIndex(i)]:T);
        UE_LOG(LogTemp,Display,TEXT("BONE %s %s"),*Name.ToString(),*Pose.Last().ToString());
    }
    return 0;
#else
    return 1;
#endif
}
