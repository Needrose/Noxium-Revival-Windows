#pragma once

#if defined(NMC)

#include <cstdint>

namespace memory {
bool isX86();
}

#define Offsets ArmOffsets
#include "offsets-arm.hpp"
#undef Offsets

#define Offsets X86Offsets
#include "offsets-x86.hpp"
#undef Offsets

namespace Offsets {

template <typename T>
struct Offset {
    T arm;
    T x86;

    operator T() const {
        return memory::isX86() ? x86 : arm;
    }
};

#define OFFSET(group, name, type) namespace group { inline const Offset<type> name{ArmOffsets::group::name, X86Offsets::group::name}; }

OFFSET(BasePart, LocalTransparencyModifier, uintptr_t)
OFFSET(BasePart, Primitive, uintptr_t)
OFFSET(BasePart, ReadableTransparency, uintptr_t)
OFFSET(Camera, CFrame, uintptr_t)
OFFSET(Camera, CameraSubject, uintptr_t)
OFFSET(Camera, CameraType, uintptr_t)
OFFSET(Camera, FieldOfView, uintptr_t)
OFFSET(Camera, Viewport, uintptr_t)
OFFSET(Camera, ViewportSize, uintptr_t)
OFFSET(DataModel, CreatorId, uintptr_t)
OFFSET(DataModel, GameId, uintptr_t)
OFFSET(DataModel, GameLoaded, uintptr_t)
OFFSET(DataModel, HasWriteLock, uintptr_t)
OFFSET(DataModel, InstanceOffset, uintptr_t)
OFFSET(DataModel, JobId, uintptr_t)
OFFSET(DataModel, PlaceId, uintptr_t)
OFFSET(DataModel, PlaceVersion, uintptr_t)
OFFSET(DataModel, PrimitiveCount, uintptr_t)
OFFSET(DataModel, ServerIP, uintptr_t)
OFFSET(DataModel, SubmitTask, uintptr_t)
OFFSET(DataModel, ToRenderView1, uintptr_t)
OFFSET(DataModel, ToRenderView2, uintptr_t)
OFFSET(DataModel, ToRenderView3, uintptr_t)
OFFSET(DataModel, Workspace, uintptr_t)
OFFSET(FakeDataModel, Pointer, uintptr_t)
OFFSET(FakeDataModel, RealDataModel, intptr_t)
OFFSET(GuiService, MenuIsOpen, uintptr_t)
OFFSET(Humanoid, AutoJumpEnabled, uintptr_t)
OFFSET(Humanoid, AutoRotate, uintptr_t)
OFFSET(Humanoid, AutomaticScalingEnabled, uintptr_t)
OFFSET(Humanoid, BreakJointsOnDeath, uintptr_t)
OFFSET(Humanoid, CameraOffset, uintptr_t)
OFFSET(Humanoid, DisplayDistanceType, uintptr_t)
OFFSET(Humanoid, DisplayName, uintptr_t)
OFFSET(Humanoid, EvaluateStateMachine, uintptr_t)
OFFSET(Humanoid, FloorMaterial, uintptr_t)
OFFSET(Humanoid, Health, uintptr_t)
OFFSET(Humanoid, HealthDisplayDistance, uintptr_t)
OFFSET(Humanoid, HealthDisplayType, uintptr_t)
OFFSET(Humanoid, HipHeight, uintptr_t)
OFFSET(Humanoid, Jump, uintptr_t)
OFFSET(Humanoid, JumpHeight, uintptr_t)
OFFSET(Humanoid, JumpPower, uintptr_t)
OFFSET(Humanoid, MaxHealth, uintptr_t)
OFFSET(Humanoid, MaxSlopeAngle, uintptr_t)
OFFSET(Humanoid, MoveDirection, uintptr_t)
OFFSET(Humanoid, MoveToPart, uintptr_t)
OFFSET(Humanoid, MoveToPoint, uintptr_t)
OFFSET(Humanoid, NameDisplayDistance, uintptr_t)
OFFSET(Humanoid, NameOcclusion, uintptr_t)
OFFSET(Humanoid, PlatformStand, uintptr_t)
OFFSET(Humanoid, RequiresNeck, uintptr_t)
OFFSET(Humanoid, RigType, uintptr_t)
OFFSET(Humanoid, RootPart, uintptr_t)
OFFSET(Humanoid, SeatPart, uintptr_t)
OFFSET(Humanoid, Sit, uintptr_t)
OFFSET(Humanoid, State, uintptr_t)
OFFSET(Humanoid, TargetPoint, uintptr_t)
OFFSET(Humanoid, UseJumpPower, uintptr_t)
OFFSET(Humanoid, Walkspeed, uintptr_t)
OFFSET(Humanoid, WalkspeedCheck, uintptr_t)
OFFSET(HumanoidState, Id, uintptr_t)
OFFSET(Instance, ChildrenStart, uintptr_t)
OFFSET(Instance, ClassDescriptor, uintptr_t)
OFFSET(Instance, ClassName, uintptr_t)
OFFSET(Instance, Name, uintptr_t)
OFFSET(Instance, NameContainer, uintptr_t)
OFFSET(Instance, Parent, uintptr_t)
OFFSET(Instance, PropertyMap, uintptr_t)
OFFSET(Instance, This, uintptr_t)
OFFSET(IntValue, Value, uintptr_t)
OFFSET(LocalScript, Bytecode, uintptr_t)
OFFSET(LogService, Print, uintptr_t)
OFFSET(Misc, StringFlag, uintptr_t)
OFFSET(Misc, StringLength, uintptr_t)
OFFSET(ModuleScript, Bytecode, uintptr_t)
OFFSET(ModuleScript, Context, uintptr_t)
OFFSET(ObjectValue, Value, uintptr_t)
OFFSET(Player, LocalPlayer, uintptr_t)
OFFSET(Player, MaxZoomDistance, uintptr_t)
OFFSET(Player, MinZoomDistance, uintptr_t)
OFFSET(Player, ModelInstance, uintptr_t)
OFFSET(Player, Mouse, uintptr_t)
OFFSET(Player, Team, uintptr_t)
OFFSET(Primitive, AssemblyAngularVelocity, uintptr_t)
OFFSET(Primitive, AssemblyLinearVelocity, uintptr_t)
OFFSET(Primitive, CFrame, uintptr_t)
OFFSET(Primitive, Flags, uintptr_t)
OFFSET(Primitive, Position, uintptr_t)
OFFSET(Primitive, Rotation, uintptr_t)
OFFSET(Primitive, Size, uintptr_t)
OFFSET(PrimitiveFlags, Anchored, uintptr_t)
OFFSET(PrimitiveFlags, CanCollide, uintptr_t)
OFFSET(Property, Name, uintptr_t)
OFFSET(Property, Scriptable, uintptr_t)
OFFSET(Property, ScriptableBit, uintptr_t)
OFFSET(PropertyMap, Entries, uintptr_t)
OFFSET(PropertyMap, EntrySize, uintptr_t)
OFFSET(PropertyMap, EntryState, uintptr_t)
OFFSET(PropertyMap, Mask, uintptr_t)
OFFSET(ScriptContext, RequireBypass, uintptr_t)
OFFSET(SharedString, Data, uintptr_t)
OFFSET(SharedString, Flag, uintptr_t)
OFFSET(SharedString, Size, uintptr_t)
OFFSET(UserInputService, WindowInputState, uintptr_t)
OFFSET(VisualEngine, Dimensions, uintptr_t)
OFFSET(VisualEngine, Pointer, uintptr_t)
OFFSET(VisualEngine, ViewMatrix, uintptr_t)
OFFSET(WindowInputState, CurrentTextBox, uintptr_t)
OFFSET(Workspace, ReadOnlyGravity, uintptr_t)
OFFSET(Workspace, World, uintptr_t)
OFFSET(World, Gravity, uintptr_t)
OFFSET(WorldRoot, FindPartOnRayWithIgnoreListBoundDesc, uintptr_t)
OFFSET(WorldRoot, FindPartOnRayWithIgnoreListFn, uintptr_t)
OFFSET(WorldRoot, FindPartOnRayWithWhitelistBoundDesc, uintptr_t)
OFFSET(WorldRoot, FindPartOnRayWithWhitelistFn, uintptr_t)
OFFSET(WorldRoot, FunctionPointerOffset, uintptr_t)
OFFSET(WorldRoot, RaycastBoundDesc, uintptr_t)
OFFSET(WorldRoot, RaycastFn, uintptr_t)

#undef OFFSET

}
#elif defined(NOX_X86) || defined(__x86_64__)
#include "offsets-x86.hpp"
#else
#include "offsets-arm.hpp"
#endif
