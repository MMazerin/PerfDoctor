# mm. PerfDoctor · 0.2.1 β

**[Unreal Editor 5.9 · Windows x64 · ZIP](https://github.com/MMazerin/PerfDoctor/releases/tag/v0.2.1)**

## Français

Mesurez une scène, sélectionnez des réglages temporaires et comparez deux captures dans un panneau Slate. Module C++ pour Unreal Editor, sans Python ni service externe.

### Installation et essai

1. Fermez Unreal. Conservez une copie de votre ancienne version hors du dossier Plugins. Décompressez le ZIP dans le projet pour obtenir `Plugins/PerfDoctor/PerfDoctor.uplugin`. Activez **mm. PerfDoctor** et redémarrez. Utilisez le binaire avec le même build d’Unreal. Les autres builds nécessitent une recompilation.
2. Ouvrez **Outils → mm. PerfDoctor**. Hors antenne, fixez votre cadence cible et lancez **A · Diagnostiquer**. Gardez la vue 3D visible en temps réel à côté du panneau. Après 30 images de stabilisation, la capture mesure 600 intervalles entre fins de cycle ayant effectivement dessiné cette vue. Une absence de rendu pendant cinq secondes annule la capture. Stop annule la capture.
3. Vérifiez les pistes, puis cochez un essai à la fois. Les options sans réduction possible, verrouillées ou de priorité supérieure sont grisées. Vérifiez la valeur proposée et confirmez **Sauver et appliquer**. Ces changements concernent tout l’éditeur. Ils peuvent dégrader l’image. Une vue peut ignorer la résolution interne et les ombres virtuelles peuvent ignorer la limite des ombres classiques.
4. Attendez la stabilisation puis lancez **B · Comparer** avec le même cadrage, le même trajet et la même résolution de sortie. Utilisez **Mesurer B puis restaurer** pour retirer les essais dès la fin ou en cas d’annulation. Le changement de niveau ou de dimensions de la vue invalide la comparaison. Dans la vue éditeur, dix poses sont comparées et un écart supérieur à 10 cm ou 1° déclenche un avertissement. Une baisse du P95 et une hausse du 1 % low sont favorables. Vérifiez aussi l’image. Répétez pour écarter un effet de chauffe. **Restaurer** retire les essais. Fermer l’onglet déclenche aussi la restauration.
5. Ouvrez **Rapport** puis choisissez **Imprimer** et une imprimante PDF. Les rapports HTML locaux peuvent contenir des noms de ressources. La commande console `PerfDoctor.Capture` lance A puis B pour les mesures suivantes sans ouvrir le panneau.

### Sauvegardes et limites

Chaque application écrit puis relit un TSV distinct dans `Saved/PerfDoctor/Backups`. Il conserve les noms, valeurs initiales, valeurs proposées et priorités. Un échec bloque l’application. La restauration retire uniquement la prévisualisation identifiée de PerfDoctor et vérifie les valeurs retrouvées. Une modification externe prioritaire est préservée et signalée. Après un arrêt brutal, redémarrez et comparez les valeurs au TSV. Les fichiers ne sont jamais exécutés ou réimportés. Aucun changement de niveau, d’asset ou de configuration n’est enregistré. Cette sauvegarde locale couvre uniquement les réglages sélectionnés.

Le budget vaut 1 000 / fps. Le 1 % low est l’inverse du temps moyen des six images les plus lentes, exprimé en fps. Un pic dépasse à la fois deux fois la médiane et 1,5 fois le budget. Les dépassements simultanés sont classés par fréquence. La confiance est modérée à partir de dix coïncidences couvrant au moins la moitié des dépassements avec 90 % de mesures valides, faible sinon. Les temps peuvent se chevaucher ou être décalés. La cadence de l’éditeur ne mesure pas les pertes de sortie vidéo.

L’inventaire porte sur les maillages statiques chargés et enregistrés, y compris ceux hors champ. Les triangles LOD0 et emplacements de matériaux pondérés par les instances indiquent une complexité potentielle. Les noms identiques sont regroupés. Vérifiez le coût réel dans ProfileGPU ou Insights. La VRAM indiquée est la capacité dédiée, les textures sont les allocations rapportées par le moteur. Les indicateurs Nanite, éclairage, réflexions et ombres décrivent la configuration globale. Aucun temps par matériau ou par effet n’est déduit.

## English

Measure a scene, select temporary settings and compare two captures in a Slate panel. C++ module for Unreal Editor, with no Python or external service required.

### Installation and trial

1. Close Unreal. Keep a copy of the previous version outside Plugins. Extract the ZIP into the project to obtain `Plugins/PerfDoctor/PerfDoctor.uplugin`. Enable **mm. PerfDoctor** and restart. Use the binary with the matching Unreal build. Other builds require recompilation.
2. Open **Tools → mm. PerfDoctor**. Off air, set your target frame rate and run **A · Diagnose**. Keep the realtime 3D viewport visible beside the panel. After 30 warm-up frames, the capture measures 600 intervals between frame ends that drew the selected view. Five seconds without rendering cancels capture. Stop cancels capture.
3. Review the checks and select one trial at a time. Options that cannot be reduced, are locked or have higher priority are disabled. Check the proposed value and confirm **Back up and apply**. Changes affect the entire editor. Image quality may decrease. A viewport can override internal resolution and virtual shadows may ignore the conventional shadow limit.
4. Let the scene settle and run **B · Compare** with the same framing, path and output resolution. Choose **Measure B then restore** to remove trials at completion or cancellation. A level or viewport size change invalidates the comparison. In the editor viewport, ten poses are compared and a difference above 10 cm or 1° triggers a warning. Lower P95 and higher 1% low are favorable. Check image quality too. Repeat to rule out warm-up effects. **Restore** removes trials. Closing the tab also triggers restoration.
5. Open **Report**, choose **Print** and select a PDF printer. Local HTML reports may include asset names. The console command `PerfDoctor.Capture` runs A and then B for subsequent measurements without opening the panel.

### Backups and limitations

Each application writes and reads back a separate TSV in `Saved/PerfDoctor/Backups`. It records names, original values, proposed values and priorities. Failure blocks application. Restoration removes only the tagged PerfDoctor preview and verifies the resulting values. Higher-priority external changes are preserved and flagged. After a crash, restart and compare values with the TSV. Files are never executed or reimported. No level, asset or configuration changes are saved. This local backup covers selected settings only.

Budget is 1,000 / fps. The 1% low is the reciprocal of the average duration of the six slowest frames, expressed in fps. A spike exceeds both twice the median and 1.5 times the budget. Concurrent overruns are ranked by frequency. Confidence is moderate for at least ten hits covering at least half the overruns with 90% valid readings, low otherwise. Timings can overlap or lag. Editor frame rate does not measure video output drops.

The inventory covers loaded and registered static meshes including those outside the view. Instance-weighted LOD0 triangles and material slots indicate potential complexity. Identical names are grouped. Verify actual cost in ProfileGPU or Insights. VRAM is dedicated capacity and textures are engine-reported allocations. Nanite, lighting, reflection and shadow indicators describe global settings. No per-material or per-effect timings are inferred.
