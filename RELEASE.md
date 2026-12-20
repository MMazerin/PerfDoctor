# mm. PerfDoctor 0.2.1 β · Unreal Editor 5.9.0 · Win64

## Français

- La capture attend les rendus de la vue active. Une vue invisible ou inactive pendant cinq secondes annule la capture. Laissez le panneau à côté de la vue 3D.
- Comparaison A/B à taille de vue et niveau constants. La taille est affichée dans le rapport. Un avertissement signale les différences de trajectoire détectées sur dix poses dans la vue éditeur.
- **Mesurer B puis restaurer** retire automatiquement les réglages temporaires en fin de capture ou en cas d’annulation. Le TSV de sauvegarde reste dans `Saved/PerfDoctor/Backups`.
- Test hors écran sur une scène 3D avec trois passages de 600 images, contrôle de la trajectoire et retour à la valeur et à la priorité initiales du halo. Aucun gain de performance garanti.
- Binaire pour le build 61469031. Déplacez l’ancienne version hors de Plugins avant installation. La commande console de capture laisse la vue visible sans ouvrir le panneau.

## English

- Capture waits for the active viewport to render. Five seconds without a viewport draw cancels capture. Keep the panel beside the 3D view.
- A/B comparisons require the same viewport dimensions and level. The report shows the viewport dimensions. A warning flags path differences detected across ten poses in the editor viewport.
- **Measure B then restore** automatically removes temporary settings when capture completes or is cancelled. The TSV backup stays in `Saved/PerfDoctor/Backups`.
- Offscreen 3D scene test with three 600-frame passes, camera path checks and restoration of the original bloom value and priority. No performance gain guaranteed.
- Binary for build 61469031. Move the previous version outside Plugins before installation. The capture console command leaves the viewport visible without opening the panel.
