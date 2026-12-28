# M32 DM7 Converter (v8.0 Gold)

**Convertisseur bidirectionnel natif macOS entre Midas M32 / Behringer X32 (`.scn`) et Yamaha DM7 (`.dm7f`).**

Développé par **LGProd-Audio** — Décembre 2026  
GitHub : https://github.com  
Licence : **GNU General Public License v3 (GNU GPLv3)**

---

## Fonctionnalités principales

- **Manipulation binaire native `#YAMAHA MBDFProjectFile` :** Décompresse et recompresse directement les flux `zlib` internes (`Current`, `CurrentBackupFile.bup` et mémoires de scènes `.dm7s`) sans perte de structure.
- **Conversion complète des tranches (M32 ⇄ DM7) :**
  - **32 Entrées & 8 Aux In :** Noms, couleurs, gains préamplis, +48V, inversion de phase, filtres HPF, Gates, EQ paramétriques 4 bandes (`PEQ`, `LShv`, `HShv`, `LCut`, `HCut`), Compresseurs, Panoramiques, assignations DCA / Mute Groups, Faders et Mutes.
  - **16 Mix Sends :** Niveaux d'envoi, états ON/OFF et points de prélèvement Pre/Post Fader.
  - **Sorties (16 Mix Bus, 6 Matrices, Main LR, Mono/C, 8 DCA) :** Noms, couleurs, EQ 4/6 bandes, envois Matrices, Faders et Mutes.
- **Application autonome & Mode Lot (*Batch*) :** Modèle `base.dm7f` embarqué, glisser-déposer de fichiers ou de dossiers complets, sauvegarde automatique `.bak` et génération d'un rapport de conversion (`_Rapport.txt`).

## Compilation sur macOS (Universal Binary arm64 + x86_64)

```bash
make
open M32DM7Converter.app
```

## Licence

Ce logiciel est distribué sous licence **GNU GPLv3**. Voir le fichier `LICENSE` pour plus de détails.
