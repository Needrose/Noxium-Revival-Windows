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
     ⠀⠀⠀⣳⠀⠀⠀⡴⠞⢲⡗⠀⠈⣻⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⡇⠀      =======   version-3b0126187faf4c64 (ARM64)
     ⢰⠳⠚⠁⠊⢰⠛⠣⠀⠘⠀⠐⠛⠛⠻⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣿⣧⡀      =======
     ⢸⠀⠀⠀⠀⠘⠦⢼⡆⠀⠀⠀⠀⣀⣠⣜⢿⣿⣿⣿⣿⣶⣿⣿⣿⣿⣧⠀      =======   Total Dumped Offsets: 87
     ⠈⠳⠤⢴⠀⡴⠤⠞⣀⡤⠐⠀⠉⠀⠀⣸⠖⢩⣾⣶⣿⣿⣿⣷⠈⠁⠈⠁      =======   Dumped At: 12:39 11/1/26 (CST)
     ⠀⠀⠀⠈⠳⣇⣴⣾⣧⢄⠀⠀⢀⡠⠈⠁⠀⣾⢻⣿⣿⣿⣿⣿⡇⠀⠀⠀      =======   Dumped in: 21.80s
     ⠀⠀⠀⠀⠀⠀⠳⣿⣿⣷⣀⠄⠈⠀⠀⠀⠘⠁⠸⣿⣿⣿⣿⡏⠃⠀⠀⠀      =======
     ⠀⠀⠀⠀⠀⠀⠀⠙⠿⠝⠁⠀⠀⠀⠀⠀⠀⠀⠀⠋⠉⠙⢿⡧⠀⠀⠀⠀      =========================================================
     ⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠃⠀⠀⠀⠀      =========================================================
‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾
----------------------------------------------------------------------------------------------------
*/

#pragma once

#include <cstdint>

namespace Offsets {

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

    namespace FakeDataModel {
        inline constexpr uintptr_t Pointer = 0x6f1f028;
        inline constexpr intptr_t RealDataModel = -0xe0;
    }

    namespace Humanoid {
        inline constexpr uintptr_t AutoJumpEnabled = 0x1b8;
        inline constexpr uintptr_t AutoRotate = 0x1b9;
        inline constexpr uintptr_t AutomaticScalingEnabled = 0x1ba;
        inline constexpr uintptr_t BreakJointsOnDeath = 0x1bc;
        inline constexpr uintptr_t CameraOffset = 0x100;
        inline constexpr uintptr_t DisplayDistanceType = 0x164;
        inline constexpr uintptr_t DisplayName = 0xa0;
        inline constexpr uintptr_t EvaluateStateMachine = 0x1bd;
        inline constexpr uintptr_t FloorMaterial = 0x168;
        inline constexpr uintptr_t Health = 0x174;
        inline constexpr uintptr_t HealthDisplayDistance = 0x16c;
        inline constexpr uintptr_t HealthDisplayType = 0x170;
        inline constexpr uintptr_t HipHeight = 0x178;
        inline constexpr uintptr_t Jump = 0x1c0;
        inline constexpr uintptr_t JumpHeight = 0x184;
        inline constexpr uintptr_t JumpPower = 0x188;
        inline constexpr uintptr_t MaxHealth = 0x18c;
        inline constexpr uintptr_t MaxSlopeAngle = 0x190;
        inline constexpr uintptr_t MoveDirection = 0x124;
        inline constexpr uintptr_t MoveToPart = 0xf0;
        inline constexpr uintptr_t MoveToPoint = 0x148;
        inline constexpr uintptr_t NameDisplayDistance = 0x194;
        inline constexpr uintptr_t NameOcclusion = 0x198;
        inline constexpr uintptr_t PlatformStand = 0x1c2;
        inline constexpr uintptr_t RequiresNeck = 0x1c3;
        inline constexpr uintptr_t RigType = 0x1a4;
        inline constexpr uintptr_t RootPart = 0xd0;
        inline constexpr uintptr_t SeatPart = 0xe0;
        inline constexpr uintptr_t Sit = 0x1c4;
        inline constexpr uintptr_t State = 0x810;
        inline constexpr uintptr_t TargetPoint = 0x130;
        inline constexpr uintptr_t UseJumpPower = 0x1c6;
        inline constexpr uintptr_t Walkspeed = 0x1b4;
        inline constexpr uintptr_t WalkspeedCheck = 0x38c;
    }

    namespace HumanoidState {
        inline constexpr uintptr_t Id = 0x20;
    }

    namespace Instance {
        inline constexpr uintptr_t ChildrenStart = 0x70;
        inline constexpr uintptr_t ClassDescriptor = 0x18;
        inline constexpr uintptr_t ClassName = 0x8;
        inline constexpr uintptr_t Name = 0x0;
        inline constexpr uintptr_t NameContainer = 0x68;
        inline constexpr uintptr_t This = 0x8;
    }

    namespace IntValue {
        inline constexpr uintptr_t Value = 0xa0;
    }

    namespace LocalScript {
        inline constexpr uintptr_t Bytecode = 0x168;
    }

    namespace LogService {
        inline constexpr uintptr_t Print = 0x2a3b590;
    }

    namespace Misc {
        inline constexpr uintptr_t StringFlag = 0x17;
        inline constexpr uintptr_t StringLength = 0x8;
    }

    namespace ModuleScript {
        inline constexpr uintptr_t Bytecode = 0x110;
        inline constexpr uintptr_t Context = 0x138;
    }

    namespace Player {
        inline constexpr uintptr_t LocalPlayer = 0x108;
        inline constexpr uintptr_t ModelInstance = 0x258;
        inline constexpr uintptr_t Team = 0x298;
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

    namespace ScriptContext {
        inline constexpr uintptr_t RequireBypass = 0xab0;
    }

    namespace SharedString {
        inline constexpr uintptr_t Data = 0x10;
        inline constexpr uintptr_t Flag = 0x27;
        inline constexpr uintptr_t Size = 0x18;
    }

    namespace VisualEngine {
        inline constexpr uintptr_t Dimensions = 0xb40;
        inline constexpr uintptr_t Pointer = 0x718f868;
        inline constexpr uintptr_t ViewMatrix = 0x1e0;
    }

    namespace Workspace {
        inline constexpr uintptr_t ReadOnlyGravity = 0x948;
        inline constexpr uintptr_t World = 0x3b8;
    }

    namespace World {
        inline constexpr uintptr_t Gravity = 0x210;
    }

    namespace WorldRoot {
        inline constexpr uintptr_t FindPartOnRayWithIgnoreListBoundDesc = 0x6cae280;
        inline constexpr uintptr_t FindPartOnRayWithIgnoreListBoundFn = 0xa8;
        inline constexpr uintptr_t FindPartOnRayWithIgnoreListFn = 0x10f7b94;
        inline constexpr uintptr_t RaycastBoundDesc = 0x6cad6a8;
        inline constexpr uintptr_t RaycastBoundFn = 0xa8;
        inline constexpr uintptr_t RaycastFn = 0x10fd5ac;
    }

}
