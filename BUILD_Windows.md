# LUFS Target — VST3 plugin (build návod pro Windows)

LUFS metr (Momentary / Short-term / Integrated dle ITU-R BS.1770) **+**
LUFS-targeting auto-gain (plynulé přiblížení výstupu zvolené cílové hlasitosti).
Funguje pro **mono i stereo**. Výstupní binárka: `.vst3` (+ standalone .exe).

---

## 1. Co nainstalovat (jednorázově)

1. **Visual Studio 2022 Community** (zdarma)
   - Při instalaci zaškrtni workload **„Desktop development with C++"**.
   - https://visualstudio.microsoft.com/downloads/
2. **CMake ≥ 3.22**
   - https://cmake.org/download/ → „Windows x64 Installer".
   - Během instalace zvol **„Add CMake to the system PATH"**.
3. **Git for Windows**
   - https://git-scm.com/download/win
   - Potřeba, protože CMake si JUCE stáhne sám přes `git`.

> JUCE **nemusíš** stahovat ručně — `CMakeLists.txt` ho stáhne automaticky
> (verze 8.0.4) při prvním configure. Vyžaduje to jen funkční internet.

---

## 2. Build (PowerShell nebo „x64 Native Tools Command Prompt for VS 2022")

Ve složce projektu (tam, kde je `CMakeLists.txt`):

```bat
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

- První příkaz nastaví projekt a **stáhne JUCE** (chvíli to trvá).
- Druhý zkompiluje plugin v Release režimu.

---

## 3. Kde je výsledek

Po úspěšném buildu:

```
build\LufsTarget_artefacts\Release\VST3\LUFS Target.vst3
build\LufsTarget_artefacts\Release\Standalone\LUFS Target.exe
```

Díky `COPY_PLUGIN_AFTER_BUILD TRUE` se `.vst3` zároveň automaticky zkopíruje do:

```
C:\Program Files\Common Files\VST3\
```

…takže ho DAW (Reaper, Cubase, Studio One, Ableton s VST3…) najde po
rescanu pluginů. Standalone `.exe` můžeš spustit i bez DAW pro otestování.

---

## 4. Ovládání

- **Target LUFS** — cílová hlasitost (výchozí −14, typické pro streaming).
- **Adapt (s)** — jak rychle se gain přizpůsobuje (0.1–10 s). Vyšší = klidnější.
- **Max Gain dB** — strop, o kolik max. smí zesílit/zeslabit (ochrana).
- **Auto-Gain** — vypínač regulace. Když je vyplý, plugin jen měří.

Regulace se řídí podle **short-term** loudness, takže reaguje hudebně a
neskáče po jednotlivých špičkách.

---

## 5. Časté problémy

| Problém | Řešení |
|---|---|
| `git` not found při configure | Doinstaluj Git for Windows, otevři nový terminál. |
| CMake nenalezen | Zaškrtnul jsi „Add to PATH"? Jinak použij plnou cestu k cmake.exe. |
| Stažení JUCE selže | Zkontroluj internet/firewall; configure pak spusť znovu. |
| DAW plugin nevidí | Udělej rescan VST3; ověř, že soubor je v `Common Files\VST3`. |
| Chceš jiný cíl než −14 | Změň přímo v UI, nebo default v `createLayout()` v PluginProcessor.cpp. |

---

## Pozn. k „LUFS limiteru"

Tenhle plugin dělá **LUFS targeting** (auto-gain na cíl), ne brick-wall
limiter — LUFS se měří z delšího okna, takže nemůže fungovat jako vzorkový
limiter. Pokud chceš navíc tvrdý strop proti špičkám, dá se za tohle zařadit
true-peak limiter (rád doplním jako další modul).
