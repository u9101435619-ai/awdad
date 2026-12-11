# Fortnite External ESP (nur ESP)

Ein externer, read-only ESP für Fortnite (nur Visualisierung).  
**Kein Aimbot, kein Trigger, kein Injection, kein Schreiben in den Spielprozess.**

## Was es kann
- Enemy-Box ESP (2D Boxes)
- Snaplines (optional)
- Distanz in Metern (optional)
- Team-Check (eigene Team-Mitglieder werden ausgeblendet)
- Overlay-Fenster (transparent, click-through, topmost)

## Warum "nur ESP" + "external/read-only"
- Liest nur Speicher (`ReadProcessMemory`) über einen Windows-Handle.
- Keine DLL-Injection, keine Hooks, keine Schreibzugriffe.
- Dadurch ist die Codebasis klein und sauber.

> Build ist bewusst minimal gehalten: **external + read-only + nur ESP** (kein Injection, keine Memory-Writes, keine Aim-Features).

## Projektstruktur
- `src/main.cpp` – Overlay, Render-Loop, Hotkeys
- `src/esp.cpp` – ESP-Logik (Actor-Loop, W2S, Filter)
- `src/memory.cpp` – Prozess finden/öffnen/lesen (read-only)
- `include/offsets.h` – **Patch-Offsets (hier aktualisieren)**
- `include/config.h` – ESP-Einstellungen

## Voraussetzungen
- Windows 10/11
- Visual Studio 2022 (Desktopentwicklung mit C++) inkl. Windows SDK
- CMake 3.20+

## Build
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Output: `build/Release/fortnite_esp.exe`

## Offsets setzen (wichtig)
Fortnite-Offsets ändern sich pro Update. Ohne korrekte Offsets zeigt das ESP nichts an.

Öffne `include/offsets.h` und setze mindestens:
- `GWorld`
- `ViewProjection` (4x4 ViewProjection Matrix, 64 bytes)

Die restlichen Offsets (`GameInstance`, `LocalPlayers`, `AcknowledgedPawn`, `PlayerState`, `RootComponent`, `ActorArray`, etc.) müssen ebenfalls zum Patch passen.

## Nutzung
1. Fortnite starten (Borderless/Windowed empfohlen)
2. `fortnite_esp.exe` als Administrator starten
3. `END` drücken zum Beenden

## Konfiguration
In `include/config.h` kannst du anpassen:
- Box / Snapline / Distanz an/aus
- Team-Check an/aus
- Max. Distanz
- Farben

## Troubleshooting
- **"Waiting for Fortnite..."**: Prozess nicht gefunden oder nicht als Admin gestartet.
- **"Offsets fehlen..."**: `GWorld` / `ViewProjection` sind noch 0.
- **Keine Boxen**: Offsets falsch für den aktuellen Patch oder Fenster/Modus passt nicht.
- **Flicker/Performance**: `kLoopDelayMs` in `config.h` erhöhen.

## Sicherheit / Scope
Dieses Projekt ist absichtlich auf ESP beschränkt. Keine Aim-Funktionen, keine Eingabe-Manipulation, keine Memory-Writes.

