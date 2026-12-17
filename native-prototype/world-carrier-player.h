#pragma once
#include <deque>
#include "world-coop-commands.h"
#define TANKTICS_CARRIER_PLAYER_RUNTIME 1

// Resource-context lifetime owns every flying header. UID generation prevents
// retired or unrelated actors from borrowing another crane's health/motion.
struct NativeFlyingBodyRegistry {
 std::array<std::unique_ptr<NativeFlyingBodyKinematics>,WorldActorLedger::Capacity> entries;
 WorldActorLedger::Handle primary;
 bool canBind(WorldActorLedger::Handle actor,bool asPrimary=false)const{return actor.slot>=0&&actor.slot<WorldActorLedger::Capacity&&actor.generation&&!entries[actor.slot]&&(!asPrimary||primary.slot<0);}
 bool bind(std::unique_ptr<NativeFlyingBodyKinematics> body,bool asPrimary=false){if(!body||!canBind(body->actor,asPrimary))return false;const auto actor=body->actor;entries[actor.slot]=std::move(body);if(asPrimary)primary=actor;return true;}
 NativeFlyingBodyKinematics* find(WorldActorLedger::Handle actor){if(actor.slot<0||actor.slot>=WorldActorLedger::Capacity)return nullptr;auto* value=entries[actor.slot].get();return value&&NativePhysicalLinks::same(value->actor,actor)?value:nullptr;}
 const NativeFlyingBodyKinematics* find(WorldActorLedger::Handle actor)const{if(actor.slot<0||actor.slot>=WorldActorLedger::Capacity)return nullptr;const auto* value=entries[actor.slot].get();return value&&NativePhysicalLinks::same(value->actor,actor)?value:nullptr;}
};

// Canonical per-crane state. Sharing a tank faction does not share a crane's
// held object, transform clocks, liquid feedback or motion accumulator.
struct CarrierPlayerRuntime {
 struct LiquidOwner : NativeActorTemplateFeedback {
  WorldActorLedger::Handle actor;ContactMotionMode mode;NativeActorLiquidState liquid;NativeLiquidShadowState shadow;IgnitionStatus nativeBurn;int32_t radius=0,nominalRadius=0;
 };
 struct MagnetSelection {
  bool known=false,defaultsKnown=false;std::array<uint16_t,4> targets{{65535,65535,65535,65535}};std::array<uint8_t,26> sourceDefaults{};
 };
 struct Native {
  bool clockPrepared=false;
  std::array<WorldActorLedger::Handle,3> actors;
  std::array<NativeActorTransformClock,3> transforms;
  std::array<NativeActorCachedPose,3> poses;
  bool magnetTransformOn=false;std::array<int32_t,3> magnetVelocity{};uint32_t poseFlags=0;WorldActorLedger::Handle load;
  MagnetSelection magnetSelection;std::array<LiquidOwner,2> liquids;uint32_t magnetCommonFlags=0;std::string physicalFailure;
  uint64_t flyingCompatibilityEpoch=0;int magnetAttractionHandled=-1;
  bool rigBound=false,magnetBound=false,flyingBound=false,itemCarryBound=false;
  std::weak_ptr<void> rigOwner,magnetOwner,flyingOwner,itemCarryOwner;
 } native;
 int playerIndex=0;CoopCommandSession::SaddleColor color=CoopCommandSession::SaddleColor::Red;
 // Only the peer needs a separate controller. The existing host owns player 1 input.
 std::unique_ptr<CarrierControls> controls;
 int analogLeaseTicks=0;
 uint64_t networkFlightSequence=0;
 uint64_t pendingMotionFirst=0;
 std::deque<CoopCraneInput> deferredCraneInputs;
 bool pendingFlightStop=false;
 std::optional<CoopCraneInput> pendingFlightTarget;
 bool pendingHome=false;
 struct MagnetInput {
  CoopCraneInput command;
  std::array<int16_t,2> priorSwipe{};
  uint64_t priorSwipeFirst=0;
  bool approachStarted=false;
 };
 std::deque<MagnetInput> pendingMagnetInputs;
 uint64_t networkMagnetSequence=0;
 struct ReleasedCargo {
  uint64_t sequence=0;
  WorldActorLedger::Handle actor;
  bool contactPass=false,contacted=false;
 } releasedCargo;
 std::deque<ReleasedCargo> priorReleases;
 uint64_t renderContinuity=0;
 std::deque<CoopCraneInput> pendingTankActions;
 struct TankSelection {WorldActorLedger::Handle tank,radar;};
 std::vector<TankSelection> tankSelection;
 int recalledGroup=-1;
 std::optional<uint64_t> commandFeedbackTick;
 ContactVector commandFeedbackPoint;
 uint8_t commandFeedbackMode=255;
 Crane crane;BirdMagnet bird;CarrierActivation activation;
 CarrierPlayerRuntime(LoadedLevel& level,TrainingSession& controls,int index):playerIndex(index),color(CoopCommandSession::saddleColor(index)),crane(level.components,controls,loadCrane(level.world,localCarrierEra(level))),bird(crane,loadBirdMeshes(localCarrierEra(level)),localCarrierEra(level)){
  if(index<0||index>=2)throw std::runtime_error("Invalid cooperative carrier player");
 }
 CarrierPlayerRuntime(const CarrierPlayerRuntime&)=delete;
 CarrierPlayerRuntime& operator=(const CarrierPlayerRuntime&)=delete;
 CarrierPlayerRuntime(CarrierPlayerRuntime&&)=delete;
 CarrierPlayerRuntime& operator=(CarrierPlayerRuntime&&)=delete;
};

// Explicit per-player native handlers shadow the retained primary API aliases.
// These references always point into stable, canonical player-owned storage.
#define TANKTICS_CARRIER_LOCALS(index) \
 auto& selectedCarrier=this->carrierPlayer(index); \
 [[maybe_unused]] auto& carrier=selectedCarrier.crane; \
 [[maybe_unused]] auto& bird=selectedCarrier.bird; \
 [[maybe_unused]] auto& playerCarrier=selectedCarrier.activation; \
 [[maybe_unused]] auto& nativeCarrierClockPrepared=selectedCarrier.native.clockPrepared; \
 [[maybe_unused]] auto& nativeCarrierTransformActors=selectedCarrier.native.actors; \
 [[maybe_unused]] auto& nativeCarrierTransforms=selectedCarrier.native.transforms; \
 [[maybe_unused]] auto& nativeCarrierPoses=selectedCarrier.native.poses; \
 [[maybe_unused]] auto& nativeMagnetTransformOn=selectedCarrier.native.magnetTransformOn; \
 [[maybe_unused]] auto& nativeMagnetVelocity=selectedCarrier.native.magnetVelocity; \
 [[maybe_unused]] auto& nativeCarrierPoseFlags=selectedCarrier.native.poseFlags; \
 [[maybe_unused]] auto& nativeCarrierLoad=selectedCarrier.native.load; \
 [[maybe_unused]] auto& nativeMagnetSelection=selectedCarrier.native.magnetSelection; \
 [[maybe_unused]] auto& nativeCarrierLiquids=selectedCarrier.native.liquids; \
 [[maybe_unused]] auto& nativeMagnetCommonFlags=selectedCarrier.native.magnetCommonFlags; \
 [[maybe_unused]] auto& nativeFlyingCompatibilityEpoch=selectedCarrier.native.flyingCompatibilityEpoch; \
 [[maybe_unused]] auto& nativeMagnetAttractionHandled=selectedCarrier.native.magnetAttractionHandled; \
 [[maybe_unused]] auto& playableRigCommonBound=selectedCarrier.native.rigBound; \
 [[maybe_unused]] auto& playableRigCommonOwner=selectedCarrier.native.rigOwner; \
 [[maybe_unused]] auto& playableMagnetClassBound=selectedCarrier.native.magnetBound; \
 [[maybe_unused]] auto& playableMagnetClassOwner=selectedCarrier.native.magnetOwner; \
 [[maybe_unused]] auto& playableFlyingClassBound=selectedCarrier.native.flyingBound; \
 [[maybe_unused]] auto& playableFlyingClassOwner=selectedCarrier.native.flyingOwner; \
 [[maybe_unused]] auto& nativeRigPhysicalFailureDetail=selectedCarrier.native.physicalFailure; \
 [[maybe_unused]] auto& playableNativeItemCarryBound=selectedCarrier.native.itemCarryBound; \
 [[maybe_unused]] auto& playableNativeItemCarryOwner=selectedCarrier.native.itemCarryOwner;
