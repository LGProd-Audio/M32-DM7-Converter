# M32 DM7 Converter — v11.0.0 Pro Edition

🇫🇷 **Français** | 🇬🇧 **English**

---

## 🇫🇷 Présentation de l'application

**M32 DM7 Converter** est un logiciel libre, rapide et autonome conçu pour les ingénieurs du son live, prestataires et régisseurs d'accueil. Il assure la **conversion bidirectionnelle directe** entre les fichiers de scènes ou shows **Midas M32 / Behringer X32** (`.scn` / `.shw`) et les projets **Yamaha DM7 / DM7 Compact** (`.dm7f`), sans nécessiter de console physique ni de logiciel tiers.

Compilé nativement en **C++17** pour **macOS (Universal Binary Apple Silicon `arm64` + Intel `x86_64`)** et **Windows 64-bit**, il fonctionne en glisser-déposer graphique ou en ligne de commande (CLI).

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

**M32 DM7 Converter** is a free, standalone, native **C++17** utility built for live sound engineers and system techs. It provides **direct bidirectional conversion** between **Midas M32 / Behringer X32** scene/show files (`.scn` / `.shw`) and **Yamaha DM7 / DM7 Compact** project files (`.dm7f`), available for **macOS (Universal Binary `arm64` + `x86_64`)** and **Windows 64-bit**.

### 📦 Downloads & License
- **Releases:** [Download latest macOS (.pkg / .zip) & Windows (.exe / .zip) builds](https://github.com)
- **Author:** [LGProd-Audio](https://github.com) — December 2026
- **License:** GNU General Public License v3.0 (`GNU GPLv3`)
