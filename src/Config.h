#pragma once

#include <cstdint>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

struct RuleConfig
{
    std::string name;
    bool enabled = true;

    std::vector<std::uint32_t> triggerSlots;
    std::vector<std::uint32_t> hideSlots;

    std::vector<std::string> ignoreTriggerKeywords;
    std::vector<std::string> ignoreTriggerFormsRaw;
    std::vector<std::string> ignoreHideKeywords;
    std::vector<std::string> ignoreHideFormsRaw;

    std::unordered_set<RE::FormID> ignoredTriggerKeywordIDs;
    std::unordered_set<RE::FormID> ignoredTriggerFormIDs;
    std::unordered_set<std::string> ignoredTriggerPlugins;

    std::unordered_set<RE::FormID> ignoredHideKeywordIDs;
    std::unordered_set<RE::FormID> ignoredHideFormIDs;
    std::unordered_set<std::string> ignoredHidePlugins;

    [[nodiscard]] std::vector<std::uint32_t> GetTriggerBipedIndices() const;
    [[nodiscard]] std::vector<std::uint32_t> GetHideBipedIndices() const;
    [[nodiscard]] bool IsTriggerArmorIgnored(const RE::TESObjectARMO* a_armor) const;
    [[nodiscard]] bool IsHideArmorIgnored(const RE::TESObjectARMO* a_armor) const;
};

class Config
{
public:
    static Config& GetSingleton()
    {
        static Config instance;
        return instance;
    }

    void Load(const std::filesystem::path& a_path);
    void Save(const std::filesystem::path& a_path) const;
    void Save() const;
    void Reload();
    void ResolveForms();

    [[nodiscard]] bool IsEnabled() const;
    void SetEnabled(bool a_enabled);
    bool ToggleEnabled();

    [[nodiscard]] bool ApplyToPlayer() const;
    void SetApplyToPlayer(bool a_apply);

    [[nodiscard]] bool ApplyToNPCs() const;
    void SetApplyToNPCs(bool a_apply);

    [[nodiscard]] bool IgnoreNonPlayableTriggers() const;
    void SetIgnoreNonPlayableTriggers(bool a_ignore);

    [[nodiscard]] std::uint32_t GetToggleHotkey() const;
    void SetToggleHotkey(std::uint32_t a_hotkey);

    [[nodiscard]] std::vector<RuleConfig> GetRules() const;
    void SetRule(std::size_t a_index, RuleConfig a_rule);

    [[nodiscard]] bool IsBuiltInNudeForm(RE::FormID a_formID) const;

    [[nodiscard]] static constexpr std::optional<std::uint32_t> SkyrimSlotToBipedIndex(std::uint32_t a_slot) noexcept
    {
        if (a_slot >= 30 && a_slot <= 61) {
            return a_slot - 30;
        }
        return std::nullopt;
    }

    [[nodiscard]] const std::filesystem::path& GetIniPath() const noexcept { return _iniPath; }

private:
    Config() = default;

    void InitDefaultRules();

    static std::vector<std::uint32_t> ParseSlotList(std::string_view a_text);
    static std::vector<std::string> ParseStringList(std::string_view a_text);
    static std::string FormatSlotList(const std::vector<std::uint32_t>& a_slots);
    static std::string FormatStringList(const std::vector<std::string>& a_items);
    static std::string ToLower(std::string_view a_text);

    static bool MatchesExclusion(
        const RE::TESObjectARMO* a_armor,
        const std::unordered_set<RE::FormID>& a_keywordIDs,
        const std::unordered_set<RE::FormID>& a_formIDs,
        const std::unordered_set<std::string>& a_plugins);

    static void ResolveExclusionLists(
        RE::TESDataHandler* a_dataHandler,
        const std::vector<std::string>& a_keywordsRaw,
        const std::vector<std::string>& a_formsRaw,
        std::unordered_set<RE::FormID>& a_keywordIDsOut,
        std::unordered_set<RE::FormID>& a_formIDsOut,
        std::unordered_set<std::string>& a_pluginsOut);

    mutable std::mutex _mutex;
    std::filesystem::path _iniPath;

    bool _enabled = true;
    bool _applyToPlayer = true;
    bool _applyToNPCs = true;
    bool _ignoreNonPlayableTriggers = true;
    std::uint32_t _toggleHotkey = 0;

    std::vector<RuleConfig> _rules;
    std::unordered_set<RE::FormID> _builtInNudeFormIDs;
};
