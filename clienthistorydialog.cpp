#include "clienthistorydialog.h"
#include <QSqlQuery>
#include <QHeaderView>
#include <QFormLayout>
#include <QHBoxLayout>
ClientHistoryDialog::ClientHistoryDialog(int clientId, QWidget *parent)
    : QDialog(parent), m_clientId(clientId) {

    m_clientId = clientId;
    setWindowTitle("Tableau de bord Fidélité");
    resize(850, 650);

    // --- DESIGN INNOVANT (QSS) ---
    QString mainStyle = R"(
        QDialog {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #ffffff, stop:1 #f0f4f0);
            font-family: 'Segoe UI', Arial;
        }
        QLabel#TitleLabel {
            color: #1b5e20;
            font-size: 24px;
            font-weight: bold;
            margin-bottom: 10px;
        }
        QLabel#SectionTitle {
            color: #455a64;
            font-size: 14px;
            font-weight: bold;
            text-transform: uppercase;
            letter-spacing: 1px;
        }
        /* Style des Tableaux */
        QTableView {
            background-color: white;
            border: 1px solid #e0e0e0;
            border-radius: 12px;
            gridline-color: transparent;
            selection-background-color: #e8f5e9;
            selection-color: #2e7d32;
            outline: none;
        }
        QHeaderView::section {
            background-color: #f8f9fa;
            padding: 10px;
            border: none;
            border-bottom: 2px solid #2e7d32;
            color: #2e7d32;
            font-weight: bold;
        }
        /* Carte de Fidélité */
        QFrame#StatusCard {
            background-color: white;
            border-radius: 15px;
            border: 1px solid #cfd8dc;
        }
    )";
    this->setStyleSheet(mainStyle);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(25, 25, 25, 25);
    mainLayout->setSpacing(15);

    // Titre Principal
    QSqlQuery q;
    q.prepare("SELECT NOM_CLIENT FROM CLIENT WHERE ID_CLIENT = :id");
    q.bindValue(":id", m_clientId);
    q.exec(); q.next();

    QLabel *title = new QLabel("✨ Dashboard Fidélité : " + q.value(0).toString());
    title->setObjectName("TitleLabel");
    mainLayout->addWidget(title);

    // Section Produits
    QLabel *lblProd = new QLabel("📦 Historique des Achats");
    lblProd->setObjectName("SectionTitle");
    mainLayout->addWidget(lblProd);

    viewProduits = new QTableView(this);
    viewProduits->setShowGrid(false);
    viewProduits->setAlternatingRowColors(true);
    viewProduits->verticalHeader()->hide();
    mainLayout->addWidget(viewProduits);

    // Section Contrats
    QLabel *lblContrat = new QLabel("📄 Contrats & Engagements");
    lblContrat->setObjectName("SectionTitle");
    mainLayout->addWidget(lblContrat);

    viewContrats = new QTableView(this);
    viewContrats->setShowGrid(false);
    viewContrats->setAlternatingRowColors(true);
    viewContrats->verticalHeader()->hide();
    mainLayout->addWidget(viewContrats);

    // --- CARTE DE FIDÉLITÉ (Innovante) ---
    statusCard = new QFrame(this);
    statusCard->setObjectName("StatusCard");
    statusCard->setMinimumHeight(100);

    QHBoxLayout *cardLayout = new QHBoxLayout(statusCard);

    iconLabel = new QLabel(this); // Pour une icône cadeau ou alerte
    lblTotalPoints = new QLabel(this);
    lblTotalPoints->setWordWrap(true);

    cardLayout->addWidget(iconLabel);
    cardLayout->addWidget(lblTotalPoints, 1);

    mainLayout->addWidget(statusCard);

    loadData();
}

void ClientHistoryDialog::loadData() {
    // 1. Charger Produits Vendus
    QSqlQueryModel *modProd = new QSqlQueryModel();
    QSqlQuery qp;
    qp.prepare("SELECT TO_CHAR(ID_PRODUIT) AS ID_PRODUIT, TYPE_PRODUIT, POIDS_KG, DATE_DE_VENTE, PRIX_VENTE_ESTIME "
               "FROM PRODUIT WHERE ID_CLIENT = :id AND UPPER(STATUT) = 'VENDU'");
    qp.bindValue(":id", m_clientId);
    qp.exec();
    modProd->setQuery(qp);
    viewProduits->setModel(modProd);
    viewProduits->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    // 2. Charger Contrats
    QSqlQueryModel *modContrat = new QSqlQueryModel();
    QSqlQuery qc;
    qc.prepare("SELECT ID_CONTRAT, TYPE_EXCLUSIVITE, DATE_DEBUT, STATUT_CONTRAT "
               "FROM CONTRAT WHERE ID_CLIENT = :id");
    qc.bindValue(":id", m_clientId);
    qc.exec();
    modContrat->setQuery(qc);
    viewContrats->setModel(modContrat);
    viewContrats->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    // 3. Calculer les points en temps réel
    int ptsProd = modProd->rowCount() * 2;
    int ptsContrat = modContrat->rowCount() * 1;
    int total = ptsProd + ptsContrat;

    QString statusText;
    if (total >= 10) {
        // STYLE SUCCÈS (Vert)
        statusCard->setStyleSheet("QFrame#StatusCard { background-color: #e8f5e9; border: 2px solid #4caf50; }");
        statusText = QString("<p style='font-size:18px; color:#1b5e20;'><b>Félicitations !</b><br>"
                             "Vous avez cumulé <b>%1 points</b>. Une remise de 15% est prête ! 🎁</p>").arg(total);
    } else {
        // STYLE EN ATTENTE (Orange/Bleu)
        statusCard->setStyleSheet("QFrame#StatusCard { background-color: #fff3e0; border: 2px solid #ff9800; }");
        int restant = 10 - total;
        statusText = QString("<p style='font-size:16px; color:#e65100;'><b>Presque arrivé !</b><br>"
                             "Points : <b>%1</b>. Plus que <b>%2 points</b> pour débloquer votre cadeau. 🚀</p>")
                         .arg(total).arg(restant);
    }
    lblTotalPoints->setText(statusText);
}
