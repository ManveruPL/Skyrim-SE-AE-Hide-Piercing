#include "Config.h"

#include <SimpleIni.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <sstream>

namespace
{
    std::string Trim(std::string_view a_sv)
    {
        while (!a_sv.empty() && std::isspace(static_cast<unsigned char>(a_sv.front()))) {
            a_sv.remove_prefix(1);
        }
        while (!a_sv.empty() && std::isspace(static_cast<unsigned char>(a_sv.back()))) {
            a_sv.remove_suffix(1);
        }
        return std::string{ a_sv };
    }

    std::optional<std::uint32_t> ParseHexOrDec(std::string_view a_sv)
    {
        auto s = Trim(a_sv);
        if (s.empty()) {
            return std::nullopt;
        }

        int base = 10;
        if (s.size() > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
            s = s.substr(2);
            base = 16;
        }

        std::uint32_t value = 0;
        auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), value, base);
        if (ec != std::errc{} || ptr != s.data() + s.size()) {
            return std::nullopt;
        }
        return value;
    }
}

std::vector<std::uint32_t> RuleConfig::GetTriggerBipedIndices() const
{
    std::vector<std::uint32_t> indices;
    indices.reserve(triggerSlots.size());
    for (const auto slot : triggerSlots) {
        if (auto idx = Config::SkyrimSlotToBipedIndex(slot); idx.has_value()) {
            indices.push_back(*idx);
        }
    }
    return indices;
}

std::vector<std::uint32_t> RuleConfig::GetHideBipedIndices() const
{
    std::vector<std::uint32_t> indices;
    indices.reserve(hideSlots.size());
    for (const auto slot : hideSlots) {
        if (auto idx = Config::SkyrimSlotToBipedIndex(slot); idx.has_value()) {
            indices.push_back(*idx);
        }
    }
    return indices;
}

bool RuleConfig::IsTriggerArmorIgnored(const RE::TESObjectARMO* a_armor) const
{
    if (!a_armor) {
        return false;
    }
    if (ignoredTriggerFormIDs.contains(a_armor->GetFormID())) {
        return true;
    }
    if (!ignoredTriggerPlugins.empty()) {
        if (const auto* file = a_armor->GetFile(0); file && file->fileName[0] != '\0') {
            std::string pluginName{ file->fileName };
            std::transform(pluginName.begin(), pluginName.end(), pluginName.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            if (ignoredTriggerPlugins.contains(pluginName)) {
                return true;
            }
        }
    }
    if (!ignoredTriggerKeywordIDs.empty()) {
        for (std::uint32_t i = 0; i < a_armor->numKeywords; ++i) {
            if (const auto* kw = a_armor->keywords ? a_armor->keywords[i] : nullptr) {
                if (ignoredTriggerKeywordIDs.contains(kw->GetFormID())) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool RuleConfig::IsHideArmorIgnored(const RE::TESObjectARMO* a_armor) const
{
    if (!a_armor) {
        return false;
    }
    if (ignoredHideFormIDs.contains(a_armor->GetFormID())) {
        return true;
    }
    if (!ignoredHidePlugins.empty()) {
        if (const auto* file = a_armor->GetFile(0); file && file->fileName[0] != '\0') {
            std::string pluginName{ file->fileName };
            std::transform(pluginName.begin(), pluginName.end(), pluginName.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            if (ignoredHidePlugins.contains(pluginName)) {
                return true;
            }
        }
    }
    if (!ignoredHideKeywordIDs.empty()) {
        for (std::uint32_t i = 0; i < a_armor->numKeywords; ++i) {
            if (const auto* kw = a_armor->keywords ? a_armor->keywords[i] : nullptr) {
                if (ignoredHideKeywordIDs.contains(kw->GetFormID())) {
                    return true;
                }
            }
        }
    }
    return false;
}

std::string Config::ToLower(std::string_view a_text)
{
    std::string out{ a_text };
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

std::vector<std::uint32_t> Config::ParseSlotList(std::string_view a_text)
{
    std::vector<std::uint32_t> result;
    std::size_t start = 0;
    while (start < a_text.size()) {
        auto end = a_text.find(',', start);
        if (end == std::string_view::npos) {
            end = a_text.size();
        }
        if (auto val = ParseHexOrDec(a_text.substr(start, end - start)); val.has_value()) {
            if (SkyrimSlotToBipedIndex(*val).has_value()) {
                if (std::find(result.begin(), result.end(), *val) == result.end()) {
                    result.push_back(*val);
                }
            } else {
                logger::warn("Ignoring out-of-range slot {} (valid range: 30-61)", *val);
            }
        }
        start = end + 1;
    }
    return result;
}

std::vector<std::string> Config::ParseStringList(std::string_view a_text)
{
    std::vector<std::string> result;
    std::size_t start = 0;
    while (start < a_text.size()) {
        auto end = a_text.find(',', start);
        if (end == std::string_view::npos) {
            end = a_text.size();
        }
        auto item = Trim(a_text.substr(start, end - start));
        if (!item.empty()) {
            result.push_back(std::move(item));
        }
        start = end + 1;
    }
    return result;
}

std::string Config::FormatSlotList(const std::vector<std::uint32_t>& a_slots)
{
    std::ostringstream oss;
    for (std::size_t i = 0; i < a_slots.size(); ++i) {
        if (i > 0) {
            oss << ", ";
        }
        oss << a_slots[i];
    }
    return oss.str();
}

std::string Config::FormatStringList(const std::vector<std::string>& a_items)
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

void Config::InitDefaultRules()
{
    _rules.clear();

    RuleConfig nipplesRule;
    nipplesRule.name = "NipplesRule";
    nipplesRule.enabled = true;
    nipplesRule.triggerSlots = { 32 };
    nipplesRule.hideSlots = { 55, 56 };
    _rules.push_back(std::move(nipplesRule));

    RuleConfig bellyRule;
    bellyRule.name = "BellyRule";
    bellyRule.enabled = true;
    bellyRule.triggerSlots = { 32 };
    bellyRule.hideSlots = { 48 };
    _rules.push_back(std::move(bellyRule));

    RuleConfig labiaRule;
    labiaRule.name = "LabiaRule";
    labiaRule.enabled = true;
    labiaRule.triggerSlots = { 49 };
    labiaRule.hideSlots = { 58 };
    _rules.push_back(std::move(labiaRule));
}

void Config::Load(const std::filesystem::path& a_path)
{
    std::scoped_lock lock{ _mutex };
    _iniPath = a_path;
    InitDefaultRules();

    CSimpleIniA ini;
    ini.SetUnicode();

    if (!std::filesystem::exists(a_path)) {
        logger::info("Config file not found at '{}', using defaults.", a_path.string());
        return;
    }

    const auto rc = ini.LoadFile(a_path.c_str());
    if (rc < 0) {
        logger::error("Failed to load config file '{}' (error {}).", a_path.string(), rc);
        return;
    }

    _enabled = ini.GetBoolValue("General", "Enabled", true);
    _applyToPlayer = ini.GetBoolValue("General", "ApplyToPlayer", true);
    _applyToNPCs = ini.GetBoolValue("General", "ApplyToNPCs", true);
    _ignoreNonPlayableTriggers = ini.GetBoolValue("General", "IgnoreNonPlayableTriggers", true);
    _toggleHotkey = static_cast<std::uint32_t>(ini.GetLongValue("General", "ToggleHotkey", 0));

    auto loadRuleSection = [&](const char* a_section, RuleConfig& a_rule) {
        a_rule.enabled = ini.GetBoolValue(a_section, "Enabled", a_rule.enabled);
        if (const char* val = ini.GetValue(a_section, "TriggerSlots", nullptr)) {
            a_rule.triggerSlots = ParseSlotList(val);
        }
        if (const char* val = ini.GetValue(a_section, "HideSlots", nullptr)) {
            a_rule.hideSlots = ParseSlotList(val);
        }
        if (const char* val = ini.GetValue(a_section, "IgnoreTriggerKeywords", nullptr)) {
            a_rule.ignoreTriggerKeywords = ParseStringList(val);
        }
        if (const char* val = ini.GetValue(a_section, "IgnoreTriggerForms", nullptr)) {
            a_rule.ignoreTriggerFormsRaw = ParseStringList(val);
        }
        if (const char* val = ini.GetValue(a_section, "IgnoreHideKeywords", nullptr)) {
            a_rule.ignoreHideKeywords = ParseStringList(val);
        }
        if (const char* val = ini.GetValue(a_section, "IgnoreHideForms", nullptr)) {
            a_rule.ignoreHideFormsRaw = ParseStringList(val);
        }
    };

    const bool hasThreeGroupSections =
        ini.GetSectionSize("NipplesRule") >= 0 ||
        ini.GetSectionSize("BellyRule") >= 0 ||
        ini.GetSectionSize("LabiaRule") >= 0;

    if (hasThreeGroupSections) {
        if (ini.GetSectionSize("NipplesRule") >= 0) {
            loadRuleSection("NipplesRule", _rules[0]);
        }
        if (ini.GetSectionSize("BellyRule") >= 0) {
            loadRuleSection("BellyRule", _rules[1]);
        }
        if (ini.GetSectionSize("LabiaRule") >= 0) {
            loadRuleSection("LabiaRule", _rules[2]);
        }
    } else if (ini.GetSectionSize("BodyRule") >= 0 || ini.GetSectionSize("PantiesRule") >= 0) {
        // Fallback from 2-rule INI
        if (ini.GetSectionSize("BodyRule") >= 0) {
            loadRuleSection("BodyRule", _rules[0]);
            _rules[0].name = "NipplesRule";
            _rules[1] = _rules[0];
            _rules[1].name = "BellyRule";
        }
        if (ini.GetSectionSize("PantiesRule") >= 0) {
            loadRuleSection("PantiesRule", _rules[2]);
            _rules[2].name = "LabiaRule";
        }
    } else if (ini.GetSectionSize("Rules") >= 0) {
        // Legacy fallback for single-rule INI
        loadRuleSection("Rules", _rules[0]);
        if (const char* val = ini.GetValue("Exclusions", "IgnoreTriggerKeywords", nullptr)) {
            _rules[0].ignoreTriggerKeywords = ParseStringList(val);
        }
        if (const char* val = ini.GetValue("Exclusions", "IgnoreForms", nullptr)) {
            _rules[0].ignoreTriggerFormsRaw = ParseStringList(val);
        }
    }

    logger::info("Loaded config: Enabled={}, ApplyToPlayer={}, ApplyToNPCs={}, Hotkey={}",
        _enabled, _applyToPlayer, _applyToNPCs, _toggleHotkey);
    for (const auto& r : _rules) {
        logger::info("  Rule [{}] Enabled={}, Trigger=[{}], Hide=[{}]",
            r.name, r.enabled, FormatSlotList(r.triggerSlots), FormatSlotList(r.hideSlots));
    }
}

void Config::Save(const std::filesystem::path& a_path) const
{
    std::scoped_lock lock{ _mutex };

    CSimpleIniA ini;
    ini.SetUnicode();
    if (std::filesystem::exists(a_path)) {
        ini.LoadFile(a_path.c_str());
    }

    ini.SetBoolValue("General", "Enabled", _enabled);
    ini.SetBoolValue("General", "ApplyToPlayer", _applyToPlayer);
    ini.SetBoolValue("General", "ApplyToNPCs", _applyToNPCs);
    ini.SetBoolValue("General", "IgnoreNonPlayableTriggers", _ignoreNonPlayableTriggers);
    ini.SetLongValue("General", "ToggleHotkey", static_cast<long>(_toggleHotkey));

    for (const auto& rule : _rules) {
        const char* sec = rule.name.c_str();
        ini.SetBoolValue(sec, "Enabled", rule.enabled);
        ini.SetValue(sec, "TriggerSlots", FormatSlotList(rule.triggerSlots).c_str());
        ini.SetValue(sec, "HideSlots", FormatSlotList(rule.hideSlots).c_str());
        ini.SetValue(sec, "IgnoreTriggerKeywords", FormatStringList(rule.ignoreTriggerKeywords).c_str());
        ini.SetValue(sec, "IgnoreTriggerForms", FormatStringList(rule.ignoreTriggerFormsRaw).c_str());
        ini.SetValue(sec, "IgnoreHideKeywords", FormatStringList(rule.ignoreHideKeywords).c_str());
        ini.SetValue(sec, "IgnoreHideForms", FormatStringList(rule.ignoreHideFormsRaw).c_str());
    }

    if (a_path.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(a_path.parent_path(), ec);
    }

    const auto rc = ini.SaveFile(a_path.c_str());
    if (rc < 0) {
        logger::error("Failed to save config file '{}' (error {}).", a_path.string(), rc);
    } else {
        logger::info("Saved config to '{}'.", a_path.string());
    }
}

void Config::ResolveExclusionLists(
    RE::TESDataHandler* a_dataHandler,
    const std::vector<std::string>& a_keywordsRaw,
    const std::vector<std::string>& a_formsRaw,
    std::unordered_set<RE::FormID>& a_keywordIDsOut,
    std::unordered_set<RE::FormID>& a_formIDsOut,
    std::unordered_set<std::string>& a_pluginsOut)
{
    a_keywordIDsOut.clear();
    a_formIDsOut.clear();
    a_pluginsOut.clear();

    for (const auto& kwName : a_keywordsRaw) {
        if (auto* kw = RE::TESForm::LookupByEditorID<RE::BGSKeyword>(kwName)) {
            a_keywordIDsOut.insert(kw->GetFormID());
            logger::info("Exclusion keyword resolved: '{}' -> {:08X}", kwName, kw->GetFormID());
        } else {
            logger::warn("Exclusion keyword '{}' not found.", kwName);
        }
    }

    for (const auto& entry : a_formsRaw) {
        if (const auto sep = entry.find('|'); sep != std::string::npos) {
            const auto plugin = Trim(std::string_view{ entry }.substr(0, sep));
            const auto idStr = Trim(std::string_view{ entry }.substr(sep + 1));
            if (auto rawId = ParseHexOrDec(idStr); rawId.has_value()) {
                if (const auto formID = a_dataHandler->LookupFormID(*rawId, plugin); formID != 0) {
                    a_formIDsOut.insert(formID);
                    logger::info("Exclusion form resolved: '{}|{:X}' -> {:08X}", plugin, *rawId, formID);
                } else {
                    logger::warn("Exclusion form '{}|{}' could not be resolved.", plugin, idStr);
                }
            }
        } else if (auto rawId = ParseHexOrDec(entry); rawId.has_value()) {
            a_formIDsOut.insert(*rawId);
            logger::info("Exclusion FormID added: {:08X}", *rawId);
        } else {
            a_pluginsOut.insert(ToLower(entry));
            logger::info("Exclusion plugin added: '{}'", entry);
        }
    }
}

void Config::ResolveForms()
{
    std::scoped_lock lock{ _mutex };

    auto* dataHandler = RE::TESDataHandler::GetSingleton();
    if (!dataHandler) {
        logger::warn("TESDataHandler unavailable during ResolveForms.");
        return;
    }

    _builtInNudeFormIDs.clear();
    if (const auto slNude = dataHandler->LookupFormID(0x18715, "SexLab.esm"); slNude != 0) {
        _builtInNudeFormIDs.insert(slNude);
        logger::info("Detected SexLabNudeSuit ({:08X}) -> ignored as naked state.", slNude);
    }
    if (const auto* slNudeEdid = RE::TESForm::LookupByEditorID<RE::TESObjectARMO>("SexLabNudeSuit")) {
        _builtInNudeFormIDs.insert(slNudeEdid->GetFormID());
    }

    for (auto& rule : _rules) {
        ResolveExclusionLists(
            dataHandler,
            rule.ignoreTriggerKeywords,
            rule.ignoreTriggerFormsRaw,
            rule.ignoredTriggerKeywordIDs,
            rule.ignoredTriggerFormIDs,
            rule.ignoredTriggerPlugins);

        ResolveExclusionLists(
            dataHandler,
            rule.ignoreHideKeywords,
            rule.ignoreHideFormsRaw,
            rule.ignoredHideKeywordIDs,
            rule.ignoredHideFormIDs,
            rule.ignoredHidePlugins);
    }
}

bool Config::IsEnabled() const
{
    std::scoped_lock lock{ _mutex };
    return _enabled;
}

void Config::SetEnabled(bool a_enabled)
{
    std::scoped_lock lock{ _mutex };
    _enabled = a_enabled;
}

bool Config::ToggleEnabled()
{
    std::scoped_lock lock{ _mutex };
    _enabled = !_enabled;
    return _enabled;
}

void Config::Save() const
{
    std::filesystem::path pathCopy;
    {
        std::scoped_lock lock{ _mutex };
        pathCopy = _iniPath;
    }
    if (!pathCopy.empty()) {
        Save(pathCopy);
    }
}

void Config::Reload()
{
    std::filesystem::path pathCopy;
    {
        std::scoped_lock lock{ _mutex };
        pathCopy = _iniPath;
    }
    if (!pathCopy.empty()) {
        Load(pathCopy);
        ResolveForms();
    }
}

bool Config::ApplyToPlayer() const
{
    std::scoped_lock lock{ _mutex };
    return _applyToPlayer;
}

void Config::SetApplyToPlayer(bool a_apply)
{
    std::scoped_lock lock{ _mutex };
    _applyToPlayer = a_apply;
}

bool Config::ApplyToNPCs() const
{
    std::scoped_lock lock{ _mutex };
    return _applyToNPCs;
}

void Config::SetApplyToNPCs(bool a_apply)
{
    std::scoped_lock lock{ _mutex };
    _applyToNPCs = a_apply;
}

bool Config::IgnoreNonPlayableTriggers() const
{
    std::scoped_lock lock{ _mutex };
    return _ignoreNonPlayableTriggers;
}

void Config::SetIgnoreNonPlayableTriggers(bool a_ignore)
{
    std::scoped_lock lock{ _mutex };
    _ignoreNonPlayableTriggers = a_ignore;
}

std::uint32_t Config::GetToggleHotkey() const
{
    std::scoped_lock lock{ _mutex };
    return _toggleHotkey;
}

void Config::SetToggleHotkey(std::uint32_t a_hotkey)
{
    std::scoped_lock lock{ _mutex };
    _toggleHotkey = a_hotkey;
}

std::vector<RuleConfig> Config::GetRules() const
{
    std::scoped_lock lock{ _mutex };
    return _rules;
}

void Config::SetRule(std::size_t a_index, RuleConfig a_rule)
{
    {
        std::scoped_lock lock{ _mutex };
        if (a_index >= _rules.size()) {
            return;
        }
        _rules[a_index] = std::move(a_rule);
    }
    ResolveForms();
}

bool Config::IsBuiltInNudeForm(RE::FormID a_formID) const
{
    std::scoped_lock lock{ _mutex };
    return _builtInNudeFormIDs.contains(a_formID);
}
