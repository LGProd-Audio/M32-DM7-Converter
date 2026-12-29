# M32 DM7 Converter — v10.0.0 Ultimate Edition

🇫🇷 **Français** | 🇬🇧 **English**

---

## 🇫🇷 Français

**Convertisseur bidirectionnel natif pour macOS (Universal Binary `arm64` + `x86_64`) et Windows 64-bit entre les consoles Midas M32 / Behringer X32 (`.scn`) et Yamaha DM7 (`.dm7f`).**

### 📦 Téléchargement & Installation
Rendez-vous dans la section **[Releases](https://github.comLGProd-Audio/M32-DM7-Converter/releases)** pour télécharger l'installateur adapté à votre système :
- **macOS (Apple Silicon & Intel) :** `M32DM7Converter_v10.0_macOS.pkg` (installateur dans `/Applications`) ou `M32DM7Converter_v10.0_macOS.zip` (archive portable).
- **Windows (64-bit) :** `M32DM7Converter_v10.0_Windows_x64.exe` (exécutable autonome) ou `M32DM7Converter_v10.0_Windows_x64.zip` (archive portable).

> **Note macOS (Gatekeeper) :** Lors de la première ouverture, faites un **clic droit > Ouvrir** sur `M32DM7Converter.app` (ou autorisez-la dans *Réglages Système > Confidentialité et sécurité*).

### ✨ Fonctionnalités principales (v10.0.0)
- **Moteur binaire natif Yamaha MBDF :** Lecture et écriture directes des blocs mémoire actifs et des 30 emplacements de scènes internes d'un fichier `.dm7f`.
- **Conversion complète des tranches (M32 ⇄ DM7) :**
  - **32 Entrées & 8 Aux In :** Noms, couleurs, gains préamplis, +48V, phase, filtres HPF, Gates, EQ paramétriques 4 bandes (`PEQ`, `LShv`, `HShv`, `LCut`, `HCut`), Compresseurs, Panoramiques, assignations DCA / Mute Groups, Faders et Mutes.
  - **16 Mix Sends & Sorties :** Niveaux d'envoi, états ON/OFF, Pre/Post Fader, 16 Mix Bus, 6 Matrices, Main LR, Mono/C et 8 DCA.
- **Couplage Stéréo & Routage Dante :** Activation native des paires stéréo (`Channel Link` / `Bus Link`) et option de remapping automatique des entrées 1..32 vers Dante 1..32.
- **Racks d'Effets & Show Multi-Scènes :** Détection des slots FX 1..4 dans le rapport et assemblage de jusqu'à 30 fichiers `.scn` dans un seul Show `.dm7f`.
- **Interface Bilingue & Sécurité :** Bascule instantanée FR / EN, tableau d'aperçu en direct des 32 voies, sauvegarde `.bak` automatique et rapport détaillé `_Rapport.txt`.

### 🛠️ Compilation depuis les sources
- **macOS :** `make` (nécessite Xcode Command Line Tools).
- **Windows :** Compilé automatiquement via GitHub Actions avec Visual Studio 2026 (`MSVC` + `zlib` statique).

---
## 🇬🇧 English

**Native bidirectional converter for macOS (Universal Binary `arm64` + `x86_64`) and Windows 64-bit between Midas M32 / Behringer X32 (`.scn`) and Yamaha DM7 (`.dm7f`) consoles.**

### 📦 Download & Installation
Go to the **[Releases](https://github.comLGProd-Audio/M32-DM7-Converter/releases)** page to download your build:
- **macOS (Apple Silicon & Intel):** `M32DM7Converter_v10.0_macOS.pkg` (installer for `/Applications`) or `M32DM7Converter_v10.0_macOS.zip` (portable archive).
- **Windows (64-bit):** `M32DM7Converter_v10.0_Windows_x64.exe` (standalone executable) or `M32DM7Converter_v10.0_Windows_x64.zip` (portable archive).

> **macOS Gatekeeper Note:** On first launch, **Right-click > Open** on `M32DM7Converter.app` (or allow it under *System Settings > Privacy & Security*).

### ✨ Key Features (v10.0.0)
- **Native Yamaha MBDF Binary Engine:** Direct read/write of active memory blocks and all 30 internal scene slots inside a `.dm7f` file.
- **Full Channel & Bus Translation (M32 ⇄ DM7):**
  - **32 Input Channels & 8 Aux Ins:** Names, colors, preamp gains, +48V, phase invert, HPF, Gates, 4-band parametric EQs (`PEQ`, `LShv`, `HShv`, `LCut`, `HCut`), Compressors, Pan, DCA / Mute Group assignments, Faders, and Mutes.
  - **16 Mix Sends & Outputs:** Send levels, ON/OFF states, Pre/Post Fader tap points, 16 Mix Buses, 6 Matrices, Main LR, Mono/C, and 8 DCAs.
- **Stereo Linking & Dante Routing:** Native stereo pairing (`Channel Link` / `Bus Link`) and optional 1..32 input remapping to Dante 1..32.
- **FX Racks & Multi-Scene Show Builder:** Extracts internal FX 1..4 slots into the conversion report and combines up to 30 `.scn` files into a single multi-scene `.dm7f` Show.
- **Bilingual UI & Safe Workflow:** Instant FR / EN switcher, live 32-channel preview table, automatic `.bak` safety backup, and detailed `_Rapport.txt` report.

### 🛠️ Building from Source
- **macOS:** Run `make` (requires Xcode Command Line Tools).
- **Windows:** Built automatically via GitHub Actions using Visual Studio 2026 (`MSVC` + static `zlib`).

---

## 👤 Auteur & Licence / Author & License
- **Développé par / Developed by:** [LGProd-Audio](https://github.comLGProd-Audio) — Décembre 2026
- **Licence / License:** GNU General Public License v3.0 (GNU GPLv3) — Voir [`LICENSE`](LICENSE).
