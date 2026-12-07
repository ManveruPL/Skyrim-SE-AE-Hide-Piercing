#include "SlotHider.h"
#include "Config.h"

#include <array>

namespace
{
    bool IsNakedSkin(RE::Actor* a_actor, const RE::TESObjectARMO* a_armor)
    {
        if (!a_armor) {
            return true;
        }
        if (a_actor) {
            if (a_armor == a_actor->GetSkin()) {
                return true;
            }
            if (const auto* race = a_actor->GetRace(); race && a_armor == race->skin) {
                return true;
            }
        }
        const auto formID = a_armor->GetFormID();
        if (formID == 0x00000D64 || formID == 0x00000D67) {
            return true;
        }
        const auto& config = Config::GetSingleton();
        if (config.IsBuiltInNudeForm(formID)) {
            return true;
        }
        if (!a_armor->GetPlayable()) {
            if (config.IgnoreNonPlayableTriggers()) {
                return true;
            }
            const char* name = a_armor->GetName();
            if (!name || name[0] == '\0') {
                return true;
            }
        }
        return false;
    }

    bool IsRuleTriggerActive(
        RE::Actor* a_actor,
        const RE::BSTSmartPointer<RE::BipedAnim>& a_biped3rd,
        const RE::BSTSmartPointer<RE::BipedAnim>& a_biped1st,
        const RuleConfig& a_rule)
    {
        const auto triggerIndices = a_rule.GetTriggerBipedIndices();
        if (triggerIndices.empty()) {
            return false;
        }

        auto checkBiped = [&](const RE::BSTSmartPointer<RE::BipedAnim>& a_biped) -> bool {
            if (!a_biped) {
                return false;
            }
            for (const auto idx : triggerIndices) {
                if (idx >= RE::BIPED_OBJECTS::kTotal) {
                    continue;
                }
                const auto* form = a_biped->objects[idx].item;
                if (!form) {
                    continue;
                }
                if (const auto* armor = form->As<RE::TESObjectARMO>()) {
                    if (!IsNakedSkin(a_actor, armor) && !a_rule.IsTriggerArmorIgnored(armor)) {
                        return true;
                    }
                } else {
                    return true;
                }
            }
            return false;
        };

        if (checkBiped(a_biped3rd) || checkBiped(a_biped1st)) {
            return true;
        }

        for (const auto idx : triggerIndices) {
            const auto slotMask = static_cast<RE::BIPED_MODEL::BipedObjectSlot>(1u << idx);
            if (const auto* armor = a_actor->GetWornArmor(slotMask)) {
                if (!IsNakedSkin(a_actor, armor) && !a_rule.IsTriggerArmorIgnored(armor)) {
                    return true;
                }
            }
        }

        return false;
    }

    const RE::TESObjectARMO* GetSlotArmor(
        const RE::BSTSmartPointer<RE::BipedAnim>& a_biped3rd,
        const RE::BSTSmartPointer<RE::BipedAnim>& a_biped1st,
        std::uint32_t a_idx)
    {
        if (a_idx >= RE::BIPED_OBJECTS::kTotal) {
            return nullptr;
        }
        if (a_biped3rd && a_biped3rd->objects[a_idx].item) {
            return a_biped3rd->objects[a_idx].item->As<RE::TESObjectARMO>();
        }
        if (a_biped1st && a_biped1st->objects[a_idx].item) {
            return a_biped1st->objects[a_idx].item->As<RE::TESObjectARMO>();
        }
        return nullptr;
    }

    void ApplySlotCulling(
        const RE::BSTSmartPointer<RE::BipedAnim>& a_biped,
        std::uint32_t a_idx,
        bool a_cull)
    {
        if (!a_biped || a_idx >= RE::BIPED_OBJECTS::kTotal) {
            return;
        }
        if (auto& partClone = a_biped->objects[a_idx].partClone) {
            partClone->CullNode(a_cull);
        }
    }
}

namespace SlotHider
{
    void UpdateActor(RE::Actor* a_actor)
    {
        if (!a_actor || a_actor->IsDisabled() || a_actor->IsDeleted()) {
            return;
        }

        const auto& config = Config::GetSingleton();
        const bool isPlayer = a_actor->IsPlayerRef();

        if (isPlayer && !config.ApplyToPlayer()) {
            return;
        }
        if (!isPlayer && !config.ApplyToNPCs()) {
            return;
        }

        const auto rules = config.GetRules();
        if (rules.empty()) {
            return;
        }

        const auto biped3rd = a_actor->GetBiped(false);
        const auto biped1st = isPlayer ? a_actor->GetBiped(true) : RE::BSTSmartPointer<RE::BipedAnim>{};

        if (!biped3rd && !biped1st) {
            return;
        }

        std::array<bool, 32> managedSlot{};
        std::array<bool, 32> shouldHideSlot{};

        const bool globalEnabled = config.IsEnabled();

        for (const auto& rule : rules) {
            const auto hideIndices = rule.GetHideBipedIndices();
            if (hideIndices.empty()) {
                continue;
            }

            const bool triggerActive =
                globalEnabled && rule.enabled && IsRuleTriggerActive(a_actor, biped3rd, biped1st, rule);

            for (const auto idx : hideIndices) {
                if (idx >= 32) {
                    continue;
                }
                managedSlot[idx] = true;
                if (!triggerActive) {
                    continue;
                }
                const auto* hideArmor = GetSlotArmor(biped3rd, biped1st, idx);
                if (!rule.IsHideArmorIgnored(hideArmor)) {
                    shouldHideSlot[idx] = true;
                }
            }
        }

        for (std::uint32_t idx = 0; idx < 32; ++idx) {
            if (!managedSlot[idx]) {
                continue;
            }
            ApplySlotCulling(biped3rd, idx, shouldHideSlot[idx]);
            ApplySlotCulling(biped1st, idx, shouldHideSlot[idx]);
        }
    }

    void UpdateAllActors()
    {
        if (auto* player = RE::PlayerCharacter::GetSingleton()) {
            UpdateActor(player);
        }

        if (auto* processLists = RE::ProcessLists::GetSingleton()) {
            for (const auto& handle : processLists->highActorHandles) {
                if (auto actor = handle.get()) {
                    UpdateActor(actor.get());
                }
            }
        }
    }
}
