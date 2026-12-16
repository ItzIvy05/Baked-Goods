#include "MoveRefUnload.h"

namespace {
    using QueueUnload3D_t = void(RE::TaskQueueInterface*, RE::TESObjectREFR*);
    REL::Relocation<QueueUnload3D_t> QueueUnload3D{RELOCATION_ID(35968, 36943)};  // task 0x18, unload 3D

    // a loader thread unloading the ref waits on its own queued load, hand it to the main thread
    struct Unload3D {
        static void thunk(RE::TESObjectREFR* a_ref, RE::NiAVObject* a_3D, bool a_queue) {
            if (RE::Main::GetSingleton()->GetMainRuntimeData().threadID != REX::W32::GetCurrentThreadId()) {
                QueueUnload3D(RE::TaskQueueInterface::GetSingleton(), a_ref);
                return;
            }
            func(a_ref, a_3D, a_queue);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };
}

namespace MoveRefUnload {
    void Install() {
        REL::Relocation<std::uintptr_t> target{RELOCATION_ID(19372, 19799), REL::VariantOffset(0x1E6, 0x1D8, 0x0)};  // MoveRefToNewSpace, unload 3D
        Unload3D::func = target.write_call<5>(Unload3D::thunk);
    }
}