#include "Menu.h"
#include "Config.h"
#include "SlotHider.h"

#include <atomic>
#include <filesystem>
#include <SKSEMenuFramework.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    std::string g_statusMessage;
    std::size_t g_inspectorTargetRule = 0;

    void QueueRefreshAll()
    {
        if (auto* taskInterface = SKSE::GetTaskInterface()) {
            taskInterface->AddTask([]() {
                SlotHider::UpdateAllActors();
            });
        }
    }

    const char* GetRuleDisplayName(const std::string& a_name)
    {
        if (a_name == "NipplesRule") {
            return "Nipples";
        }
        if (a_name == "BellyRule") {
            return "Belly";
        }
        if (a_name == "LabiaRule") {
            return "Labia";
        }
        return a_name.c_str();
    }

    const char* GetSlotShortName(std::uint32_t a_slot)
    {
        switch (a_slot) {
        case 30: return "30 Head";
        case 31: return "31 Hair";
        case 32: return "32 Body";
        case 33: return "33 Hands";
        case 34: return "34 Forearms";
        case 35: return "35 Amulet";
        case 36: return "36 Ring";
        case 37: return "37 Feet";
        case 38: return "38 Calves";
        case 39: return "39 Shield";
        case 40: return "40 Tail";
        case 41: return "41 LongHair";
        case 42: return "42 Circlet";
        case 43: return "43 Ears";
        case 48: return "48 Belly/Acc";
        case 49: return "49 Pelvis/Panties";
        case 52: return "52 Pelvis/Under";
        case 55: return "55 Nipple/Acc";
        case 56: return "56 Nipple/Chest";
        case 58: return "58 Labia/Acc";
        case 60: return "60 Misc/HDT";
        case 61: return "61 FX";
        default: return nullptr;
        }
    }

    std::string FormatSlots(const std::vector<std::uint32_t>& a_slots)
    {
        if (a_slots.empty()) {
            return "none";
        }
        std::ostringstream oss;
        for (std::size_t i = 0; i < a_slots.size(); ++i) {
            if (i > 0) {
                oss << ", ";
            }
            oss << a_slots[i];
        }
        return oss.str();
    }

    std::string JoinStrings(const std::vector<std::string>& a_items)
    {
        std::ostringstream oss;
        for (std::size_t i = 0; i < a_items.size(); ++i) {
            if (i > 0) {
                oss << ", ";
            }
            oss << a_items[i];
        }
        return oss.str();
    }

    std::vector<std::string> SplitStrings(const char* a_text)
    {
        std::vector<std::string> out;
        if (!a_text) {
            return out;
        }
        std::string_view sv{ a_text };
        std::size_t start = 0;
        while (start < sv.size()) {
            auto end = sv.find(',', start);
            if (end == std::string_view::npos) {
                end = sv.size();
            }
            auto part = sv.substr(start, end - start);
            while (!part.empty() && std::isspace(static_cast<unsigned char>(part.front()))) {
                part.remove_prefix(1);
            }
            while (!part.empty() && std::isspace(static_cast<unsigned char>(part.back()))) {
                part.remove_suffix(1);
            }
            if (!part.empty()) {
                out.emplace_back(part);
            }
            start = end + 1;
        }
        return out;
    }

    bool RenderSlotGrid(const char* a_id, std::vector<std::uint32_t>& a_slots)
    {
        bool changed = false;
        if (ImGuiMCP::BeginTable(a_id, 4, ImGuiMCP::ImGuiTableFlags_SizingStretchSame)) {
            for (std::uint32_t slot = 30; slot <= 61; ++slot) {
                ImGuiMCP::TableNextColumn();
                auto it = std::find(a_slots.begin(), a_slots.end(), slot);
                bool checked = (it != a_slots.end());

                char label[48];
                if (const char* name = GetSlotShortName(slot)) {
                    std::snprintf(label, sizeof(label), "%s", name);
                } else {
                    std::snprintf(label, sizeof(label), "Slot %u", slot);
                }

                if (ImGuiMCP::Checkbox(label, &checked)) {
                    if (checked && it == a_slots.end()) {
                        a_slots.push_back(slot);
                        std::sort(a_slots.begin(), a_slots.end());
                    } else if (!checked && it != a_slots.end()) {
                        a_slots.erase(it);
                    }
                    changed = true;
                }
            }
            ImGuiMCP::EndTable();
        }
        return changed;
    }

    struct RuleTextBuffers
    {
        std::array<char, 512> ignoreTrigKw{};
        std::array<char, 512> ignoreTrigForms{};
        std::array<char, 512> ignoreHideKw{};
        std::array<char, 512> ignoreHideForms{};
        bool initialized = false;

        void SyncFrom(const RuleConfig& a_rule)
        {
            auto copyStr = [](std::array<char, 512>& dst, const std::vector<std::string>& src) {
                const auto joined = JoinStrings(src);
                std::snprintf(dst.data(), dst.size(), "%s", joined.c_str());
            };
            copyStr(ignoreTrigKw, a_rule.ignoreTriggerKeywords);
            copyStr(ignoreTrigForms, a_rule.ignoreTriggerFormsRaw);
            copyStr(ignoreHideKw, a_rule.ignoreHideKeywords);
            copyStr(ignoreHideForms, a_rule.ignoreHideFormsRaw);
            initialized = true;
        }
    };

    std::vector<RuleTextBuffers> g_ruleBuffers;

    void __stdcall RenderSettingsPage()
    {
        auto& config = Config::GetSingleton();

        // Top action bar
        if (ImGuiMCP::Button("Save to INI")) {
            config.Save();
            g_statusMessage = "Saved to " + config.GetIniPath().string();
        }
        ImGuiMCP::SameLine();
        if (ImGuiMCP::Button("Apply / Refresh")) {
            QueueRefreshAll();
            g_statusMessage = "Refreshed all actors.";
        }
        ImGuiMCP::SameLine();
        if (ImGuiMCP::Button("Reload INI")) {
            config.Reload();
            g_ruleBuffers.clear();
            QueueRefreshAll();
            g_statusMessage = "Reloaded from INI.";
        }

        if (!g_statusMessage.empty()) {
            ImGuiMCP::SameLine();
            ImGuiMCP::TextColored(ImGuiMCP::ImVec4{ 0.4f, 0.9f, 0.4f, 1.0f }, "%s", g_statusMessage.c_str());
        }

        ImGuiMCP::Separator();

        // Compact general settings
        bool enabled = config.IsEnabled();
        if (ImGuiMCP::Checkbox("Enabled", &enabled)) {
            config.SetEnabled(enabled);
            QueueRefreshAll();
        }
        ImGuiMCP::SameLine();
        bool applyPlayer = config.ApplyToPlayer();
        if (ImGuiMCP::Checkbox("Apply to Player", &applyPlayer)) {
            config.SetApplyToPlayer(applyPlayer);
            QueueRefreshAll();
        }
        ImGuiMCP::SameLine();
        bool applyNPCs = config.ApplyToNPCs();
        if (ImGuiMCP::Checkbox("Apply to NPCs", &applyNPCs)) {
            config.SetApplyToNPCs(applyNPCs);
            QueueRefreshAll();
        }
        ImGuiMCP::SameLine();
        bool ignoreNonPlayable = config.IgnoreNonPlayableTriggers();
        if (ImGuiMCP::Checkbox("Ignore Non-Playable Triggers", &ignoreNonPlayable)) {
            config.SetIgnoreNonPlayableTriggers(ignoreNonPlayable);
            QueueRefreshAll();
        }

        int hotkey = static_cast<int>(config.GetToggleHotkey());
        if (ImGuiMCP::InputInt("Toggle Hotkey (DXScanCode, 0 = off)", &hotkey)) {
            if (hotkey < 0) {
                hotkey = 0;
            }
            config.SetToggleHotkey(static_cast<std::uint32_t>(hotkey));
        }

        ImGuiMCP::Separator();

        // Group tabs: Nipples | Belly | Labia
        auto rules = config.GetRules();
        if (g_ruleBuffers.size() != rules.size()) {
            g_ruleBuffers.resize(rules.size());
        }

        if (ImGuiMCP::BeginTabBar("PiercingGroups")) {
            for (std::size_t i = 0; i < rules.size(); ++i) {
                auto& rule = rules[i];
                auto& buf = g_ruleBuffers[i];
                if (!buf.initialized) {
                    buf.SyncFrom(rule);
                }

                const char* tabTitle = GetRuleDisplayName(rule.name);
                if (ImGuiMCP::BeginTabItem(tabTitle)) {
                    ImGuiMCP::PushID(static_cast<int>(i));
                    bool ruleChanged = false;

                    if (ImGuiMCP::Checkbox("Rule Enabled", &rule.enabled)) {
                        ruleChanged = true;
                    }
                    ImGuiMCP::SameLine();
                    ImGuiMCP::TextColored(
                        ImGuiMCP::ImVec4{ 0.7f, 0.85f, 1.0f, 1.0f },
                        "  Triggers: [%s]  ->  Hide: [%s]",
                        FormatSlots(rule.triggerSlots).c_str(),
                        FormatSlots(rule.hideSlots).c_str());

                    if (ImGuiMCP::CollapsingHeader("Trigger Slots (what covers this area)", ImGuiMCP::ImGuiTreeNodeFlags_DefaultOpen)) {
                        if (RenderSlotGrid("TriggerGrid", rule.triggerSlots)) {
                            ruleChanged = true;
                        }
                    }

                    if (ImGuiMCP::CollapsingHeader("Hide Slots (piercing slots to hide)", ImGuiMCP::ImGuiTreeNodeFlags_DefaultOpen)) {
                        if (RenderSlotGrid("HideGrid", rule.hideSlots)) {
                            ruleChanged = true;
                        }
                    }

                    if (ImGuiMCP::CollapsingHeader("Exclusions")) {
                        ImGuiMCP::Text("Comma-separated Keywords (EditorID) or Forms (Plugin.esp|0xID, 0xID, Plugin.esp):");
                        bool exclChanged = false;
                        exclChanged |= ImGuiMCP::InputText("Ignore Trigger Keywords", buf.ignoreTrigKw.data(), buf.ignoreTrigKw.size());
                        exclChanged |= ImGuiMCP::InputText("Ignore Trigger Forms", buf.ignoreTrigForms.data(), buf.ignoreTrigForms.size());
                        ImGuiMCP::Separator();
                        exclChanged |= ImGuiMCP::InputText("Ignore Hide Keywords", buf.ignoreHideKw.data(), buf.ignoreHideKw.size());
                        exclChanged |= ImGuiMCP::InputText("Ignore Hide Forms", buf.ignoreHideForms.data(), buf.ignoreHideForms.size());

                        if (ImGuiMCP::Button("Apply Exclusions") || exclChanged) {
                            rule.ignoreTriggerKeywords = SplitStrings(buf.ignoreTrigKw.data());
                            rule.ignoreTriggerFormsRaw = SplitStrings(buf.ignoreTrigForms.data());
                            rule.ignoreHideKeywords = SplitStrings(buf.ignoreHideKw.data());
                            rule.ignoreHideFormsRaw = SplitStrings(buf.ignoreHideForms.data());
                            ruleChanged = true;
                        }
                    }

                    if (ruleChanged) {
                        config.SetRule(i, rule);
                        QueueRefreshAll();
                    }

                    ImGuiMCP::PopID();
                    ImGuiMCP::EndTabItem();
                }
            }
            ImGuiMCP::EndTabBar();
        }
    }

    void AddSlotToRule(std::size_t a_ruleIdx, bool a_isTrigger, std::uint32_t a_slot)
    {
        auto& config = Config::GetSingleton();
        auto rules = config.GetRules();
        if (a_ruleIdx >= rules.size()) {
            return;
        }
        auto& vec = a_isTrigger ? rules[a_ruleIdx].triggerSlots : rules[a_ruleIdx].hideSlots;
        if (std::find(vec.begin(), vec.end(), a_slot) == vec.end()) {
            vec.push_back(a_slot);
            std::sort(vec.begin(), vec.end());
            config.SetRule(a_ruleIdx, rules[a_ruleIdx]);
            QueueRefreshAll();
        }
    }

    void AddFormExclusionToRule(std::size_t a_ruleIdx, bool a_isTrigger, const std::string& a_entry)
    {
        auto& config = Config::GetSingleton();
        auto rules = config.GetRules();
        if (a_ruleIdx >= rules.size()) {
            return;
        }
        auto& vec = a_isTrigger ? rules[a_ruleIdx].ignoreTriggerFormsRaw : rules[a_ruleIdx].ignoreHideFormsRaw;
        if (std::find(vec.begin(), vec.end(), a_entry) == vec.end()) {
            vec.push_back(a_entry);
            config.SetRule(a_ruleIdx, rules[a_ruleIdx]);
            if (a_ruleIdx < g_ruleBuffers.size()) {
                g_ruleBuffers[a_ruleIdx].SyncFrom(rules[a_ruleIdx]);
            }
            QueueRefreshAll();
        }
    }

    std::string FormatFormEntry(const RE::TESForm* a_form)
    {
        if (!a_form) {
            return {};
        }
        char buf[128];
        if (const auto* file = a_form->GetFile(0); file && file->fileName[0] != '\0') {
            const auto localID = a_form->GetLocalFormID();
            std::snprintf(buf, sizeof(buf), "%s|0x%X", file->fileName, localID);
        } else {
            std::snprintf(buf, sizeof(buf), "0x%08X", a_form->GetFormID());
        }
        return std::string{ buf };
    }

    void __stdcall RenderInspectorPage()
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) {
            ImGuiMCP::Text("Player not loaded.");
            return;
        }

        const auto biped = player->GetBiped(false);
        if (!biped) {
            ImGuiMCP::Text("Player 3D biped not loaded.");
            return;
        }

        const auto rules = Config::GetSingleton().GetRules();
        if (g_inspectorTargetRule >= rules.size()) {
            g_inspectorTargetRule = 0;
        }

        ImGuiMCP::Text("Target Group:");
        for (std::size_t r = 0; r < rules.size(); ++r) {
            ImGuiMCP::SameLine();
            const bool selected = (g_inspectorTargetRule == r);
            std::string btnLabel = selected
                ? std::string("[ ") + GetRuleDisplayName(rules[r].name) + " ]"
                : std::string(GetRuleDisplayName(rules[r].name));
            if (ImGuiMCP::Button(btnLabel.c_str())) {
                g_inspectorTargetRule = r;
            }
        }

        ImGuiMCP::Separator();

        if (ImGuiMCP::BeginTable("InspectorTable", 5, ImGuiMCP::ImGuiTableFlags_Borders | ImGuiMCP::ImGuiTableFlags_RowBg)) {
            ImGuiMCP::TableSetupColumn("Slot");
            ImGuiMCP::TableSetupColumn("FormID");
            ImGuiMCP::TableSetupColumn("Plugin");
            ImGuiMCP::TableSetupColumn("Name");
            ImGuiMCP::TableSetupColumn("Quick Actions");
            ImGuiMCP::TableHeadersRow();

            for (std::uint32_t idx = 0; idx < 32; ++idx) {
                const auto& obj = biped->objects[idx];
                if (!obj.item) {
                    continue;
                }

                const std::uint32_t slot = idx + 30;
                const auto formID = obj.item->GetFormID();
                if (formID == 0x00000D64 || formID == 0x00000D67) {
                    continue;
                }

                const auto* file = obj.item->GetFile(0);
                const char* pluginName = (file && file->fileName[0] != '\0') ? file->fileName : "<dynamic>";
                const char* itemName = obj.item->GetName();
                if (!itemName || itemName[0] == '\0') {
                    itemName = "<unnamed>";
                }

                ImGuiMCP::PushID(static_cast<int>(slot));
                ImGuiMCP::TableNextRow();

                ImGuiMCP::TableNextColumn();
                ImGuiMCP::Text("%u", slot);

                ImGuiMCP::TableNextColumn();
                ImGuiMCP::Text("%08X", formID);

                ImGuiMCP::TableNextColumn();
                ImGuiMCP::Text("%s", pluginName);

                ImGuiMCP::TableNextColumn();
                ImGuiMCP::Text("%s%s", itemName, obj.partClone ? "" : " (no 3D)");

                ImGuiMCP::TableNextColumn();
                const auto formEntry = FormatFormEntry(obj.item);
                if (ImGuiMCP::Button("+Trigger")) {
                    AddSlotToRule(g_inspectorTargetRule, true, slot);
                }
                ImGuiMCP::SameLine();
                if (ImGuiMCP::Button("+Hide")) {
                    AddSlotToRule(g_inspectorTargetRule, false, slot);
                }
                ImGuiMCP::SameLine();
                if (ImGuiMCP::Button("+ExclTrig")) {
                    AddFormExclusionToRule(g_inspectorTargetRule, true, formEntry);
                }
                ImGuiMCP::SameLine();
                if (ImGuiMCP::Button("+ExclHide")) {
                    AddFormExclusionToRule(g_inspectorTargetRule, false, formEntry);
                }

                ImGuiMCP::PopID();
            }

            ImGuiMCP::EndTable();
        }
    }
}

namespace Menu
{
    void Register()
    {
#ifdef DISABLE_SKSE_MENU_FRAMEWORK
        logger::info("SKSE Menu Framework support disabled in this build.");
        return;
#else
        if (!SKSEMenuFramework::IsInstalled()) {
            logger::info("SKSE Menu Framework not detected; skipping in-game menu registration.");
            return;
        }

        SKSEMenuFramework::SetSection("Hide Piercing");
        SKSEMenuFramework::AddSectionItem("Settings & Rules", RenderSettingsPage);
        SKSEMenuFramework::AddSectionItem("Equipped Slots Inspector", RenderInspectorPage);

        logger::info("Registered SKSE Menu Framework section 'Hide Piercing'.");
#endif
    }
}
