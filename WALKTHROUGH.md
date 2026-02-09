# OpenEasyCad - Walkthrough

## Summary
Résolution des erreurs de compilation et ajout du support Wayland via XWayland.

---

## Phase 1: Corrections de Build

### Corrections effectuées:
| Problème | Solution |
|----------|----------|
| Conflits X11/Qt | Créé [OcctQtCompat.h](file:///home/animehq/OpenEasyCad/src/OcctQtCompat.h) pour `#undef` les macros X11 |
| `SnapType::None` | Renommé en `SnapType::NoSnap` |
| Méthode `Ratio()` manquante | Ajoutée dans [OcctWindow.cpp](file:///home/animehq/OpenEasyCad/src/viewer/OcctWindow.cpp) |
| Noms librairies OCCT 7.9.3 | `TKDESTEP`, `TKDEIGES` au lieu de `TKSTEP`, `TKIGES` |
| `QMenuBar` include | Ajouté dans `MainWindow.cpp` |

---

## Phase 2: Support Wayland

### Contexte
OpenCASCADE (OCCT) n'a **pas de support Wayland natif** - il utilise des appels X11 directs via `Aspect_DisplayConnection` et `Xw_Window`.

### Solution Implémentée: XWayland automatique
Sur les systèmes Wayland, l'application détecte l'environnement et force Qt à utiliser **XWayland** via le platform plugin `xcb`.

### Fichiers modifiés:

#### [main.cpp](file:///home/animehq/OpenEasyCad/src/main.cpp)
- Détection de `WAYLAND_DISPLAY` et `XDG_SESSION_TYPE`
- Forçage automatique de `QT_QPA_PLATFORM=xcb` sur Wayland
- Préservation du choix utilisateur si `QT_QPA_PLATFORM` est déjà défini

### Nouveau viewer (travail futur):
Créé [OcctGLWidget.h](file:///home/animehq/OpenEasyCad/src/viewer/OcctGLWidget.h) / [.cpp](file:///home/animehq/OpenEasyCad/src/viewer/OcctGLWidget.cpp) basé sur `QOpenGLWidget` avec `Aspect_NeutralWindow` pour un support Wayland natif futur quand OCCT l'ajoutera.

---

## Validation

### Tests réussis:
- ✅ Build avec GCC
- ✅ Exécution sur X11 (via XWayland sur système Wayland)
- ✅ Pas de crash BadWindow

### Pour lancer l'application:
```bash
cd /home/animehq/OpenEasyCad/build
./OpenEasyCad
```

### Pour forcer une plateforme:
```bash
# Forcer X11/XWayland
QT_QPA_PLATFORM=xcb ./OpenEasyCad

# Tester Wayland natif (ne fonctionne pas encore à cause d'OCCT)
QT_QPA_PLATFORM=wayland ./OpenEasyCad
```

---

## Limitations Actuelles
- OCCT ne supporte pas Wayland nativement
- L'application utilise XWayland sur les systèmes Wayland
- Le nouveau `OcctGLWidget` est prêt mais non utilisé par défaut

---

## Phase 3: Outils de Sketch 2D et Précision

### Outils Implémentés:
1.  **LineTool** : Segments connectés.
2.  **RectangleTool** : Faces rectangulaires.
3.  **CircleTool** : Faces circulaires (Centre + Rayon).

### Ray-Casting pour Interaction Précise:
Nous avons remplacé la projection orthogonale simple par un **Ray-Casting** complet pour garantir que les clics de souris correspondent exactement aux points sur le plan de travail 3D (Z=0), quelle que soit l'orientation de la caméra. Cela permet une modélisation précise sans erreurs de parallaxe.
