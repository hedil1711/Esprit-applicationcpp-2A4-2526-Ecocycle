#include "mapwidget.h"
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QDebug>
#include <QFile>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QUrl>
#include <QTextStream>

MapWidget::MapWidget(QWidget *parent)
    : QWidget(parent)
{
    // Interface Qt simple
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(15);

    QLabel *titleLabel = new QLabel("Logistique & Itinéraires - EcoCycle");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1b5e20;");
    layout->addWidget(titleLabel);

    QLabel *descLabel = new QLabel("Calculez le trajet optimal entre le dépôt d'El Ghazela et vos points de collecte.");
    descLabel->setStyleSheet("color: #666; font-size: 13px;");
    layout->addWidget(descLabel);

    openMapButton = new QPushButton("Ouvrir la Carte Interactive");
    openMapButton->setMinimumHeight(45);
    openMapButton->setMaximumWidth(300);
    openMapButton->setCursor(Qt::PointingHandCursor);
    openMapButton->setStyleSheet(
        "QPushButton { "
        "  background-color: #2e7d32; color: white; border: none; "
        "  border-radius: 8px; font-size: 15px; font-weight: bold; "
        "} "
        "QPushButton:hover { background-color: #388e3c; } "
        "QPushButton:pressed { background-color: #1b5e20; }");

    connect(openMapButton, &QPushButton::clicked, this, &MapWidget::onOpenMapClicked);
    layout->addWidget(openMapButton, 0, Qt::AlignCenter);

    layout->addStretch();
    setLayout(layout);
}

void MapWidget::setPoubelles(const QVector<GeoPoubelle> &list)
{
    data = list;
}

void MapWidget::onOpenMapClicked()
{
    generateAndOpenMap();
}

void MapWidget::generateAndOpenMap()
{
    // 1. Calcul des statistiques (Design original)
    int total = 0, functional = 0, broken = 0;
    for (const auto &pb : data) {
        if (pb.etat.toUpper() == "EN_STOCK" || pb.etat.isEmpty()) continue;
        total++;
        bool isFunctional = (pb.statut_capteur.toUpper().contains("FONCTION") ||
                             pb.statut_capteur.toUpper() == "FONCTIONNEL" ||
                             pb.statut_capteur.toUpper() == "OK" ||
                             pb.statut_capteur.toUpper() == "ACTIF");
        bool isBroken = (pb.statut_capteur.toUpper().contains("PANNE") ||
                         pb.statut_capteur.toUpper() == "EN_PANNE");
        if (isFunctional) functional++;
        if (isBroken) broken++;
    }

    // 2. Génération des marqueurs poubelles (Style 34px + 🗑️)
    QString markers = "";
    for (const auto &pb : data) {
        if (pb.etat.toUpper() == "EN_STOCK" || pb.etat.isEmpty()) continue;

        // Écartement automatique (Offset) pour les marqueurs ayant la même adresse afin d'éviter la superposition absolue
        double offsetLat = ((pb.id * 13) % 100 - 50) * 0.00015;
        double offsetLng = ((pb.id * 27) % 100 - 50) * 0.00015;
        double lat = ((pb.lat == 0) ? 36.8942 : pb.lat) + offsetLat;
        double lng = ((pb.lng == 0) ? 10.1864 : pb.lng) + offsetLng;

        QString color = "#999999";
        bool isFunctional = (pb.statut_capteur.toUpper().contains("FONCTION") || pb.statut_capteur.toUpper() == "OK" || pb.statut_capteur.toUpper() == "ACTIF");
        bool isBroken = (pb.statut_capteur.toUpper().contains("PANNE") || pb.statut_capteur.toUpper() == "EN_PANNE");

        if (isFunctional) color = "#4caf50";
        else if (isBroken) color = "#f44336";

        QString status = isFunctional ? "Fonctionnelle" : (isBroken ? "Panne" : "Etat inconnu");

        markers += QString(
                       "const marker%1 = L.marker([%2, %3], {\n"
                       "    icon: L.divIcon({\n"
                       "        className: 'custom-div-icon',\n"
                       "        html: '<div style=\"font-size: 24px; display: flex; align-items: center; justify-content: center; width: 34px; height: 34px; background: %4; border-radius: 50%%; border: 2px solid white; box-shadow: 0 2px 5px rgba(0,0,0,0.3);\">🗑️</div>',\n"
                       "        iconSize: [34, 34], iconAnchor: [17, 17]\n"
                       "    })\n"
                       "}).bindPopup(`\n"
                       "    <div style='font-family: Arial; font-size: 12px; width: 190px;'>\n"
                       "        <strong>Poubelle #%1</strong><br>\n"
                       "        Type: %5<br>\n"
                       "        Adresse: %6<br>\n"
                       "        État: %7<br>\n"
                       "        Batterie: %8%%<br>\n"
                       "        <span style='display: inline-block; margin-top: 5px; padding: 3px 8px; border-radius: 3px; color: white; background: %4'>%9</span>\n"
                       "        <hr style='margin:8px 0'>\n"
                       "        <button onclick=\"window.open('poubelle_3d.html?id=%1&fill=%10&etat=%7&panne=%11', '_blank', 'width=900,height=750')\" \n" // Ajout de &panne=%11
                       "                style='width:100%%; background:#2196F3; color:white; border:none; padding:6px; border-radius:4px; cursor:pointer; font-weight:bold; margin-bottom:5px;'>\n"
                       "                📦 Jumeau Numérique (IA)\n"
                       "        </button>\n"
                       " <button onclick='tracerItineraire(%2, %3, false)' style='width:100%%; background:#1b5e20; color:white; border:none; padding:6px; border-radius:4px; cursor:pointer; font-weight:bold;'>Tracer l\\'itinéraire</button>\n"
                       "    </div>\n"
                       "`);\n"
                       "markerClusterGroup.addLayer(marker%1);\n"
                       ).arg(pb.id)
                       .arg(lat)
                       .arg(lng)
                       .arg(color)
                       .arg(pb.type)
                       .arg(pb.adresse)
                       .arg(pb.etat)
                       .arg(pb.batterie)
                       .arg(status)
                       .arg(pb.remplissage)
                       .arg(isBroken ? 1 : 0); // %11 : Transmet 1 si en panne, 0 si fonctionnelle
    }

    // 3. HTML de la page 3D (Couvercle ouvert >85%, jauge toujours verte, vue plongeante)
    QString html3D = R"HTML(
<!DOCTYPE html><html><head><meta charset="utf-8">
<script src="https://cdn.jsdelivr.net/npm/three@0.128.0/build/three.min.js"></script>
<script src="https://cdn.jsdelivr.net/npm/@mediapipe/camera_utils/camera_utils.js"></script>
<script src="https://cdn.jsdelivr.net/npm/@mediapipe/hands/hands.js"></script>
<style>
    body { margin: 0; background: #181a1f; color: white; font-family: 'Segoe UI', Arial; overflow: hidden; }
    #ui { position: absolute; top: 20px; width: 100%; text-align: center; z-index: 100; }
    #ui h1 { margin: 0; font-size: 24px; color: #ffffff; text-shadow: 0 2px 4px rgba(0,0,0,0.5); }
    #ui p { margin: 5px 0 0 0; color: #a0aab5; }
    #status { position: absolute; bottom: 20px; left: 20px; padding: 10px 15px; border-radius: 8px; background: rgba(0,0,0,0.7); border: 1px solid #333; z-index: 100; font-weight: bold; }
    .loader { border: 3px solid #333; border-top: 3px solid #00e5ff; border-radius: 50%; width: 18px; height: 18px; animation: spin 1s linear infinite; display: inline-block; vertical-align: middle; margin-right: 10px; }
    .input_video { position: absolute; bottom: 20px; right: 20px; width: 200px; border-radius: 10px; border: 2px solid #00e5ff; transform: scaleX(-1); box-shadow: 0px 4px 15px rgba(0,0,0,0.8); z-index: 10; }
    @keyframes spin { 0% { transform: rotate(0deg); } 100% { transform: rotate(360deg); } }
</style></head>
<body>
    <div id="ui"> <h1 id="t">Chargement...</h1> <p id="d"></p> </div>
    <div id="status"> <div class="loader" id="ld"></div> <span id="st">Connexion caméra en cours...</span> </div>
    <video class="input_video" autoplay muted playsinline></video>

<script>
    const params = new URLSearchParams(window.location.search);
    const id = params.get('id');
    const fill = parseInt(params.get('fill')) || 0;
    const isPanne = params.get('panne') === '1';

    document.getElementById('t').innerText = "Poubelle Intelligente #" + id;
    document.getElementById('d').innerText = "Remplissage : " + (isPanne ? "Inconnu" : fill + "%") + " | État : " + (isPanne ? "En Panne ⚠️" : "Fonctionnelle OK ✅");

    const scene = new THREE.Scene();
    scene.background = new THREE.Color(0x181a1f);
    scene.fog = new THREE.FogExp2(0x181a1f, 0.015);

    // CAMÉRA PLONGÉE POUR BIEN VOIR L'INTÉRIEUR (Hauteur y=7, Distance z=11)
    const camera = new THREE.PerspectiveCamera(60, window.innerWidth/window.innerHeight, 0.1, 1000);
    camera.position.set(0, 7, 11);
    camera.lookAt(0, 1, 0); // La caméra regarde vers le centre/bas de la poubelle

    const renderer = new THREE.WebGLRenderer({ antialias: true });
    renderer.setSize(window.innerWidth, window.innerHeight);
    document.body.appendChild(renderer.domElement);

    const poubelle = new THREE.Group();
    scene.add(poubelle);

    // MATÉRIAU PRINCIPAL
    const bodyMat = new THREE.MeshStandardMaterial({ color: 0x2b2d31, metalness: 0.6, roughness: 0.4 });

    function createRoundedRect(width, depth, radius) {
        const s = new THREE.Shape();
        s.moveTo(-width/2 + radius, -depth/2);
        s.lineTo(width/2 - radius, -depth/2);
        s.quadraticCurveTo(width/2, -depth/2, width/2, -depth/2 + radius);
        s.lineTo(width/2, depth/2 - radius);
        s.quadraticCurveTo(width/2, depth/2, width/2 - radius, depth/2);
        s.lineTo(-width/2 + radius, depth/2);
        s.quadraticCurveTo(-width/2, depth/2, -width/2, depth/2 - radius);
        s.lineTo(-width/2, -depth/2 + radius);
        s.quadraticCurveTo(-width/2, -depth/2, -width/2 + radius, -depth/2);
        return s;
    }

    const w = 4.5, d = 3.5, r = 0.8, t = 0.25;
    const hollowShape = createRoundedRect(w, d, r);
    const innerShape = createRoundedRect(w - t*2, d - t*2, r - t/2);

    hollowShape.holes.push(innerShape);
    const solidShape = createRoundedRect(w, d, r);

    // 1. CORPS CREUX DE LA POUBELLE
    const extrudeSettings = { depth: 7.5, bevelEnabled: true, bevelSegments: 4, steps: 1, bevelSize: 0.15, bevelThickness: 0.15 };
    const bodyGeo = new THREE.ExtrudeGeometry(hollowShape, extrudeSettings);
    bodyGeo.rotateX(Math.PI / 2);
    bodyGeo.translate(0, 3.75, 0);
    const bodyMesh = new THREE.Mesh(bodyGeo, bodyMat);
    poubelle.add(bodyMesh);

    // 2. FOND DE LA POUBELLE
    const baseGeo = new THREE.ExtrudeGeometry(solidShape, { depth: 0.3, bevelEnabled: false });
    baseGeo.rotateX(Math.PI / 2);
    baseGeo.translate(0, -3.5, 0);
    const baseMesh = new THREE.Mesh(baseGeo, bodyMat);
    poubelle.add(baseMesh);

    // 3. ANNEAU LED
    let ledHue = isPanne ? 0.0 : 0.5; // Rouge si panne, Cyan si OK
    const ledGeo = new THREE.ExtrudeGeometry(hollowShape, { depth: 0.06, bevelEnabled: false });
    ledGeo.rotateX(Math.PI / 2);
    const ledMat = new THREE.MeshBasicMaterial();
    ledMat.color.setHSL(ledHue, 1, 0.5);
    const ledMesh = new THREE.Mesh(ledGeo, ledMat);
    ledMesh.position.y = 3.8;
    poubelle.add(ledMesh);

    // 4. COUVERCLE ET CHARNIÈRE
    const lidGeo = new THREE.ExtrudeGeometry(solidShape, { depth: 0.3, bevelEnabled: true, bevelSegments: 3, bevelSize: 0.1, bevelThickness: 0.1 });
    lidGeo.rotateX(Math.PI / 2);
    const lidMesh = new THREE.Mesh(lidGeo, bodyMat);

    const lidGroup = new THREE.Group();
    lidGroup.position.set(0, 4.2, -d/2);
    lidMesh.position.set(0, 0, d/2);
    lidGroup.add(lidMesh);
    poubelle.add(lidGroup);

    // OUVERTURE SI > 85% (Grand angle pour bien voir dedans)
    if (!isPanne && fill > 85) {
        lidGroup.rotation.x = -Math.PI / 1.7; // ~105 degrés d'ouverture vers l'arrière
    }

    // 5. DÉCHETS VOLUMÉTRIQUES À L'INTÉRIEUR (Uniquement si fonctionnelle et >0%)
    if (!isPanne && fill > 0) {
        let fillHeight = 7.5 * (fill / 100);
        if (fillHeight < 0.2) fillHeight = 0.2;

        const trashGeo = new THREE.ExtrudeGeometry(innerShape, { depth: fillHeight, bevelEnabled: false });
        trashGeo.rotateX(Math.PI / 2);
        trashGeo.translate(0, -3.75 + fillHeight, 0);

        const trashMat = new THREE.MeshStandardMaterial({ color: 0x1a2118, roughness: 0.9, metalness: 0.1 });
        const trashMesh = new THREE.Mesh(trashGeo, trashMat);
        poubelle.add(trashMesh);

        const trashTopGroup = new THREE.Group();
        trashTopGroup.position.y = -3.75 + fillHeight;

        const debrisGeo = new THREE.BoxGeometry(0.4, 0.3, 0.4);
        const debrisColors = [0x555555, 0x2e4a30, 0x1b2e21, 0x4a4a30, 0x6e5233];

        for (let i = 0; i < 30; i++) {
            const mat = new THREE.MeshStandardMaterial({ color: debrisColors[Math.floor(Math.random()*debrisColors.length)], roughness: 1.0 });
            const debris = new THREE.Mesh(debrisGeo, mat);
            debris.position.x = (Math.random() - 0.5) * (w - t*2 - 0.8);
            debris.position.z = (Math.random() - 0.5) * (d - t*2 - 0.8);
            debris.position.y = Math.random() * 0.2;
            debris.rotation.set(Math.random()*Math.PI, Math.random()*Math.PI, Math.random()*Math.PI);
            trashTopGroup.add(debris);
        }
        poubelle.add(trashTopGroup);
    }

    // 6. VITRE FRONTALE ET JAUGE
    const winWidth = 0.7, winHeight = 5.0;
    const windowGeo = new THREE.PlaneGeometry(winWidth, winHeight);
    const windowMat = new THREE.MeshBasicMaterial({ color: 0x050505 });
    const windowMesh = new THREE.Mesh(windowGeo, windowMat);
    windowMesh.position.set(0, -0.2, d/2 + 0.16);
    poubelle.add(windowMesh);

    // JAUGE DE REMPLISSAGE (Uniquement si fonctionnelle, et TOUJOURS VERTE)
    if (!isPanne) {
        let s = fill / 100;
        if (s < 0.05) s = 0.05;

        const fillColor = 0x4caf50; // VERT (Peu importe le pourcentage)

        const fillGeo = new THREE.PlaneGeometry(winWidth - 0.2, winHeight);
        const fillMat = new THREE.MeshBasicMaterial({ color: fillColor });
        const fillMesh = new THREE.Mesh(fillGeo, fillMat);

        fillMesh.scale.y = s;
        fillMesh.position.set(0, -0.2 - (winHeight / 2) + (winHeight * s) / 2, d/2 + 0.17);
        poubelle.add(fillMesh);

        const glowLight = new THREE.PointLight(fillColor, 0.8, 6);
        glowLight.position.set(0, fillMesh.position.y, d/2 + 0.5);
        poubelle.add(glowLight);
    }

    // ÉCLAIRAGE DE STUDIO
    const ambientLight = new THREE.AmbientLight(0xffffff, 0.7);
    scene.add(ambientLight);
    const dirLight1 = new THREE.DirectionalLight(0xffffff, 0.9);
    dirLight1.position.set(10, 15, 10);
    scene.add(dirLight1);
    const dirLight2 = new THREE.DirectionalLight(0xa0b0ff, 0.4);
    dirLight2.position.set(-10, 5, 5);
    scene.add(dirLight2);

    // INTÉGRATION CAMERA & IA
    const video = document.getElementsByClassName('input_video')[0];
    const stText = document.getElementById('st');
    let controlActif = false;

    const hands = new Hands({locateFile: (file) => {
        return `https://cdn.jsdelivr.net/npm/@mediapipe/hands/${file}`;
    }});

    hands.setOptions({ maxNumHands: 1, modelComplexity: 1, minDetectionConfidence: 0.5, minTrackingConfidence: 0.5 });

    hands.onResults((res) => {
        if(res.multiHandLandmarks && res.multiHandLandmarks.length > 0) {
            controlActif = true;
            stText.innerText = "IA Active : Tournez la poubelle";
            stText.style.color = "#00e5ff";
            document.getElementById('ld').style.display="none";

            const pt = res.multiHandLandmarks[0][8];
            poubelle.rotation.y = (pt.x - 0.5) * 6;
            poubelle.rotation.x = (pt.y - 0.5) * 2;
        } else {
            controlActif = false;
            stText.innerText = "Caméra OK : Montrez votre main";
            stText.style.color = "#a0aab5";
            document.getElementById('ld').style.display="none";
        }
    });

    const cam = new Camera(video, { onFrame: async () => { await hands.send({image: video}); }, width: 640, height: 480 });

    cam.start().then(() => {
        stText.innerText = "Caméra prête.";
    }).catch(err => {
        stText.innerText = "Erreur caméra.";
        stText.style.color = "#ff5252";
        document.getElementById('ld').style.display="none";
    });

    let time = 0;
    function animate() {
        requestAnimationFrame(animate);
        if (!controlActif) {
            poubelle.rotation.y += 0.003;
        }

        time += 0.05;
        if (isPanne) {
            ledMat.color.setHSL(0.0, 1.0, 0.3 + Math.sin(time * 3) * 0.3); // Clignote en rouge vif
        } else {
            ledMat.color.setHSL(0.5, 1.0, 0.4 + Math.sin(time) * 0.1); // Respire en Cyan
        }

        renderer.render(scene, camera);
    }
    animate();

    window.addEventListener('resize', () => {
        camera.aspect = window.innerWidth / window.innerHeight;
        camera.updateProjectionMatrix();
        renderer.setSize(window.innerWidth, window.innerHeight);
    });
</script></body></html>
)HTML";

    // 4. HTML de la carte principale (votre design d'origine)
    QString htmlContent = QString(R"HTML(
<!DOCTYPE html>
<html>
<head>
    <meta charset="utf-8" />
    <title>EcoCycle - Map</title>
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.9.4/leaflet.min.css" />
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/leaflet.markercluster/1.4.1/MarkerCluster.css" />
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/leaflet.markercluster/1.4.1/MarkerCluster.Default.css" />
    <link rel="stylesheet" href="https://unpkg.com/leaflet-routing-machine@latest/dist/leaflet-routing-machine.css" />

    <script src="https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.9.4/leaflet.min.js"></script>
    <script src="https://cdnjs.cloudflare.com/ajax/libs/leaflet.markercluster/1.4.1/leaflet.markercluster.js"></script>
    <script src="https://unpkg.com/leaflet-routing-machine@latest/dist/leaflet-routing-machine.js"></script>
    <style>

        * { margin: 0; padding: 0; }
        html, body { height: 100%; width: 100%; font-family: Arial, sans-serif; }
        #map { position: absolute; top: 0; left: 0; width: 100%; height: 100%; }
        .title { position: absolute; top: 10px; left: 50px; background: white; padding: 10px 15px; border-radius: 8px; box-shadow: 0 2px 8px rgba(0,0,0,0.15); font-weight: bold; color: #1b5e20; z-index: 1000; }
        .legend { background: white; padding: 12px 15px; border-radius: 8px; box-shadow: 0 2px 8px rgba(0,0,0,0.15); font-size: 12px; position: absolute; bottom: 80px; left: 10px; z-index: 1000; }
        .legend-item { display: flex; align-items: center; margin: 6px 0; }
        .legend-color { width: 12px; height: 12px; border-radius: 50%; margin-right: 8px; border: 1px solid white; }
        .stats { background: rgba(27, 94, 32, 0.95); color: white; padding: 10px 15px; border-radius: 6px; font-size: 11px; z-index: 1000; position: absolute; bottom: 10px; left: 10px; }
        .btn-clear { background: #f44336; color: white; border: none; padding: 6px; border-radius: 4px; cursor: pointer; margin-top: 10px; width: 100%; font-weight: bold; }
.btn-clear { background: #f44336; color: white; border: none; padding: 6px; border-radius: 4px; cursor: pointer; margin-top: 10px; width: 100%; font-weight: bold; }

        /* NOUVEAU : Rendre le déplacement du camion fluide */
        .moving-truck {
            transition: transform 0.2s linear !important;
            z-index: 1000 !important;
        }
    </style>
</head>
<body>
    <div id="map"></div>
    <div class="title">EcoCycle - Carte Tunisie</div>

    <div class="legend">
        <div style="font-weight: bold; margin-bottom: 8px; color: #1b5e20;">Etat des Poubelles</div>
        <div class="legend-item"><div class="legend-color" style="background: #4caf50;"></div><span>Fonctionnelle</span></div>
        <div class="legend-item"><div class="legend-color" style="background: #f44336;"></div><span>En Panne</span></div>
        <div class="legend-item"><div class="legend-color" style="background: #999999;"></div><span>Etat Inconnu</span></div>
        <button onclick="effacerItineraire()" class="btn-clear">❌ Effacer l'itinéraire</button>
    </div>

    <div class="stats">Total: %1 | Fonctionnelles: %2 | Pannes: %3</div>

    <script>
        const map = L.map('map').setView([36.8942, 10.1864], 13);
        L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png').addTo(map);

        const markerClusterGroup = L.markerClusterGroup();
        const startPoint = L.latLng(36.8942, 10.1864); // Coordonnées El Ghazela

        // --- MARQUEUR DÉPÔT (Taille identique aux poubelles : 34px) ---
        L.marker(startPoint, {
            icon: L.divIcon({
                html: '<div style=\"font-size: 24px; display: flex; align-items: center; justify-content: center; width: 34px; height: 34px; background: #0d47a1; border-radius: 50%; border: 2px solid white; box-shadow: 0 2px 5px rgba(0,0,0,0.3);\">🏢</div>',
                className: 'depot-marker',
                iconSize: [34, 34],
                iconAnchor: [17, 17]
            })
        }).addTo(map).bindPopup("<b>Dépôt Central EcoCycle</b><br>Pôle Technologique, El Ghazela");

let routingControl = null;
        let truckMarker = null;
        let truckInterval = null;

        function effacerItineraire() {
            if (routingControl) {
                map.removeControl(routingControl);
                routingControl = null;
            }
            if (truckMarker) {
                map.removeLayer(truckMarker);
                truckMarker = null;
            }
            if (truckInterval) {
                clearInterval(truckInterval);
                truckInterval = null;
            }
        }

function tracerItineraire(lat, lng, animate) {
            effacerItineraire();
            routingControl = L.Routing.control({
                waypoints: [startPoint, L.latLng(lat, lng)],
                lineOptions: { styles: [{color: '#1b5e20', weight: 6, opacity: 0.8}] },
                addWaypoints: false,
                createMarker: function() { return null; },
                fitSelectedRoutes: true
            }).on('routesfound', function(e) {
                // On n'anime le véhicule que si 'animate' est TRUE (Mission)
                if (animate === true) {
                    var routes = e.routes;
                    animerVehicule(routes[0].coordinates);
                }
            }).addTo(map);
        }

function animerVehicule(points) {
            // Un magnifique design SVG de camion de recyclage écologique
            var truckSvg = `
            <svg width="45" height="45" viewBox="0 0 64 64" xmlns="http://www.w3.org/2000/svg" style="filter: drop-shadow(2px 4px 6px rgba(0,0,0,0.5));">
                <g transform="translate(0, 5)">
                    <!-- Remorque (Verte) -->
                    <path d="M 5 15 L 35 15 L 35 45 L 5 45 Z" fill="#2E7D32"/>
                    <path d="M 5 15 L 15 5 L 35 15 Z" fill="#43A047"/>
                    <!-- Logo Recyclage simplifie sur la remorque -->
                    <circle cx="20" cy="30" r="6" fill="none" stroke="#A5D6A7" stroke-width="2" stroke-dasharray="4 2"/>

                    <!-- Cabine (Blanche) -->
                    <path d="M 35 20 L 48 20 L 55 30 L 55 45 L 35 45 Z" fill="#F5F5F5"/>
                    <path d="M 35 20 L 48 20 L 55 30 L 55 45 L 35 45 Z" fill="none" stroke="#2E7D32" stroke-width="2"/>
                    <!-- Fenetre -->
                    <path d="M 38 23 L 46 23 L 51 30 L 38 30 Z" fill="#81D4FA"/>

                    <!-- Roues -->
                    <circle cx="15" cy="45" r="6" fill="#424242"/>
                    <circle cx="15" cy="45" r="2" fill="#E0E0E0"/>
                    <circle cx="45" cy="45" r="6" fill="#424242"/>
                    <circle cx="45" cy="45" r="2" fill="#E0E0E0"/>

                    <!-- Pare-chocs et phare -->
                    <rect x="54" y="38" width="3" height="4" fill="#FFC107"/>
                    <rect x="3" y="40" width="4" height="5" fill="#757575"/>
                </g>
            </svg>`;

 var truckIcon = L.divIcon({ html: truckSvg, className: 'moving-truck', iconSize: [45, 45], iconAnchor: [22, 22] });
            truckMarker = L.marker(points[0], {icon: truckIcon}).addTo(map);

            var step = 0;
            var numSteps = points.length;

            truckInterval = setInterval(function() {
                if (step >= numSteps) {
                    clearInterval(truckInterval);
                    // Affiche le message de succès uniquement à la fin de l'animation
                    truckMarker.bindPopup(
                        "<div style='text-align:center; color:#1b5e20; font-family:Arial; font-size:15px; padding:5px;'>" +
                        "<b style='font-size:18px;'>✅ Mission Accomplie !</b><br><br>" +
                        "La poubelle a été vidée avec succès.<br><i>Niveau remis à 0%.</i></div>",
                        {closeButton: false, minWidth: 200}
                    ).openPopup();
                    return;
                }
                truckMarker.setLatLng(points[step]);
                step++;
            }, 200);
        }

        %4 // Insertion automatique des marqueurs (🗑️)

        map.addLayer(markerClusterGroup);

        // --- DÉCLENCHEMENT AUTOMATIQUE ---
        // On passe 'true' ici pour activer l'animation lors d'une mission
        if (%5) {
            setTimeout(function() {
                tracerItineraire(%6, %7, true);
            }, 1000);
        }
    </script>
</body>
</html>
)HTML").arg(total).arg(functional).arg(broken).arg(markers)
                              .arg(hasAutoRoute ? "true" : "false")
                              .arg(QString::number(autoDestLat, 'f', 6))
                              .arg(QString::number(autoDestLng, 'f', 6));

    // 5. Sauvegarde des deux fichiers HTML et lancement
    QString tempPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation);

    // Sauvegarde du jumeau numérique 3D
    QFile f3d(tempPath + "/poubelle_3d.html");
    if(f3d.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out3D(&f3d);
        out3D << html3D;
        f3d.close();
    }

    // Sauvegarde et ouverture de la carte
    QString filePath = tempPath + "/ecocycle_map.html";
    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << htmlContent;
        file.close();
        QDesktopServices::openUrl(QUrl::fromLocalFile(filePath));
    }
    this->hasAutoRoute = false;
}
void MapWidget::tracerItineraireAutomatique(int binId, QString vehicleName)
{
    Q_UNUSED(vehicleName);
    this->hasAutoRoute = true;

    // Valeurs par défaut (Dépôt) au cas où l'ID n'est pas trouvé
    this->autoDestLat = 36.8942;
    this->autoDestLng = 10.1864;

    // Trouver les coordonnées EXACTES de la poubelle sur la carte (avec son décalage)
    for (const auto &pb : data) {
        if (pb.id == binId) {
            double offsetLat = ((pb.id * 13) % 100 - 50) * 0.00015;
            double offsetLng = ((pb.id * 27) % 100 - 50) * 0.00015;

            this->autoDestLat = ((pb.lat == 0) ? 36.8942 : pb.lat) + offsetLat;
            this->autoDestLng = ((pb.lng == 0) ? 10.1864 : pb.lng) + offsetLng;
            break;
        }
    }

    generateAndOpenMap(); // Ouvre la carte
}
