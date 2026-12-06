#include "GameMonth.h"

namespace
{
    using GetRefObject_t = RE::SCRIPT_REFERENCED_OBJECT*(RE::Script*, std::uint32_t, RE::ScriptLocals*);
    REL::Relocation<GetRefObject_t> GetRefObject{ RELOCATION_ID(21424, 21909) };  // Script::GetRefObject

    bool checkMonth = false;
    bool checkHour = false;

    // console can set the gamemonth with no range check, that can hangs the ai schedule and kill the game
    struct EvaluateSet
    {
        static double thunk(std::int32_t* a_error, const char* a_expr, RE::TESObjectREFR* a_this, RE::TESObjectREFR* a_containing, RE::Script* a_script, RE::ScriptLocals* a_locals, std::int32_t a_length, bool a_parseOnly)
        {
            const auto value = func(a_error, a_expr, a_this, a_containing, a_script, a_locals, a_length, a_parseOnly);
            if (*a_error != 0 || a_parseOnly || a_expr[-5] != 'G') {
                return value;
            }
            const auto ref = GetRefObject(a_script, *reinterpret_cast<const std::int16_t*>(a_expr - 4), a_locals);
            if (!ref) {
                return value;
            }
            const auto calendar = RE::Calendar::GetSingleton();
            const auto number = static_cast<float>(value);
            if (checkMonth && ref->form == calendar->gameMonth && !(number >= 0.0f && number < 12.0f)) {
                RE::ConsoleLog::GetSingleton()->Print("GameMonth must be 0 to 11.");
                *a_error = 5;
            }
            if (checkHour && ref->form == calendar->gameHour && !(number >= 0.0f && number <= 24.0f)) {
                RE::ConsoleLog::GetSingleton()->Print("GameHour must be 0 to 24.");
                *a_error = 5;
            }
            return value;
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };
}

namespace GameMonth
{
    void Install(bool a_month, bool a_hour)
    {
        checkMonth = a_month;
        checkHour = a_hour;
        REL::Relocation<std::uintptr_t> target{ RELOCATION_ID(22879, 23329), REL::VariantOffset(0x2A8, 0x2A0, 0x0) };  // script line set
        EvaluateSet::func = target.write_call<5>(EvaluateSet::thunk);
    }
}