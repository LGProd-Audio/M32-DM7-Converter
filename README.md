# M32 DM7 Converter — v9.0 Gold (macOS Universal Binary)

🇫🇷 **Français** | 🇬🇧 **English** below

---

## 🇫🇷 Français

**Convertisseur bidirectionnel natif macOS (Universal Binary `arm64` + `x86_64`) entre Midas M32 / Behringer X32 (`.scn`) et Yamaha DM7 (`.dm7f`).**

### 📦 Téléchargement & Installation
Rendez-vous dans la section **[Releases](https://github.com)** pour télécharger :
- **`M32DM7Converter_v9.0_macOS.pkg`** : Installateur natif macOS (installe automatiquement l'application dans `/Applications`).
- **`M32DM7Converter_v9.0_macOS.zip`** : Archive portable prête à l'emploi.

> **Note macOS (Gatekeeper) :** L'application étant signée en ad-hoc open source, lors de la première ouverture, faites un **clic droit > Ouvrir** sur `M32DM7Converter.app` (ou autorisez-la dans *Réglages Système > Confidentialité et sécurité*).

### ✨ Fonctionnalités principales
- **Moteur binaire natif `#YAMAHA MBDFProjectFile` :** Décompression et recompression `zlib` directe des blocs mémoire actifs (`Current`, `CurrentBackupFile.bup`) et de l'ensemble des scènes internes (`.dm7s`).
- **Conversion audio complète (M32 ⇄ DM7) :**
  - **32 Entrées & 8 Aux In :** Noms, couleurs, gains préamplis, +48V, inversion de phase, filtres HPF, Gates, EQ paramétriques 4 bandes (`PEQ`, `LShv`, `HShv`, `LCut`, `HCut`), Compresseurs, Panoramiques, assignations DCA / Mute Groups, Faders et Mutes.
  - **16 Mix Sends :** Niveaux d'envoi, états ON/OFF et points de prélèvement Pre/Post Fader.
  - **Sorties (16 Mix Bus, 6 Matrices, Main LR, Mono/C, 8 DCA) :** Noms, couleurs, EQ 4 et 6 bandes, envois Matrices, Faders et Mutes.
- **Autonome & Sécurisé :** Modèle `base.dm7f` embarqué, glisser-déposer de fichiers ou de dossiers complets (mode *Batch*), sauvegarde automatique `.bak` avant écrasement et génération d'un rapport détaillé (`_Rapport.txt`).

### 🛠️ Compilation depuis les sources (macOS)
Nécessite Xcode Command Line Tools (`clang++`) :
```bash
make
open M32DM7Converter.app
```

---

## 🇬🇧 English

**Native macOS bidirectional converter (Universal Binary `arm64` + `x86_64`) between Midas M32 / Behringer X32 (`.scn`) and Yamaha DM7 (`.dm7f`).**

### 📦 Download & Installation
Go to the **[Releases](https://github.com)** section to download:
- **`M32DM7Converter_v9.0_macOS.pkg`**: Native macOS installer (automatically installs the app into `/Applications`).
- **`M32DM7Converter_v9.0_macOS.zip`**: Portable archive ready to run.

> **macOS Gatekeeper Note:** As this open-source app uses an ad-hoc signature, **Right-click > Open** on first launch (or allow it under *System Settings > Privacy & Security*).

### ✨ Key Features
- **Native `#YAMAHA MBDFProjectFile` Binary Engine:** Direct `zlib` decompression and recompression of active memory blocks (`Current`, `CurrentBackupFile.bup`) and all internal scene memories (`.dm7s`).
- **Full Channel & Bus Translation (M32 ⇄ DM7):**
  - **32 Input Channels & 8 Aux Ins:** Names, colors, preamp gains, +48V phantom power, phase invert, HPF, Gates, 4-band parametric EQs (`PEQ`, `LShv`, `HShv`, `LCut`, `HCut`), Compressors, Pan, DCA / Mute Group assignments, Faders, and Mutes.
  - **16 Mix Sends:** Send levels, ON/OFF states, and Pre/Post Fader tap points.
  - **Outputs (16 Mix Buses, 6 Matrices, Main LR, Mono/C, 8 DCAs):** Names, colors, 4/6-band EQs, Matrix sends, Faders, and Mutes.
- **Standalone & Safe Workflow:** Embedded `base.dm7f` template, drag-and-drop single files or entire folders (*Batch* mode), automatic `.bak` backup before overwriting, and detailed conversion report (`_Rapport.txt`).

### 🛠️ Building from Source (macOS)
Requires Xcode Command Line Tools (`clang++`):
```bash
make
open M32DM7Converter.app
```

---

## 👤 Auteur & Licence / Author & License
- **Développé par / Developed by:** [LGProd-Audio](https://github.com) — Décembre 2026
- **Licence / License:** GNU General Public License v3.0 (GNU GPLv3) — Voir le fichier [`LICENSE`](LICENSE).
