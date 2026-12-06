# Plan projektu: Hide Piercing (SKSE Plugin)

## 1. Cel moda
Automatyczne, **czysto wizualne** ukrywanie wybranych slotów pancerza (np. kolczyków na sutkach/ciele) zawsze wtedy, gdy postać ma założony przedmiot zajmujący określony slot nadrzędny (domyślnie **slot 32 — Body**).

- Przedmiot **nie jest zdejmowany** z ekwipunku (zachowuje statystyki, zaklęcia i integracje z innymi modami).
- Po zdjęciu ubrania/zbroi (np. podczas mycia się w *Bathing in Skyrim* lub rozbierania w scenach *SexLab*) ukryte elementy natychmiast stają się z powrotem widoczne.
- Brak pliku `.esp` — czysty plugin SKSE (`.dll` + plik konfiguracyjny).

---

## 2. Wymagania i środowisko docelowe
- **Gra:** Skyrim Special Edition / Anniversary Edition (`1.6.x`, `1.7.104+`, wsparcie multi-version przez CommonLibSSE-NG).
- **Zależności w grze:** SKSE64 + Address Library for SKSE Plugins.
- **Narzędzia deweloperskie:**
  - Visual Studio Community (zainstalowane w `C:\Program Files\Microsoft Visual Studio\18\Community`)
  - CMake + Ninja / MSBuild
  - `vcpkg` + **CommonLibSSE-NG** (C++20/23)

---

## 3. Architektura techniczna (jak ma działać w silniku)

### 3.1. Wykrywanie zmian ekwipunku i odświeżania postaci
- Subskrypcja `TESEquipEvent` (reakcja na założenie/zdjęcie pancerza przez gracza i NPC).
- Dodatkowo obsługa `TESObjectLoadedEvent` / `On3DLoaded` (aby ukrycie działało od razu po załadowaniu zapisu, zmianie lokacji lub wejściu NPC w zasięg).

### 3.2. Mechanizm ukrywania wizualnego (bez `UnequipItem`)
1. Dla danego `RE::Actor*` pobieramy aktualny `RE::BipedAnim` (`GetBiped(false)` dla 3. osoby oraz `GetBiped(true)` dla 1. osoby).
2. Sprawdzamy, czy którykolwiek ze slotów z `TriggerSlots` (domyślnie slot `32`, maska bitowa `1 << (32 - 30)`) jest zajęty przez założony `TESObjectARMO` (i nie jest na liście wykluczeń).
3. Dla każdego slotu z `HideSlots` (np. `55`, `60`):
   - Pobieramy przypisany obiekt 3D (`BipedAnim::objects[slotIndex].partClone`, czyli `NiPointer<NiAVObject>`).
   - Jeśli `TriggerSlot` jest zajęty (i spełnione są warunki wykluczeń), ustawiamy `partClone->SetAppCulled(true)` (ukrywa rendering mesha na postaci).
   - Jeśli `TriggerSlot` jest pusty, ustawiamy `partClone->SetAppCulled(false)` (przywraca widoczność).
4. **Opcjonalnie (faza 2 / dopracowanie):** Hook na funkcję silnika odświeżającą `BipedAnim` (np. `BipedAnim::AddObject` / `UpdateArmorAbility`), aby gra nie resetowała flagi `kAppCulled` po zmianie innego slotu (np. założeniu butów lub hełmu).

---

## 4. Konfiguracja (`SKSE\Plugins\HidePiercing.ini` lub `.json`)
Prosty plik konfiguracyjny pozwalający dopasować zachowanie bez rekompilacji:

```ini
[General]
Enabled = true
ApplyToPlayer = true
ApplyToNPCs = true
; Opcjonalny klawisz DXScanCode do ręcznego przełączania (0 = wyłączony)
ToggleHotkey = 0

[Rules]
; Sloty, które wyzwalają ukrywanie (np. 32 = Body)
TriggerSlots = 32
; Sloty, które mają zostać ukryte (np. kolczyki, akcesoria)
HideSlots = 55, 60

[Exclusions]
; Opcjonalne wykluczenia po Keywordzie (np. przezroczysta/skąpa bielizna nie ukrywa kolczyków)
IgnoreTriggerKeywords =
; Opcjonalne wykluczenia konkretnych pluginów lub FormID
IgnoreForms =
```

---

## 5. Struktura projektu
```text
C:\Users\Maneru\Documents\projects\moding\Hide Piercing\
├── PLAN.md
├── CMakeLists.txt
├── vcpkg.json
├── config\
│   └── HidePiercing.ini
├── fomod\
│   ├── info.xml
│   └── ModuleConfig.xml
├── fianl_mod\                # Wyjściowa paczka instalatora FOMOD (.zip/.7z + rozpakowana struktura)
└── src\
    ├── main.cpp              # Punkt wejścia SKSE, rejestracja logów i listenerów
    ├── Config.h / .cpp       # Wczytywanie i zapisywanie HidePiercing.ini
    ├── Events.h / .cpp       # TESEquipEvent, TESObjectLoadedEvent, input hotkey
    ├── SlotHider.h / .cpp    # Logika BipedAnim + SetAppCulled dla 1. i 3. osoby
    └── Menu.h / .cpp         # (Faza 2) Integracja z SKSE Menu Framework
```

---

## 6. Etapy realizacji

### Faza 1: Rdzeń pluginu SKSE + paczka FOMOD
1. **Inicjalizacja projektu CMake + CommonLibSSE-NG:** konfiguracja `CMakeLists.txt`, `vcpkg.json` i pustego szkieletu pluginu kompilującego się do `HidePiercing.dll` (z logowaniem do `SKSE\HidePiercing.log`).
2. **Parser konfiguracji:** obsługa `HidePiercing.ini` (parsowanie list slotów `32`, `55`, `60`, mapowanie numerów slotów Skyrim `30–61` na indeksy `BipedObjectSlot` `0–31`, zapisywanie zmian).
3. **Rdzeń `SlotHider`:** implementacja przechodzenia po `BipedAnim` (3rd person + 1st person) i ustawiania `SetAppCulled(true/false)`.
4. **Obsługa zdarzeń i hooków:** podpięcie `TESEquipEvent`, `TESObjectLoadedEvent` oraz ewentualnego hooka na odświeżanie `BipedAnim`, żeby flaga ukrycia nie znikała przy zmianie innych części garderoby.
5. **Wykluczenia i hotkey:** obsługa `IgnoreTriggerKeywords` / `IgnoreForms` i klawisza szybkiego przełączania.
6. **Budowanie paczki FOMOD w `fianl_mod\`:**
   - Przygotowanie `fomod\info.xml` i `fomod\ModuleConfig.xml` (opcje instalacyjne: np. domyślne presety slotów do ukrywania `55, 60`, wybór włączania dla NPC itp.).
   - Złożenie gotowej paczki instalatora FOMOD (wraz z `SKSE\Plugins\HidePiercing.dll` i `HidePiercing.ini`) do katalogu `fianl_mod\` w folderze projektu.

### Faza 2 (do zrobienia później): Menu ustawień w SKSE Menu Framework
1. **Integracja z SKSE Menu Framework:** podpięcie API **SKSE Menu Framework** (obecnego już jako zależność opcjonalna/wykrywana w runtime, bez twardego wymogu, jeśli ktoś nie używa SMF).
2. **Interfejs wizualny w grze:**
   - Przełączniki `Enabled`, `ApplyToPlayer`, `ApplyToNPCs`.
   - Wizualny wybór slotów wyzwalających (`TriggerSlots`, np. checkboxy dla slotu `32` itd.) i slotów do ukrycia (`HideSlots`, np. `55`, `60` i pozostałe sloty `30–61`).
   - Podgląd aktualnie zajętych slotów na postaci gracza, aby łatwo zidentyfikować slot kolczyków bez SSEEdit.
   - Przypisanie klawisza `ToggleHotkey` oraz zarządzanie wykluczeniami (`IgnoreTriggerKeywords` / `IgnoreForms`).
   - Przyciski **Apply / Refresh** (natychmiastowe odświeżenie widoczności na postaci) oraz **Save to INI** (zapis ustawień do `HidePiercing.ini`).

---

## 7. Scenariusze testowe po instalacji paczki z `fianl_mod\`
1. Założenie i zdjęcie ubrania (slot 32) u gracza i NPC.
2. Założenie butów/rękawic przy już ukrytym piercingu (czy piercing pozostaje ukryty).
3. Przełączenie kamery 1. ↔ 3. osoba.
4. Rozebranie się do mycia / sceny SexLab (czy kolczyki wracają natychmiast).
5. Zapis i wczytanie gry w ubraniu.
6. *(Faza 2)* Zmiana slotów i przełączników w menu **SKSE Menu Framework** w grze oraz weryfikacja zapisu w `HidePiercing.ini`.
