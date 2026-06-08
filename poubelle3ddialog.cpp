#include "poubelle3ddialog.h"
#include <QVBoxLayout>
#include <QByteArray>
#include <QStringList>
#include <QCoreApplication>
#include <QDebug>

// Includes Qt 3D
#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DExtras/QCylinderMesh>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DExtras/QPhongAlphaMaterial>
#include <Qt3DExtras/QOrbitCameraController>
#include <Qt3DCore/QEntity>
#include <Qt3DCore/QTransform>
#include <Qt3DRender/QCamera>
#include <Qt3DRender/QPointLight>
#include <Qt3DExtras/QForwardRenderer>

Poubelle3DDialog::Poubelle3DDialog(int idPoubelle, QWidget *parent)
    : QDialog(parent), aiProcess(nullptr)
{
    // 1. Récupération des données depuis la base de données
    currentPoubelle = Poubelle::getPoubelle(idPoubelle);

    setWindowTitle(QString("Jumeau Numérique 3D - Poubelle ID : %1").arg(idPoubelle));
    resize(800, 600);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    // 2. Initialisation de la vue 3D
    Qt3DExtras::Qt3DWindow *view = new Qt3DExtras::Qt3DWindow();
    view->defaultFrameGraph()->setClearColor(QColor(40, 40, 40)); // Fond sombre élégant

    // Intégrer la fenêtre 3D dans le QDialog
    container = QWidget::createWindowContainer(view);
    layout->addWidget(container);

    // 3. Création de la scène principale
    Qt3DCore::QEntity *rootEntity = new Qt3DCore::QEntity();

    // 4. Configuration de la Caméra
    Qt3DRender::QCamera *camera = view->camera();
    camera->lens()->setPerspectiveProjection(45.0f, 16.0f/9.0f, 0.1f, 1000.0f);
    camera->setPosition(QVector3D(0.0f, 8.0f, 25.0f));
    camera->setViewCenter(QVector3D(0.0f, 0.0f, 0.0f));

    // Contrôleur de caméra pour aussi permettre l'usage de la souris
    Qt3DExtras::QOrbitCameraController *camController = new Qt3DExtras::QOrbitCameraController(rootEntity);
    camController->setCamera(camera);
    camController->setLookSpeed(180.0f);
    camController->setLinearSpeed(50.0f);

    // 5. Ajout d'une lumière
    Qt3DCore::QEntity *lightEntity = new Qt3DCore::QEntity(rootEntity);
    Qt3DRender::QPointLight *light = new Qt3DRender::QPointLight(lightEntity);
    light->setColor("white");
    light->setIntensity(1.0f);
    Qt3DCore::QTransform *lightTransform = new Qt3DCore::QTransform(lightEntity);
    lightTransform->setTranslation(QVector3D(20.0f, 20.0f, 20.0f));
    lightEntity->addComponent(light);
    lightEntity->addComponent(lightTransform);

    // ==========================================
    // 6. MODÈLE DE LA POUBELLE (Cylindre extérieur)
    // ==========================================
    Qt3DCore::QEntity *poubelleEntity = new Qt3DCore::QEntity(rootEntity);

    Qt3DExtras::QCylinderMesh *poubelleMesh = new Qt3DExtras::QCylinderMesh();
    poubelleMesh->setRadius(3.0f);
    poubelleMesh->setLength(10.0f); // Hauteur = 10
    poubelleMesh->setRings(2);
    poubelleMesh->setSlices(30);

    // Matériau semi-transparent
    Qt3DExtras::QPhongAlphaMaterial *poubelleMat = new Qt3DExtras::QPhongAlphaMaterial();
    poubelleMat->setDiffuse(QColor(180, 180, 180, 80)); // Gris translucide

    // Transform initialisé en tant que membre de classe pour être modifié par l'IA
    poubelleTransform = new Qt3DCore::QTransform();
    poubelleTransform->setTranslation(QVector3D(0.0f, 0.0f, 0.0f));

    poubelleEntity->addComponent(poubelleMesh);
    poubelleEntity->addComponent(poubelleMat);
    poubelleEntity->addComponent(poubelleTransform);

    // ==========================================
    // 7. MODÈLE DES DÉCHETS (Niveau de remplissage)
    // ==========================================
    int niveau = currentPoubelle.getNiveauRemplissage();
    QString etat = currentPoubelle.getEtat();

    if (niveau > 0) {
        Qt3DCore::QEntity *dechetEntity = new Qt3DCore::QEntity(poubelleEntity); // Lié à la poubelle pour tourner avec !

        Qt3DExtras::QCylinderMesh *dechetMesh = new Qt3DExtras::QCylinderMesh();
        dechetMesh->setRadius(2.9f);

        float maxHeight = 9.8f;
        float currentHeight = maxHeight * (niveau / 100.0f);
        if (currentHeight < 0.2f) currentHeight = 0.2f;

        dechetMesh->setLength(currentHeight);

        Qt3DExtras::QPhongMaterial *dechetMat = new Qt3DExtras::QPhongMaterial();
        if (etat == "MAINTENANCE" || niveau >= 85) {
            dechetMat->setDiffuse(QColor(231, 76, 60)); // Rouge
        } else {
            dechetMat->setDiffuse(QColor(46, 204, 113)); // Vert
        }

        Qt3DCore::QTransform *dechetTransform = new Qt3DCore::QTransform();
        float yPosition = -4.9f + (currentHeight / 2.0f);
        dechetTransform->setTranslation(QVector3D(0.0f, yPosition, 0.0f));

        dechetEntity->addComponent(dechetMesh);
        dechetEntity->addComponent(dechetMat);
        dechetEntity->addComponent(dechetTransform);
    }

    // Activer la scène
    view->setRootEntity(rootEntity);

    // ==========================================
    // 8. LANCER L'IA PYTHON EN ARRIÈRE-PLAN
    // ==========================================
    aiProcess = new QProcess(this);
    connect(aiProcess, &QProcess::readyReadStandardOutput, this, &Poubelle3DDialog::onCameraDataReceived);

    // Le script Python doit être dans le dossier de build (à côté de l'exe)
    aiProcess->start("python", QStringList() << "ai_hand_tracker.py");

    if(!aiProcess->waitForStarted()) {
        qDebug() << "Erreur: Impossible de lancer le script Python de tracking.";
    }
}

Poubelle3DDialog::~Poubelle3DDialog()
{
    // Couper la caméra proprement à la fermeture de la fenêtre
    if(aiProcess && aiProcess->state() == QProcess::Running) {
        aiProcess->kill();
        aiProcess->waitForFinished();
    }
}

// Fonction appelée chaque fois que Python détecte la main
void Poubelle3DDialog::onCameraDataReceived()
{
    if (!poubelleTransform) return;

    QByteArray data = aiProcess->readAllStandardOutput();
    QString text = QString(data).trimmed();
    QStringList lines = text.split("\n", Qt::SkipEmptyParts);

    if (!lines.isEmpty()) {
        // Prendre uniquement la dernière position (la plus récente)
        QString lastLine = lines.last();
        QStringList coords = lastLine.split(",");

        if (coords.size() == 2) {
            float x = coords[0].toFloat();
            float y = coords[1].toFloat();

            // Convertir les coordonnées (0 à 1) en angles (degrés)
            float angleY = (x - 0.5f) * 360.0f; // Rotation Gauche/Droite
            float angleX = (y - 0.5f) * 180.0f; // Rotation Haut/Bas

            poubelleTransform->setRotationX(angleX);
            poubelleTransform->setRotationY(angleY);
        }
    }
}
