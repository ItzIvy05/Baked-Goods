#include "MoveRefUnload.h"

#include <functional>
#include <mutex>
#include <unordered_set>

namespace {
    std::mutex pendingLock;
    std::unordered_set<std::uint32_t> pending;

    using IsCellLoaded_t = bool(RE::TES*, RE::TESObjectCELL*, bool);
    REL::Relocation<IsCellLoaded_t> IsCellLoaded{RELOCATION_ID(13163, 13308)};  // TES::IsCellLoaded

    void RunUnload(RE::ObjectRefHandle a_handle);

    // a loader thread unloading the ref waits on its own queued load, hand it to the main thread once per ref
    struct Unload3D {
        static void thunk(RE::TESObjectREFR* a_ref, RE::NiAVObject* a_3D, bool a_queue) {
            if (RE::Main::GetSingleton()->GetMainRuntimeData().threadID != REX::W32::GetCurrentThreadId()) {
                const auto handle = a_ref->CreateRefHandle();
                {
                    std::scoped_lock lock(pendingLock);
                    if (!pending.insert(handle.native_handle()).second) {
                        return;
                    }
                }
                SKSE::GetTaskInterface()->AddTask(std::bind(RunUnload, handle));
                return;
            }
            func(a_ref, a_3D, a_queue);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    // handle holds no ref, the engine queue's task did and wrapped refCount
    // cell may have loaded since
    void RunUnload(RE::ObjectRefHandle a_handle) {
        {
            std::scoped_lock lock(pendingLock);
            pending.erase(a_handle.native_handle());
        }
        if (const auto ref = a_handle.get()) {
            if (!IsCellLoaded(RE::TES::GetSingleton(), ref->GetParentCell(), false)) {
                Unload3D::func(ref.get(), nullptr, false);
            }
        }
    }
}

namespace MoveRefUnload {
    void Install() {
        REL::Relocation<std::uintptr_t> target{RELOCATION_ID(19372, 19799), REL::VariantOffset(0x1E6, 0x1D8, 0x0)};  // MoveRefToNewSpace, unload 3D
        REL::Relocation<std::uintptr_t> addRef{RELOCATION_ID(19000, 19411), REL::VariantOffset(0x6FB, 0x5B2, 0x0)}; // TESObjectCELL::AddReference, unload 3D
        Unload3D::func = target.write_call<5>(Unload3D::thunk);
        if (REL::Module::IsAE()) {
            addRef.write_call<6>(Unload3D::thunk);
        } else {
            addRef.write_call<5>(Unload3D::thunk);
        }
    }
}