#include "equipementAI.h"

#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QFont>
#include <QRegularExpression>

// ═══════════════════════════════════════════════════════════════════════════════
//  Constructor
// ═══════════════════════════════════════════════════════════════════════════════
EquipementAIPanel::EquipementAIPanel(const QString   &apiKey,
                                     QPlainTextEdit  *taskInput,
                                     QPlainTextEdit  *outputEdit,
                                     QWidget         *container,
                                     QObject         *parent)
    : QObject(parent)
    , m_apiKey(apiKey)
    , m_taskInput(taskInput)
    , m_outputEdit(outputEdit)
    , m_container(container)
    , m_animTimer(new QTimer(this))
    , m_network(new QNetworkAccessManager(this))
{
    // ── Animation timer ───────────────────────────────────────────────────────
    m_animTimer->setInterval(500);
    connect(m_animTimer, &QTimer::timeout,
            this,        &EquipementAIPanel::onAnimationTimer);

    // ── Network reply handler ─────────────────────────────────────────────────
    connect(m_network, &QNetworkAccessManager::finished,
            this,      &EquipementAIPanel::onNetworkReply);

    // ── Build the robot label + Analyser button inside the container ──────────
    buildEmbeddedWidgets();

    m_taskInput->setPlaceholderText(
        "Décrivez la tâche que vous souhaitez accomplir…\n"
        "Ex: « Numériser des documents d'archive » ou « Collecter des déchets en zone humide »");

    // ── Prepare the output text area ──────────────────────────────────────────
    m_outputEdit->setReadOnly(true);
    m_outputEdit->setPlaceholderText(
        "Bonjour ! Décrivez votre tâche ci-dessus et cliquez sur Analyser.");

    // ── Populate the type combo from the DB ───────────────────────────────────


    // ── Wire the combo so state changes are reflected immediately ─────────────
    connect(m_taskInput, &QPlainTextEdit::textChanged, this, [this]() {
        const bool hasText = !m_taskInput->toPlainText().trimmed().isEmpty();
        m_analyzeBtn->setEnabled(hasText && m_state != State::Thinking);
    });

    // ── Start in idle (wave) state ────────────────────────────────────────────
    setRobotImage("wave.png");
}

// ═══════════════════════════════════════════════════════════════════════════════
//  buildEmbeddedWidgets
// ═══════════════════════════════════════════════════════════════════════════════
void EquipementAIPanel::buildEmbeddedWidgets()
{
    // Centred horizontally: x = (341 - 140) / 2 = 100
    m_robotLabel = new QLabel(m_container);
    m_robotLabel->setGeometry(100, 78, ROBOT_W, ROBOT_H);
    m_robotLabel->setAlignment(Qt::AlignCenter);
    m_robotLabel->setScaledContents(false);
    m_robotLabel->setStyleSheet("border: none; background: transparent;");
    m_robotLabel->show();

    // Centred: x = (341 - 141) / 2 = 100, just below the robot (y=225)
    m_analyzeBtn = new QPushButton("⚡  Analyser", m_container);
    m_analyzeBtn->setGeometry(100, 225, 141, 34);
    m_analyzeBtn->setEnabled(false);
    m_analyzeBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #1B4332; color: white;"
        "  border-radius: 6px; font-weight: bold; font-size: 12px;"
        "}"
        "QPushButton:hover    { background-color: #2E7D52; }"
        "QPushButton:pressed  { background-color: #145228; }"
        "QPushButton:disabled { background-color: #BDBDBD; color: #777; }");
    m_analyzeBtn->show();

    connect(m_analyzeBtn, &QPushButton::clicked,
            this,         &EquipementAIPanel::onAnalyzeClicked);
}

// ═══════════════════════════════════════════════════════════════════════════════
//  loadEquipmentTypes  —  populate combo from DB
// ═══════════════════════════════════════════════════════════════════════════════


// ═══════════════════════════════════════════════════════════════════════════════
//  Slot: type combo changed
// ═══════════════════════════════════════════════════════════════════════════════

// ═══════════════════════════════════════════════════════════════════════════════
//  Slot: Analyser button clicked
// ═══════════════════════════════════════════════════════════════════════════════
void EquipementAIPanel::onAnalyzeClicked()
{
    const QString task = m_taskInput->toPlainText().trimmed();
    if (task.isEmpty()) return;

    m_state = State::Thinking;
    m_analyzeBtn->setEnabled(false);
    m_taskInput->setEnabled(false);
    m_outputEdit->clear();
    m_outputEdit->setPlaceholderText("Analyse en cours, veuillez patienter…");
    startThinkingAnimation();

    callOpenAI(buildPrompt(task));
}

// ═══════════════════════════════════════════════════════════════════════════════
//  fetchEquipmentData  —  query DB and build a Markdown table for the prompt
// ═══════════════════════════════════════════════════════════════════════════════
QString EquipementAIPanel::fetchEquipmentData()
{
    QSqlQuery q;
    if (!q.exec(
            "SELECT EQ.EQUIPMENT_ID, "
            "       EQ.EQUIPMENT_TYPE, "
            "       EQ.FABRICANT, EQ.STATUT, "
            "       EQ.DATE_DER_MAINT, EQ.DATE_SUIV_MAINT, "
            "       EQ.NOTES "
            "FROM   EQUIPMENT EQ "
            "ORDER BY EQ.EQUIPMENT_TYPE, EQ.EQUIPMENT_ID")) {
        return QString("Erreur DB : %1").arg(q.lastError().text());
    }

    if (!q.next())
        return "Aucun équipement trouvé dans la base de données.";

    QString table;
    table += "| ID | Type | Fabricant | Statut | Dern. Maint. | Proch. Maint. | Notes |\n";
    table += "|----|------|-----------|--------|--------------|---------------|-------|\n";

    do {
        const QString id     = q.value(0).toString();
        const QString type   = q.value(1).toString().trimmed();
        const QString fab    = q.value(2).toString().trimmed();
        const QString statut = q.value(3).toString().trimmed();
        const QString lastM  = q.value(4).toDateTime().toString("dd/MM/yyyy");
        const QString nextM  = q.value(5).toDateTime().toString("dd/MM/yyyy");
        QString notes        = q.value(6).toString().simplified();
        if (notes.length() > 200) notes = notes.left(197) + "…";

        table += QString("| %1 | %2 | %3 | %4 | %5 | %6 | %7 |\n")
                     .arg(id,
                          type.isEmpty()   ? "—" : type,
                          fab.isEmpty()    ? "—" : fab,
                          statut.isEmpty() ? "—" : statut,
                          lastM.isEmpty()  ? "—" : lastM,
                          nextM.isEmpty()  ? "—" : nextM,
                          notes.isEmpty()  ? "—" : notes);
    } while (q.next());

    return table;
}

// ═══════════════════════════════════════════════════════════════════════════════
//  buildPrompt  —  assemble the full prompt text
// ═══════════════════════════════════════════════════════════════════════════════
QString EquipementAIPanel::buildPrompt(const QString &task)
{
    const QString data = fetchEquipmentData();

    return QString(
               "You are an expert in industrial equipment management for a waste "
               "collection and recycling enterprise.\n\n"

               "The user needs to accomplish the following task:\n"
               "« %1 »\n\n"

               "Here is the complete equipment inventory from the database:\n\n"
               "%2\n\n"

               "Your mission (respond in French):\n"
               "1. **Type recommandé** : Identify the most suitable equipment TYPE "
               "for this task and explain why in 2–3 sentences.\n"
               "2. **Meilleur(s) équipement(s)** : From the inventory above, select "
               "the best available unit(s) by ID. Justify your choice based on "
               "statut, maintenance history, fabricant reliability, and notes.\n"
               "3. **Résumé** : One short line.\n\n"
               "Be precise, structured, and professional and most importantly talk like a human, not an apparent bot. Maximum 8 lines total."
               ).arg(task, data);
}

// ═══════════════════════════════════════════════════════════════════════════════
//  callOpenAI  —  HTTP POST to the Gemini generateContent endpoint
// ═══════════════════════════════════════════════════════════════════════════════
void EquipementAIPanel::callOpenAI(const QString &prompt)
{
    // 1. We use gemini-1.5-flash-latest to satisfy Google's servers
    QString urlStr = "https://generativelanguage.googleapis.com/v1/models/gemini-2.5-flash:generateContent?key=" + m_apiKey.trimmed();

    // 2. Debug print to the console so we can PROVE Qt is using our new code
    qDebug() << "--- DEBUG AI ---";
    qDebug() << "Model URL being used:" << urlStr.left(85) << "...[KEY HIDDEN]";

    // 3. Setup the request
    QNetworkRequest request((QUrl(urlStr)));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    // ── Gemini JSON body ──────────────────────────────────────────────────────
    QString fullPrompt =
        "You are an expert industrial equipment management analyst "
        "with deep knowledge of maintenance planning and NLP-based "
        "text analysis. Always respond in French.\n\n" + prompt;

    QJsonObject part;
    part["text"] = fullPrompt;

    QJsonObject content;
    content["parts"] = QJsonArray{ part };

    QJsonObject generationConfig;
    generationConfig["maxOutputTokens"] = 10000;
    generationConfig["temperature"]     = 0.4;

    QJsonObject body;
    body["contents"]         = QJsonArray{ content };
    body["generationConfig"] = generationConfig;

    m_network->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
}

// ═══════════════════════════════════════════════════════════════════════════════
//  Slot: network reply received
// ═══════════════════════════════════════════════════════════════════════════════
void EquipementAIPanel::onNetworkReply(QNetworkReply *reply)
{
    // Read body BEFORE deleteLater() — Gemini returns JSON error details
    // (bad key, quota exceeded, etc.) even for HTTP 4xx responses.
    const QByteArray raw       = reply->readAll();
    const int        httpStatus = reply->attribute(
                                      QNetworkRequest::HttpStatusCodeAttribute).toInt();

    reply->deleteLater();

    stopThinkingAnimation();
    m_taskInput->setEnabled(true);
    m_analyzeBtn->setEnabled(true);
    m_outputEdit->setPlaceholderText(
        "Bonjour ! Décrivez votre tâche ci-dessus et cliquez sur Analyser.");

    // Try to parse body as JSON (works for both success and Gemini error bodies)
    QJsonParseError parseErr;
    QJsonDocument   doc        = QJsonDocument::fromJson(raw, &parseErr);
    const bool      bodyIsJson = (parseErr.error == QJsonParseError::NoError);

    // ── Network / transport-level failure (no HTTP response at all) ───────────
    if (reply->error() != QNetworkReply::NoError && httpStatus == 0) {
        m_state = State::Done;
        m_outputEdit->setPlainText(
            QString("⚠️  Erreur réseau : %1\n\n"
                    "Vérifiez votre connexion internet.\n"
                    "Si le problème persiste, SSL est peut-être absent :\n"
                    "copiez libssl-1_1-x64.dll et libcrypto-1_1-x64.dll dans le "
                    "dossier de votre exécutable.")
            .arg(reply->errorString()));
        setRobotImage("wave.png");
        return;
    }

    // ── HTTP-level error (4xx / 5xx) — read Gemini error body ────────────────
    if (reply->error() != QNetworkReply::NoError) {
        m_state = State::Done;
        QString detail;

        if (bodyIsJson && doc.object().contains("error")) {
            // Gemini error envelope: { "error": { "code": 400, "message": "...", "status": "..." } }
            const QJsonObject err = doc.object()["error"].toObject();
            const QString msg    = err["message"].toString();
            const QString status = err["status"].toString();
            const int     code   = err["code"].toInt();
            detail = QString("Status : %1\nCode   : %2\nDétail : %3")
                         .arg(status.isEmpty() ? "—" : status)
                         .arg(code)
                         .arg(msg.isEmpty() ? "—" : msg);
        } else {
            detail = QString::fromUtf8(raw).trimmed();
            if (detail.isEmpty()) detail = reply->errorString();
        }

        const bool keyError = (httpStatus == 400 || httpStatus == 401 ||
                               httpStatus == 403 ||
                               detail.contains("API_KEY", Qt::CaseInsensitive) ||
                               detail.contains("invalid", Qt::CaseInsensitive) ||
                               detail.contains("API key", Qt::CaseInsensitive));

        QString msg = QString("⚠️  Erreur HTTP %1\n\n%2").arg(httpStatus).arg(detail);
        if (keyError)
            msg += "\n\n🔑 Votre clé API Gemini semble invalide.\n"
                   "Générez-en une nouvelle sur aistudio.google.com "
                   "et mettez-la à jour dans mainwindow.cpp.";

        m_outputEdit->setPlainText(msg);
        setRobotImage("wave.png");
        return;
    }

    // ── Parse success body ────────────────────────────────────────────────────
    if (!bodyIsJson) {
        m_state = State::Done;
        m_outputEdit->setPlainText(
            QString("⚠️  Réponse JSON invalide : %1\n\nBrut :\n%2")
            .arg(parseErr.errorString(), QString::fromUtf8(raw)));
        setRobotImage("wave.png");
        return;
    }

    // API-level error inside a 200 OK
    if (doc.object().contains("error")) {
        m_state = State::Done;
        const QString apiErr =
            doc.object()["error"].toObject()["message"].toString();
        m_outputEdit->setPlainText(
            QString("⚠️  Erreur API Gemini :\n%1").arg(apiErr));
        setRobotImage("wave.png");
        return;
    }

    // ── Extract Gemini response ───────────────────────────────────────────────
    // Gemini path: candidates[0] → content → parts[0] → text
    const QJsonArray candidates = doc.object()["candidates"].toArray();
    if (candidates.isEmpty()) {
        m_state = State::Done;
        m_outputEdit->setPlainText(
            "⚠️  Aucune réponse reçue de l'API (tableau candidates vide).");
        setRobotImage("wave.png");
        return;
    }

    const QString result =
        candidates[0].toObject()["content"].toObject()
                     ["parts"].toArray()[0].toObject()
                     ["text"].toString().trimmed();

    if (result.isEmpty()) {
        m_state = State::Done;
        m_outputEdit->setPlainText("⚠️  L'IA a retourné une réponse vide.");
        setRobotImage("wave.png");
        return;
    }

    // ── Strip Markdown (QPlainTextEdit is plain-text only) ───────────────────
    QString cleaned = result;
    // Remove headers: "### Title" → "Title"
    cleaned.replace(QRegularExpression("^#{1,6}\\s*",
                        QRegularExpression::MultilineOption), "");
    // Replace horizontal rules with a visual divider
    cleaned.replace(QRegularExpression("^-{3,}\\s*$",
                        QRegularExpression::MultilineOption),
                    "────────────────────────────");
    // Remove bold/italic markers keeping inner text: **text** → text
    cleaned.replace(QRegularExpression("\\*{1,3}([^*\\n]+)\\*{1,3}"), "\\1");
    // Remove inline code backticks: `code` → code
    cleaned.replace(QRegularExpression("`([^`]+)`"), "\\1");
    // Collapse 3+ blank lines into 2
    cleaned.replace(QRegularExpression("\\n{3,}"), "\n\n");

    // ── Success ───────────────────────────────────────────────────────────────
    m_state = State::Done;
    m_outputEdit->setPlainText(cleaned.trimmed());
    setRobotImage("idea.png");
}

// ═══════════════════════════════════════════════════════════════════════════════
//  Robot image helpers
// ═══════════════════════════════════════════════════════════════════════════════
void EquipementAIPanel::setRobotImage(const QString &resourceName)
{
    const QStringList candidates = {
        ":/"           + resourceName,
        ":/images/"    + resourceName,
        ":/resources/" + resourceName,
        ":/assets/"    + resourceName,
        resourceName
    };

    QPixmap pix;
    for (const QString &path : candidates) {
        pix = QPixmap(path);
        if (!pix.isNull()) {
            qDebug() << "[AI] image loaded from:" << path;
            break;
        }
    }

    if (!pix.isNull()) {
        m_robotLabel->setText(QString());
        m_robotLabel->setStyleSheet("border: none; background: transparent;");
        m_robotLabel->setPixmap(
            pix.scaled(ROBOT_W, ROBOT_H, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        qDebug() << "[AI] image NOT found for" << resourceName
                 << "-- tried:" << candidates;
        m_robotLabel->setPixmap(QPixmap());
        m_robotLabel->setStyleSheet(
            "font-size: 64px; border: none; background: transparent;");
        m_robotLabel->setText(
            resourceName == "wave.png" ? "🤖" :
            resourceName == "idea.png" ? "💡" : "🔄");
    }
}

void EquipementAIPanel::startThinkingAnimation()
{
    m_animPhase = false;
    setRobotImage("think1.png");
    m_animTimer->start();
}

void EquipementAIPanel::stopThinkingAnimation()
{
    m_animTimer->stop();
}

void EquipementAIPanel::onAnimationTimer()
{
    m_animPhase = !m_animPhase;
    setRobotImage(m_animPhase ? "think2.png" : "think1.png");
}
