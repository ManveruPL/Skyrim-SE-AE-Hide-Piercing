#include "Events.h"
#include "Config.h"
#include "SlotHider.h"

#include <mutex>
#include <unordered_map>

namespace
{
    std::mutex g_retryMutex;
    std::unordered_map<RE::FormID, std::pair<RE::ActorHandle, int>> g_pendingRetries;

    void StepRetryTask(RE::FormID a_formID)
    {
        RE::ActorHandle handle;
        bool keepGoing = false;
        {
            std::scoped_lock lock{ g_retryMutex };
            auto it = g_pendingRetries.find(a_formID);
            if (it == g_pendingRetries.end()) {
                return;
            }
            handle = it->second.first;
            it->second.second -= 1;
            if (it->second.second <= 0) {
                g_pendingRetries.erase(it);
            } else {
                keepGoing = true;
            }
        }

        if (auto actor = handle.get()) {
            SlotHider::UpdateActor(actor.get());
        } else {
            std::scoped_lock lock{ g_retryMutex };
            g_pendingRetries.erase(a_formID);
            return;
        }

        if (keepGoing) {
            if (auto* taskInterface = SKSE::GetTaskInterface()) {
                taskInterface->AddTask([a_formID]() {
                    StepRetryTask(a_formID);
                });
            }
        }
    }

    void QueueActorUpdate(RE::Actor* a_actor, int a_retryFrames = 15)
    {
        if (!a_actor) {
            return;
        }

        SlotHider::UpdateActor(a_actor);

        if (a_retryFrames <= 0) {
            return;
        }

        const auto formID = a_actor->GetFormID();
        const auto handle = a_actor->GetHandle();
        bool startChain = false;
        {
            std::scoped_lock lock{ g_retryMutex };
            auto [it, inserted] = g_pendingRetries.emplace(formID, std::make_pair(handle, a_retryFrames));
            if (inserted) {
                startChain = true;
            } else {
                it->second.first = handle;
                if (it->second.second < a_retryFrames) {
                    it->second.second = a_retryFrames;
                }
            }
        }

        if (startChain) {
            if (auto* taskInterface = SKSE::GetTaskInterface()) {
                taskInterface->AddTask([formID]() {
                    StepRetryTask(formID);
                });
            }
        }
    }

    class EquipEventSink final : public RE::BSTEventSink<RE::TESEquipEvent>
    {
    public:
        static EquipEventSink* GetSingleton()
        {
            static EquipEventSink singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESEquipEvent* a_event,
            RE::BSTEventSource<RE::TESEquipEvent>*) override
        {
            if (a_event && a_event->actor) {
                if (auto* actor = a_event->actor->As<RE::Actor>()) {
                    QueueActorUpdate(actor);
                }
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    class ObjectLoadedEventSink final : public RE::BSTEventSink<RE::TESObjectLoadedEvent>
    {
    public:
        static ObjectLoadedEventSink* GetSingleton()
        {
            static ObjectLoadedEventSink singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESObjectLoadedEvent* a_event,
            RE::BSTEventSource<RE::TESObjectLoadedEvent>*) override
        {
            if (a_event && a_event->loaded) {
                if (auto* actor = RE::TESForm::LookupByID<RE::Actor>(a_event->formID)) {
                    QueueActorUpdate(actor);
                }
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    class MenuOpenCloseEventSink final : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
    {
    public:
        static MenuOpenCloseEventSink* GetSingleton()
        {
            static MenuOpenCloseEventSink singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::MenuOpenCloseEvent* a_event,
            RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
        {
            if (a_event && !a_event->opening) {
                const auto& name = a_event->menuName;
                if (name == RE::InventoryMenu::MENU_NAME ||
                    name == RE::ContainerMenu::MENU_NAME ||
                    name == RE::FavoritesMenu::MENU_NAME ||
                    name == RE::BarterMenu::MENU_NAME ||
                    name == RE::GiftMenu::MENU_NAME ||
                    name == RE::RaceSexMenu::MENU_NAME) {
                    if (auto* player = RE::PlayerCharacter::GetSingleton()) {
                        QueueActorUpdate(player, 10);
                    }
                }
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    class InputEventSink final : public RE::BSTEventSink<RE::InputEvent*>
    {
    public:
        static InputEventSink* GetSingleton()
        {
            static InputEventSink singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            RE::InputEvent* const* a_event,
            RE::BSTEventSource<RE::InputEvent*>*) override
        {
            if (!a_event) {
                return RE::BSEventNotifyControl::kContinue;
            }

            const auto hotkey = Config::GetSingleton().GetToggleHotkey();
            if (hotkey == 0) {
                return RE::BSEventNotifyControl::kContinue;
            }

            if (auto* ui = RE::UI::GetSingleton(); ui && ui->GameIsPaused()) {
                return RE::BSEventNotifyControl::kContinue;
            }

            for (const auto* event = *a_event; event; event = event->next) {
                if (event->GetEventType() != RE::INPUT_EVENT_TYPE::kButton) {
                    continue;
                }
                const auto* button = event->AsButtonEvent();
                if (!button || !button->IsDown()) {
                    continue;
                }
                if (button->GetDevice() == RE::INPUT_DEVICE::kKeyboard && button->GetIDCode() == hotkey) {
                    const bool nowEnabled = Config::GetSingleton().ToggleEnabled();
                    if (auto* taskInterface = SKSE::GetTaskInterface()) {
                        taskInterface->AddTask([]() {
                            SlotHider::UpdateAllActors();
                        });
                    }
                    logger::info("Hotkey {} pressed -> Enabled = {}", hotkey, nowEnabled);
                }
            }

            return RE::BSEventNotifyControl::kContinue;
        }
    };
}

namespace Events
{
    void Register()
    {
        if (auto* holder = RE::ScriptEventSourceHolder::GetSingleton()) {
            holder->AddEventSink(EquipEventSink::GetSingleton());
            holder->AddEventSink(ObjectLoadedEventSink::GetSingleton());
            logger::info("Registered TESEquipEvent and TESObjectLoadedEvent sinks.");
        } else {
            logger::error("Failed to get ScriptEventSourceHolder.");
        }

        if (auto* ui = RE::UI::GetSingleton()) {
            ui->AddEventSink<RE::MenuOpenCloseEvent>(MenuOpenCloseEventSink::GetSingleton());
            logger::info("Registered MenuOpenCloseEvent sink.");
        }
    }

    void RegisterInput()
    {
        if (auto* inputMgr = RE::BSInputDeviceManager::GetSingleton()) {
            inputMgr->AddEventSink(InputEventSink::GetSingleton());
            logger::info("Registered InputEvent sink.");
        } else {
            logger::warn("Failed to get BSInputDeviceManager.");
        }
    }
}
