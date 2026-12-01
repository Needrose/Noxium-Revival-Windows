/*
----------------------------------------------------------------------------------------------------
___________________________________________
     ⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠒⣦⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀      =========================================================
     ⠀⠀⠀⠀⠀⢠⠶⠚⠛⠲⠦⣤⣀⡤⠏⣧⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀      =========================================================
     ⠀⠀⠀⠀⠀⢸⡀⠀⠀⠀⠀⣀⣀⣀⣠⠟⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀      =======   EXTERNAL OFFSETS DUMPER FOR MAC BY: @yeenrux <3
     ⠀⠀⢀⡴⠒⢦⡉⢲⣦⡀⢠⠟⠀⠀⠀⠀⠀⠀⣠⣶⡆⠀⠀⠀⢀⠀⠀⠀      =========================================================
     ⠀⣰⠋⠀⠀⠀⢹⠊⢠⠔⠛⢢⡀⠀⠀⠀⢠⣾⣿⣿⣿⠀⢀⣴⣿⣆⠀⠀      =========================================================
     ⠀⢿⠀⠀⠀⠀⠸⡀⠈⢤⠤⠼⠁⠀⠀⣰⣿⣿⣿⣿⣿⠀⣾⣿⣿⣿⡀⠀      =========================================================
     ⠀⠈⠣⣀⡀⠀⠀⠀⠀⠀⣆⠀⣀⣠⣴⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⡇⠀      =======
     ⠀⠀⠀⣳⠀⠀⠀⡴⠞⢲⡗⠀⠈⣻⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⡇⠀      =======   version-445548190fe44ee2 (X86_64)
     ⢰⠳⠚⠁⠊⢰⠛⠣⠀⠘⠀⠐⠛⠛⠻⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣧⡀      =======
     ⢸⠀⠀⠀⠀⠘⠦⢼⡆⠀⠀⠀⠀⣀⣠⣜⢿⣿⣿⣿⣿⣶⣿⣿⣿⣿⣧⠀      =======   Total Dumped Offsets: 167
     ⠈⠳⠤⢴⠀⡴⠤⠞⣀⡤⠐⠀⠉⠀⠀⣸⠖⢩⣾⣶⣿⣿⣿⣷⠈⠁⠈⠁      =======   Dumped At: 19:07 11/30/26 (CST)
     ⠀⠀⠀⠈⠳⣇⣴⣾⣧⢄⠀⠀⢀⡠⠈⠁⠀⣾⢻⣿⣿⣿⣿⣿⡇⠀⠀⠀      =======   Dumped in: 51.05s
     ⠀⠀⠀⠀⠀⠀⠳⣿⣿⣷⣀⠄⠈⠀⠀⠀⠘⠁⠸⣿⣿⣿⣿⡏⠃⠀⠀⠀      =======
     ⠀⠀⠀⠀⠀⠀⠀⠙⠿⠝⠁⠀⠀⠀⠀⠀⠀⠀⠀⠋⠉⠙⢿⡧⠀⠀⠀⠀      =========================================================
     ⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠃⠀⠀⠀⠀      =========================================================
‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾
----------------------------------------------------------------------------------------------------
https://discord.gg/urJGFzdA3s
*/

#pragma once

#include <cstdint>

namespace Offsets {

    namespace Atmosphere {
        inline constexpr uintptr_t Density = 0xb8;
        inline constexpr uintptr_t Glare = 0xbc;
        inline constexpr uintptr_t Haze = 0xc0;
        inline constexpr uintptr_t Offset = 0xc4;
    }

    namespace BasePart {
        inline constexpr uintptr_t LocalTransparencyModifier = 0xe8;
        inline constexpr uintptr_t Primitive = 0x168;
        inline constexpr uintptr_t ReadableTransparency = 0x110;
    }

    namespace Camera {
        inline constexpr uintptr_t CFrame = 0xb8;
        inline constexpr uintptr_t CameraSubject = 0xa8;
        inline constexpr uintptr_t CameraType = 0x118;
        inline constexpr uintptr_t FieldOfView = 0x120;
        inline constexpr uintptr_t Viewport = 0x2a4;
        inline constexpr uintptr_t ViewportSize = 0x2bc;
    }

    namespace DataModel {
        inline constexpr uintptr_t CreatorId = 0x368;
        inline constexpr uintptr_t GameId = 0x370;
        inline constexpr uintptr_t GameLoaded = 0x5e8;
        inline constexpr uintptr_t HasWriteLock = 0x4ff4300;
        inline constexpr uintptr_t InstanceOffset = 0x1f0;
        inline constexpr uintptr_t JobId = 0x2f8;
        inline constexpr uintptr_t PlaceId = 0x378;
        inline constexpr uintptr_t PlaceVersion = 0x394;
        inline constexpr uintptr_t PrimitiveCount = 0x5c8;
        inline constexpr uintptr_t ServerIP = 0x738;
        inline constexpr uintptr_t SubmitTask = 0x4ff35d8;
        inline constexpr uintptr_t ToRenderView1 = 0x1b8;
        inline constexpr uintptr_t ToRenderView2 = 0x8;
        inline constexpr uintptr_t ToRenderView3 = 0x28;
        inline constexpr uintptr_t Workspace = 0x340;
    }

    namespace FakeDataModel {
        inline constexpr uintptr_t Pointer = 0x7bbf050;
        inline constexpr intptr_t RealDataModel = 0x1f8;
    }

    namespace FriendService {
        inline constexpr uintptr_t Count = 0x1d0;
        inline constexpr uintptr_t Entries = 0x1c8;
    }

    namespace GuiService {
        inline constexpr uintptr_t MenuIsOpen = 0x135;
    }

    namespace Humanoid {
        inline constexpr uintptr_t AutoJumpEnabled = 0x1bc;
        inline constexpr uintptr_t AutoRotate = 0x1bd;
        inline constexpr uintptr_t AutomaticScalingEnabled = 0x1be;
        inline constexpr uintptr_t BreakJointsOnDeath = 0x1c0;
        inline constexpr uintptr_t CameraOffset = 0x100;
        inline constexpr uintptr_t DisplayDistanceType = 0x164;
        inline constexpr uintptr_t DisplayName = 0xa0;
        inline constexpr uintptr_t EvaluateStateMachine = 0x1c1;
        inline constexpr uintptr_t FloorMaterial = 0x168;
        inline constexpr uintptr_t Health = 0x174;
        inline constexpr uintptr_t HealthDisplayDistance = 0x16c;
        inline constexpr uintptr_t HealthDisplayType = 0x170;
        inline constexpr uintptr_t HipHeight = 0x178;
        inline constexpr uintptr_t Jump = 0x1c4;
        inline constexpr uintptr_t JumpHeight = 0x188;
        inline constexpr uintptr_t JumpPower = 0x18c;
        inline constexpr uintptr_t MaxHealth = 0x190;
        inline constexpr uintptr_t MaxSlopeAngle = 0x194;
        inline constexpr uintptr_t MoveDirection = 0x124;
        inline constexpr uintptr_t MoveToPart = 0xf0;
        inline constexpr uintptr_t MoveToPoint = 0x148;
        inline constexpr uintptr_t NameDisplayDistance = 0x198;
        inline constexpr uintptr_t NameOcclusion = 0x19c;
        inline constexpr uintptr_t PlatformStand = 0x1c5;
        inline constexpr uintptr_t RequiresNeck = 0x1c6;
        inline constexpr uintptr_t RigType = 0x1a8;
        inline constexpr uintptr_t RootPart = 0x440;
        inline constexpr uintptr_t SeatPart = 0xe0;
        inline constexpr uintptr_t Sit = 0x1c7;
        inline constexpr uintptr_t State = 0x810;
        inline constexpr uintptr_t TargetPoint = 0x130;
        inline constexpr uintptr_t UseJumpPower = 0x1c9;
        inline constexpr uintptr_t Walkspeed = 0x1b8;
        inline constexpr uintptr_t WalkspeedCheck = 0x38c;
    }

    namespace HumanoidState {
        inline constexpr uintptr_t Id = 0x20;
    }

    namespace Instance {
        inline constexpr uintptr_t ChildrenEnd = 0x78;
        inline constexpr uintptr_t ChildrenStart = 0x70;
        inline constexpr uintptr_t ClassDescriptor = 0x18;
        inline constexpr uintptr_t ClassName = 0x8;
        inline constexpr uintptr_t Name = 0x0;
        inline constexpr uintptr_t NameContainer = 0x68;
        inline constexpr uintptr_t Parent = 0x60;
        inline constexpr uintptr_t PropertyMap = 0x208;
        inline constexpr uintptr_t This = 0x8;
    }

    namespace IntValue {
        inline constexpr uintptr_t Value = 0xa0;
    }

    namespace Lighting {
        inline constexpr uintptr_t Ambient = 0xb8;
        inline constexpr uintptr_t Atmosphere = 0x1c8;
        inline constexpr uintptr_t Brightness = 0x100;
        inline constexpr uintptr_t ClockTime = 0xb0;
        inline constexpr uintptr_t ExposureCompensation = 0x10c;
        inline constexpr uintptr_t FogEnd = 0x114;
        inline constexpr uintptr_t FogStart = 0x118;
        inline constexpr uintptr_t GlobalShadows = 0x130;
        inline constexpr uintptr_t GradientBottom = 0x180;
        inline constexpr uintptr_t GradientTop = 0x140;
        inline constexpr uintptr_t LightColor = 0x14c;
        inline constexpr uintptr_t LightDirection = 0x158;
        inline constexpr uintptr_t MoonPosition = 0x174;
        inline constexpr uintptr_t OutdoorAmbient = 0xe8;
        inline constexpr uintptr_t ShadowSoftness = 0x128;
        inline constexpr uintptr_t Sky = 0x1b8;
        inline constexpr uintptr_t Source = 0x164;
        inline constexpr uintptr_t SunPosition = 0x168;
    }

    namespace LocalScript {
        inline constexpr uintptr_t Bytecode = 0x168;
    }

    namespace LogService {
        inline constexpr uintptr_t Print = 0x2b3effd;
    }

    namespace Misc {
        inline constexpr uintptr_t StringFlag = 0x0;
        inline constexpr uintptr_t StringLength = 0x8;
    }

    namespace ModuleScript {
        inline constexpr uintptr_t Bytecode = 0x110;
        inline constexpr uintptr_t Context = 0x120;
    }

    namespace ObjectValue {
        inline constexpr uintptr_t Value = 0xa0;
    }

    namespace Player {
        inline constexpr uintptr_t AccountAge = 0x31c;
        inline constexpr uintptr_t CameraMode = 0x330;
        inline constexpr uintptr_t DisplayName = 0x108;
        inline constexpr uintptr_t HealthDisplayDistance = 0x358;
        inline constexpr uintptr_t LocalPlayer = 0x108;
        inline constexpr uintptr_t LocaleId = 0xf0;
        inline constexpr uintptr_t MaxZoomDistance = 0x328;
        inline constexpr uintptr_t MinZoomDistance = 0x32c;
        inline constexpr uintptr_t ModelInstance = 0x258;
        inline constexpr uintptr_t Mouse = 0x1170;
        inline constexpr uintptr_t NameDisplayDistance = 0x368;
        inline constexpr uintptr_t Team = 0x298;
        inline constexpr uintptr_t TeamColor = 0x370;
        inline constexpr uintptr_t UserId = 0xb8;
    }

    namespace Primitive {
        inline constexpr uintptr_t AssemblyAngularVelocity = 0xec;
        inline constexpr uintptr_t AssemblyLinearVelocity = 0xe0;
        inline constexpr uintptr_t CFrame = 0xb0;
        inline constexpr uintptr_t Flags = 0x1be;
        inline constexpr uintptr_t Position = 0xd4;
        inline constexpr uintptr_t Rotation = 0xb0;
        inline constexpr uintptr_t Size = 0x1c4;
    }

    namespace PrimitiveFlags {
        inline constexpr uintptr_t Anchored = 0x2;
        inline constexpr uintptr_t CanCollide = 0x8;
    }

    namespace Property {
        inline constexpr uintptr_t Name = 0x8;
        inline constexpr uintptr_t Scriptable = 0xa9;
        inline constexpr uintptr_t ScriptableBit = 0x10;
    }

    namespace PropertyMap {
        inline constexpr uintptr_t Entries = 0x10;
        inline constexpr uintptr_t EntrySize = 0x10;
        inline constexpr uintptr_t EntryState = 0x8;
        inline constexpr uintptr_t Mask = 0x18;
    }

    namespace RenderView {
        inline constexpr uintptr_t LightingValid = 0x278;
        inline constexpr uintptr_t VisualEngine = 0x20;
    }

    namespace ScriptContext {
        inline constexpr uintptr_t RequireBypass = 0xb3c;
    }

    namespace SharedString {
        inline constexpr uintptr_t Data = 0x28;
        inline constexpr uintptr_t Flag = 0x18;
        inline constexpr uintptr_t Size = 0x20;
    }

    namespace TaskScheduler {
        inline constexpr uintptr_t JobEnd = 0xd8;
        inline constexpr uintptr_t JobName = 0x18;
        inline constexpr uintptr_t JobStart = 0xd0;
        inline constexpr uintptr_t MaxFPS = 0xb8;
        inline constexpr uintptr_t Pointer = 0x7a41b20;
    }

    namespace Team {
        inline constexpr uintptr_t BrickColor = 0xa0;
    }

    namespace UserInputService {
        inline constexpr uintptr_t WindowInputState = 0x290;
    }

    namespace VisualEngine {
        inline constexpr uintptr_t Dimensions = 0xb40;
        inline constexpr uintptr_t Pointer = 0x7767cc8;
        inline constexpr uintptr_t RenderView = 0xc80;
        inline constexpr uintptr_t ViewMatrix = 0x1e0;
    }

    namespace WindowInputState {
        inline constexpr uintptr_t CurrentTextBox = 0x30;
    }

    namespace Workspace {
        inline constexpr uintptr_t CurrentCamera = 0x458;
        inline constexpr uintptr_t DistributedGameTime = 0x478;
        inline constexpr uintptr_t ReadOnlyGravity = 0x950;
        inline constexpr uintptr_t World = 0x3b8;
    }

    namespace World {
        inline constexpr uintptr_t AirProperties = 0x228;
        inline constexpr uintptr_t FallenPartsDestroyHeight = 0x204;
        inline constexpr uintptr_t Gravity = 0x210;
        inline constexpr uintptr_t Primitives = 0x278;
        inline constexpr uintptr_t worldStepsPerSec = 0x800;
    }

    namespace WorldRoot {
        inline constexpr uintptr_t FindPartOnRayWithIgnoreListBoundDesc = 0x79dfa88;
        inline constexpr uintptr_t FindPartOnRayWithIgnoreListFn = 0x115b05e;
        inline constexpr uintptr_t FindPartOnRayWithWhitelistBoundDesc = 0x79dfb60;
        inline constexpr uintptr_t FindPartOnRayWithWhitelistFn = 0x115b0e4;
        inline constexpr uintptr_t FunctionPointerOffset = 0xa8;
        inline constexpr uintptr_t RaycastBoundDesc = 0x79deeb0;
        inline constexpr uintptr_t RaycastFn = 0x11615cc;
    }

}
