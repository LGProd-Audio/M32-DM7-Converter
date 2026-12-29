# M32 DM7 Converter — v12.0.0 Stage Edition

🇫🇷 **Français** | 🇬🇧 **English**

---

## 🇫🇷 Présentation de l'application

**M32 DM7 Converter** est un logiciel libre, rapide et autonome conçu pour les ingénieurs du son live, prestataires et régisseurs d'accueil. Il assure la **conversion bidirectionnelle directe** entre les fichiers de scènes ou shows **Midas M32 / Behringer X32** (`.scn` / `.shw`) et les projets **Yamaha DM7 / DM7 Compact** (`.dm7f`), sans nécessiter de console physique ni de logiciel tiers.

Compilé nativement en **C++17** pour **macOS (Universal Binary Apple Silicon `arm64` + Intel `x86_64`)** et **Windows 64-bit**, il fonctionne en glisser-déposer graphique ou en ligne de commande (CLI).

### ✨ Nouveautés de la version v12.0.0 Stage Edition
- **Fiche de Patch Scène imprimable (`_PatchList.html`) :** Génère automatiquement un document HTML coloré prêt pour la régie ou l'export PDF (pastilles de couleur console, noms d'instruments, couplage stéréo, +48V, gain préampli, HPF, ports Dante et Mix Bus 1..16).
- **Export Tableur (`_PatchList.csv`) :** Génère un fichier CSV compatible Microsoft Excel, Apple Numbers et Google Sheets.
- **Ouverture automatique :** Ouvre la fiche de patch dès la fin de la conversion sur macOS et Windows.

### 📊 Tableau de compatibilité & paramètres transférés

| Catégorie | Midas M32 / Behringer X32 (`.scn` / `.shw`) | Yamaha DM7 / DM7 Compact (`.dm7f`) | Sens |
| :--- | :--- | :--- | :---: |
| **Entrées & Aux** | 32 Input Channels + 8 Aux In | Tranches 1..32 + 33..40 (Noms, Couleurs, Gains, +48V, Phase) | ⇄ |
| **Couplage Stéréo** | `Channel Link` (1-2..31-32) & `Bus Link` | Paires Stéréo natives (`STEREO` / `MONO`) | ⇄ |
| **Traitement dynamique** | HPF, Gate (Seuil, Range, Att, Rel), Compresseur | HPF, Gate, Compresseur (Seuil, Ratio, Makeup, Att, Rel) | ⇄ |
| **Égalisation** | PEQ 4 bandes (Entrées/Bus) & 6 bandes (Main) | EQ Paramétrique 4 & 6 bandes (`PEQ`, `LShv`, `HShv`, `LCut`, `HCut`) | ⇄ |
| **Bus & Envois** | 16 Mix Sends (Pre/Post), 16 Bus, 6 Matrices, Main LR/M, 8 DCA | 16 Mix Sends, Mix 1..16, Matrix 1..6, Stereo/Mono, DCA 1..8 | ⇄ |
| **Routage I/O** | Patch d'entrée scène | Conservation du patch modèle DM7 ou Remapping **Dante 1..32** | ➔ |
| **Shows & Effets** | Fichier Show complet `.shw` & Racks FX 1..8 (GEQ 31 bandes) | Injection dans `Scene 001`..`Scene 030` + Rapport `_Rapport.txt` | ➔ |

---
### 💻 Exemples d'utilisation en ligne de commande (CLI)

En plus de l'interface graphique bilingue (FR/EN) avec tableau d'aperçu en direct, l'application intègre un mode **CLI** pour automatiser vos conversions :

```bash
# Convertir une scène M32 (.scn) vers Yamaha DM7 (.dm7f) avec remapping Dante 1..32
M32DM7Converter --in "Concert.scn" --out "Concert_DM7.dm7f" --dante

# Convertir un Show M32/X32 complet (.shw) vers un Show multi-scènes Yamaha DM7
M32DM7Converter --in "Tournee_2026.shw" --out "Tournee_DM7.dm7f"

# Exporter un projet Yamaha DM7 (.dm7f) vers une scène Midas M32 (.scn)
M32DM7Converter --in "Accueil_Festival.dm7f" --out "Accueil_M32.scn"
```

---

## 🇬🇧 Application Overview

**M32 DM7 Converter** is a free, fast, standalone **C++17** utility designed for live sound engineers, rental companies, and FOH/system technicians. It provides **direct bidirectional conversion** between **Midas M32 / Behringer X32** scene or show files (`.scn` / `.shw`) and **Yamaha DM7 / DM7 Compact** project files (`.dm7f`), without requiring physical consoles or third-party runtimes.

Compiled natively for **macOS (Universal Binary Apple Silicon `arm64` + Intel `x86_64`)** and **Windows 64-bit**, it supports drag-and-drop GUI workflows as well as scriptable Command-Line Interface (CLI) execution.

### ✨ What's New in v12.0.0 Stage Edition
- **Printable Stage Patch Sheet (`_PatchList.html`):** Automatically generates a color-coded HTML sheet ready for stage crew or PDF export (console color badges, instrument names, stereo links, +48V, preamp gain, HPF, Dante ports, and Mix Buses 1..16).
- **Spreadsheet Export (`_PatchList.csv`):** Generates a CSV file ready for Microsoft Excel, Apple Numbers, and Google Sheets.
- **Auto-Open Workflow:** Automatically opens the generated patch sheet right after conversion on both macOS and Windows.

### 📊 Compatibility Matrix & Translated Parameters

| Category | Midas M32 / Behringer X32 (`.scn` / `.shw`) | Yamaha DM7 / DM7 Compact (`.dm7f`) | Direction |
| :--- | :--- | :--- | :---: |
| **Inputs & Aux** | 32 Input Channels + 8 Aux In | Channels 1..32 + 33..40 (Names, Colors, Gains, +48V, Phase) | ⇄ |
| **Stereo Linking** | `Channel Link` (1-2..31-32) & `Bus Link` | Native Stereo Pairs (`STEREO` / `MONO`) | ⇄ |
| **Dynamics** | HPF, Gate (Threshold, Range, Att, Rel), Compressor | HPF, Gate, Compressor (Threshold, Ratio, Makeup, Att, Rel) | ⇄ |
| **Equalization** | 4-band PEQ (Inputs/Buses) & 6-band PEQ (Main) | 4-band & 6-band Parametric EQ (`PEQ`, `LShv`, `HShv`, `LCut`, `HCut`) | ⇄ |
| **Buses & Sends** | 16 Mix Sends (Pre/Post), 16 Buses, 6 Matrices, Main LR/M, 8 DCAs | 16 Mix Sends, Mix 1..16, Matrix 1..6, Stereo/Mono, DCA 1..8 | ⇄ |
| **I/O Patching** | Scene input patch | Keep DM7 template patch or Remap to **Dante 1..32** | ➔ |
| **Shows & FX** | Full `.shw` Show file & FX Racks 1..8 (31-band GEQ) | Injected into `Scene 001`..`Scene 030` + `_Rapport.txt` report | ➔ |

### 💻 Command-Line Interface (CLI) Examples

Alongside the bilingual (FR/EN) GUI featuring a live 32-channel preview table, you can automate conversions directly from your terminal or scripts:

```bash
# Convert an M32 scene (.scn) to Yamaha DM7 (.dm7f) with 1..32 Dante remapping
M32DM7Converter --in "Concert.scn" --out "Concert_DM7.dm7f" --dante

# Convert a complete M32/X32 Show (.shw) into a multi-scene Yamaha DM7 Show
M32DM7Converter --in "Tour_2026.shw" --out "Tour_DM7.dm7f"

# Export a Yamaha DM7 project (.dm7f) back to a Midas M32 scene (.scn)
M32DM7Converter --in "Festival_FOH.dm7f" --out "Festival_M32.scn"
```

### 📦 Downloads & License
- **Releases:** https://github.comLGProd-Audio/M32-DM7-Converter/releases

- **Author:** [LGProd-Audio](https://github.com "LGProd-Audio GitHub") — December 2026
- **License:** GNU General Public License v3.0 (`GNU GPLv3`)
