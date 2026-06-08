#include "chatbot.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QScrollBar>
#include <QTimer>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QSslSocket>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlRecord>
#include <QPainter>
#include <QRandomGenerator>
#include <QPainterPath>
#include <QRadialGradient>
#include <QLinearGradient>
#include <QConicalGradient>
#include <QtMath>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>

// ═══════════════════════════════════════════════════════════════
//  MascotWidget  Implementation
// ═══════════════════════════════════════════════════════════════

MascotWidget::MascotWidget(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(70, 70);
    setAttribute(Qt::WA_TranslucentBackground);
    setupAnimations();
}

MascotWidget::~MascotWidget() {}

void MascotWidget::setupAnimations()
{
    // ── 1. Flottement vertical (bob) ──────────────────────────
    m_bobAnim = new QPropertyAnimation(this, "bobOffset", this);
    m_bobAnim->setDuration(2200);
    m_bobAnim->setStartValue(0.0f);
    m_bobAnim->setKeyValueAt(0.5, -4.0f);
    m_bobAnim->setEndValue(0.0f);
    m_bobAnim->setEasingCurve(QEasingCurve::InOutSine);
    m_bobAnim->setLoopCount(-1);
    m_bobAnim->start();

    // ── 2. Pulsation antenne ──────────────────────────────────
    m_glowAnim = new QPropertyAnimation(this, "antennaGlow", this);
    m_glowAnim->setDuration(1000);
    m_glowAnim->setStartValue(0.3f);
    m_glowAnim->setKeyValueAt(0.5, 1.0f);
    m_glowAnim->setEndValue(0.3f);
    m_glowAnim->setEasingCurve(QEasingCurve::InOutQuad);
    m_glowAnim->setLoopCount(-1);
    m_glowAnim->start();

    // ── 3. Clignement yeux (fermeture puis ouverture rapide) ──
    m_blinkSeq = new QSequentialAnimationGroup(this);

    QPropertyAnimation *closeEyes = new QPropertyAnimation(this, "eyeOpenness");
    closeEyes->setDuration(80);
    closeEyes->setStartValue(1.0f);
    closeEyes->setEndValue(0.05f);
    closeEyes->setEasingCurve(QEasingCurve::InQuart);

    QPropertyAnimation *openEyes = new QPropertyAnimation(this, "eyeOpenness");
    openEyes->setDuration(120);
    openEyes->setStartValue(0.05f);
    openEyes->setEndValue(1.0f);
    openEyes->setEasingCurve(QEasingCurve::OutBack);

    m_blinkSeq->addAnimation(closeEyes);
    m_blinkSeq->addAnimation(openEyes);

    // Scheduler aléatoire pour déclencher les clignements
    m_blinkScheduler = new QTimer(this);
    connect(m_blinkScheduler, &QTimer::timeout, this, &MascotWidget::triggerBlink);
    m_blinkScheduler->start(2800 + static_cast<int>(QRandomGenerator::global()->bounded(1500u)));

    // ── 4. Rotation arc de pensée ─────────────────────────────
    m_thinkAnim = new QPropertyAnimation(this, "thinkRot", this);
    m_thinkAnim->setDuration(900);
    m_thinkAnim->setStartValue(0.0f);
    m_thinkAnim->setEndValue(360.0f);
    m_thinkAnim->setLoopCount(-1);
}

void MascotWidget::triggerBlink()
{
    if (m_blinkSeq->state() != QAbstractAnimation::Running) {
        m_blinkSeq->start();
    }
    // Reprogrammer le prochain clignement aléatoirement
    m_blinkScheduler->setInterval(2500 + static_cast<int>(QRandomGenerator::global()->bounded(2500u)));
}

void MascotWidget::setThinking(bool thinking)
{
    m_thinking = thinking;
    if (thinking) {
        m_thinkAnim->start();
    } else {
        m_thinkAnim->stop();
        m_thinkRot = 0.0f;
        update();
    }
}

// ─── Helpers de dessin ────────────────────────────────────────

void MascotWidget::drawGlowCircle(QPainter &p, QPointF center, float radius, QColor color, float alpha)
{
    QRadialGradient g(center, radius);
    color.setAlphaF(alpha * 0.9f);
    g.setColorAt(0.0, color);
    color.setAlphaF(0.0f);
    g.setColorAt(1.0, color);
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawEllipse(center, radius, radius);
}

void MascotWidget::drawAntenna(QPainter &p, float cx, float cy)
{
    // Tige de l'antenne
    QPen antennaPen(QColor(180, 220, 180), 1.8f, Qt::SolidLine, Qt::RoundCap);
    p.setPen(antennaPen);
    p.setBrush(Qt::NoBrush);
    p.drawLine(QPointF(cx, cy - 18), QPointF(cx + 3, cy - 27));

    // Halo extérieur (glow)
    float glowR = 5.0f + m_antennaGlow * 3.0f;
    drawGlowCircle(p, QPointF(cx + 3, cy - 29), glowR, QColor(80, 255, 120), m_antennaGlow * 0.6f);

    // Orbe principal de l'antenne
    QRadialGradient orbGrad(cx + 2.2f, cy - 30.5f, 3.8f);
    orbGrad.setColorAt(0.0, QColor(180, 255, 180));
    orbGrad.setColorAt(0.4, QColor(50, 210, 80).lighter(110 + int(m_antennaGlow * 40)));
    orbGrad.setColorAt(1.0, QColor(20, 140, 50));
    p.setPen(Qt::NoPen);
    p.setBrush(orbGrad);
    p.drawEllipse(QPointF(cx + 3, cy - 29), 4.0f, 4.0f);

    // Reflet blanc sur l'orbe
    p.setBrush(QColor(255, 255, 255, 180));
    p.drawEllipse(QPointF(cx + 2.0f, cy - 30.5f), 1.5f, 1.0f);
}

void MascotWidget::drawRobotHead(QPainter &p, float cx, float cy)
{
    // ── Ombre portée ──
    QRadialGradient shadowGrad(cx, cy + 22, 20);
    shadowGrad.setColorAt(0.0, QColor(0, 0, 0, 55));
    shadowGrad.setColorAt(1.0, QColor(0, 0, 0, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(shadowGrad);
    p.drawEllipse(QPointF(cx, cy + 22), 20, 4.5f);

    // ── Corps du robot (tête arrondie) ──
    QPainterPath headPath;
    float hw = 25.0f, hh = 21.0f, r = 8.5f;
    headPath.addRoundedRect(QRectF(cx - hw, cy - hh, hw * 2, hh * 2), r, r);

    // Dégradé principal vert métallique
    QLinearGradient headGrad(cx, cy - hh, cx, cy + hh);
    headGrad.setColorAt(0.0,  QColor(46, 160, 80));
    headGrad.setColorAt(0.35, QColor(34, 139, 65));
    headGrad.setColorAt(0.75, QColor(22, 110, 50));
    headGrad.setColorAt(1.0,  QColor(15, 85,  38));
    p.setBrush(headGrad);

    // Bordure légèrement lumineuse
    p.setPen(QPen(QColor(100, 220, 130, 180), 1.2f));
    p.drawPath(headPath);

    // ── Reflet supérieur (brillance) ──
    QPainterPath shineTop;
    shineTop.addRoundedRect(QRectF(cx - 20, cy - 20, 40, 10), 7, 7);
    QLinearGradient shineGrad(cx, cy - 20, cx, cy - 10);
    shineGrad.setColorAt(0.0, QColor(255, 255, 255, 55));
    shineGrad.setColorAt(1.0, QColor(255, 255, 255, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(shineGrad);
    p.drawPath(shineTop);

    // ── Petites oreilles (prises latérales) ──
    QLinearGradient earGrad(0, cy - 6, 0, cy + 6);
    earGrad.setColorAt(0, QColor(50, 170, 90));
    earGrad.setColorAt(1, QColor(20, 100, 45));
    p.setBrush(earGrad);
    p.setPen(QPen(QColor(80, 200, 110, 150), 0.8f));
    // Oreille gauche
    p.drawRoundedRect(QRectF(cx - hw - 7, cy - 6, 7, 12), 3, 3);
    // Oreille droite
    p.drawRoundedRect(QRectF(cx + hw, cy - 6, 7, 12), 3, 3);

    // Petit détail sur les oreilles
    p.setBrush(QColor(100, 230, 140, 160));
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(cx - hw - 3.5f, cy), 1.8f, 1.8f);
    p.drawEllipse(QPointF(cx + hw + 3.5f, cy), 1.8f, 1.8f);
}

void MascotWidget::drawEyes(QPainter &p, float cx, float cy)
{
    float eyePositions[2] = { cx - 9.0f, cx + 9.0f };
    float eyeY  = cy - 3.5f;
    float eyeW  = 7.5f;
    float eyeH  = 7.0f * m_eyeOpenness;

    for (int i = 0; i < 2; ++i) {
        float ex = eyePositions[i];

        // Fond de l'œil (blanc cassé)
        QRadialGradient eyeBg(ex, eyeY, eyeW);
        eyeBg.setColorAt(0.0, QColor(240, 255, 245));
        eyeBg.setColorAt(1.0, QColor(200, 230, 210));
        p.setBrush(eyeBg);
        p.setPen(QPen(QColor(30, 100, 50, 120), 0.8f));
        p.drawEllipse(QPointF(ex, eyeY), eyeW, eyeH);

        if (m_eyeOpenness > 0.15f) {
            // Iris (cercle coloré)
            QRadialGradient irisGrad(ex - 1.0f, eyeY - 1.0f, 5.0f);
            irisGrad.setColorAt(0.0, QColor(80, 210, 130));
            irisGrad.setColorAt(0.5, QColor(30, 160, 80));
            irisGrad.setColorAt(1.0, QColor(10, 90,  40));
            p.setBrush(irisGrad);
            p.setPen(Qt::NoPen);
            float irisH = 5.0f * m_eyeOpenness;
            p.drawEllipse(QPointF(ex, eyeY), 5.0f, irisH);

            // Pupille
            p.setBrush(QColor(15, 25, 20));
            float pupH = 3.0f * m_eyeOpenness;
            p.drawEllipse(QPointF(ex, eyeY), 2.8f, pupH);

            // Reflet principal (éclat)
            p.setBrush(QColor(255, 255, 255, 230));
            p.drawEllipse(QPointF(ex - 1.8f, eyeY - 1.5f * m_eyeOpenness), 1.8f, 1.4f * m_eyeOpenness);

            // Petit reflet secondaire
            p.setBrush(QColor(255, 255, 255, 130));
            p.drawEllipse(QPointF(ex + 1.4f, eyeY + 1.0f * m_eyeOpenness), 0.9f, 0.7f * m_eyeOpenness);
        }
    }
}

void MascotWidget::drawMouth(QPainter &p, float cx, float cy)
{
    float mouthY = cy + 10.0f;

    // Sourire courbe (arc de Bézier)
    QPainterPath smilePath;
    float spread = 7.0f + m_mouthAnim * 2.0f;
    float depth  = 3.5f  + m_mouthAnim * 1.5f;

    smilePath.moveTo(cx - spread, mouthY);
    smilePath.cubicTo(cx - spread + 3, mouthY + depth,
                      cx + spread - 3, mouthY + depth,
                      cx + spread,     mouthY);

    // Fond de la bouche
    QPainterPath mouthFill = smilePath;
    mouthFill.lineTo(cx + spread, mouthY);
    mouthFill.lineTo(cx - spread, mouthY);
    mouthFill.closeSubpath();

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(10, 60, 25, 180));
    p.drawPath(mouthFill);

    // Lèvre (arc)
    QPen smilePen(QColor(180, 255, 200), 1.6f, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(smilePen);
    p.setBrush(Qt::NoBrush);
    p.drawPath(smilePath);

    // Petits coins de bouche
    p.setBrush(QColor(180, 255, 200, 200));
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(cx - spread, mouthY), 1.5f, 1.5f);
    p.drawEllipse(QPointF(cx + spread, mouthY), 1.5f, 1.5f);
}

void MascotWidget::drawLeafDeco(QPainter &p, float cx, float cy)
{
    // Petite feuille décorative en bas à droite
    QPainterPath leaf;
    float lx = cx + 16, ly = cy + 14;
    leaf.moveTo(lx, ly);
    leaf.cubicTo(lx + 7, ly - 8, lx + 12, ly - 5, lx + 9, ly + 3);
    leaf.cubicTo(lx + 7, ly + 9, lx - 1, ly + 7, lx, ly);

    QLinearGradient leafGrad(lx, ly - 8, lx + 9, ly + 3);
    leafGrad.setColorAt(0.0, QColor(100, 220, 80));
    leafGrad.setColorAt(1.0, QColor(40, 160, 40));
    p.setBrush(leafGrad);
    p.setPen(QPen(QColor(30, 120, 30), 0.6f));
    p.drawPath(leaf);

    // Nervure centrale
    QPen veinPen(QColor(200, 255, 180, 180), 0.6f);
    p.setPen(veinPen);
    p.drawLine(QPointF(lx, ly), QPointF(lx + 8, ly - 3));
}

void MascotWidget::drawThinkDots(QPainter &p, float cx, float cy)
{
    float orbitR = 15.0f;
    float baseAngle = m_thinkRot;
    for (int i = 0; i < 3; ++i) {
        float angle   = qDegreesToRadians(baseAngle + i * 120.0f);
        float dotSize = 2.5f + 1.0f * qSin(qDegreesToRadians(baseAngle * 2 + i * 120.0f));
        float dx = cx + orbitR * qCos(angle);
        float dy = (cy - 3) + orbitR * 0.5f * qSin(angle);

        float alpha = 0.4f + 0.6f * ((qSin(angle) + 1.0f) * 0.5f);
        QColor dotColor(80, 240, 130, int(alpha * 255));

        drawGlowCircle(p, QPointF(dx, dy), dotSize * 2.0f, dotColor, alpha * 0.5f);
        p.setBrush(dotColor);
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(dx, dy), dotSize, dotSize);
    }
}

// ─── paintEvent  (chef d'orchestre du rendu) ─────────────────

void MascotWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // Centre du widget + offset de flottement
    float cx = width()  * 0.5f;
    float cy = height() * 0.5f + m_bobOffset + 2.0f;

    // 1. Halo ambiant autour du robot
    drawGlowCircle(p, QPointF(cx, cy), 32.0f, QColor(50, 200, 100), 0.12f + m_antennaGlow * 0.06f);

    // 2. Antenne
    drawAntenna(p, cx, cy);

    // 3. Corps / tête
    drawRobotHead(p, cx, cy);

    // 4. Yeux
    drawEyes(p, cx, cy);

    // 5. Bouche
    drawMouth(p, cx, cy);

    // 6. Petite feuille éco
    drawLeafDeco(p, cx, cy);

    // 7. Cercle de pensée (si mode thinking)
    if (m_thinking) {
        drawThinkDots(p, cx, cy);
    }
}


// ═══════════════════════════════════════════════════════════════
//  Chatbot  Implementation
// ═══════════════════════════════════════════════════════════════

#include "configmanager.h"

Chatbot::Chatbot(QWidget *parent)
    : QWidget(parent)
    , m_isWaiting(false)
{
    m_apiKey = ConfigManager::instance().getValue("OPENROUTER_API_KEY", "");
    m_networkManager = new QNetworkAccessManager(this);
    this->setFixedWidth(380);
    setupUI();

    addMessage("EcoBot", "Bonjour! Je suis EcoBot Experts. J'ai maintenant un accès complet aux détails de votre base de données EcoCycle. Posez-moi vos questions précises sur les employés, contrats, équipements ou produits !", false);
}

Chatbot::~Chatbot() {}

void Chatbot::setupUI()
{
    QVBoxLayout *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(10, 10, 10, 10);

    QFrame *mainFrame = new QFrame();
    mainFrame->setObjectName("mainFrame");
    mainFrame->setStyleSheet(
        "QFrame#mainFrame { background-color: #ffffff; border-radius: 20px; border: 1px solid #e0e0e0; }"
    );

    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
    shadow->setBlurRadius(24);
    shadow->setXOffset(0);
    shadow->setYOffset(6);
    shadow->setColor(QColor(0, 0, 0, 45));
    mainFrame->setGraphicsEffect(shadow);

    QVBoxLayout *mainLayout = new QVBoxLayout(mainFrame);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ── Header avec mascotte ──────────────────────────────────
    QFrame *header = new QFrame();
    header->setFixedHeight(80);
    header->setStyleSheet(
        "QFrame { background: qlineargradient(x1:0, y1:0, x2:1, y2:1,"
        "  stop:0 #1b5e20, stop:0.5 #2e7d32, stop:1 #1b5e20);"
        "  border-top-left-radius: 20px; border-top-right-radius: 20px; }"
    );

    QHBoxLayout *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(16, 8, 20, 8);
    headerLayout->setSpacing(12);

    // Mascotte
    m_mascot = new MascotWidget(header);

    // Textes du header
    QVBoxLayout *titleLayout = new QVBoxLayout();
    titleLayout->setSpacing(2);

    QLabel *title = new QLabel("EcoBot Expert AI");
    title->setStyleSheet("font-weight: 800; font-size: 17px; color: white; background: transparent;");

    QLabel *subtitle = new QLabel("Assistant EcoCycle • En ligne");
    subtitle->setStyleSheet("font-size: 11px; color: rgba(255,255,255,0.75); background: transparent;");

    titleLayout->addWidget(title);
    titleLayout->addWidget(subtitle);

    // Pastille de statut animée
    QWidget *statusDot = new QWidget();
    statusDot->setFixedSize(10, 10);
    statusDot->setStyleSheet("background-color: #69f080; border-radius: 5px;");

    headerLayout->addWidget(m_mascot);
    headerLayout->addLayout(titleLayout);
    headerLayout->addStretch();
    headerLayout->addWidget(statusDot);

    mainLayout->addWidget(header);

    // ── Zone de messages ──────────────────────────────────────
    m_scrollArea = new QScrollArea();
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setStyleSheet("background: transparent; border: none;");

    m_scrollContent = new QWidget();
    m_scrollContent->setStyleSheet("background: transparent;");
    m_chatLayout = new QVBoxLayout(m_scrollContent);
    m_chatLayout->setAlignment(Qt::AlignTop);
    m_chatLayout->setContentsMargins(15, 20, 15, 20);
    m_chatLayout->setSpacing(15);

    m_scrollArea->setWidget(m_scrollContent);
    mainLayout->addWidget(m_scrollArea, 1);

    // ── Barre de saisie ───────────────────────────────────────
    QFrame *inputFrame = new QFrame();
    inputFrame->setFixedHeight(80);
    inputFrame->setStyleSheet(
        "background-color: #f8f9fa; border-bottom-left-radius: 20px;"
        "border-bottom-right-radius: 20px; border-top: 1px solid #eee;"
    );

    QHBoxLayout *inputLayout = new QHBoxLayout(inputFrame);
    inputLayout->setContentsMargins(15, 10, 15, 15);
    inputLayout->setSpacing(10);

    m_inputField = new QLineEdit();
    m_inputField->setPlaceholderText("Question sur la base de données...");
    m_inputField->setStyleSheet(
        "QLineEdit { border: 1px solid #ddd; border-radius: 22px; padding: 8px 18px;"
        "  background-color: white; font-size: 14px; color: #333; }"
        "QLineEdit:focus { border: 2px solid #2E7D32; }"
    );
    connect(m_inputField, &QLineEdit::returnPressed, this, &Chatbot::onSendClicked);

    m_sendButton = new QPushButton("➤");
    m_sendButton->setFixedSize(44, 44);
    m_sendButton->setCursor(Qt::PointingHandCursor);
    m_sendButton->setStyleSheet(
        "QPushButton { background-color: #2E7D32; color: white; border-radius: 22px;"
        "  font-size: 18px; border: none; }"
        "QPushButton:hover { background-color: #1b5e20; }"
        "QPushButton:disabled { background-color: #ccc; }"
    );
    connect(m_sendButton, &QPushButton::clicked, this, &Chatbot::onSendClicked);

    inputLayout->addWidget(m_inputField);
    inputLayout->addWidget(m_sendButton);

    mainLayout->addWidget(inputFrame);
    outerLayout->addWidget(mainFrame);
    this->setLayout(outerLayout);
}

void Chatbot::addMessage(const QString &sender, const QString &message, bool isUser)
{
    QWidget *msgContainer = new QWidget();
    QHBoxLayout *msgLayout = new QHBoxLayout(msgContainer);
    msgLayout->setContentsMargins(0, 0, 0, 0);

    QLabel *msgLabel = new QLabel(message);
    msgLabel->setWordWrap(true);
    msgLabel->setMaximumWidth(260);
    msgLabel->setTextFormat(Qt::MarkdownText);

    if (isUser) {
        msgLabel->setStyleSheet(
            "background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #2E7D32, stop:1 #1b5e20);"
            "color: white; border-radius: 18px; border-top-right-radius: 4px;"
            "padding: 12px 16px; font-size: 13px;"
        );
        msgLayout->addStretch();
        msgLayout->addWidget(msgLabel);
    } else {
        msgLabel->setStyleSheet(
            "background-color: #f1f3f5; color: #212529; border-radius: 18px;"
            "border-top-left-radius: 4px; padding: 12px 16px; font-size: 13px;"
            "border: 1px solid #e9ecef;"
        );
        msgLayout->addWidget(msgLabel);
        msgLayout->addStretch();
    }

    m_chatLayout->addWidget(msgContainer);
    QTimer::singleShot(100, [this]() {
        m_scrollArea->verticalScrollBar()->setValue(m_scrollArea->verticalScrollBar()->maximum());
    });
}

void Chatbot::onSendClicked()
{
    QString text = m_inputField->text().trimmed();
    if (text.isEmpty() || m_isWaiting) return;
    m_inputField->clear();
    addMessage("Vous", text, true);
    m_isWaiting = true;
    m_sendButton->setEnabled(false);

    // Mascotte passe en mode "thinking"
    if (m_mascot) m_mascot->setThinking(true);

    sendToLlama(text);
}

// ─── Helpers base de données ─────────────────────────────────

QString fetchTableSample(const QString &tableName, int limit = 200)
{
    QSqlQuery q;
    if (!q.exec(QString("SELECT count(*) FROM %1").arg(tableName)))
        return "";

    QString result = QString("\n--- TABLE %1 ---\n").arg(tableName);
    if (q.exec(QString("SELECT * FROM %1 WHERE ROWNUM <= %2").arg(tableName).arg(limit))) {
        QSqlRecord rec = q.record();
        for (int i = 0; i < rec.count(); ++i)
            result += rec.fieldName(i) + (i == rec.count() - 1 ? "" : " | ");
        result += "\n";
        while (q.next()) {
            for (int i = 0; i < rec.count(); ++i)
                result += q.value(i).toString() + (i == rec.count() - 1 ? "" : " | ");
            result += "\n";
        }
    }
    return result;
}

QString Chatbot::getDatabaseContext()
{
    QString context = "[ECOCYCLE SYSTEM BRAIN DUMP]\n";
    context += fetchTableSample("CLIENT");
    context += fetchTableSample("CONTRAT");
    context += fetchTableSample("EMPLOYE");
    context += fetchTableSample("EQUIPMENT");
    context += fetchTableSample("POUBELLE_INTELLIGENTE");
    context += fetchTableSample("PRODUIT");
    return context;
}

void Chatbot::sendToLlama(const QString &userMessage)
{
    QString context = getDatabaseContext();

    QNetworkRequest request(QUrl("https://openrouter.ai/api/v1/chat/completions"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", "Bearer " + m_apiKey.toUtf8());
    request.setRawHeader("HTTP-Referer", "http://localhost");
    request.setRawHeader("X-Title", "EcoCycleApp");

    QJsonObject systemMsg;
    systemMsg["role"] = "system";
    systemMsg["content"] =
        "Tu es EcoBot, l'Assistant Virtuel Professionnel d'EcoCycle. Tu as accès aux données exactes des tables : Employé, Client, Contrat, Produit, Équipement, Poubelle.\n"
        "RÈGLES DE COMMUNICATION :\n"
        "1. ADOPTE UN TON PROFESSIONNEL : Formule tes réponses sous forme de phrases claires, polies et structurées.\n"
        "2. NI TROP BREF, NI TROP DÉTAILLÉ : Va à l'essentiel avec courtoisie.\n"
        "3. PRÉCISION ABSOLUE : Utilise scrupuleusement les données pour répondre.\n"
        "4. AUCUNE TRACE DE CALCUL : Ne montre jamais tes étapes de réflexion.\n"
        "5. HORS SUJET : Si la question ne concerne pas EcoCycle, réponds poliment : 'Je suis navré, mais je gère uniquement les données liées à EcoCycle.'";

    QJsonObject userMsg;
    userMsg["role"] = "user";
    userMsg["content"] = QString("CONTEXTE DATA:\n%1\n\nQUESTION: %2").arg(context).arg(userMessage);

    QJsonArray messages;
    messages.append(systemMsg);
    messages.append(userMsg);

    QJsonObject body;
    body["model"]    = "deepseek/deepseek-chat";
    body["messages"] = messages;

    QNetworkReply *reply = m_networkManager->post(request, QJsonDocument(body).toJson());
    connect(reply, &QNetworkReply::finished, this, &Chatbot::handleApiResponse);
}

void Chatbot::handleApiResponse()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;

    // Mascotte repasse en mode normal
    if (m_mascot) m_mascot->setThinking(false);

    if (reply->error() == QNetworkReply::NoError) {
        QJsonDocument response = QJsonDocument::fromJson(reply->readAll());
        QString answer = response.object()["choices"].toArray()[0].toObject()["message"].toObject()["content"].toString();

        int thinkIndex = answer.indexOf("</think>");
        if (thinkIndex != -1)
            answer = answer.mid(thinkIndex + 8).trimmed();

        addMessage("EcoBot", answer, false);
    } else {
        QString err = reply->errorString();
        int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        addMessage("EcoBot", QString("⚠️ Erreur (%1): %2").arg(statusCode).arg(err), false);
        if (!QSslSocket::supportsSsl()) addMessage("EcoBot", "💡 Erreur SSL détectée.", false);
        else if (statusCode == 429)     addMessage("EcoBot", "💡 Service saturé, réessayez dans 1 min.", false);
    }

    m_isWaiting = false;
    m_sendButton->setEnabled(true);
    reply->deleteLater();
}
