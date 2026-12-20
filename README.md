# mm. PerfDoctor · 0.5.0 β

**[Unreal Editor 5.0 – 5.9 · Windows x64 · ZIP](https://github.com/MMazerin/PerfDoctor/releases/tag/v0.5.0)**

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

## Français

Mesurez une scène, sélectionnez des réglages temporaires et comparez deux captures dans un panneau Slate. Module C++ pour Unreal Editor, sans Python ni service externe.

### Compatibilité

Choisissez le ZIP du tableau correspondant au **BuildId** de votre fichier `Engine/Binaries/Win64/UnrealEditor.modules`. Gardez une seule version du plugin par projet. Les tests de régression dans Unreal Editor sans rendu GPU couvrent les calculs, la relecture du TSV, les conflits et le retour du Bloom à sa valeur et à sa priorité initiales. La qualité d’image et les performances GPU restent à valider sur votre scène.

- **5.0 à 5.2** — La vue éditeur ne permet pas de vérifier séparément l’état de prévisualisation. L’essai à 85 % y est désactivé. Les attentes des threads de jeu et de rendu sont indisponibles (−1 dans le CSV). Le rapport indique la mémoire des textures sans ventilation et compte les maillages avec données Nanite valides.
- **5.0 à 5.3** — Les variables sont modifiées à priorité constante. La restauration vérifie que la valeur et la priorité correspondent encore à l’essai. Une écriture externe identique reste indétectable.
- **5.3 à 5.9** — La prévisualisation à 85 % est proposée dans les vues compatibles. Les compteurs d’attente dépendent du moteur.
- **5.4 à 5.9** — La restauration retire uniquement les réglages temporaires marqués par le plugin.

### Installation et essai

1. Fermez Unreal. Conservez une copie de votre ancienne version hors du dossier Plugins. Décompressez le ZIP dans le projet pour obtenir `Plugins/PerfDoctor/PerfDoctor.uplugin`. Activez **mm. PerfDoctor** et redémarrez. Utilisez le binaire avec le même build d’Unreal. Les autres builds nécessitent une recompilation.
2. Ouvrez **Outils → mm. PerfDoctor**. Hors antenne, fixez votre cadence cible et lancez **A · Diagnostiquer**. Gardez la vue 3D visible en temps réel à côté du panneau. Après 30 images de stabilisation, la capture mesure 600 intervalles entre fins de cycle ayant effectivement dessiné cette vue. Une absence de rendu pendant cinq secondes annule la capture. Stop annule la capture.
3. Vérifiez les pistes, puis cochez un essai à la fois. Les options sans réduction possible, verrouillées ou de priorité supérieure sont grisées. Vérifiez la valeur proposée et confirmez **Sauver et appliquer**. À partir de la 5.3, dans la vue éditeur, l’essai à 85 % utilise la prévisualisation de résolution interne de cette vue. La taille de sortie reste identique. Les variables de console sont globales. Ces essais peuvent dégrader l’image. La limite des ombres classiques peut être sans effet avec des ombres virtuelles.
4. Attendez la stabilisation puis lancez **B · Comparer** avec le même cadrage, le même trajet et la même résolution de sortie. Utilisez **Mesurer B puis restaurer** pour retirer les essais dès la fin ou en cas d’annulation. Le changement de niveau ou de dimensions de la vue invalide la comparaison. Dans la vue éditeur, dix poses sont comparées et un écart supérieur à 10 cm ou 1° déclenche un avertissement. Une baisse du P95 et une hausse du 1 % low sont favorables. Vérifiez aussi l’image. Répétez pour écarter un effet de chauffe. **Restaurer** retire les essais. Fermer l’onglet déclenche aussi la restauration.
5. Ouvrez **Rapport** puis choisissez **Imprimer** et une imprimante PDF. Les rapports HTML locaux peuvent contenir des noms de ressources. La commande console `PerfDoctor.Capture` lance A puis B pour les mesures suivantes sans ouvrir le panneau.

### Comparer les images et localiser les attentes

Hors mesure, cliquez sur **Enregistrer la vue PNG** avant l’essai, pendant la prévisualisation et après restauration. Les images restent dans `Saved/PerfDoctor/Images`. Comparez à taille réelle les contours fins, les caractères et les motifs répétitifs. Laissez la vue se stabiliser après chaque lecture de pixels.

À 50 i/s, chaque intervalle supérieur à 20 ms dépasse le budget. Le rapport donne la série la plus longue et détaille jusqu’à huit dépassements. Le CSV voisin du HTML contient les 600 intervalles. Consultez les attentes des threads de jeu et de rendu, le ramasse-miettes et les durées avant le début du cycle, jusqu’au rendu de la vue puis jusqu’au relevé. Ces phases décrivent le temps écoulé côté CPU. Les compteurs peuvent se recouvrir.

Pour approfondir, enregistrez une trace CPU dans Unreal Insights. Examinez le thread de jeu entre deux marqueurs `PerfDoctor_Sample` consécutifs de la même capture. Si une attente domine, inspectez aussi les tâches et le thread de rendu. Répétez sans trace pour vérifier le coût de l’instrumentation.

### Vérifier le gain GPU

Dans la vue éditeur, faites **A → Mesurer B puis restaurer → A** en reproduisant le trajet. Le dernier rapport compare le temps GPU médian de B à la moyenne des deux témoins. Il signale les écarts inférieurs ou égaux à la variation entre les témoins. C’est un repère de variabilité. Vérifiez aussi les images hors budget, le P95 et la qualité visuelle. Répétez les passages avant de conclure. Cette comparaison exige la même scène, les mêmes dimensions, des poses compatibles et une restauration vérifiée. Le calcul du GPU nécessite au moins 90 % de valeurs valides.

### Sauvegardes et limites

Chaque application écrit puis relit un TSV distinct dans `Saved/PerfDoctor/Backups`. Il conserve les noms, valeurs initiales, valeurs proposées et priorités. Un échec bloque l’application. Pour la vue, le mode de prévisualisation et son pourcentage sont sauvegardés puis rétablis. À partir de la 5.4, pour les variables de console, la restauration retire la prévisualisation identifiée de PerfDoctor et vérifie les valeurs retrouvées. Une modification externe prioritaire est préservée et signalée. Après un arrêt brutal, redémarrez et comparez les valeurs au TSV. Les fichiers ne sont jamais exécutés ou réimportés. Aucun changement de niveau, d’asset ou de configuration n’est enregistré. Cette sauvegarde locale couvre uniquement les réglages sélectionnés.

Le budget vaut 1 000 / fps. Le 1 % low est l’inverse du temps moyen des six images les plus lentes, exprimé en fps. Un pic dépasse à la fois deux fois la médiane et 1,5 fois le budget. Les dépassements simultanés sont classés par fréquence. La confiance est modérée à partir de dix coïncidences couvrant au moins la moitié des dépassements avec 90 % de mesures valides, faible sinon. Les temps peuvent se chevaucher ou être décalés. La cadence de l’éditeur ne mesure pas les pertes de sortie vidéo.

L’inventaire porte sur les maillages statiques chargés et enregistrés, y compris ceux hors champ. Les triangles LOD0 et emplacements de matériaux pondérés par les instances indiquent une complexité potentielle. Les noms identiques sont regroupés. Vérifiez le coût réel dans ProfileGPU ou Insights. La VRAM indiquée est la capacité dédiée, les textures sont les allocations rapportées par le moteur. Les indicateurs Nanite, éclairage, réflexions et ombres décrivent la configuration globale. Aucun temps par matériau ou par effet n’est déduit.

## English

Measure a scene, select temporary settings and compare two captures in a Slate panel. C++ module for Unreal Editor, with no Python or external service required.

### Compatibility

Choose the ZIP matching the **BuildId** in your `Engine/Binaries/Win64/UnrealEditor.modules` file from the table above. Keep one plugin version per project. Unreal Editor regression tests without GPU rendering cover calculations, TSV readback, conflicts and restoration of the original Bloom value and priority. Validate image quality and GPU performance in your own scene.

- **5.0 to 5.2** — The editor viewport cannot separately verify preview state. The 85% trial is disabled there. Game and render thread wait counters are unavailable (−1 in CSV). The report shows texture memory without a breakdown and counts meshes with valid Nanite data.
- **5.0 to 5.3** — Variables keep their priority. Restoration checks that both the current value and priority still match the trial. Identical external writes cannot be detected.
- **5.3 to 5.9** — The 85% preview is available in supported viewports. Wait counters depend on the engine.
- **5.4 to 5.9** — Restoration removes only temporary settings tagged by the plugin.

### Installation and trial

1. Close Unreal. Keep a copy of the previous version outside Plugins. Extract the ZIP into the project to obtain `Plugins/PerfDoctor/PerfDoctor.uplugin`. Enable **mm. PerfDoctor** and restart. Use the binary with the matching Unreal build. Other builds require recompilation.
2. Open **Tools → mm. PerfDoctor**. Off air, set your target frame rate and run **A · Diagnose**. Keep the realtime 3D viewport visible beside the panel. After 30 warm-up frames, the capture measures 600 intervals between frame ends that drew the selected view. Five seconds without rendering cancels capture. Stop cancels capture.
3. Review the checks and select one trial at a time. Options that cannot be reduced, are locked or have higher priority are disabled. Check the proposed value and confirm **Back up and apply**. From 5.3 onward, the editor viewport’s 85% trial uses that view’s internal resolution preview. Output size stays the same. Console variables are global. Trials may reduce image quality. Virtual shadows may ignore the conventional shadow limit.
4. Let the scene settle and run **B · Compare** with the same framing, path and output resolution. Choose **Measure B then restore** to remove trials at completion or cancellation. A level or viewport size change invalidates the comparison. In the editor viewport, ten poses are compared and a difference above 10 cm or 1° triggers a warning. Lower P95 and higher 1% low are favorable. Check image quality too. Repeat to rule out warm-up effects. **Restore** removes trials. Closing the tab also triggers restoration.
5. Open **Report**, choose **Print** and select a PDF printer. Local HTML reports may include asset names. The console command `PerfDoctor.Capture` runs A and then B for subsequent measurements without opening the panel.

### Compare images and locate waits

Outside timed captures, click **Save viewport PNG** before the trial, during preview and after restoration. Images stay in `Saved/PerfDoctor/Images`. Compare fine edges, lettering and repeating patterns at actual size. Let the view settle after each pixel readback.

At 50 fps, every interval above 20 ms exceeds budget. The report shows the longest streak and details up to eight overruns. The CSV beside the HTML contains all 600 intervals. Check game and render thread waits, garbage collection and elapsed time before frame start, through viewport rendering and then to sampling. These phases describe CPU wall time. Counters may overlap.

For a closer look, record a CPU trace in Unreal Insights. Inspect the game thread between consecutive `PerfDoctor_Sample` markers in the same capture. If a wait dominates, inspect tasks and the render thread too. Repeat without tracing to check instrumentation overhead.

### Checking GPU gains

In the editor viewport, run **A → Measure B then restore → A** along the same path. The final report compares B’s median GPU time with the mean of both baselines. It flags differences no larger than the spread between those baselines. This is a variability indicator. Also check over-budget frames, P95 and image quality. Repeat before drawing conclusions. This comparison requires the same scene, dimensions, matching poses and verified restoration. GPU comparison requires at least 90% valid readings.

### Backups and limitations

Each application writes and reads back a separate TSV in `Saved/PerfDoctor/Backups`. It records names, original values, proposed values and priorities. Failure blocks application. The viewport preview mode and percentage are backed up and restored. From 5.4 onward, for console variables, restoration removes the tagged PerfDoctor preview and verifies the resulting values. Higher-priority external changes are preserved and flagged. After a crash, restart and compare values with the TSV. Files are never executed or reimported. No level, asset or configuration changes are saved. This local backup covers selected settings only.

Budget is 1,000 / fps. The 1% low is the reciprocal of the average duration of the six slowest frames, expressed in fps. A spike exceeds both twice the median and 1.5 times the budget. Concurrent overruns are ranked by frequency. Confidence is moderate for at least ten hits covering at least half the overruns with 90% valid readings, low otherwise. Timings can overlap or lag. Editor frame rate does not measure video output drops.

The inventory covers loaded and registered static meshes including those outside the view. Instance-weighted LOD0 triangles and material slots indicate potential complexity. Identical names are grouped. Verify actual cost in ProfileGPU or Insights. VRAM is dedicated capacity and textures are engine-reported allocations. Nanite, lighting, reflection and shadow indicators describe global settings. No per-material or per-effect timings are inferred.
