#include "Events.h"
#include "Config.h"
#include "SlotHider.h"

namespace
{
    void QueueActorUpdate(RE::Actor* a_actor)
    {
        if (!a_actor) {
            return;
        }

        SlotHider::UpdateActor(a_actor);

        const auto handle = a_actor->GetHandle();
        if (auto* taskInterface = SKSE::GetTaskInterface()) {
            taskInterface->AddTask([handle]() {
                if (auto actor = handle.get()) {
                    SlotHider::UpdateActor(actor.get());
                }
            });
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
