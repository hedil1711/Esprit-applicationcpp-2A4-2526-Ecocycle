#include "contratgenerator.h"
#include <QTextDocument>
#include <QPrinter>
#include <QPageLayout>
#include <QApplication>
#include <QDesktopServices>
#include <QUrl>
#include <QFile>
#include <QDateTime>
#include <QDebug>

// Charge une image depuis les ressources Qt et la retourne en base64 data URI
static QString imageToBase64(const QString &resourcePath)
{
    QFile f(resourcePath);
    if (!f.open(QIODevice::ReadOnly)) return QString();
    QByteArray data = f.readAll();
    QString ext = resourcePath.split('.').last().toLower();
    return QString("data:image/%1;base64,%2").arg(ext, QString(data.toBase64()));
}

ContratGenerator::ContratGenerator()
{
}

// â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•
// GÃ‰NÃ‰RATION HTML PRINCIPALE
// â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•
QString ContratGenerator::generateContractHTML(const ContratData &data, bool forEmail)
{
    QString html = R"(
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <style>
        * {
            margin: 0;
            padding: 0;
        }
        body {
            font-family: 'Segoe UI', 'Arial', sans-serif;
            line-height: 1.6;
            color: #333;
            background-color: #ffffff;
            padding: 10px;
        }
        .container {
            width: 100%;
            margin: 0;
            background-color: #ffffff;
            padding: 10px;
        }
        .header {
            text-align: center;
            margin-top: 40px;
            margin-bottom: 40px;
            border-bottom: 3px solid #1b5e20;
            padding-bottom: 20px;
        }
        .logo {
            font-size: 28px;
            font-weight: bold;
            color: #1b5e20;
            margin-bottom: 10px;
        }
        .document-title {
            font-size: 24px;
            font-weight: bold;
            color: #1b5e20;
            margin: 20px 0;
            text-transform: uppercase;
        }
        .document-subtitle {
            font-size: 14px;
            color: #666;
            font-style: italic;
        }
        .parties-section {
            margin: 30px 0;
            padding: 20px;
            background-color: #f9f9f9;
            border-left: 4px solid #1b5e20;
        }
        .party {
            margin: 15px 0;
        }
        .party-label {
            font-weight: bold;
            color: #1b5e20;
            margin-bottom: 5px;
        }
        .article {
            margin: 25px 0;
            padding: 15px;
            border-left: 3px solid #2d7c4d;
        }
        .article-title {
            font-weight: bold;
            font-size: 16px;
            color: #1b5e20;
            margin-bottom: 10px;
        }
        .article-content {
            margin-left: 20px;
            line-height: 1.8;
            color: #555;
        }
        .signature-section {
            margin-top: 50px;
            padding-top: 30px;
            border-top: 2px solid #1b5e20;
        }
        .signature-lines {
            display: flex;
            justify-content: space-between;
            margin-top: 30px;
        }
        .signature-box {
            text-align: center;
            width: 45%;
        }
        .signature-line {
            border-top: 1px solid #333;
            margin-top: 70px;
            margin-bottom: 5px;
        }
        .signature-name {
            font-weight: bold;
            font-size: 14px;
        }
        .footer {
            text-align: center;
            margin-top: 40px;
            font-size: 12px;
            color: #999;
            border-top: 1px solid #ddd;
            padding-top: 20px;
        }
        .highlight {
            background-color: #e8f5e9;
            padding: 10px;
            border-radius: 4px;
            margin: 10px 0;
        }
        table {
            width: 100%;
            margin: 15px 0;
            border-collapse: collapse;
        }
        th, td {
            padding: 10px;
            border: 1px solid #ddd;
            text-align: left;
        }
        th {
            background-color: #1b5e20;
            color: white;
        }
    </style>
</head>
<body>
    <div class="container">
        <!-- EN-TETE -->
        <div class="header">
            <div style="text-align: center; margin-bottom: 5px;">
                <img src=")";
    if (forEmail) {
        html += "cid:logo";
        html += R"(" alt="Ecocycle Logo" style="height:130px;">
            </div>)";
    } else {
        html += imageToBase64(":/new/prefix1/images/lougo.png");
        html += R"(" alt="Ecocycle Logo" style="height:100px; margin-bottom: -15px;">
            </div>)";
    }
    html += R"(
            <p style="text-align: center; color: #666; font-size: 12px;">Gestion &Eacute;cologique - Durabilit&eacute; &amp; Responsabilit&eacute;</p>
        </div>

        <!-- TITRE DU DOCUMENT -->
        <div style="text-align: center;">
            <div class="document-title">CONTRAT D'EXCLUSIVIT&Eacute;</div>
            <div class="document-subtitle">)";
    
    html += "Version: <strong>" + data.type_exclusivite + "</strong> - ";
    html += "Gamme: <strong>" + data.gamme + "</strong>";
    
    html += R"(</div>
            <p style="margin-top: 10px; color: #999; font-size: 12px;">G&eacute;n&eacute;r&eacute; le: )";
    html += QDate::currentDate().toString("dd/MM/yyyy");
    html += " - Contrat ID: " + QString::number(data.id_contrat);
    html += R"(</p>
        </div>

        <!-- PARTIES CONTRACTANTES -->
        <table width="100%" style="border: none; page-break-inside: avoid;"><tr><td style="border: none; padding: 0;">
        <div class="parties-section">
            <div class="document-title" style="font-size: 18px; margin: 0 0 15px 0;">PARTIES CONTRACTANTES</div>
            
            <div class="party">
                <div class="party-label">&#10148; CLIENT</div>
                <div style="margin-left: 20px;">
                    <p><strong>)";
    html += data.nom_client;
    html += "</strong></p>";
    html += "<p>Adresse: " + (data.adresse_client.isEmpty() ? "N/A" : data.adresse_client) + "</p>";
    html += "<p>T\u00e9l\u00e9phone: " + (data.tel_client.isEmpty() ? "N/A" : data.tel_client) + "</p>";
    if (!data.email_client.isEmpty()) {
        html += "<p>Email: " + data.email_client + "</p>";
    }
    
    html += R"(                </div>
            </div>

            <div class="party">
                <div class="party-label">&#10148; PRESTATAIRE</div>
                <div style="margin-left: 20px;">
                    <p><strong>Ecocycle</strong></p>
                    <p>Entreprise sp&eacute;cialis&eacute;e en gestion &eacute;cologique et recyclage</p>
                    <p>Adresse: Tunis, Tunisie</p>
                    <p>T&eacute;l: +216 71 XXX XXX</p>
                </div>
            </div>
        </div>
        </td></tr></table>

        <!-- ARTICLES DU CONTRAT -->
        <div style="margin-top: 40px;">
)";

    // Ajouter les articles selon le type de contrat
    html += generateArticlesForContractType(data);

    html += R"(
        </div>

        <!-- SECTION SIGNATURES -->
        <table width="100%" style="border: none; margin-top: 40px; page-break-inside: avoid;">
            <tr><td style="border: none; padding: 0;">
                <div class="signature-section" style="border-top: 2px solid #1b5e20; padding-top: 20px;">
                    <p style="font-weight: bold; margin-bottom: 20px;">SIGNATURES</p>
                    <p style="font-size: 12px; color: #666; margin-bottom: 30px;">
                        Les parties contractantes reconnaissent avoir lu et accept&eacute; les termes et conditions du pr&eacute;sent contrat.
                    </p>
                    
                    <table width="100%" class="sig-table" style="border: none; margin-top: 10px;">
                        <tr>
                            <td width="50%" align="center" valign="top" style="border: none; text-align: center;">
                                <span style="font-size:12px; color:#999;">Signature du Client</span><br>
                                <b>)";
    html += data.nom_client;
    html += R"(</b><br><br><br>
                                <hr style="border:1px solid #333; width:60%; margin: 0 auto;">
                            </td>
                            <td width="50%" align="center" valign="top" style="border: none; text-align: center;">
                                <span style="font-size:12px; color:#999;">Repr&eacute;sentant L&eacute;gal</span><br>
                                <b>Ecocycle</b><br>
                                <img src=")";
    if (forEmail) {
        html += "cid:signature";
        html += R"(" alt="Signature" style="height:180px; margin-top: 5px;"><br>)";
    } else {
        html += imageToBase64(":/new/prefix1/images/signa.png");
        html += R"(" alt="Signature" style="height:90px; margin-top: 5px;"><br>)";
    }
    
    html += R"(
                                <hr style="border:1px solid #333; width:60%; margin: 0 auto;">
                            </td>
                        </tr>
                    </table>
                </div>
            </td></tr>
        </table>

        <!-- FOOTER -->
        <div class="footer">
            <p>Ce contrat d'exclusivit&eacute; est &eacute;tabli en deux exemplaires originaux, conform&eacute;ment &agrave; la l&eacute;gislation tunisienne.</p>
            <p style="margin-top: 10px; color: #ccc;">
                &copy; 2026 Ecocycle - Tous droits r&eacute;serv&eacute;s | Document g&eacute;n&eacute;r&eacute; automatiquement
            </p>
        </div>
    </div>
</body>
</html>
)";

    return html;
}

// =============================================================================
// GENERATION DES ARTICLES SELON LE TYPE
// =============================================================================
QString ContratGenerator::generateArticlesForContractType(const ContratData &data)
{
    QString articles;
    
    int duree = calculateDuration(data.date_debut, data.date_fin);
    
    // ARTICLE 1: OBJET DU CONTRAT
    articles += R"(
        <div class="article">
            <div class="article-title">Article 1 : OBJET DU CONTRAT</div>
            <div class="article-content">
                <p>)";
    
    if (data.type_exclusivite == "Totale") {
        articles += "Le CLIENT conf&egrave;re au PRESTATAIRE une exclusivit&eacute; <strong>TOTALE</strong> pour la distribution, la revente "
                   "et la commercialisation des produits EcoCycleApp de la gamme " + data.gamme + " sur son territoire. "
                   "Le CLIENT s'engage &agrave; ne pas proposer de produits similaires ou concurrents durant la p&eacute;riode du contrat.";
    } else {
        QString typeExCaps = data.type_exclusivite.toUpper();
        articles += "Le CLIENT conf&egrave;re au PRESTATAIRE une exclusivit&eacute; <strong>" + typeExCaps + "</strong> pour la distribution et la "
                   "commercialisation des produits EcoCycleApp de la gamme " + data.gamme + ". Cette exclusivit&eacute; ne s'applique "
                   "que aux cat&eacute;gories de produits mentionn&eacute;es ci-apr&egrave;s : " + data.produits_concernes + ".";
    }
    
    articles += R"(</p>
            </div>
        </div>
)";

    // ARTICLE 2: DUREE DU CONTRAT
    articles += R"(
        <div class="article">
            <div class="article-title">Article 2 : DUR&Eacute;E ET P&Eacute;RIODE DE VALIDIT&Eacute;</div>
            <div class="article-content">
                <p>Le pr&eacute;sent contrat est &eacute;tabli pour une dur&eacute;e de <strong>)";
    articles += QString::number(duree) + " mois</strong>, &agrave; compter du <strong>" + formatDate(data.date_debut) 
              + "</strong> jusqu'au <strong>" + formatDate(data.date_fin) + "</strong>.</p>";
    
    articles += R"(
                <p style="margin-top: 10px;">&Agrave; l'expiration de ce d&eacute;lai, le contrat sera automatiquement r&eacute;sili&eacute; sauf accord 
                express des deux parties pour son renouvellement.</p>
            </div>
        </div>
)";

    // ARTICLE 3: PRODUITS ET GAMMES
    articles += R"(
        <div class="article">
            <div class="article-title">Article 3 : PRODUITS ET GAMMES CONCERN&Eacute;S</div>
            <div class="article-content">
                <div class="highlight">
                    <p><strong>Gamme :</strong> )";
    articles += data.gamme + "</p>";
    articles += "<p><strong>Produits concern&eacute;s :</strong> " + data.produits_concernes + "</p>";
    articles += R"(
                </div>
                <p style="margin-top: 10px;">Le PRESTATAIRE s'engage &agrave; maintenir un stock minimum suffisant pour satisfaire 
                la demande du march&eacute; et assurer une distribution efficace des produits &eacute;num&eacute;r&eacute;s ci-dessus.</p>
            </div>
        </div>
)";

    // ARTICLES COMMERCIAUX
    articles += generateCommercialArticles(data);
    
    // ARTICLES D'EXCLUSIVITE
    articles += generateExclusivityArticles(data);
    
    // ARTICLES GENERAUX
    articles += generateGeneralArticles(data);

    return articles;
}

// =============================================================================
// ARTICLES COMMERCIAUX
// =============================================================================
QString ContratGenerator::generateCommercialArticles(const ContratData &data)
{
    QString articles;

    // ARTICLE 4: CONDITIONS COMMERCIALES
    articles += R"(
        <div class="article">
            <div class="article-title">Article 4 : CONDITIONS COMMERCIALES ET PRIX</div>
            <div class="article-content">
                <table>
                    <tr>
                        <th>&Eacute;l&eacute;ment</th>
                        <th>Valeur</th>
                    </tr>
                    <tr>
                        <td>Objectif d'achat annuel</td>
                        <td><strong>)";
    articles += QString::number(data.objectif_achat_annuel, 'f', 2) + " TND</strong></td>";
    articles += R"(
                    </tr>
                    <tr>
                        <td>Taux de remise accord&eacute;</td>
                        <td><strong>)";
    articles += QString::number(data.taux_remise_accorde, 'f', 2) + "%</strong></td>";
    articles += R"(
                    </tr>
                    <tr>
                        <td>Statut du contrat</td>
                        <td><strong>)";
    articles += data.statut_contrat + "</strong></td>";
    articles += R"(
                    </tr>
                </table>
                
                <p style="margin-top: 15px;">
                    <strong>Modalit&eacute;s de paiement :</strong> Le client s'engage &agrave; respecter un d&eacute;lai de paiement de 30 jours 
                    &agrave; compter de la livraison des produits, sauf accord pr&eacute;alable du PRESTATAIRE pour d'autres modalit&eacute;s.
                </p>
            </div>
        </div>
)";

    // ARTICLE 5: FACTURATION ET PAIEMENT
    articles += R"(
        <div class="article">
            <div class="article-title">Article 5 : FACTURATION ET CONDITIONS DE PAIEMENT</div>
            <div class="article-content">
                <ul style="margin-left: 30px; margin-top: 10px;">
                    <li>Les factures seront &eacute;tablies mensuellement ou selon les modalit&eacute;s convenues.</li>
                    <li>Un d&eacute;lai de paiement de <strong>30 jours nets</strong> est accord&eacute; &agrave; compter de la date de facturation.</li>
                    <li>Les retards de paiement entra&icirc;neront des p&eacute;nalit&eacute;s selon la loi tunisienne en vigueur.</li>
                    <li>Les factures impay&eacute;es apr&egrave;s 60 jours donneront lieu &agrave; des actions en recouvrement.</li>
                </ul>
            </div>
        </div>
)";

    return articles;
}

// =============================================================================
// ARTICLES D'EXCLUSIVITE
// =============================================================================
QString ContratGenerator::generateExclusivityArticles(const ContratData &data)
{
    QString articles;

    articles += R"(
        <div class="article">
            <div class="article-title">Article 6 : CONDITIONS D'EXCLUSIVIT&Eacute;</div>
            <div class="article-content">
)";

    if (data.type_exclusivite == "Totale") {
        articles += R"(
                <p><strong>EXCLUSIVIT&Eacute; TOTALE :</strong></p>
                <ul style="margin-left: 30px; margin-top: 10px;">
                    <li>Le CLIENT devient le distributeur exclusif et unique pour la gamme sp&eacute;cifi&eacute;e.</li>
                    <li>Le CLIENT s'interdit formellement de proposer des produits concurrents ou similaires sans l'accord &eacute;crit pr&eacute;alable du PRESTATAIRE.</li>
                    <li>Le CLIENT accepte que le territoire du contrat soit r&eacute;serv&eacute; exclusivement &agrave; sa distribution.</li>
                    <li>Toute violation de cette clause entrainera l'application de p&eacute;nalit&eacute;s et la possible r&eacute;siliation du contrat.</li>
                </ul>
)";
    } else {
        articles += R"(
                <p><strong>EXCLUSIVIT&Eacute; PARTIELLE :</strong></p>
                <ul style="margin-left: 30px; margin-top: 10px;">
                    <li>L'exclusivit&eacute; s'applique uniquement aux cat&eacute;gories de produits mentionn&eacute;es &agrave; l'Article 3.</li>
                    <li>Le CLIENT peut commercialiser des produits compl&eacute;mentaires ou non-concurrents.</li>
                    <li>Le PRESTATAIRE conserve le droit de distribuer d'autres produits EcoCycleApp via d'autres canaux.</li>
                    <li>Cette exclusivit&eacute; ne s'applique pas &agrave; la vente directe du PRESTATAIRE.</li>
                </ul>
)";
    }

    articles += R"(
            </div>
        </div>

        <div class="article">
            <div class="article-title">Article 7 : OBLIGATIONS DU CLIENT</div>
            <div class="article-content">
                <p>Le CLIENT s'engage &agrave; :</p>
                <ul style="margin-left: 30px; margin-top: 10px;">
                    <li>Maintenir un niveau de ventes conforme aux objectifs d'achat annuel d&eacute;finis &agrave; l'Article 4.</li>
                    <li>Assurer une bonne pr&eacute;sentation et promotion des produits EcoCycleApp.</li>
                    <li>Fournir des rapports mensuels sur les ventes et la distribution.</li>
                    <li>Respecter les normes de qualit&eacute; et les standards EcoCycleApp.</li>
                    <li>Prot&eacute;ger la marque et l'image de EcoCycleApp sur son territoire.</li>
                </ul>
            </div>
        </div>

        <div class="article">
            <div class="article-title">Article 8 : OBLIGATIONS DU PRESTATAIRE (ECOCYCLEAPP)</div>
            <div class="article-content">
                <p>Le PRESTATAIRE s'engage &agrave; :</p>
                <ul style="margin-left: 30px; margin-top: 10px;">
                    <li>Fournir les produits dans les d&eacute;lais convenus.</li>
                    <li>Assurer la qualit&eacute; et la conformit&eacute; des produits livr&eacute;s.</li>
                    <li>Fournir un support marketing et commercial au CLIENT.</li>
                    <li>Accorder la remise commerciale d&eacute;finie &agrave; l'Article 4.</li>
                    <li>Garantir l'exclusivit&eacute; convenue dans le domaine territorial d&eacute;fini.</li>
                </ul>
            </div>
        </div>
)";

    return articles;
}

// â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•
// ARTICLES GÃ‰NÃ‰RAUX
// â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•
QString ContratGenerator::generateGeneralArticles(const ContratData &data)
{
    QString articles;

    articles += R"(
        <div class="article">
            <div class="article-title">Article 9 : R&Eacute;SILIATION ET R&Eacute;SILIATION ANTICIP&Eacute;E</div>
            <div class="article-content">
                <p><strong>R&eacute;siliation par d&eacute;faut :</strong></p>
                <ul style="margin-left: 30px; margin-top: 10px;">
                    <li>Non-respect des objectifs de vente pendant 3 mois cons&eacute;cutifs.</li>
                    <li>Non-paiement des factures apr&egrave;s 60 jours de retard.</li>
                    <li>Violation des conditions d'exclusivit&eacute;.</li>
                    <li>Insolvabilit&eacute; ou faillite du CLIENT.</li>
                </ul>
                <p style="margin-top: 15px;"><strong>Pr&eacute;avis de r&eacute;siliation :</strong> Un pr&eacute;avis &eacute;crit de 30 jours est n&eacute;cessaire.</p>
            </div>
        </div>

        <div class="article">
            <div class="article-title">Article 10 : CONFIDENTIALIT&Eacute; ET DONN&Eacute;ES</div>
            <div class="article-content">
                <p>Les deux parties s'engagent &agrave; :</p>
                <ul style="margin-left: 30px; margin-top: 10px;">
                    <li>Traiter toutes les informations commerciales de mani&egrave;re confidentielle.</li>
                    <li>Ne pas divulguer les prix, remises ou conditions sans autorisation.</li>
                    <li>Se conformer &agrave; la loi tunisienne sur la protection des donn&eacute;es.</li>
                </ul>
            </div>
        </div>

        <div class="article">
            <div class="article-title">Article 11 : CLAUSES P&Eacute;NALES</div>
            <div class="article-content">
                <div class="highlight">
                    <p>)";
    
    if (data.clause_penale.isEmpty()) {
        articles += "Les p&eacute;nalit&eacute;s applicables en cas de manquement seront d&eacute;finies selon les usages commerciaux tunisiens.";
    } else {
        articles += data.clause_penale;
    }
    
    articles += R"(</p>
                </div>
            </div>
        </div>

        <div class="article">
            <div class="article-title">Article 12 : JURIDICTION ET L&Eacute;GISLATION</div>
            <div class="article-content">
                <p>Le pr&eacute;sent contrat est soumis &agrave; la l&eacute;gislation tunisienne. Tout litige d&eacute;coulant de ce contrat sera de la 
                comp&eacute;tence exclusive des tribunaux comp&eacute;tents de Tunis.</p>
            </div>
        </div>

        <div class="article">
            <div class="article-title">Article 13 : MODIFICATIONS ET ADDENDUMS</div>
            <div class="article-content">
                <p>Toute modification des termes du pr&eacute;sent contrat devra faire l'objet d'un addendum &eacute;crit sign&eacute; par les 
                deux parties contractantes.</p>
            </div>
        </div>
)";

    return articles;
}

// â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•
// EXPORT PDF
// â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•
bool ContratGenerator::exportToPDF(const ContratData &data, const QString &filePath)
{
    QString html = generateContractHTML(data);

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(filePath);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);

    QTextDocument document;
    // Use Point units (1/72 inch): A4 = ~595Ã—842 pt â€” avoids microscopic text
    document.setPageSize(printer.pageRect(QPrinter::Point).size());
    document.setHtml(html);
    document.print(&printer);

    qDebug() << "PDF exportÃ©:" << filePath;
    return true;
}


// â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•
// UTILITAIRES
// â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•â•
QString ContratGenerator::formatDate(const QDate &date)
{
    QStringList months = {"", "janvier", "f\u00e9vrier", "mars", "avril", "mai", "juin",
                          "juillet", "ao\u00fbt", "septembre", "octobre", "novembre", "d\u00e9cembre"};
    return QString::number(date.day()) + " " + months[date.month()] + " " + QString::number(date.year());
}

int ContratGenerator::calculateDuration(const QDate &debut, const QDate &fin)
{
    return debut.daysTo(fin) / 30; // Approximation en mois
}

