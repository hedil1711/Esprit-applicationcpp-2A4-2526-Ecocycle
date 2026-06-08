#include "login.h"
#include "ui_login.h"
#include <QMessageBox>
#include "smtp.h"
#include <QRandomGenerator>
#include <QSettings>
#include <QCoreApplication>
#include <QFile>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QAction>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QLabel>
#include <QDebug>
#include <QGraphicsDropShadowEffect>

// Générateur d'icônes vectorielles nettes et fluides
static QIcon createVectorIcon(const QString &type, QColor color) {
    QPixmap pix(32, 32);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);

    if (type == "user") {
        p.drawEllipse(QRectF(11, 6, 10, 10));
        p.drawArc(QRectF(6, 17, 20, 16), 0, 180 * 16);
    } else if (type == "lock") {
        p.drawRoundedRect(QRectF(8, 14, 16, 12), 3, 3);
        QPainterPath shackle;
        shackle.moveTo(11, 14);
        shackle.cubicTo(11, 8, 21, 8, 21, 14);
        p.drawPath(shackle);
    } else if (type == "eye_slash") {
        p.drawArc(QRectF(6, 8, 20, 16), 35 * 16, 110 * 16);
        p.drawArc(QRectF(6, 8, 20, 16), 215 * 16, 110 * 16);
        p.setBrush(color);
        p.drawEllipse(QRectF(13, 13, 6, 6));
        p.setBrush(Qt::NoBrush);
        p.drawLine(6, 6, 26, 26);
    } else if (type == "eye") {
        p.drawArc(QRectF(6, 8, 20, 16), 35 * 16, 110 * 16);
        p.drawArc(QRectF(6, 8, 20, 16), 215 * 16, 110 * 16);
        p.setBrush(color);
        p.drawEllipse(QRectF(13, 13, 6, 6));
    } else if (type == "face_id") {
        p.drawLine(6, 11, 6, 6);
        p.drawLine(6, 6, 11, 6);
        p.drawLine(21, 6, 26, 6);
        p.drawLine(26, 6, 26, 11);
        p.drawLine(6, 21, 6, 26);
        p.drawLine(6, 26, 11, 26);
        p.drawLine(21, 26, 26, 26);
        p.drawLine(26, 26, 26, 21);
        p.drawEllipse(QRectF(12, 10, 8, 8));
        p.drawArc(QRectF(9, 19, 14, 12), 0, 180 * 16);
    } else if (type == "arrow_right") {
        p.setPen(QPen(color, 2));
        p.drawEllipse(QRectF(4, 4, 24, 24));
        p.drawLine(10, 16, 22, 16);
        p.drawLine(17, 11, 22, 16);
        p.drawLine(17, 21, 22, 16);
    }
    return QIcon(pix);
}

Login::Login(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Login)
{
    ui->setupUi(this);

    // 1. Enlever la barre de titre standard
    setWindowFlags(Qt::FramelessWindowHint);
    
    // Fixer la taille générale du dialogue
    setFixedSize(1000, 600);

    // 2. Charger les utilisateurs
    chargerUtilisateurs();

    // 3. StackedWidget page login par défaut
    ui->stackedWidget->setCurrentIndex(0);

    // Empêcher la touche Espace ou Entrée de déclencher d'autres boutons par défaut (comme Mot de passe oublié)
    ui->btn_forgot->setAutoDefault(false);
    ui->btn_faceid->setAutoDefault(false);
    ui->btn_back->setAutoDefault(false);
    ui->btn_reset->setAutoDefault(false);
    ui->btn_login->setDefault(true);
    ui->btn_login->setAutoDefault(true);

    // ─── RECONSTRUCTION COMPLÈTE DE LA STRUCTURE D'INTERFACE ───
    
    // Layout principal horizontal pour les deux panneaux
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(ui->frame_left, 35);      // 35% de la largeur
    mainLayout->addWidget(ui->stackedWidget, 65);   // 65% de la largeur

    // Configuration du panneau gauche avec le logo d'origine non écrasé et mis en valeur
    QVBoxLayout *leftLayout = new QVBoxLayout(ui->frame_left);
    leftLayout->setContentsMargins(30, 40, 30, 40);
    
    // Charger la pixmap d'origine lego.png (avec un e)
    QPixmap logoPix;
    // 1. Chemin absolu local pour forcer le chargement en direct chez vous sans attendre la recompilation des ressources
    logoPix.load("C:/Users/misst/Downloads/poubelle3d jdida/to do list (2)/to do list/ChangementsEqEcoCycle/EcoCycleFinal4/images/lego.png");
    
    // 2. Fallbacks de secours (ressources et relatifs)
    if (logoPix.isNull()) {
        logoPix.load(":/images/lego.png");
    }
    if (logoPix.isNull()) {
        logoPix.load("images/lego.png");
    }
    if (logoPix.isNull()) {
        logoPix.load("../images/lego.png");
    }
    if (logoPix.isNull()) {
        logoPix.load(QCoreApplication::applicationDirPath() + "/images/lego.png");
    }
    if (logoPix.isNull()) {
        logoPix.load(QCoreApplication::applicationDirPath() + "/../images/lego.png");
    }
    if (logoPix.isNull()) {
        logoPix.load(":/new/prefix1/images/logo.png");
    }
    if (logoPix.isNull()) {
        logoPix.load(":/images/logo-removebg-preview (1) (1).png");
    }
    
    if (!logoPix.isNull()) {
        QImage img = logoPix.toImage().convertToFormat(QImage::Format_ARGB32);
        
        // 1. Détecter la couleur de fond au pixel (0,0)
        QRgb bgColor = img.pixel(0, 0);
        int bgR = qRed(bgColor);
        int bgG = qGreen(bgColor);
        int bgB = qBlue(bgColor);
        int bgA = qAlpha(bgColor);

        // Si le coin supérieur gauche n'est pas déjà transparent, on supprime cette couleur
        if (bgA > 50) {
            for (int y = 0; y < img.height(); ++y) {
                for (int x = 0; x < img.width(); ++x) {
                    QRgb pixel = img.pixel(x, y);
                    // Rendre transparents tous les pixels proches de la couleur de fond
                    if (qAbs(qRed(pixel) - bgR) < 25 &&
                        qAbs(qGreen(pixel) - bgG) < 25 &&
                        qAbs(qBlue(pixel) - bgB) < 25) {
                        img.setPixel(x, y, qRgba(0, 0, 0, 0));
                    }
                }
            }
        }
        
        // Rendre transparent tout pixel restant blanc ou très clair (supérieur à 230)
        for (int y = 0; y < img.height(); ++y) {
            for (int x = 0; x < img.width(); ++x) {
                QRgb pixel = img.pixel(x, y);
                if (qRed(pixel) > 230 && qGreen(pixel) > 230 && qBlue(pixel) > 230) {
                    img.setPixel(x, y, qRgba(0, 0, 0, 0));
                }
            }
        }

        // 2. Détecter la boîte englobante des pixels visibles (non transparents)
        int top = img.height(), bottom = 0, left = img.width(), right = 0;
        for (int y = 0; y < img.height(); ++y) {
            for (int x = 0; x < img.width(); ++x) {
                QRgb pixel = img.pixel(x, y);
                if (qAlpha(pixel) > 15) {
                    if (x < left) left = x;
                    if (x > right) right = x;
                    if (y < top) top = y;
                    if (y > bottom) bottom = y;
                }
            }
        }
        
        // Rogner l'image à la partie utile (le logo lui-même sans le cadre blanc)
        if (left < right && top < bottom) {
            img = img.copy(left, top, right - left + 1, bottom - top + 1);
        }
        
        logoPix = QPixmap::fromImage(img);

        // Redimensionner le logo proprement
        QPixmap scaledPix = logoPix.scaled(180, 180, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        ui->label->setPixmap(scaledPix);
        ui->label->setFixedSize(scaledPix.size());
    }
    
    // Centrage vertical et horizontal parfait du logo
    leftLayout->addStretch(1);
    leftLayout->addWidget(ui->label, 0, Qt::AlignCenter);
    leftLayout->addStretch(1);
    
    // Assurer que le QLabel n'a pas de bordure ni de fond
    ui->label->setStyleSheet("background: transparent; border: none;");
    
    // Effet d'ombre douce sous le logo (suit maintenant la forme du pin et du texte)
    QGraphicsDropShadowEffect *logoShadow = new QGraphicsDropShadowEffect(this);
    logoShadow->setBlurRadius(20);
    logoShadow->setXOffset(0);
    logoShadow->setYOffset(5);
    logoShadow->setColor(QColor(0, 0, 0, 45));
    ui->label->setGraphicsEffect(logoShadow);

    ui->label->show();

    // Fond blanc pur sur le panneau gauche pour sublimer le logo
    ui->frame_left->setStyleSheet(
        "QFrame {"
        "  background-color: #ffffff;"
        "  border: none;"
        "}"
    );

    // Panneau droit : page de connexion
    QVBoxLayout *pageLayout = new QVBoxLayout(ui->page);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->addWidget(ui->frame_right);

    QVBoxLayout *rightLayout = new QVBoxLayout(ui->frame_right);
    rightLayout->setContentsMargins(80, 50, 80, 50);
    rightLayout->setSpacing(15);

    // Traduction en français des boutons
    ui->btn_forgot->setText("Mot de passe oublié ?");

    // Message d'en-tête de bienvenue style Premium avec feuilles
    ui->label_2->setText("<html><body style='margin:0; padding:0; text-align:center;'>"
                         "<span style='font-size:36px; color:#66bb6a;'>🌿</span><br>"
                         "<span style='font-size:28px; color:white; font-weight:bold; font-family:\"Segoe UI\";'>Bienvenue !</span><br>"
                         "<span style='font-size:13px; color:#a2bca6; font-family:\"Segoe UI\";'>Connectez-vous à votre espace <b style=\"color:#66bb6a;\">EcoCycle</b></span>"
                         "</body></html>");
    ui->label_2->setAlignment(Qt::AlignCenter);

    // Champ utilisateur en français
    ui->le_username->setPlaceholderText("Identifiant ou E-mail");
    ui->le_username->addAction(createVectorIcon("user", QColor(162, 188, 166)), QLineEdit::LeadingPosition);

    // Champ mot de passe + bouton de visibilité à droite
    ui->le_password->setPlaceholderText("Mot de passe");
    ui->le_password->addAction(createVectorIcon("lock", QColor(162, 188, 166)), QLineEdit::LeadingPosition);

    QAction *eyeIconAction = new QAction(this);
    eyeIconAction->setIcon(createVectorIcon("eye_slash", QColor(162, 188, 166)));
    ui->le_password->addAction(eyeIconAction, QLineEdit::TrailingPosition);

    connect(eyeIconAction, &QAction::triggered, this, [this, eyeIconAction]() {
        if (ui->le_password->echoMode() == QLineEdit::Password) {
            ui->le_password->setEchoMode(QLineEdit::Normal);
            eyeIconAction->setIcon(createVectorIcon("eye", QColor(162, 188, 166)));
        } else {
            ui->le_password->setEchoMode(QLineEdit::Password);
            eyeIconAction->setIcon(createVectorIcon("eye_slash", QColor(162, 188, 166)));
        }
    });

    // Bouton de connexion
    ui->btn_login->setText("Se connecter");
    ui->btn_login->setIcon(createVectorIcon("arrow_right", Qt::white));
    ui->btn_login->setIconSize(QSize(20, 20));
    ui->btn_login->setLayoutDirection(Qt::RightToLeft);

    // Bouton Face ID en français
    ui->btn_faceid->setText("Se connecter avec Face ID");
    ui->btn_faceid->setIcon(createVectorIcon("face_id", QColor(162, 188, 166)));
    ui->btn_faceid->setIconSize(QSize(20, 20));

    // Séparateur "ou" en français
    QLabel *lblOr = new QLabel(this);
    lblOr->setText("<html><body style='margin:0; padding:0;'><table width='100%'><tr>"
                   "<td style='vertical-align: middle;'><hr style='border: none; border-top: 1px solid rgba(162,188,166,0.2);'></td>"
                   "<td style='width: 30px; text-align: center; vertical-align: middle; color: #a2bca6; font-size: 13px; font-family: \"Segoe UI\";'>ou</td>"
                   "<td style='vertical-align: middle;'><hr style='border: none; border-top: 1px solid rgba(162,188,166,0.2);'></td>"
                   "</tr></table></body></html>");

    // Organisation verticale du panneau droit
    rightLayout->addStretch(1);
    rightLayout->addWidget(ui->label_2);
    rightLayout->addSpacing(15);
    rightLayout->addWidget(ui->le_username);
    rightLayout->addWidget(ui->le_password);
    rightLayout->addWidget(ui->btn_forgot);
    rightLayout->addSpacing(10);
    rightLayout->addWidget(ui->btn_login);
    rightLayout->addSpacing(5);
    rightLayout->addWidget(lblOr);
    rightLayout->addSpacing(5);
    rightLayout->addWidget(ui->btn_faceid);
    rightLayout->addStretch(1);

    delete ui->verticalLayoutWidget;

    // Panneau droit : page de réinitialisation en français
    QVBoxLayout *page2Layout = new QVBoxLayout(ui->page_2);
    page2Layout->setContentsMargins(80, 50, 80, 50);
    page2Layout->setSpacing(20);

    ui->label_3->setText("<html><body style='margin:0; padding:0; text-align:center;'>"
                         "<span style='font-size:36px; color:#66bb6a;'>🌿</span><br>"
                         "<span style='font-size:28px; color:white; font-weight:bold; font-family:\"Segoe UI\";'>Réinitialisation</span><br>"
                         "<span style='font-size:13px; color:#a2bca6; font-family:\"Segoe UI\";'>Entrez votre e-mail de récupération</span>"
                         "</body></html>");
    ui->label_3->setAlignment(Qt::AlignCenter);

    ui->le_reset_email->setPlaceholderText("E-mail de récupération");
    ui->le_reset_email->addAction(createVectorIcon("user", QColor(162, 188, 166)), QLineEdit::LeadingPosition);

    ui->btn_reset->setText("Réinitialiser");
    ui->btn_back->setText("Retour");

    page2Layout->addStretch(1);
    page2Layout->addWidget(ui->label_3);
    page2Layout->addSpacing(20);
    page2Layout->addWidget(ui->le_reset_email);
    page2Layout->addWidget(ui->btn_reset);
    page2Layout->addWidget(ui->btn_back);
    page2Layout->addStretch(1);

    delete ui->verticalLayoutWidget_2;

    // Stylesheet premium avec le dégradé vert exact de l'image
    QString rightStyle = 
        "QStackedWidget, QWidget#page, QWidget#page_2, QFrame#frame_right {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #03321c, stop:1 #009c4d);"
        "  border: none;"
        "}"
        "QLineEdit {"
        "  background-color: rgba(4, 45, 34, 0.6);"
        "  border: 1.5px solid #0e6e4f;"
        "  border-radius: 12px;"
        "  padding: 10px 12px 10px 12px;"
        "  font-size: 14px;"
        "  color: white;"
        "}"
        "QLineEdit:focus {"
        "  border: 1.5px solid #66bb6a;"
        "  background-color: rgba(4, 45, 34, 0.9);"
        "}"
        "QPushButton#btn_forgot {"
        "  background-color: transparent;"
        "  border: none;"
        "  color: #a2bca6;"
        "  font-size: 12px;"
        "  text-align: right;"
        "}"
        "QPushButton#btn_forgot:hover {"
        "  color: #81c784;"
        "  text-decoration: underline;"
        "}"
        "QPushButton#btn_login, QPushButton#btn_reset {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #8dd756, stop:1 #1fa96a);"
        "  color: white;"
        "  border-radius: 12px;"
        "  padding: 12px;"
        "  font-size: 15px;"
        "  font-weight: bold;"
        "  border: none;"
        "}"
        "QPushButton#btn_login:hover, QPushButton#btn_reset:hover {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #9ce466, stop:1 #22bd77);"
        "}"
        "QPushButton#btn_login:pressed, QPushButton#btn_reset:pressed {"
        "  background: #198c58;"
        "}"
        "QPushButton#btn_faceid, QPushButton#btn_back {"
        "  background-color: transparent;"
        "  border: 1px solid rgba(162, 188, 166, 0.4);"
        "  color: white;"
        "  border-radius: 12px;"
        "  padding: 12px;"
        "  font-size: 14px;"
        "  font-weight: bold;"
        "}"
        "QPushButton#btn_faceid:hover, QPushButton#btn_back:hover {"
        "  background-color: rgba(255, 255, 255, 0.05);"
        "  border: 1px solid #81c784;"
        "}"
        "QPushButton#btn_faceid:disabled {"
        "  color: #a2bca6;"
        "  border-color: rgba(162, 188, 166, 0.2);"
        "}";

    ui->stackedWidget->setStyleSheet(rightStyle);

    // =========================================================================
    // ===                 INITIALISATION DU FACE ID                        ===
    // =========================================================================

    emailToImage.insert("rej.rayan@gmail.com", "1.jpg");
    emailToImage.insert("fafabenasker@gmail.com", "2.jpg");
    emailToImage.insert("dhrifmeriem1231230@gmail.com", "3.jpg");
    emailToImage.insert("hedil.gazzah@gmail.com", "4.jpg");
    emailToImage.insert("kapoxxkaisxx@gmail.com", "5.jpg");
    emailToImage.insert("amine@gmail.com", "6.jpg");

    pythonProcess = new QProcess(this);

    connect(pythonProcess, &QProcess::readyReadStandardOutput, this, &Login::onFaceAuthOutput);

    connect(pythonProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error){
        qDebug() << "Erreur de processus :" << error;
        ui->btn_faceid->setEnabled(true);
        ui->btn_faceid->setText("Se connecter avec Face ID");

        QString errorMsg = "Impossible de lancer Python en tâche de fond.\n";
        errorMsg += "Code d'erreur système : " + QString::number(error) + "\n\n";

        if (error == QProcess::FailedToStart) {
            errorMsg += "Détail : Le programme n'a pas pu démarrer (problème d'accès ou chemin introuvable).";
        } else if (error == QProcess::Crashed) {
            errorMsg += "Détail : Le programme a démarré mais a planté immédiatement.";
        }

        QMessageBox::critical(this, "Erreur de lancement", errorMsg);
    });
}

Login::~Login()
{
    if (pythonProcess && pythonProcess->state() != QProcess::NotRunning) {
        pythonProcess->blockSignals(true);
        pythonProcess->kill();
        pythonProcess->waitForFinished();
    }
    delete ui;
}

void Login::on_btn_faceid_clicked()
{
    QString email = ui->le_username->text().trimmed();

    if (email.isEmpty()) {
        QMessageBox::warning(this, "Erreur", "Veuillez d'abord saisir votre e-mail.");
        return;
    }

    if (!emailToImage.contains(email)) {
        QMessageBox::warning(this, "Face ID non configuré", "Aucune empreinte faciale n'est associée à cet e-mail.");
        return;
    }

    QString imageName = emailToImage.value(email);
    QString scriptPath = QCoreApplication::applicationDirPath() + "/face_auth/face_auth.py";
    QString imagePath = QCoreApplication::applicationDirPath() + "/face_auth/images/" + imageName;

    if (!QFile::exists(scriptPath)) {
        QMessageBox::critical(this, "Fichier manquant",
                              "Le script face_auth.py est introuvable !\n\n"
                              "Chemin attendu :\n" + scriptPath +
                              "\n\nVérifiez que le dossier 'face_auth' est bien dans votre dossier 'debug'.");
        return;
    }

    if (!QFile::exists(imagePath)) {
        QMessageBox::critical(this, "Photo manquante",
                              "Votre photo de référence '" + imageName + "' est introuvable !\n\n"
                                                                         "Vérifiez que vous l'avez bien placée dans le dossier :\n" +
                                  QCoreApplication::applicationDirPath() + "/face_auth/images/");
        return;
    }

    if (pythonProcess->state() != QProcess::NotRunning) {
        pythonProcess->blockSignals(true);
        pythonProcess->kill();
        pythonProcess->waitForFinished();
        pythonProcess->blockSignals(false);
    }

    QStringList arguments;
    QString shell = qEnvironmentVariable("COMSPEC", "cmd.exe");
    arguments << "/c" << "python" << scriptPath << imageName;

    ui->btn_faceid->setEnabled(false);
    ui->btn_faceid->setText("Analyse en cours...");

    pythonProcess->start(shell, arguments);
}

void Login::onFaceAuthOutput()
{
    QString output = pythonProcess->readAllStandardOutput().trimmed();
    qDebug() << "Python dit :" << output;

    if (output.contains("MATCH_SUCCESS")) {
        this->accept();
    }
    else if (output.contains("MATCH_FAILED")) {
        ui->btn_faceid->setEnabled(true);
        ui->btn_faceid->setText("Se connecter avec Face ID");

        QMessageBox::critical(this, "Accès Refusé", "Visage non reconnu ou ne correspondant pas.");
    }
    else if (output.contains("ERREUR")) {
        ui->btn_faceid->setEnabled(true);
        ui->btn_faceid->setText("Se connecter avec Face ID");

        QMessageBox::critical(this, "Erreur Système", output);
    }
}

void Login::chargerUtilisateurs()
{
    QSettings settings("EcoCycle", "Securite");
    QMap<QString, QString> utilisateursParDefaut;
    utilisateursParDefaut.insert("HR", "hr123");
    utilisateursParDefaut.insert("rej.rayan@gmail.com", "admin123");
    utilisateursParDefaut.insert("fafabenasker@gmail.com", "farah123");
    utilisateursParDefaut.insert("dhrifmeriem1231230@gmail.com", "meriem123");
    utilisateursParDefaut.insert("hedil.gazzah@gmail.com", "hedil123");
    utilisateursParDefaut.insert("kapoxxkaisxx@gmail.com", "kais123");
    utilisateursParDefaut.insert("amine@gmail.com", "amine123");

    for (auto it = utilisateursParDefaut.begin(); it != utilisateursParDefaut.end(); ++it) {
        QString email = it.key();
        QString mdpDefaut = it.value();
        QString mdpSauvegarde = settings.value(email + "_password", mdpDefaut).toString();
        utilisateurs.insert(email, mdpSauvegarde);
    }
}

void Login::on_btn_login_clicked()
{
    QString username = ui->le_username->text().trimmed();
    QString password = ui->le_password->text();

    if (utilisateurs.contains(username) && utilisateurs.value(username) == password) {
        this->accept();
    }
    else {
        QMessageBox::warning(this, "Login Failed", "Invalid username or password.");
    }
}

void Login::on_btn_forgot_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->page_2);
}

void Login::on_btn_reset_clicked()
{
    QString email = ui->le_reset_email->text().trimmed();
    if (email.isEmpty()) {
        QMessageBox::warning(this, "Erreur", "Veuillez entrer votre adresse e-mail.");
        return;
    }
    if (!utilisateurs.contains(email)) {
        QMessageBox::critical(this, "Erreur", "Cet utilisateur n'existe pas dans le système.");
        return;
    }
    QString nouveauMdp = QString::number(QRandomGenerator::global()->bounded(100000, 999999));
    QString sujet = "Réinitialisation de votre mot de passe - EcoCycle";
    QString corps = "<html><body>"
                    "<h2 style='color:#2E7D32;'>EcoCycle - Sécurité</h2>"
                    "<p>Bonjour,</p>"
                    "<p>Vous avez demandé la réinitialisation de votre mot de passe pour le compte <b>" + email + "</b>.</p>"
                              "<p>Voici votre mot de passe temporaire pour vous connecter :</p>"
                              "<h3 style='background-color:#f0f0f0; padding:10px; display:inline-block; border-radius:5px;'>"
                    + nouveauMdp + "</h3>"
                                   "<p>Nous vous conseillons de le conserver en lieu sûr.</p>"
                                   "<p>Cordialement,<br><b>L'équipe EcoCycle</b></p>"
                                   "</body></html>";

    QMessageBox::information(this, "Patientez", "Envoi de l'e-mail en cours...");

    if (Smtp::envoyerMail(email, sujet, corps)) {
        utilisateurs[email] = nouveauMdp;
        QSettings settings("EcoCycle", "Securite");
        settings.setValue(email + "_password", nouveauMdp);
        QMessageBox::information(this, "Succès", "Un nouveau mot de passe a été envoyé à votre adresse e-mail !");
        ui->le_reset_email->clear();
        ui->stackedWidget->setCurrentIndex(0);
    } else {
        QMessageBox::critical(this, "Erreur Réseau", "Impossible d'envoyer l'e-mail.\nVérifiez votre connexion internet.");
    }
}

void Login::on_btn_back_clicked()
{
    ui->le_reset_email->clear();
    ui->stackedWidget->setCurrentIndex(0);
}

QString Login::getEmail() const
{
    return ui->le_username->text().trimmed();
}
