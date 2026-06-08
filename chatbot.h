#ifndef CHATBOT_H
#define CHATBOT_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QPropertyAnimation>
#include <QTimer>
#include <QPainter>
#include <QPainterPath>
#include <QEasingCurve>
#include <QParallelAnimationGroup>
#include <QSequentialAnimationGroup>

// ╔══════════════════════════════════════════════════════════╗
// ║         MascotWidget  –  EcoBot  🤖🌿                   ║
// ║  Robot moderne avec animations fluides (Qt QPainter)     ║
// ╚══════════════════════════════════════════════════════════╝
class MascotWidget : public QWidget
{
    Q_OBJECT

    // Propriétés animables par QPropertyAnimation
    Q_PROPERTY(float bobOffset   READ bobOffset   WRITE setBobOffset)
    Q_PROPERTY(float antennaGlow READ antennaGlow WRITE setAntennaGlow)
    Q_PROPERTY(float eyeOpenness READ eyeOpenness WRITE setEyeOpenness)
    Q_PROPERTY(float mouthAnim   READ mouthAnim   WRITE setMouthAnim)
    Q_PROPERTY(float thinkRot    READ thinkRot    WRITE setThinkRot)

public:
    explicit MascotWidget(QWidget *parent = nullptr);
    ~MascotWidget();

    // Accesseurs pour QPropertyAnimation
    float bobOffset()   const { return m_bobOffset; }
    float antennaGlow() const { return m_antennaGlow; }
    float eyeOpenness() const { return m_eyeOpenness; }
    float mouthAnim()   const { return m_mouthAnim; }
    float thinkRot()    const { return m_thinkRot; }

    void setBobOffset  (float v) { m_bobOffset   = v; update(); }
    void setAntennaGlow(float v) { m_antennaGlow = v; update(); }
    void setEyeOpenness(float v) { m_eyeOpenness = v; update(); }
    void setMouthAnim  (float v) { m_mouthAnim   = v; update(); }
    void setThinkRot   (float v) { m_thinkRot    = v; update(); }

    // Passer en mode "réflexion" (pensée) ou normal
    void setThinking(bool thinking);

protected:
    void paintEvent(QPaintEvent *) override;

private slots:
    void triggerBlink();          // déclenche un clignement d'yeux aléatoire

private:
    void setupAnimations();
    void drawGlowCircle(QPainter &p, QPointF center, float radius, QColor color, float alpha);
    void drawRobotHead (QPainter &p, float cx, float cy);
    void drawEyes      (QPainter &p, float cx, float cy);
    void drawMouth     (QPainter &p, float cx, float cy);
    void drawAntenna   (QPainter &p, float cx, float cy);
    void drawLeafDeco  (QPainter &p, float cx, float cy);
    void drawThinkDots (QPainter &p, float cx, float cy);

    // Animation values
    float m_bobOffset   = 0.0f;   // flottement vertical [-6..6]
    float m_antennaGlow = 0.5f;   // luminosité antenne [0..1]
    float m_eyeOpenness = 1.0f;   // ouverture yeux [0..1]
    float m_mouthAnim   = 0.0f;   // animation bouche [0..1]
    float m_thinkRot    = 0.0f;   // rotation cercle de pensée [0..360]

    bool  m_thinking    = false;

    // Animations
    QPropertyAnimation        *m_bobAnim;
    QPropertyAnimation        *m_glowAnim;
    QPropertyAnimation        *m_blinkAnim;
    QPropertyAnimation        *m_thinkAnim;
    QSequentialAnimationGroup *m_blinkSeq;
    QTimer                    *m_blinkScheduler;
};


// ╔══════════════════════════════════════════════════════════╗
// ║                   Chatbot Widget                         ║
// ╚══════════════════════════════════════════════════════════╝
class Chatbot : public QWidget
{
    Q_OBJECT

public:
    explicit Chatbot(QWidget *parent = nullptr);
    ~Chatbot();

    void addMessage(const QString &sender, const QString &message, bool isUser);
    void setApiKey(const QString &key) { m_apiKey = key; }

private slots:
    void onSendClicked();
    void handleApiResponse();

private:
    void setupUI();
    QString getDatabaseContext();
    void sendToLlama(const QString &userMessage);

    QVBoxLayout           *m_chatLayout;
    QScrollArea           *m_scrollArea;
    QWidget               *m_scrollContent;
    QLineEdit             *m_inputField;
    QPushButton           *m_sendButton;
    QNetworkAccessManager *m_networkManager;
    QString                m_apiKey;
    bool                   m_isWaiting;
    MascotWidget          *m_mascot;
};

#endif // CHATBOT_H
