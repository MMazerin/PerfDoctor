# mm. PerfDoctor 0.5.0 β · Unreal Editor 5.0 – 5.9 · Win64

## Français

Dix ZIP pour une même base C++. Fermez Unreal, sauvegardez la version précédente hors de Plugins et extrayez le dossier PerfDoctor du ZIP correspondant dans Plugins. Recompilez si le BuildId diffère.

### Compatibilité

Choisissez le ZIP du tableau correspondant au **BuildId** de votre fichier `Engine/Binaries/Win64/UnrealEditor.modules`. Gardez une seule version du plugin par projet. Les tests de régression dans Unreal Editor sans rendu GPU couvrent les calculs, la relecture du TSV, les conflits et le retour du Bloom à sa valeur et à sa priorité initiales. La qualité d’image et les performances GPU restent à valider sur votre scène.

- **5.0 à 5.2** — La vue éditeur ne permet pas de vérifier séparément l’état de prévisualisation. L’essai à 85 % y est désactivé. Les attentes des threads de jeu et de rendu sont indisponibles (−1 dans le CSV). Le rapport indique la mémoire des textures sans ventilation et compte les maillages avec données Nanite valides.
- **5.0 à 5.3** — Les variables sont modifiées à priorité constante. La restauration vérifie que la valeur et la priorité correspondent encore à l’essai. Une écriture externe identique reste indétectable.
- **5.3 à 5.9** — La prévisualisation à 85 % est proposée dans les vues compatibles. Les compteurs d’attente dépendent du moteur.
- **5.4 à 5.9** — La restauration retire uniquement les réglages temporaires marqués par le plugin.

## English

Ten ZIPs from one C++ codebase. Close Unreal, back up the previous version outside Plugins and extract the matching ZIP’s PerfDoctor folder into Plugins. Rebuild if the BuildId differs.

### Compatibility

Choose the ZIP matching the **BuildId** in your `Engine/Binaries/Win64/UnrealEditor.modules` file from the table above. Keep one plugin version per project. Unreal Editor regression tests without GPU rendering cover calculations, TSV readback, conflicts and restoration of the original Bloom value and priority. Validate image quality and GPU performance in your own scene.

- **5.0 to 5.2** — The editor viewport cannot separately verify preview state. The 85% trial is disabled there. Game and render thread wait counters are unavailable (−1 in CSV). The report shows texture memory without a breakdown and counts meshes with valid Nanite data.
- **5.0 to 5.3** — Variables keep their priority. Restoration checks that both the current value and priority still match the trial. Identical external writes cannot be detected.
- **5.3 to 5.9** — The 85% preview is available in supported viewports. Wait counters depend on the engine.
- **5.4 to 5.9** — Restoration removes only temporary settings tagged by the plugin.

| Unreal Editor | BuildId | Win64 | Test / Test |
|---|---:|---|---|
| 5.0.3 | 19505902 | [ZIP](https://github.com/MMazerin/PerfDoctor/releases/download/v0.5.0/PerfDoctor-0.5.0-UE5.0.3-Win64.zip) | OK |
| 5.1.1 | 23058290 | [ZIP](https://github.com/MMazerin/PerfDoctor/releases/download/v0.5.0/PerfDoctor-0.5.0-UE5.1.1-Win64.zip) | OK |
| 5.2.1 | 25360045 | [ZIP](https://github.com/MMazerin/PerfDoctor/releases/download/v0.5.0/PerfDoctor-0.5.0-UE5.2.1-Win64.zip) | OK |
| 5.3.2 | 27405482 | [ZIP](https://github.com/MMazerin/PerfDoctor/releases/download/v0.5.0/PerfDoctor-0.5.0-UE5.3.2-Win64.zip) | OK |
| 5.4.4 | 33043543 | [ZIP](https://github.com/MMazerin/PerfDoctor/releases/download/v0.5.0/PerfDoctor-0.5.0-UE5.4.4-Win64.zip) | OK |
| 5.5.4 | 37670630 | [ZIP](https://github.com/MMazerin/PerfDoctor/releases/download/v0.5.0/PerfDoctor-0.5.0-UE5.5.4-Win64.zip) | OK |
| 5.6.1 | 43139311 | [ZIP](https://github.com/MMazerin/PerfDoctor/releases/download/v0.5.0/PerfDoctor-0.5.0-UE5.6.1-Win64.zip) | OK |
| 5.7.4 | 47537391 | [ZIP](https://github.com/MMazerin/PerfDoctor/releases/download/v0.5.0/PerfDoctor-0.5.0-UE5.7.4-Win64.zip) | OK |
| 5.8.4 | 55116800 | [ZIP](https://github.com/MMazerin/PerfDoctor/releases/download/v0.5.0/PerfDoctor-0.5.0-UE5.8.4-Win64.zip) | OK |
| 5.9.0 | 61469031 | [ZIP](https://github.com/MMazerin/PerfDoctor/releases/download/v0.5.0/PerfDoctor-0.5.0-UE5.9.0-Win64.zip) | OK |
