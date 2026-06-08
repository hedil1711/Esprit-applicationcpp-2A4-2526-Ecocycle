# EcoCycleApp ♻️

## Description

**EcoCycleApp** est une application de bureau développée avec **Qt 6 / C++** dans le cadre d'un projet étudiant à **ESPRIT**. Elle offre une plateforme intégrée de gestion pour une entreprise spécialisée dans le recyclage et la gestion des déchets (poubelles intelligentes). L'application couvre plusieurs modules métiers : gestion des employés, clients, contrats, équipements, stock, poubelles connectées et un chatbot IA.

---

## Technologies utilisées

| Couche | Technologies |
|---|---|
| **Frontend** | Qt 6.7 – QWidgets, Qt Charts, Qt 3D (Qt3DCore / Qt3DRender / Qt3DExtras) |
| **Backend** | C++17 |
| **Base de données** | Oracle SQL (via Qt SQL / ODBC) |
| **Embarqué / IoT** | Arduino (communication série Qt SerialPort) — 3 classes : Monitor, RFID, Client |
| **IA / Vision** | Python 3 · OpenCV · face_recognition (auth faciale) · MediaPipe (hand tracking) |
| **IA Analyse** | OpenAI API (recommandation équipements) · API Gemini (Chatbot) |
| **Réseau** | Qt Network (API Gemini, OpenAI, email SMTP) |
| **Génération PDF** | Qt PrintSupport · QPainter |
| **3D Qt** | Qt3DCore / Qt3DRender / Qt3DExtras (jumeau numérique poubelle) |
| **3D Web** | HTML5 Canvas + JavaScript isométrique (dépôt produits) |
| **Cartographie** | Leaflet.js + OpenStreetMap (carte + itinéraires) |

---

## Prérequis

- **Qt 6.7.3** avec le kit MinGW 64-bit
- **Qt Creator** (recommandé : ≥ 12)
- **Oracle Database** avec un DSN ODBC configuré
- **Python 3.10+** avec les packages :
  ```bash
  pip install opencv-python face_recognition mediapipe
  ```
- **Arduino IDE** (pour flasher le firmware sur la carte)
- Webcam fonctionnelle (authentification faciale + hand tracking)

---

## Structure du projet

```
EcoCycleFinal4/
├── main.cpp                       # Point d'entrée de l'application
├── EcoCycleApp.pro                # Fichier projet Qt (qmake)
├── ressources.qrc                 # Ressources Qt (images, assets)
├── stock3d.qrc                    # Ressources Qt pour la vue 3D stock
│
├── mainwindow.cpp / .h / .ui      # Fenêtre principale (navigation + tous modules)
├── login.cpp / .h / .ui           # Fenêtre de connexion + auth faciale (Python)
├── connection.cpp / .h            # Connexion Oracle (singleton)
│
├── employe.cpp / .h               # Module Employés (CRUD, stats, PDF, comptes email)
├── client.cpp / .h                # Module Clients (CRUD, historique, RFID)
├── clienthistorydialog.cpp/.h     # Dialogue historique client
├── contrat.cpp / .h               # Module Contrats (CRUD, validation)
├── contratgenerator.cpp / .h      # Génération PDF de contrats
├── emailcontrat.cpp / .h          # Envoi de contrats par email (SMTP)
│
├── equipement.cpp / .h            # Module Équipements (CRUD, stats, filtres)
├── equipementai.cpp / .h          # Panel IA : recommandation équipement (OpenAI)
│                                  #   + mission camion temps réel avec itinéraire
│
├── poubelle.cpp / .h              # Module Poubelles (CRUD, IoT Arduino)
├── poubelle3ddialog.cpp / .h      # Jumeau numérique 3D (Qt3D) + hand tracking IA
│                                  #   → poubelle rotative contrôlée à la main
│
├── produit.cpp / .h               # Module Stock / Produits (CRUD, valorisation)
├── stock3ddialog.cpp / .h         # Dépôt 3D isométrique (widget Qt)
├── stock3d/
│   └── stock3d.html               # Vue dépôt 3D isométrique (HTML5 Canvas)
│
├── arduino.cpp / .h               # 3 classes Arduino :
│                                  #   ArduinoMonitor (capteur remplissage)
│                                  #   ArduinoRFID   (lecteur badge)
│                                  #   ArduinoClient (clavier + audio)
├── mapwidget.cpp / .h             # Carte Leaflet (markers + itinéraires auto)
├── chatbot.cpp / .h               # Module Chatbot (API Gemini)
├── smtp.cpp / .h                  # Client SMTP simplifié
│
├── images/                        # Assets graphiques (logos, icônes, etc.)
├── dossier_contrats/              # Contrats PDF générés (créé à l'exécution)
│
└── build/
    └── Desktop_Qt_6_7_3_MinGW_64_bit-Debug/
        └── debug/
            ├── EcoCycleApp.exe
            ├── ai_hand_tracker.py     # Script Python hand tracking (MediaPipe)
            └── face_auth/
                ├── face_auth.py       # Script Python reconnaissance faciale
                └── images/            # Photos de référence des employés
```

---

## Installation & Compilation

1. **Cloner le dépôt**
   ```bash
   git clone https://github.com/farahbenasker9-star/Esprit-applicationcpp-2A4-2526-Ecocycle.git
   cd EcoCycleApp
   ```

2. **Ouvrir le projet dans Qt Creator**
   - Fichier → Ouvrir → `EcoCycleApp.pro`
   - Sélectionner le kit **Desktop Qt 6.7.3 MinGW 64-bit**

3. **Configurer la base de données**
   - Créer un DSN ODBC pointant vers votre instance Oracle
   - Mettre à jour les paramètres de connexion dans `connection.cpp`

4. **Configurer Python**
   ```bash
   pip install opencv-python face_recognition mediapipe
   ```
   - Placer `face_auth.py` + dossier `images/` dans le répertoire de l'exécutable (pour l'auth faciale)
   - Placer `ai_hand_tracker.py` dans le répertoire de l'exécutable (pour le hand tracking)

5. **Compiler et lancer**
   ```bash
   qmake EcoCycleApp.pro
   mingw32-make
   ```

---

## Fonctionnalités détaillées par module

---

### 🔐 Authentification
- Login sécurisé par email / mot de passe
acces admin : HR / mot de passe: hr123
- **Reconnaissance faciale** : le script Python `face_auth.py` (OpenCV + face_recognition) ouvre la webcam, compare le visage capturé avec la photo enregistrée de l'employé et renvoie `MATCH_SUCCESS` ou `MATCH_FAILED` à l'application Qt
mettre votre photo et la rennomer avec un numero: build\Desktop_Qt_6_7_3_MinGW_64_bit-Debug\debug\face_auth\images
mettre votre email et mot de passe et numero d'image dans : `mainwindow.cpp`(void MainWindow::appliquerDroitsAcces)

---

### 👷 Gestion des Employés
- CRUD complet (CIN, nom, prénom, poste, salaire, date d'embauche, badge, âge, genre)
- Recherche et tri multicritères
- Export PDF de la liste
- Génération de contrats PDF individuels (type de contrat, période d'essai, lieu de travail)
- Statistiques graphiques Qt Charts : répartition par genre, par poste, par tranche de salaire
- **Comptes email** : création et gestion des adresses email des employés directement depuis l'interface

---

### 👥 Gestion des Clients
- CRUD complet avec validation des saisies
- Historique des actions par client (dialogue dédié)
- **Lecture badge RFID** (Arduino) : identification automatique du client à son arrivée
- Réaffectation des relations en cas de suppression d'un client
- Envoi d'emails

---

### 📄 Gestion des Contrats
- CRUD avec validation en temps réel des champs (dates, montants, description)
- Prévisualisation HTML du contrat dans l'interface
- Génération de PDF stylisé avec en-tête EcoCycle et signature
- Envoi du contrat par email directement depuis l'application (SMTP)
- Statistiques par type de contrat (graphiques Qt Charts)

---

### ⚙️ Gestion des Équipements
- CRUD complet avec filtres avancés (type, fabricant, statut, nouveauté)
- Validation des formulaires avec indicateurs visuels d'erreur
- Statistiques graphiques : répartition par type et par statut
- **Module Mission (To-do list intelligente)** :
  - Un employé recommande un équipement (camion, etc.) pour vider une poubelle pleine (≥ 85 % de remplissage)
  - **Visualisation temps réel** : on voit le camion quitter le local et se diriger vers la poubelle sur la carte avec l'itinéraire tracé (`tracerItineraireAutomatique()`)
  - À l'arrivée du camion à destination : le niveau de remplissage de la poubelle est remis à **0 %** automatiquement en base de données
  - Une **notification « Mission accomplie »** est affichée à l'utilisateur
- **Analyse IA (OpenAI)** :
  - L'employé décrit la tâche dans un champ texte
  - Un robot animé (think1/think2/idea) indique l'état de l'analyse
  - L'IA recommande le **meilleur équipement à utiliser** pour la tâche décrite, en tenant compte des données de la base

---

### 🗑️ Gestion des Poubelles
- CRUD complet avec gestion des états (PLEINE, VIDE, EN MAINTENANCE)
- Seuil d'alerte configurable (défaut 80 %)
- **Capteur IoT Arduino** (`ArduinoMonitor`) : lecture du niveau de remplissage en temps réel via port série, mise à jour automatique en base de données et déclenchement d'alertes
- **Calendrier de prédiction IA** :
  - Un calendrier interactif (`PoubelleCalendarDialog`) affiche les **dates prédites de remplissage** de chaque poubelle
  - Permet d'anticiper les tournées de collecte
- **Carte géolocalisation** (Leaflet.js + OpenStreetMap) :
  - Affiche toutes les poubelles sur la carte avec leur position exacte (latitude / longitude)
  - **Itinéraire automatique** : calcule et affiche la route depuis le local EcoCycle jusqu'à l'emplacement exact de la poubelle sélectionnée (`tracerItineraireAutomatique()`)
  - Chaque marker indique en temps réel le niveau de remplissage et le statut
- **Jumeau numérique 3D** (`Poubelle3DDialog` — Qt3D) :
  - Rendu 3D d'un cylindre semi-transparent représentant la poubelle
  - Le niveau de déchets à l'intérieur est **mis à jour en temps réel** depuis la base de données (hauteur proportionnelle au % de remplissage, vert < 85 % → rouge ≥ 85 %)
  - **Contrôle à la main (Hand Tracking IA)** : le script Python `ai_hand_tracker.py` (MediaPipe) détecte la position de la main devant la webcam et transmet les coordonnées à Qt ; la poubelle 3D **tourne en temps réel** selon les mouvements de la main (rotation X/Y)
- Export PDF de la liste des poubelles

---

### 📦 Gestion du Stock / Produits
- CRUD complet (type, poids, prix, statut, client associé)
- Statuts : Disponible, Vendu, Réservé
- Calcul de valorisation du stock
- Historique des opérations filtrable (ajout, modification, suppression, réservation, vente)
- Recherche multicritères dans chaque onglet
- Export PDF
- **Dépôt 3D isométrique** (`Stock3DDialog` + `stock3d.html`) :
  - Visualisation isométrique du dépôt en **HTML5 Canvas** rendu dans un widget Qt
  - 6 allées (A–F), 15 emplacements, 3 niveaux = 270 slots au total
  - Chaque produit est représenté par un **cube coloré** selon son statut (vert = disponible, rouge = vendu, jaune = réservé, bleu = sans client)
  - **Rotation 3D** à la souris, zoom à la molette, panoramique
  - **Filtres** en temps réel par statut, type de produit, allée
  - **Tooltip détaillé** au survol d'un slot
  - **Panneau de détails** au clic sur un produit
  - **Mise à jour automatique** (timer Qt) : le dépôt se rafraîchit en temps réel depuis la base de données

---

### 🤖 Chatbot IA
- Assistant conversationnel intégré (API **Gemini** de Google)
- Accessible depuis le panneau de navigation latéral
- Réponses en temps réel via Qt Network

---

### 📊 Statistiques transversales
- Chaque module dispose de **graphiques Qt Charts** dédiés (camemberts, histogrammes)
- Modules : Employés, Clients, Contrats, Équipements, Poubelles

---

## Variables d'environnement & configuration

Paramètres clés à configurer dans le code source :

| Fichier | Paramètre |
|---|---|
| `connection.cpp` | DSN ODBC Oracle, identifiant, mot de passe |
| `arduino.cpp` | Port COM du capteur de remplissage (ex : `COM3`) |
| `arduino.h` (ArduinoRFID) | Port COM du lecteur RFID (ex : `COM4`) |
| `arduino.h` (ArduinoClient) | Port COM du clavier client (ex : `COM5`) |
| `chatbot.cpp` | Clé API Gemini |
| `equipementai.cpp` | Clé API OpenAI (`sk-…`) |
| `smtp.cpp` | Paramètres serveur SMTP (hôte, port, identifiants) |



---

## Auteurs

| GreenByte | 2A4 | 2025/2026 | Khadija Raissi |

---

## Démo

- 📹 Vidéo : [https://www.youtube.com/watch?v=8PaUY-ysCvw]
- 🌐 Déploiement : Application desktop (Windows 64-bit, Qt 6.7.3 MinGW)

---

## Licence

Projet académique — ESPRIT © 2025/2026. Tous droits réservés.
