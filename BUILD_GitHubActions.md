# Build v cloudu přes GitHub Actions (bez instalace čehokoli)

Tahle cesta zkompiluje `.vst3` na GitHubových Windows serverech a ty si
hotový soubor jen stáhneš. Nepotřebuješ Visual Studio, CMake ani Git lokálně —
stačí webový prohlížeč a účet na GitHubu (zdarma).

---

## Krok za krokem

### 1. Vytvoř si repozitář
- Přihlas se na https://github.com → vpravo nahoře **+** → **New repository**.
- Jméno např. `lufs-target`, nech ho **Public** (nebo Private, funguje obojí).
- **Bez** README/gitignore. Klikni **Create repository**.

### 2. Nahraj soubory projektu
Na stránce nového repozitáře klikni **uploading an existing file**
(odkaz „Quick setup"). Pak:

- Rozbal `LufsTarget_project.zip`, který jsi dostal.
- **Důležité:** nahraj **obsah** složky `LufsTarget` (ne tu složku samotnou),
  takže v kořeni repozitáře musí být přímo:
  ```
  CMakeLists.txt
  Source/
  .github/workflows/build.yml
  BUILD_Windows.md
  ```
- Soubory přetáhni do okna prohlížeče. Dole napiš commit message a dej
  **Commit changes**.

> Pozn.: složka `.github` může být v některých OS skrytá. Pokud se ti
> `build.yml` nenahraje, vytvoř ho ručně: v repu **Add file → Create new file**,
> do názvu napiš `.github/workflows/build.yml` a vlož obsah toho souboru.

### 3. Build se spustí sám
- Po commitu otevři záložku **Actions**.
- Uvidíš běžící workflow **„Build VST3 (Windows)"**. Trvá ~3–6 minut
  (poprvé déle, stahuje JUCE).
- Když nezačne sám, klikni na workflow vlevo → **Run workflow**.

### 4. Stáhni hotový plugin
- Po doběhnutí (zelená fajfka) klikni na ten běh.
- Dole v sekci **Artifacts** je **`LUFS-Target-VST3`** → stáhni (je to .zip).
- Uvnitř najdeš `LUFS Target.vst3` a standalone `.exe`.

### 5. Nainstaluj do DAW
- Zkopíruj `LUFS Target.vst3` do:
  ```
  C:\Program Files\Common Files\VST3\
  ```
- V DAW udělej **rescan VST3** pluginů. Hotovo.

---

## Když něco selže
- **Červený křížek u buildu** → klikni na něj, rozbal krok, který spadl, a
  pošli mi text chyby; opravím.
- **Artifact chybí** → build pravděpodobně spadl ve fázi compile; viz výš.
- **DAW plugin nevidí** → ověř cestu `Common Files\VST3` a rescan.

---

Pozn.: workflow běží i opakovaně — když v kódu cokoli změníš a commitneš,
GitHub automaticky sestaví novou verzi.
