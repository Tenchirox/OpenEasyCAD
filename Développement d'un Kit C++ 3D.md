# **Intégration Avancée de la Technologie OpenCASCADE avec Qt6 : Architecture, Interaction et Algorithmes de Modélisation sur Linux**

## **1\. Introduction et Contexte Technologique**

L'ingénierie logicielle dans le domaine de la Conception Assistée par Ordinateur (CAO) exige une convergence rigoureuse entre la précision mathématique de la géométrie et la fluidité de l'interaction utilisateur. OpenCASCADE Technology (OCCT) s'impose comme le noyau géométrique open-source de référence pour la modélisation par représentation de frontières (B-Rep), offrant les capacités nécessaires aux applications industrielles. Parallèlement, l'évolution du framework Qt vers sa version 6 a introduit des changements paradigmatiques dans l'architecture de rendu, les systèmes de compilation (avec l'adoption de CMake comme standard) et la gestion des événements d'entrée.  
Ce rapport de recherche propose une analyse exhaustive de l'intégration d'OCCT 7.x avec Qt6 sur les plateformes Linux (notamment Ubuntu). Il dépasse la simple visualisation pour explorer l'implémentation de fonctionnalités de modélisation interactive avancées : spécifiquement, le paradigme de modélisation directe "Push-Pull" (Pousser-Tirer), le magnétisme géométrique de précision (Snapping), et la navigation par caméra moderne. L'analyse synthétise les données techniques dispersées pour fournir un plan architectural cohérent, abordant les défis de la compilation modulaire, de l'incorporation de fenêtres natives sous X11 et Wayland, et de la manipulation topologique complexe.  
L'objectif est de fournir une feuille de route détaillée pour les architectes logiciels et les ingénieurs graphiques souhaitant construire des outils de CAO de nouvelle génération, en mettant l'accent sur la robustesse, la maintenabilité et la performance industrielle.

## **2\. Infrastructure Architecturale : CMake et l'Écosystème Qt6 sur Linux**

La transition de Qt5 à Qt6, couplée à l'obsolescence progressive des outils de construction hérités tels que qmake et WOK (Workshop Organization Kit) d'OpenCASCADE, impose une refonte complète de l'infrastructure de build. L'adoption de CMake ne répond pas seulement à une exigence de modernité, mais constitue une nécessité technique pour gérer la complexité croissante des dépendances modulaires sur les systèmes Linux modernes.

### **2.1 Stratégie de Configuration CMake pour la CAO**

Qt6 impose la conformité au standard C++17, une exigence qui se propage à l'ensemble de la chaîne de compilation, y compris l'intégration avec OCCT. Le système de build doit donc être configuré pour orchestrer la rencontre entre les modules Qt strictement typés et les nombreuses bibliothèques partagées d'OCCT.1

#### **2.1.1 Découverte et Liaison des Composants Qt6**

Contrairement aux versions précédentes où les modules étaient souvent monolithiques, Qt6 a segmenté ses fonctionnalités. Dans un fichier CMakeLists.txt, il est impératif de demander explicitement les composants nécessaires. Pour une application de CAO sur Linux, la gestion des contextes OpenGL et des widgets natifs est cruciale. Le composant OpenGLWidgets devient indispensable si l'architecture choisie repose sur QOpenGLWidget plutôt que sur l'intégration de fenêtres natives via QWidget.1  
L'analyse des configurations sur Ubuntu 22.04 et 24.04 révèle des défis spécifiques liés à la localisation des fichiers de configuration CMake pour Qt6, souvent installés dans des répertoires non standard ou nécessitant des paquets de développement spécifiques (qt6-base-dev, qt6-scxml-dev pour les machines d'état, etc.).2  
**Tableau 1 : Composants Qt6 Essentiels pour l'Intégration CAO**

| Composant CMake | Rôle Technique | Justification pour OCCT |
| :---- | :---- | :---- |
| Qt6::Widgets | Gestion des fenêtres et contrôles UI classiques. | Fournit le conteneur QWidget pour la fenêtre de rendu 3D native. |
| Qt6::Gui | Gestion bas niveau des événements fenêtrés et RHI. | Nécessaire pour l'interface avec le système de fenêtrage (X11/Wayland). |
| Qt6::Core | Boucle d'événements, signaux/slots, conteneurs. | Gère la boucle principale et la communication inter-objets. |
| Qt6::OpenGLWidgets | Classes pour l'intégration OpenGL moderne. | Requis si l'approche QOpenGLWidget est privilégiée pour le rendu OCCT. |
| Qt6::LinguistTools | Outils de traduction et d'internationalisation. | Souvent manquant sur les installations Linux minimales, causant des erreurs CMake.4 |

Une configuration CMake robuste doit gérer ces dépendances de manière conditionnelle et explicite :

CMake

cmake\_minimum\_required(VERSION 3.16)  
project(LinuxCadApp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE\_CXX\_STANDARD 17\)  
set(CMAKE\_CXX\_STANDARD\_REQUIRED ON)  
set(CMAKE\_AUTOMOC ON)  
set(CMAKE\_AUTORCC ON)  
set(CMAKE\_AUTOUIC ON)

\# Gestion des chemins spécifiques sur Linux (si installation manuelle de Qt)  
if(UNIX AND NOT APPLE)  
    list(APPEND CMAKE\_PREFIX\_PATH "/opt/Qt/6.5.0/gcc\_64")  
endif()

\# Recherche des paquets obligatoires  
find\_package(Qt6 COMPONENTS Widgets Gui OpenGLWidgets Core REQUIRED)  
find\_package(X11 REQUIRED)  
find\_package(OpenGL REQUIRED)  
\# Freetype est critique pour l'affichage de texte dans la vue 3D OCCT  
find\_package(Freetype REQUIRED) 

#### **2.1.2 Gestion Modulaire des Dépendances OpenCASCADE**

OpenCASCADE Technology n'est pas une bibliothèque monolithique mais un assemblage de plus de soixante "Toolkits" (TK). Une erreur fréquente consiste à tenter de lier l'ensemble des bibliothèques, ce qui gonfle inutilement le temps de chargement et l'empreinte mémoire. L'approche recommandée est une liaison granulaire basée sur les besoins fonctionnels de l'application (Modélisation, Visualisation, Échange de données).6  
Pour une application implémentant les algorithmes de "Push-Pull" et de "Snapping", les dépendances doivent couvrir les domaines suivants :

1. **Noyau et Mathématiques :** TKernel, TKMath (fondations types et algèbre linéaire).  
2. **Primitives et Algorithmes :** TKG2d, TKG3d, TKGeomBase, TKBRep. Ces bibliothèques définissent la géométrie analytique et la topologie B-Rep.  
3. **Algorithmes de Modélisation Avancés :**  
   * TKPrim : Pour la création de primitives de base (boîtes, cylindres).  
   * TKBool : Pour les opérations booléennes (Union, Intersection, Soustraction), essentielles au Push-Pull.  
   * TKFeat : Pour la gestion des fonctionnalités de forme (features) comme les protrusions et dépressions.  
   * TKFillet, TKOffset : Pour les congés et les opérations de décalage.  
   * TKTopAlgo : Algorithmes topologiques généraux.  
   * TKShHealing : Réparation de forme et unification des domaines (crucial pour nettoyer la topologie après un Push-Pull).9  
4. **Visualisation et Sélection :**  
   * TKV3d : Le gestionnaire de vue 3D.  
   * TKService : Services de base pour la visualisation.  
   * TKOpenGl : Le pilote de rendu OpenGL (ou TKOpenGles pour les cibles embarquées).  
   * TKMesh, TKHLR : Maillage pour l'ombrage et suppression des lignes cachées.

L'intégration dans CMake se fait via l'importation des cibles définies par OCCT :

CMake

\# Recherche d'OpenCASCADE via son fichier de configuration  
find\_package(OpenCASCADE REQUIRED)

\# Inclusion des en-têtes  
target\_include\_directories(LinuxCadApp PRIVATE ${OpenCASCADE\_INCLUDE\_DIR})

\# Liaison sélective des bibliothèques  
target\_link\_libraries(LinuxCadApp PRIVATE   
    Qt6::Widgets   
    Qt6::OpenGLWidgets   
    \# Bibliothèques OCCT spécifiques  
    TKernel TKMath TKBRep TKGeomBase TKTopAlgo TKPrim TKBool TKFeat TKShHealing  
    TKV3d TKService TKOpenGl  
)

### **2.3 Résolution des Conflits de Bibliothèques sur Linux**

L'environnement Linux (Ubuntu 22.04/24.04) présente des défis spécifiques liés aux bibliothèques système. OCCT dépend souvent de versions spécifiques de bibliothèques tierces comme Freetype (pour le rendu de texte) et Tcl/Tk (pour l'interpréteur de commandes DRAW). Des conflits binaires peuvent survenir si l'application Qt charge une version de ces bibliothèques différente de celle attendue par OCCT.10  
Il est recommandé de compiler OCCT à partir des sources en utilisant les mêmes bibliothèques système que celles utilisées par le système d'exploitation hôte pour minimiser ces risques. L'utilisation de variables CMake telles que USE\_FREETYPE et USE\_FREEIMAGE permet de forcer l'utilisation des bibliothèques système plutôt que des versions embarquées obsolètes. De plus, la gestion correcte du RPATH dans CMake est essentielle pour garantir que l'exécutable trouve les bibliothèques partagées OCCT (.so) au moment de l'exécution, surtout si elles sont installées dans des répertoires personnalisés comme /opt/occt.7

### **2.4 Structure de Projet pour la Scalabilité**

Pour garantir la maintenabilité d'une application intégrant des technologies aussi diverses que Qt et OCCT, une structure de répertoires rigoureuse s'impose. Cette structure doit isoler la logique métier (modélisation géométrique) de la couche de présentation (interface utilisateur).1

* **src/app** : Contient le point d'entrée main.cpp, la classe MainWindow dérivée de QMainWindow, et la gestion globale de l'application.  
* **src/occ** : Encapsule tout le code spécifique à OpenCASCADE. C'est ici que résident les classes "pont" comme la fenêtre native (OcctWindow), le widget de visualisation (OcctViewer), et le contrôleur d'entrées (AIS\_ViewController). Cette isolation permet de mettre à jour la version d'OCCT sans impacter le reste de l'interface.  
* **src/modeling** : Abrite les algorithmes de CAO purs. Les classes ici gèrent la logique du "Push-Pull", le moteur de "Snapping", et les opérations booléennes. Elles ne doivent pas dépendre de QtGui ou QtWidgets, mais uniquement des structures de données topologiques (TopoDS).  
* **src/resources** : Fichiers de ressources Qt (.qrc), shaders, et icônes.  
* **cmake** : Modules CMake personnalisés pour la recherche des dépendances non standard.

## **3\. Architecture de Visualisation : Intégration de V3d\_View dans Qt6**

Le cœur visuel d'une application de CAO réside dans sa capacité à afficher des modèles 3D complexes avec fluidité. L'intégration de la classe V3d\_View d'OCCT dans l'architecture de widgets de Qt6 sur Linux (X11/Wayland) présente deux approches techniques distinctes, chacune avec ses implications en termes de performance et de complexité.

### **3.1 Approche A : Intégration de Fenêtre Native (Performance Maximale)**

Cette méthode est historiquement privilégiée pour les applications de CAO lourdes. Elle consiste à créer une fenêtre native X11 (via la classe Xw\_Window d'OCCT) et à l'incruster physiquement dans un QWidget qui sert de conteneur. Cette technique permet au pilote OpenGL d'OCCT de dessiner directement dans le tampon de la fenêtre, contournant le moteur de composition de Qt. Cela garantit une latence minimale et des performances maximales pour les scènes complexes.13

#### **3.1.1 Implémentation Technique sous Linux (X11)**

La clé de cette intégration réside dans la récupération de l'identifiant de fenêtre (Window ID) sous-jacent du QWidget et sa transmission à OCCT. Sous Qt6, l'accès aux identifiants natifs a été abstrait, nécessitant l'utilisation de QPlatformNativeInterface ou le cast direct de winId() en type Window (XID) sur les systèmes X11.  
Pour que cette greffe fonctionne sans artefacts graphiques (scintillement, fenêtres noires), le QWidget hôte doit être configuré avec des attributs spécifiques qui désactivent le moteur de rendu de Qt pour cette zone :

C++

// Configuration du Widget Hôte  
OcctWidget::OcctWidget(QWidget\* parent) : QWidget(parent) {  
    // Indique à Qt de ne pas peindre le fond (géré par OCCT)  
    setAttribute(Qt::WA\_PaintOnScreen);  
    setAttribute(Qt::WA\_NoSystemBackground);  
    // Force la création d'une fenêtre native pour ce widget  
    setAttribute(Qt::WA\_NativeWindow);   
}

// Surcharge du moteur de peinture pour le désactiver  
QPaintEngine\* OcctWidget::paintEngine() const {  
    return nullptr;   
}

L'initialisation de la vue OCCT se fait ensuite en créant une Xw\_Window qui enveloppe le winId du widget Qt. Sur Linux, cela nécessite également une connexion au serveur d'affichage via Aspect\_DisplayConnection.15

C++

// Initialisation de la Vue OCCT sur Linux  
void OcctWidget::initializeViewer() {  
    // 1\. Connexion au serveur d'affichage X11  
    Handle(Aspect\_DisplayConnection) aDisplayConnection \= new Aspect\_DisplayConnection();  
      
    // 2\. Création du pilote graphique OpenGL  
    Handle(OpenGl\_GraphicDriver) aGraphicDriver \= new OpenGl\_GraphicDriver(aDisplayConnection);  
      
    // 3\. Création du Viewer et de la Vue  
    m\_viewer \= new V3d\_Viewer(aGraphicDriver);  
    m\_viewer-\>SetDefaultLights();  
    m\_viewer-\>SetLightOn();  
    m\_view \= m\_viewer-\>CreateView();  
      
    // 4\. Création de la fenêtre native OCCT (Xw\_Window) à partir du WinID Qt  
    // Le cast en (Window) est spécifique à l'implémentation X11  
    WId winId \= this-\>winId();  
    Handle(Xw\_Window) aWindow \= new Xw\_Window(aDisplayConnection, (Window)winId);  
      
    // 5\. Association de la fenêtre à la vue  
    m\_view-\>SetWindow(aWindow);  
    if (\!aWindow-\>IsMapped()) {  
        aWindow-\>Map();  
    }  
      
    // 6\. Création du contexte interactif pour la sélection/visualisation  
    m\_context \= new AIS\_InteractiveContext(m\_viewer);  
}

#### **3.1.2 Limitations et Défis sous Wayland**

L'approche par fenêtre native, bien que performante, est intrinsèquement liée au protocole X11 (Xw\_Window). Avec la transition d'Ubuntu vers Wayland par défaut (versions 22.04+), cette méthode rencontre des obstacles majeurs. Qt6 sous Wayland n'expose pas de XID de la même manière. Pour contourner cela, les applications doivent souvent être forcées de s'exécuter via **XWayland** en définissant la variable d'environnement QT\_QPA\_PLATFORM=xcb. Une intégration native Wayland exigerait une implémentation spécifique côté OCCT (potentiellement via EGL), qui est moins mature et documentée que l'implémentation GLX/X11 historique.17

### **3.2 Approche B : Utilisation de QOpenGLWidget (Intégration UI Supérieure)**

L'alternative moderne est l'utilisation de QOpenGLWidget. Dans ce scénario, OCCT ne rend pas directement à l'écran, mais dans un Framebuffer Object (FBO) OpenGL géré par Qt. Qt compose ensuite ce FBO avec le reste de l'interface utilisateur. Cela permet de superposer des widgets Qt (boutons, menus transparents) directement sur la vue 3D, ce qui est impossible avec l'approche par fenêtre native sans astuces complexes.13  
Cependant, cette méthode impose une pénalité de performance due à la copie des tampons (blitting) et nécessite une configuration minutieuse du pilote OpenGl\_GraphicDriver pour empêcher OCCT de gérer l'échange des tampons (buffersNoSwap \= true), déléguant cette tâche à Qt.  
**Recommandation Stratégique :** Pour une application de modélisation intensive ciblant des assemblages complexes, l'approche **Fenêtre Native (QWidget/Xw\_Window)** reste supérieure en termes de fluidité d'affichage et de réactivité, malgré ses limitations d'intégration UI. C'est l'architecture privilégiée pour les outils de CAO professionnels sur Linux.

## **4\. Moteur d'Interaction Avancé : AIS\_ViewController**

La gestion des interactions utilisateur dans un environnement 3D a été radicalement modernisée avec l'introduction de la classe AIS\_ViewController dans OCCT 7.4. Auparavant, les développeurs devaient mapper manuellement les événements de souris aux transformations de la caméra, une tâche sujette aux erreurs mathématiques et aux incohérences de comportement. AIS\_ViewController unifie cette logique, offrant une machine à états robuste pour la navigation, la sélection et le survol.20

### **4.1 Architecture du Contrôleur**

L'implémentation dans Qt6 consiste à faire hériter le widget de visualisation de AIS\_ViewController. Les méthodes d'événements de Qt (mousePressEvent, mouseMoveEvent, wheelEvent) sont surchargées pour transférer les données brutes au contrôleur, qui détermine ensuite l'action sémantique (rotation, sélection, zoom) à effectuer.  
Le contrôleur gère :

* **La reconnaissance des gestes :** Distinction entre un clic simple (sélection) et un glisser (navigation ou sélection par rectangle).  
* **La dynamique de la caméra :** Gestion de l'inertie et de l'accélération pour une navigation fluide.  
* **Le pipeline de sélection :** Routage des coordonnées de la souris vers AIS\_InteractiveContext pour la détection d'objets.  
* **La gestion multithread :** Séparation (optionnelle mais recommandée) entre le thread GUI qui reçoit les entrées et le thread de rendu qui met à jour la vue.

### **4.2 Personnalisation de la Navigation (Style SketchUp)**

Une exigence fréquente des utilisateurs venant d'autres outils de CAO est la personnalisation des contrôles. Le modèle de navigation "Style SketchUp" est particulièrement populaire :

* **Rotation (Orbit) :** Bouton du Milieu (Molette cliquée).  
* **Panoramique (Pan) :** Majuscule \+ Bouton du Milieu.  
* **Zoom :** Rotation de la molette.

AIS\_ViewController permet cette configuration via la classe AIS\_MouseGestureMap. Au lieu de coder en dur les réactions aux événements, on associe des combinaisons de touches/boutons à des énumérations d'actions.20

C++

// Configuration de la Navigation Style SketchUp  
void OcctWidget::configureGestures() {  
    AIS\_MouseGestureMap& aMap \= this-\>ChangeMouseGestureMap();  
    aMap.Clear(); // Nettoyage des défauts

    // Association de la Rotation au Bouton du Milieu (MiddleButton)  
    aMap.Bind(Aspect\_VKeyMouse\_MiddleButton, AIS\_MouseGesture\_RotateOrbit);

    // Association du Panoramique à Maj \+ Bouton du Milieu  
    aMap.Bind(Aspect\_VKeyMouse\_MiddleButton | Aspect\_VKeyFlags\_SHIFT, AIS\_MouseGesture\_Pan);

    // Le Zoom via la molette est géré par défaut par UpdateMouseScroll  
    // mais peut être ajusté via les paramètres de sensibilité  
}

// Mapping des événements Qt vers OCCT  
void OcctWidget::mousePressEvent(QMouseEvent\* event) {  
    const Graphic3d\_Vec2i pos(event-\>position().x(), event-\>position().y());  
    const Aspect\_VKeyMouse buttons \= mapQtButtons(event-\>buttons());  
    const Aspect\_VKeyFlags flags \= mapQtModifiers(event-\>modifiers());  
      
    // Le contrôleur décide si c'est un début de rotation ou une sélection  
    UpdateMouseButtons(pos, buttons, flags, false);  
      
    if (toAskNextFrame) update(); // Demande de redessin si nécessaire  
}

Cette abstraction permet de changer le schéma de navigation à la volée (par exemple, pour offrir un mode "Style SolidWorks" ou "Style Blender") sans réécrire la logique de bas niveau.

### **4.3 Gestion du Zoom "Stick-to-Ray" et High-DPI**

Un aspect critique de la navigation moderne est le zoom centré sur le curseur ("Stick-to-Ray"), où le point sous la souris reste fixe à l'écran pendant le zoom. AIS\_ViewController gère cela nativement, contrairement aux implémentations manuelles précédentes qui zoomaient souvent vers le centre de la vue.  
De plus, sur les écrans haute densité (High-DPI), fréquents sur les stations de travail Linux modernes, il est crucial de transmettre le devicePixelRatio de Qt à la vue OCCT. Sans cela, les coordonnées de picking seront décalées, rendant la sélection et le snapping imprécis.24

## **5\. Moteur de Magnétisme (Snapping) : Précision Géométrique**

La modélisation de précision est impossible sans un moteur de magnétisme (Snapping) performant. Ce système doit attirer le curseur vers des éléments topologiques remarquables (Sommets, Arêtes, Milieux, Centres de face) lorsqu'il se trouve à proximité.

### **5.1 Mécanisme Hybride de Détection**

Le snapping repose sur une interaction complexe entre la sélection 2D et la géométrie 3D. L'approche purement 2D (basée sur les pixels) est rapide mais manque de contexte de profondeur. L'approche purement 3D (lancer de rayon) est précise mais coûteuse. La solution optimale, implémentée via SelectMgr, est hybride :

1. **Détection Topologique :** Utilisation du BVH (Bounding Volume Hierarchy) d'OCCT pour identifier rapidement les objets sous le curseur.  
2. **Filtrage par Type :** Activation temporaire de modes de sélection spécifiques (TopAbs\_VERTEX, TopAbs\_EDGE) pour cibler les éléments d'intérêt.  
3. **Projection Géométrique :** Calcul précis du point le plus proche sur l'élément détecté.

### **5.2 Implémentation du Snapping sur Sommet et Arête**

OCCT gère la sélection via des "Propriétaires" (SelectMgr\_EntityOwner). Pour implémenter le snapping, on interroge le contexte interactif à chaque mouvement de souris.  
**Algorithme de Snapping :**

1. **Mouvement de la Souris :** À chaque mouseMoveEvent, le contexte effectue un MoveTo pour détecter les objets.  
2. **Priorité de Sélection :** Le snapping aux sommets doit avoir la priorité sur les arêtes, et les arêtes sur les faces. Cela se gère via les priorités de sélection dans AIS\_InteractiveContext.  
3. **Récupération de la Géométrie :** Une fois un propriétaire détecté (StdSelect\_BRepOwner), on extrait la TopoDS\_Shape sous-jacente.  
   * **Cas du Sommet (TopAbs\_VERTEX) :** On utilise BRep\_Tool::Pnt(vertex) pour obtenir les coordonnées 3D exactes.  
   * **Cas de l'Arête (TopAbs\_EDGE) :** C'est plus complexe. On projette le rayon de la souris (obtenu via V3d\_View::Convert) sur la courbe 3D de l'arête pour trouver le point le plus proche.

C++

// Logique de Snapping Simplifiée  
gp\_Pnt OcctWidget::snapToGeometry(const Graphic3d\_Vec2i& mousePos) {  
    m\_context-\>MoveTo(mousePos.x(), mousePos.y(), m\_view, Standard\_False);  
      
    if (m\_context-\>HasDetected()) {  
        Handle(SelectMgr\_EntityOwner) owner \= m\_context-\>DetectedOwner();  
        Handle(StdSelect\_BRepOwner) brepOwner \= Handle(StdSelect\_BRepOwner)::DownCast(owner);  
          
        if (\!brepOwner.IsNull()) {  
            TopoDS\_Shape shape \= brepOwner-\>Shape();  
              
            // Snapping sur Sommet  
            if (shape.ShapeType() \== TopAbs\_VERTEX) {  
                return BRep\_Tool::Pnt(TopoDS::Vertex(shape));  
            }  
              
            // Snapping sur Arête (Point le plus proche)  
            if (shape.ShapeType() \== TopAbs\_EDGE) {  
                TopoDS\_Edge edge \= TopoDS::Edge(shape);  
                // Projection du rayon souris sur la courbe de l'arête  
                // Utilisation de GeomAPI\_ProjectPointOnCurve ou Extrema\_ExtPC  
                return ComputeNearestPointOnEdge(edge, mousePos);  
            }  
        }  
    }  
    return gp\_Pnt(0,0,0); // Retour par défaut ou grille  
}

### **5.3 Snapping Avancé : Milieu et Centres**

Le snapping sur le "Milieu" d'une arête n'est pas un mode standard d'OCCT. Il doit être calculé algorithmiquement :

* Récupérer la courbe paramétrique de l'arête et son intervalle $\[u\_{min}, u\_{max}\]$.  
* Calculer le point au paramètre $u\_{mid} \= (u\_{min} \+ u\_{max}) / 2$.  
* Projeter ce point 3D en coordonnées écran.  
* Si le curseur est dans un rayon de tolérance (ex: 10 pixels) de ce point projeté, forcer le snap sur le milieu.25

## **6\. Algorithmique de Modélisation : Le Workflow "Push-Pull"**

La fonction "Push-Pull" (Pousser-Tirer) est l'archétype de la modélisation directe intuitive. Elle permet à l'utilisateur de sélectionner une face plane et de l'extruder dynamiquement pour ajouter ou soustraire de la matière. Son implémentation est un exercice complexe combinant détection, géométrie constructive et opérations booléennes.

### **6.1 Étape 1 : Détection et Validation de la Face**

Le workflow commence par le survol. L'application active le mode de sélection de faces (Mode 4). Au clic, la face sélectionnée (TopoDS\_Face) est analysée.

* **Validation de Planéité :** Le Push-Pull standard s'applique aux faces planes. On utilise BRep\_Tool::Surface pour vérifier que la géométrie sous-jacente est de type Geom\_Plane.  
* **Calcul de la Normale :** La direction d'extrusion est déterminée par la normale de la face. Il est crucial de prendre en compte l'orientation topologique (Forward/Reversed) de la face dans le solide. La normale géométrique doit être inversée si l'orientation est Reversed pour garantir qu'elle pointe vers l'extérieur du matériau.27

### **6.2 Étape 2 : Extrusion Interactive et Prévisualisation**

Pendant le glisser-déposer (drag), l'application ne modifie pas la topologie réelle (opération trop coûteuse). Elle calcule un vecteur de translation $\\vec{V} \= \\vec{N} \\times d$ (où $d$ est la distance souris projetée sur la normale). Une forme temporaire (souvent un prisme en fil de fer ou semi-transparent) est générée via BRepPrimAPI\_MakePrism pour donner un retour visuel immédiat à l'utilisateur.29

### **6.3 Étape 3 : Opération Booléenne (Fuse vs Cut)**

Au relâchement de la souris, l'opération topologique réelle est déclenchée. La nature de l'opération dépend de la direction :

* **Extrusion (Vers l'extérieur) :** Si le vecteur est aligné avec la normale, on ajoute de la matière \-\> **Fusion (BRepAlgoAPI\_Fuse)**.  
* **Intrusion (Vers l'intérieur) :** Si le vecteur est opposé à la normale, on retire de la matière \-\> **Soustraction (BRepAlgoAPI\_Cut)**.

Il existe une distinction importante entre l'utilisation de BRepPrimAPI\_MakePrism (qui crée une primitive isolée) et BRepFeat\_MakePrism. BRepFeat est une classe plus avancée conçue spécifiquement pour les "features" (fonctionnalités de forme). Elle gère mieux les conditions aux limites complexes (ex: "extruder jusqu'à la prochaine face"), mais pour un Push-Pull interactif rapide, la combinaison BRepPrimAPI \+ BRepAlgoAPI offre souvent plus de flexibilité et de contrôle.30

### **6.4 Étape 4 : Nettoyage Topologique et Unification**

C'est l'étape critique souvent négligée. Une opération booléenne brute laisse souvent des "cicatrices" : des arêtes inutiles là où la nouvelle géométrie touche l'ancienne sur un même plan (faces coplanaires). Pour obtenir un véritable comportement "Push-Pull" fluide, il faut éliminer ces redondances. L'outil **ShapeUpgrade\_UnifySameDomain** est conçu pour cela. Il analyse le modèle résultant, détecte les faces adjacentes partageant la même géométrie de surface, et les fusionne en une seule face, supprimant les arêtes internes. Sans cette étape, le modèle se fragmente rapidement, rendant les modifications ultérieures difficiles.9  
**Tableau 2 : Pipeline de l'Algorithme Push-Pull**

| Étape | Classe OCCT Principale | Fonction |
| :---- | :---- | :---- |
| 1\. Sélection | AIS\_InteractiveContext | Détection de la face sous le curseur (Mode 4). |
| 2\. Analyse | BRep\_Tool, GeomLProp\_SLProps | Vérification de planéité et calcul de la normale orientée. |
| 3\. Prévisualisation | BRepPrimAPI\_MakePrism | Création d'un prisme temporaire pour le feedback visuel. |
| 4\. Construction | BRepAlgoAPI\_Fuse / Cut | Opération booléenne entre le corps principal et le prisme. |
| 5\. Optimisation | ShapeUpgrade\_UnifySameDomain | Nettoyage des arêtes inutiles et fusion des faces coplanaires. |

## **7\. Conclusion et Perspectives**

L'intégration d'OpenCASCADE 7.x avec Qt6 sur Linux représente un défi d'ingénierie significatif, nécessitant une maîtrise à la fois des systèmes de build modernes (CMake), de l'architecture graphique bas niveau (X11/OpenGL), et de la topologie B-Rep.  
L'analyse démontre que la réussite de ce projet repose sur trois piliers :

1. **Une infrastructure CMake modulaire** capable de gérer finement les dépendances d'OCCT et les composants de Qt6.  
2. **Une architecture d'interaction robuste** basée sur AIS\_ViewController pour unifier la navigation et la sélection, offrant une expérience utilisateur fluide comparable aux standards de l'industrie (type SketchUp).  
3. **Un pipeline de modélisation rigoureux**, où le "Push-Pull" n'est pas une simple extrusion, mais une séquence sophistiquée de construction primitive, d'opérations booléennes floues (Fuzzy Booleans) et de nettoyage topologique via UnifySameDomain.

Pour les développements futurs, l'attention devra se porter sur la compatibilité native avec Wayland, l'optimisation des performances de rendu via le "Ray-Tracing" temps réel d'OCCT (intégré dans TKV3d), et la gestion des assemblages complexes via OCAF (Open CASCADE Application Framework) pour structurer les données au-delà de la géométrie pure.

#### **Sources des citations**

1. Getting started with CMake | Build with CMake | Qt 6.10.2 \- Qt Documentation, consulté le février 9, 2026, [https://doc.qt.io/qt-6/cmake-get-started.html](https://doc.qt.io/qt-6/cmake-get-started.html)  
2. Can't build QT6 with CMake on ubuntu \- Stack Overflow, consulté le février 9, 2026, [https://stackoverflow.com/questions/71448984/cant-build-qt6-with-cmake-on-ubuntu](https://stackoverflow.com/questions/71448984/cant-build-qt6-with-cmake-on-ubuntu)  
3. Qt6 \- cmake \- Qt Forum, consulté le février 9, 2026, [https://forum.qt.io/topic/121585/qt6-cmake](https://forum.qt.io/topic/121585/qt6-cmake)  
4. Ubuntu 24.04: CMake couldn't find Qt6LinguistTools \- Qt Forum, consulté le février 9, 2026, [https://forum.qt.io/topic/161483/ubuntu-24-04-cmake-couldn-t-find-qt6linguisttools](https://forum.qt.io/topic/161483/ubuntu-24-04-cmake-couldn-t-find-qt6linguisttools)  
5. How to install Qt6 LinguistTools development package on Ubuntu 24.04?, consulté le février 9, 2026, [https://askubuntu.com/questions/1535222/how-to-install-qt6-linguisttools-development-package-on-ubuntu-24-04](https://askubuntu.com/questions/1535222/how-to-install-qt6-linguisttools-development-package-on-ubuntu-24-04)  
6. Building with CMake \- Open CASCADE Technology, consulté le février 9, 2026, [https://old.opencascade.com/doc/occt-7.0.0/overview/html/occt\_dev\_guides\_\_building\_cmake.html](https://old.opencascade.com/doc/occt-7.0.0/overview/html/occt_dev_guides__building_cmake.html)  
7. Building with CMake \- Open CASCADE Technology Documentation, consulté le février 9, 2026, [https://dev.opencascade.org/doc/occt-7.4.0/overview/html/occt\_dev\_guides\_\_building\_cmake.html](https://dev.opencascade.org/doc/occt-7.4.0/overview/html/occt_dev_guides__building_cmake.html)  
8. OCC-CSG/CMakeLists.txt at master \- GitHub, consulté le février 9, 2026, [https://github.com/miho/OCC-CSG/blob/master/CMakeLists.txt](https://github.com/miho/OCC-CSG/blob/master/CMakeLists.txt)  
9. BRepAlgoAPI\_Fuse SimplifyResult() for BRepPrimAPI\_MakePrism without fuse, consulté le février 9, 2026, [https://dev.opencascade.org/content/brepalgoapifuse-simplifyresult-brepprimapimakeprism-without-fuse](https://dev.opencascade.org/content/brepalgoapifuse-simplifyresult-brepprimapimakeprism-without-fuse)  
10. Building provided Qt sample on OpenCascade 6.9.0 \- Forum Open Cascade Technology, consulté le février 9, 2026, [https://dev.opencascade.org/content/building-provided-qt-sample-opencascade-690](https://dev.opencascade.org/content/building-provided-qt-sample-opencascade-690)  
11. \[cmake\] Qt6 cmake errors · Issue \#6390 · PointCloudLibrary/pcl \- GitHub, consulté le février 9, 2026, [https://github.com/PointCloudLibrary/pcl/issues/6390](https://github.com/PointCloudLibrary/pcl/issues/6390)  
12. Developing Qt6 Projects With CMake | Tools | \#QtWS21, consulté le février 9, 2026, [https://www.qt.io/development/resources/videos/developing-qt6-projects-with-cmake-tools-qtws21?hsLang=en](https://www.qt.io/development/resources/videos/developing-qt6-projects-with-cmake-tools-qtws21?hsLang=en)  
13. How to visualize OpenCascade on QOpenGLWidget or QQuickFramebufferObject (qt6)?, consulté le février 9, 2026, [https://stackoverflow.com/questions/78922288/how-to-visualize-opencascade-on-qopenglwidget-or-qquickframebufferobject-qt6](https://stackoverflow.com/questions/78922288/how-to-visualize-opencascade-on-qopenglwidget-or-qquickframebufferobject-qt6)  
14. gkv311/occt-samples-qt: Open CASCADE Technology sample \- 3D Viewer within Qt Widgets window \- GitHub, consulté le février 9, 2026, [https://github.com/gkv311/occt-samples-qopenglwidget](https://github.com/gkv311/occt-samples-qopenglwidget)  
15. Visualization with Qt \- What is wrong in my code ? \- Forum Open Cascade Technology, consulté le février 9, 2026, [https://dev.opencascade.org/content/visualization-qt-what-wrong-my-code](https://dev.opencascade.org/content/visualization-qt-what-wrong-my-code)  
16. How to embed opencascade V3d\_View in gtkmm widget \- Stack Overflow, consulté le février 9, 2026, [https://stackoverflow.com/questions/68541925/how-to-embed-opencascade-v3d-view-in-gtkmm-widget](https://stackoverflow.com/questions/68541925/how-to-embed-opencascade-v3d-view-in-gtkmm-widget)  
17. Qt for Embedded Linux | Qt 6.10 \- Qt Documentation, consulté le février 9, 2026, [https://doc.qt.io/qt-6/embedded-linux.html](https://doc.qt.io/qt-6/embedded-linux.html)  
18. Snapcraft pack Qt6 for Ubuntu Core \- Support and Help, consulté le février 9, 2026, [https://discourse.ubuntu.com/t/snapcraft-pack-qt6-for-ubuntu-core/68227](https://discourse.ubuntu.com/t/snapcraft-pack-qt6-for-ubuntu-core/68227)  
19. OCCT Viewer and GTK \- Unlimited 3D \- WordPress.com, consulté le février 9, 2026, [https://unlimited3d.wordpress.com/2021/07/29/occt-viewer-and-gtk/](https://unlimited3d.wordpress.com/2021/07/29/occt-viewer-and-gtk/)  
20. AIS\_ViewController in OCCT 7.4.0 \- Unlimited 3D \- WordPress.com, consulté le février 9, 2026, [https://unlimited3d.wordpress.com/2019/11/06/ais\_viewcontroller-in-occt-7-4-0/](https://unlimited3d.wordpress.com/2019/11/06/ais_viewcontroller-in-occt-7-4-0/)  
21. AIS\_ViewController Class Reference \- Open CASCADE Technology, consulté le février 9, 2026, [https://dev.opencascade.org/doc/refman/html/class\_a\_i\_s\_\_\_view\_controller.html](https://dev.opencascade.org/doc/refman/html/class_a_i_s___view_controller.html)  
22. Maya Style Navigation in SketchUp \- Feature Requests, consulté le février 9, 2026, [https://forums.sketchup.com/t/maya-style-navigation-in-sketchup/6010](https://forums.sketchup.com/t/maya-style-navigation-in-sketchup/6010)  
23. Rotation Managing: AIS\_ViewCube with Left Mouse Click & Camera Rotation with Right Click \- Forum Open Cascade Technology, consulté le février 9, 2026, [https://dev.opencascade.org/content/rotation-managing-aisviewcube-left-mouse-click-camera-rotation-right-click](https://dev.opencascade.org/content/rotation-managing-aisviewcube-left-mouse-click-camera-rotation-right-click)  
24. Qt6 & V3d\_Viewer using occtWindow class implementation device pixel ratio issue, consulté le février 9, 2026, [https://dev.opencascade.org/content/qt6-v3dviewer-using-occtwindow-class-implementation-device-pixel-ratio-issue](https://dev.opencascade.org/content/qt6-v3dviewer-using-occtwindow-class-implementation-device-pixel-ratio-issue)  
25. Snap to midpoint \- Forum Open Cascade Technology, consulté le février 9, 2026, [https://dev.opencascade.org/content/snap-midpoint](https://dev.opencascade.org/content/snap-midpoint)  
26. potential algorithm for vertex snapping. : r/godot \- Reddit, consulté le février 9, 2026, [https://www.reddit.com/r/godot/comments/r1vihx/potential\_algorithm\_for\_vertex\_snapping/](https://www.reddit.com/r/godot/comments/r1vihx/potential_algorithm_for_vertex_snapping/)  
27. Set normal of surface or face \- Forum Open Cascade Technology, consulté le février 9, 2026, [https://dev.opencascade.org/content/set-normal-surface-or-face](https://dev.opencascade.org/content/set-normal-surface-or-face)  
28. Correct face normal calculation \- Forum Open Cascade Technology, consulté le février 9, 2026, [https://dev.opencascade.org/content/correct-face-normal-calculation](https://dev.opencascade.org/content/correct-face-normal-calculation)  
29. BRepPrimAPI\_MakePrism Class Reference \- Open CASCADE Technology, consulté le février 9, 2026, [https://dev.opencascade.org/doc/refman/html/class\_b\_rep\_prim\_a\_p\_i\_\_\_make\_prism.html](https://dev.opencascade.org/doc/refman/html/class_b_rep_prim_a_p_i___make_prism.html)  
30. BRepFeat\_MakePrism Class Reference \- Open CASCADE Technology, consulté le février 9, 2026, [https://dev.opencascade.org/doc/refman/html/class\_b\_rep\_feat\_\_\_make\_prism.html](https://dev.opencascade.org/doc/refman/html/class_b_rep_feat___make_prism.html)  
31. Open CASCADE Technology: Modeling Algorithms, consulté le février 9, 2026, [https://dev.opencascade.org/doc/overview/html/occt\_user\_guides\_\_modeling\_algos.html](https://dev.opencascade.org/doc/overview/html/occt_user_guides__modeling_algos.html)  
32. How to fuse face and face by OpenCascade V7.4.0? \- Forum Open Cascade Technology, consulté le février 9, 2026, [https://dev.opencascade.org/content/how-fuse-face-and-face-opencascade-v740](https://dev.opencascade.org/content/how-fuse-face-and-face-opencascade-v740)