# mm. PerfDoctor · 0.1.0 β

## Français

Plugin éditeur pour Unreal et Pixotope. Mesure la cadence et classe les pistes de ralentissement à partir du profileur CSV natif. Aucun service externe.

1. Décompresser [le ZIP](https://github.com/MMazerin/PerfDoctor/releases/tag/v0.1.0) dans Plugins du projet pour obtenir Plugins/PerfDoctor/PerfDoctor.uplugin. Activer mm. PerfDoctor et Python Editor Script Plugin, puis redémarrer.
2. Hors antenne, sans autre capture en cours, ouvrir Outils → mm. PerfDoctor → Capturer 600 images. Reproduire le ralentissement.
3. Attendre la fin de l’écriture dans Saved/Profiling/CSV. Choisir Dernier CSV à la cadence de sortie. Vérifier le nom du fichier dans le rapport local ouvert depuis Saved/PerfDoctor. Seul le CSV non compressé le plus récent est lu. Un fichier incomplet peut fausser le diagnostic.
4. Comparer le P95 au budget de 1000 / fps. Les coïncidences comptent les images où le compteur et FrameTime dépassent tous deux le budget strict. Le GPU peut être décalé. Une variation minime autour de la cible ne prouve aucune perte à la sortie vidéo. Genlock et tracking ne sont pas mesurés.

Version initiale · capture, diagnostic CPU/GPU/RHI, courbe et recommandations. Tests synthétiques avec les Python fournis par UE 5.6–5.8 et Pixotope 25.2.4 et 26.2.1 via python test_report.py. Menu et capture à valider en éditeur. Désactiver le plugin puis retirer son dossier pour désinstaller. Conserver les CSV et rapports en local.

## English

Editor plugin for Unreal and Pixotope. Measures frame pacing and ranks potential bottlenecks using the native CSV profiler. No external service.

1. Extract [the ZIP](https://github.com/MMazerin/PerfDoctor/releases/tag/v0.1.0) into the project Plugins folder to get Plugins/PerfDoctor/PerfDoctor.uplugin. Enable mm. PerfDoctor and Python Editor Script Plugin, then restart.
2. Off air, with no other capture running, open Tools → mm. PerfDoctor → Capture 600 frames. Reproduce the slowdown.
3. Wait for the file in Saved/Profiling/CSV to finish writing. Choose Latest CSV at your output frame rate. Verify the filename in the local report opened from Saved/PerfDoctor. Only the newest uncompressed CSV is read. Incomplete files can distort results.
4. Compare P95 to the 1000 / fps budget. Hits count frames where both the counter and FrameTime strictly exceed budget. GPU measurements may lag. Small fluctuations around the target do not prove video output drops. Genlock and tracking are not measured.

Initial release · capture, CPU/GPU/RHI diagnostics, chart and recommendations. Synthetic tests using python test_report.py with Python bundled in UE 5.6–5.8 and Pixotope 25.2.4 and 26.2.1. Menu and capture still require editor validation. Disable the plugin and remove its folder to uninstall. Keep CSV files and reports local.
