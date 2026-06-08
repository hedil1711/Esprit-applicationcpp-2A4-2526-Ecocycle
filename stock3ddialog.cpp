#include "stock3ddialog.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QPainterPath>
#include <QLinearGradient>
#include <cmath>

// ═══════════════════════════════════════════════════════════════════════════════
//  WarehouseView — rendu isométrique QPainter
// ═══════════════════════════════════════════════════════════════════════════════

WarehouseView::WarehouseView(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumSize(800, 500);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor("#0d1117"));
    setAutoFillBackground(true);
    setPalette(pal);
    memset(m_grid, -1, sizeof(m_grid));
}

void WarehouseView::setProducts(const QVector<Prod3D> &prods)
{
    m_products = prods;
    rebuildGrid();
    update();
}

void WarehouseView::setFilter(const QString &status, const QString &type, const QString &alee)
{
    m_filterStatus = status;
    m_filterType   = type;
    m_filterAlee   = alee;
    rebuildGrid();
    update();
}

void WarehouseView::rebuildGrid()
{
    memset(m_grid, -1, sizeof(m_grid));
    QVector<int> visible;
    for (int i = 0; i < m_products.size(); ++i) {
        const Prod3D &p = m_products[i];
        if (m_filterStatus != "all" && p.statut != m_filterStatus) continue;
        if (m_filterType   != "all" && p.type   != m_filterType)   continue;
        visible.append(i);
    }
    int idx = 0;
    for (int ai = 0; ai < ALLEES && idx < visible.size(); ++ai) {
        if (m_filterAlee != "all" && QString(char('A'+ai)) != m_filterAlee) continue;
        for (int si = 0; si < SLOTS && idx < visible.size(); ++si)
            for (int li = 0; li < LEVELS && idx < visible.size(); ++li)
                m_grid[ai][si][li] = visible[idx++];
    }
}

// ─── Projection en perspective 3D avec rotation ──────────────────────────────
QPointF WarehouseView::isoProject(double x, double y, double z) const
{
    // Centre géométrique du dépôt
    const double xc = SLOTS / 2.0;    // 7.5
    const double yc = LEVELS / 2.0;   // 1.5
    const double zc = ALLEES / 2.0;   // 3.0

    // Coordonnées 3D par rapport au centre du dépôt
    double x3 = (x - xc) * 32.0;
    double y3 = -(y - yc) * 26.0; // Y-up
    double z3 = (z - zc) * 44.0;

    // Rotation autour de Y (yaw) et X (pitch)
    const double cosY = std::cos(m_rotY);
    const double sinY = std::sin(m_rotY);
    const double cosX = std::cos(m_rotX);
    const double sinX = std::sin(m_rotX);

    double x1 = x3 * cosY + z3 * sinY;
    double z1 = -x3 * sinY + z3 * cosY;
    double y1 = y3 * cosX - z1 * sinX;
    double z2 = y3 * sinX + z1 * cosX;

    const double ZC = 800.0;
    // Perspective scale factor
    double sc = (ZC / (z2 + ZC)) * 1.8 * m_zoom;

    double cx = width() / 2.0 + m_pan.x();
    double cy = height() / 2.0 + m_pan.y();

    return { cx + x1 * sc, cy + y1 * sc };
}

// ─── Calcul de profondeur d'un emplacement ────────────────────────────────────
double WarehouseView::getDepth(double si, double li, double ai) const
{
    const double xc = SLOTS / 2.0;
    const double yc = LEVELS / 2.0;
    const double zc = ALLEES / 2.0;

    double x3 = (si + 0.5 - xc) * 32.0;
    double y3 = -((li + 0.5) - yc) * 26.0;
    double z3 = (ai + 0.5 - zc) * 44.0;

    const double sinY = std::sin(m_rotY);
    const double cosY = std::cos(m_rotY);
    const double sinX = std::sin(m_rotX);
    const double cosX = std::cos(m_rotX);

    double z1 = -x3 * sinY + z3 * cosY;
    double z2 = y3 * sinX + z1 * cosX;
    return z2;
}

// ─── Couleurs par statut ──────────────────────────────────────────────────────
static QColor topC(const Prod3D* p, bool h) {
    if (!p) return QColor(30, 45, 70, 50);
    QColor c = p->statut == "Disponible" && p->idClient.isEmpty() ? QColor(63, 185, 80) :
               p->statut == "Disponible" ? QColor(56, 139, 253) :
               p->statut == "Vendu" ? QColor(248, 81, 73) :
               p->statut == "Réservé" ? QColor(242, 204, 96) : QColor(56, 139, 253);
    return h ? c.lighter(125) : c;
}

static QColor leftC(const Prod3D* p) {
    if (!p) return QColor(20, 30, 50, 30);
    return p->statut == "Disponible" && p->idClient.isEmpty() ? QColor(46, 164, 79) :
           p->statut == "Disponible" ? QColor(31, 111, 235) :
           p->statut == "Vendu" ? QColor(218, 54, 51) :
           p->statut == "Réservé" ? QColor(227, 179, 65) : QColor(31, 111, 235);
}

static QColor rightC(const Prod3D* p) {
    if (!p) return QColor(15, 22, 40, 30);
    return p->statut == "Disponible" && p->idClient.isEmpty() ? QColor(34, 134, 58) :
           p->statut == "Disponible" ? QColor(13, 65, 157) :
           p->statut == "Vendu" ? QColor(139, 26, 26) :
           p->statut == "Réservé" ? QColor(176, 128, 16) : QColor(13, 65, 157);
}

// ─── Dessin d'un cube 3D à l'intérieur du rack ────────────────────────────────
void WarehouseView::drawCube(QPainter &p, int ai, int si, int li,
                              const Prod3D *prod, bool hover)
{
    if (!prod) return;

    // Dimensions réduites pour donner l'effet de carton posé sur étagère
    const double x_min = si + 0.15;
    const double x_max = si + 0.85;
    const double z_min = ai + 0.15;
    const double z_max = ai + 0.65;
    const double y_min = li;
    const double y_max = li + 0.75;

    // Les 8 coins du cube
    QPointF P000 = isoProject(x_min, y_min, z_min);
    QPointF P100 = isoProject(x_max, y_min, z_min);
    QPointF P010 = isoProject(x_min, y_max, z_min);
    QPointF P110 = isoProject(x_max, y_max, z_min);
    QPointF P001 = isoProject(x_min, y_min, z_max);
    QPointF P101 = isoProject(x_max, y_min, z_max);
    QPointF P011 = isoProject(x_min, y_max, z_max);
    QPointF P111 = isoProject(x_max, y_max, z_max);

    // Face TOP
    QPolygonF top; top << P010 << P110 << P111 << P011;
    // Face LEFT (z = z_max)
    QPolygonF left; left << P011 << P111 << P101 << P001;
    // Face RIGHT (x = x_max)
    QPolygonF right; right << P110 << P111 << P101 << P100;

    p.setPen(QPen(QColor(0, 0, 0, 70), 0.8));

    p.setOpacity(1.0);
    p.setBrush(topC(prod, hover));   p.drawPolygon(top);
    p.setBrush(leftC(prod));        p.drawPolygon(left);
    p.setBrush(rightC(prod));       p.drawPolygon(right);

    if (hover) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(Qt::white, 2.0));
        p.drawPolygon(top);
        p.drawPolygon(left);
        p.drawPolygon(right);
    }
}

// ─── paintEvent ──────────────────────────────────────────────────────────────
void WarehouseView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Fond dégradé sombre
    QLinearGradient bg(0, 0, 0, height());
    bg.setColorAt(0, QColor("#080d14")); bg.setColorAt(1, QColor("#0d1a2a"));
    p.fillRect(rect(), bg);

    m_hitSlots.clear();

    // ── Sol / plancher isométrique en 3D ─────────────────────────────────────
    p.setOpacity(0.25);
    p.setPen(QPen(QColor(88, 166, 255, 30), 1.0));
    for (int si = 0; si <= SLOTS; ++si) {
        p.drawLine(isoProject(si, 0, 0), isoProject(si, 0, ALLEES));
    }
    for (int ai = 0; ai <= ALLEES; ++ai) {
        p.drawLine(isoProject(0, 0, ai), isoProject(SLOTS, 0, ai));
    }
    p.setOpacity(1.0);

    // ── Racks et Cubes triés par profondeur (Painter's Algorithm) ────────────
    struct SlotEntry {
        int ai, si, li;
        double depth;
    };
    QVector<SlotEntry> entries;
    entries.reserve(ALLEES * SLOTS * LEVELS);
    for (int ai = 0; ai < ALLEES; ++ai) {
        for (int si = 0; si < SLOTS; ++si) {
            for (int li = 0; li < LEVELS; ++li) {
                entries.append({ai, si, li, getDepth(si, li, ai)});
            }
        }
    }
    std::sort(entries.begin(), entries.end(),
              [](const SlotEntry &a, const SlotEntry &b) {
                  return a.depth > b.depth; // Plus loin en premier
              });

    for (const SlotEntry &e : entries) {
        bool skipAlee = (m_filterAlee != "all" && QString(QChar('A' + e.ai)) != m_filterAlee);
        p.setOpacity(skipAlee ? 0.08 : 1.0);

        // 1. Dessiner la structure métallique du rack (fils et traverses)
        if (e.li == 0) {
            p.setPen(QPen(QColor(88, 166, 255, 60), 1.1));
            // Montant vertical avant
            p.drawLine(isoProject(e.si, 0, e.ai + 0.8), isoProject(e.si, LEVELS, e.ai + 0.8));
            // Montant vertical arrière
            p.drawLine(isoProject(e.si, 0, e.ai), isoProject(e.si, LEVELS, e.ai));
            // Traverses horizontales
            for (int l = 0; l <= LEVELS; ++l) {
                p.drawLine(isoProject(e.si, l, e.ai), isoProject(e.si, l, e.ai + 0.8));
            }
            // Traverses diagonales (X)
            for (int l = 0; l < LEVELS; ++l) {
                p.drawLine(isoProject(e.si, l, e.ai), isoProject(e.si, l + 1, e.ai + 0.8));
                p.drawLine(isoProject(e.si, l, e.ai + 0.8), isoProject(e.si, l + 1, e.ai));
            }

            // Si c'est le dernier montant de l'allée, on dessine l'extrémité droite
            if (e.si == SLOTS - 1) {
                p.drawLine(isoProject(e.si + 1, 0, e.ai + 0.8), isoProject(e.si + 1, LEVELS, e.ai + 0.8));
                p.drawLine(isoProject(e.si + 1, 0, e.ai), isoProject(e.si + 1, LEVELS, e.ai));
                for (int l = 0; l <= LEVELS; ++l) {
                    p.drawLine(isoProject(e.si + 1, l, e.ai), isoProject(e.si + 1, l, e.ai + 0.8));
                }
                for (int l = 0; l < LEVELS; ++l) {
                    p.drawLine(isoProject(e.si + 1, l, e.ai), isoProject(e.si + 1, l + 1, e.ai + 0.8));
                    p.drawLine(isoProject(e.si + 1, l, e.ai + 0.8), isoProject(e.si + 1, l + 1, e.ai));
                }
            }
        }

        // 2. Dessiner la plateforme de l'étagère
        QPointF P_bl = isoProject(e.si,     e.li, e.ai);
        QPointF P_br = isoProject(e.si + 1, e.li, e.ai);
        QPointF P_fr = isoProject(e.si + 1, e.li, e.ai + 0.8);
        QPointF P_fl = isoProject(e.si,     e.li, e.ai + 0.8);

        QPolygonF shelf;
        shelf << P_bl << P_br << P_fr << P_fl;

        p.setBrush(QColor(22, 38, 56, 120));
        p.setPen(QPen(QColor(56, 139, 253, 100), 1.0));
        p.drawPolygon(shelf);

        // Enregistrer pour hit-test si l'allée n'est pas filtrée
        if (!skipAlee) {
            SlotInfo info; info.ai = e.ai; info.si = e.si; info.li = e.li; info.top = shelf;
            m_hitSlots.append(info);
        }

        // 3. Dessiner le produit s'il y en a un
        int pidx = m_grid[e.ai][e.si][e.li];
        if (pidx >= 0) {
            const Prod3D *prod = &m_products[pidx];
            bool hover = (m_hoverAi == e.ai && m_hoverSi == e.si && m_hoverLi == e.li);
            drawCube(p, e.ai, e.si, e.li, prod, hover);
        }
    }

    // ── Labels allées ─────────────────────────────────────────────────────────
    p.setOpacity(1.0);
    for (int ai = 0; ai < ALLEES; ++ai) {
        bool skip = (m_filterAlee != "all" && QString(QChar('A' + ai)) != m_filterAlee);
        if (skip) continue;

        // Position sur l'extrémité gauche de la première étagère de l'allée
        QPointF lp = isoProject(-1.2, LEVELS + 0.2, ai + 0.4);

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(15, 30, 60, 220));
        p.drawRoundedRect(QRectF(lp.x() - 40, lp.y() - 12, 80, 24), 12, 12);

        p.setPen(QColor("#58a6ff"));
        p.setFont(QFont("Segoe UI", 9, QFont::Bold));
        p.drawText(QRectF(lp.x() - 40, lp.y() - 12, 80, 24),
                   Qt::AlignCenter,
                   QString("Allée %1").arg(QChar('A' + ai)));
    }

    // ── Tooltip hover ─────────────────────────────────────────────────────────
    if (m_hoverAi >= 0 && m_hoverSi >= 0 && m_hoverLi >= 0) {
        int pidx = m_grid[m_hoverAi][m_hoverSi][m_hoverLi];
        if (pidx >= 0 && pidx < m_products.size()) {
            const Prod3D &pr = m_products[pidx];
            QPointF tp = isoProject(m_hoverSi + 0.5, m_hoverLi + 0.8, m_hoverAi + 0.5);
            int tw = 220, th = 90;
            int tx = int(tp.x()) + 15;
            int ty = int(tp.y()) - th - 5;
            if (tx + tw > width())  tx = int(tp.x()) - tw - 15;
            if (ty < 5)             ty = 5;

            // Fond du Tooltip
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#161b22"));
            p.drawRoundedRect(tx, ty, tw, th, 9, 9);
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor("#30363d"), 1));
            p.drawRoundedRect(tx, ty, tw, th, 9, 9);

            QColor sc = pr.statut == "Disponible" && pr.idClient.isEmpty() ? QColor("#3fb950") :
                        pr.statut == "Disponible" ? QColor("#79c0ff") :
                        pr.statut == "Vendu" ? QColor("#f85149") :
                        pr.statut == "Réservé" ? QColor("#e3b341") : QColor("#79c0ff");

            // Barre colorée en haut
            p.setBrush(sc); p.setPen(Qt::NoPen);
            QPainterPath bar; bar.addRoundedRect(tx, ty, tw, 4, 2, 2);
            p.drawPath(bar);

            p.setFont(QFont("Segoe UI", 9, QFont::Bold));
            p.setPen(QColor("#58a6ff"));
            p.drawText(QRect(tx + 10, ty + 8, tw - 20, 18), Qt::AlignLeft | Qt::AlignVCenter,
                       QString("#%1").arg(pr.id));
            p.setPen(sc);
            p.setFont(QFont("Segoe UI", 8, QFont::Bold));
            p.drawText(QRect(tx + 10, ty + 26, tw - 20, 16), Qt::AlignLeft | Qt::AlignVCenter,
                       pr.statut);
            p.setPen(QColor("#8b949e"));
            p.setFont(QFont("Segoe UI", 8));
            p.drawText(QRect(tx + 10, ty + 44, tw - 20, 16), Qt::AlignLeft | Qt::AlignVCenter,
                       QString("%1  —  %2 kg  —  %3 DT")
                       .arg(pr.type).arg(pr.poids, 0, 'f', 1).arg(pr.prix, 0, 'f', 2));
            p.drawText(QRect(tx + 10, ty + 62, tw - 20, 16), Qt::AlignLeft | Qt::AlignVCenter,
                       QString("Allée %1  /  Slot %2  /  Niv. %3")
                       .arg(QChar('A' + m_hoverAi)).arg(m_hoverSi + 1).arg(m_hoverLi + 1));
        }
    }
}

// ─── Hit-test ─────────────────────────────────────────────────────────────────
int WarehouseView::hitTest(const QPoint &pt) const
{
    // Recherche inversée pour trouver la face visible en premier
    for (int i = m_hitSlots.size() - 1; i >= 0; --i) {
        if (m_hitSlots[i].top.containsPoint(pt, Qt::OddEvenFill)) {
            return i;
        }
    }
    return -1;
}

void WarehouseView::mousePressEvent(QMouseEvent *e)
{
    m_drag = true;
    m_lastPos = e->pos();
    m_dragButton = e->button();
}

void WarehouseView::mouseReleaseEvent(QMouseEvent *e)
{
    if (!m_drag) return;
    int dx = e->pos().x() - m_lastPos.x();
    int dy = e->pos().y() - m_lastPos.y();
    m_drag = false;

    if (std::abs(dx) < 5 && std::abs(dy) < 5 && m_dragButton == Qt::LeftButton) {
        int idx = hitTest(e->pos());
        if (idx >= 0) {
            const SlotInfo &si = m_hitSlots[idx];
            int pidx = m_grid[si.ai][si.si][si.li];
            emit slotClicked(QString(QChar('A' + si.ai)), si.si + 1, si.li + 1,
                             pidx >= 0 ? &m_products[pidx] : nullptr);
        } else {
            emit slotClicked("", 0, 0, nullptr);
        }
    }
}

void WarehouseView::mouseMoveEvent(QMouseEvent *e)
{
    if (m_drag) {
        QPoint delta = e->pos() - m_lastPos;
        m_lastPos = e->pos();

        if (m_dragButton == Qt::LeftButton) {
            // Rotation Y (yaw) et X (pitch)
            m_rotY += delta.x() * 0.006;
            m_rotX += delta.y() * 0.006;
            m_rotX = qBound(-1.1, m_rotX, 1.2);
        } else if (m_dragButton == Qt::RightButton) {
            // Panoramique (pan)
            m_pan += QPointF(delta);
        }
        update();
        return;
    }

    int idx = hitTest(e->pos());
    int na = -1, ns = -1, nl = -1;
    if (idx >= 0) {
        na = m_hitSlots[idx].ai;
        ns = m_hitSlots[idx].si;
        nl = m_hitSlots[idx].li;
        setCursor(Qt::PointingHandCursor);
    } else {
        setCursor(Qt::OpenHandCursor);
    }

    if (na != m_hoverAi || ns != m_hoverSi || nl != m_hoverLi) {
        m_hoverAi = na; m_hoverSi = ns; m_hoverLi = nl;
        update();
    }
}

void WarehouseView::wheelEvent(QWheelEvent *e)
{
    double f = e->angleDelta().y() > 0 ? 1.08 : 0.93;
    m_zoom = qBound(0.2, m_zoom * f, 4.0);
    update();
}

void WarehouseView::leaveEvent(QEvent *)
{
    m_hoverAi = -1; m_hoverSi = -1; m_hoverLi = -1;
    update();
}

// ═══════════════════════════════════════════════════════════════════════════════
//  Stock3DDialog
// ═══════════════════════════════════════════════════════════════════════════════

Stock3DDialog::Stock3DDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle("🏭 Simulation 3D — Dépôt EcoCycle");
    setModal(false);
    setMinimumSize(1100, 680);
    resize(1320, 800);
    setStyleSheet(
        "QDialog{background:#0d1117;}"
        "QLabel{color:#c9d1d9;background:transparent;}"
        "QComboBox{background:#21262d;color:#c9d1d9;border:1px solid #30363d;"
        "border-radius:5px;padding:3px 8px;min-width:110px;}"
        "QComboBox::drop-down{border:none;width:20px;}"
        "QComboBox QAbstractItemView{background:#21262d;color:#c9d1d9;"
        "border:1px solid #30363d;selection-background-color:#1f6feb;outline:none;}"
    );

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0,0,0,0);
    root->setSpacing(0);

    // ── Toolbar ───────────────────────────────────────────────────────────────
    QWidget *tb = new QWidget; tb->setFixedHeight(50);
    tb->setStyleSheet("background:#161b22;border-bottom:1px solid #30363d;");
    QHBoxLayout *tbL = new QHBoxLayout(tb);
    tbL->setContentsMargins(14,0,14,0); tbL->setSpacing(10);

    QLabel *ttl = new QLabel("🏭  Simulation 3D — Dépôt EcoCycle");
    ttl->setStyleSheet("color:#58a6ff;font-weight:bold;font-size:14px;");
    tbL->addWidget(ttl); tbL->addStretch();

    auto mkLbl=[](const QString&t){
        auto*l=new QLabel(t); l->setStyleSheet("color:#8b949e;font-size:11px;");
        return l;
    };
    m_cmbStatus=new QComboBox; m_cmbStatus->setFixedWidth(120);
    m_cmbStatus->addItems({"Tous statuts","Disponible","Vendu","Réservé"});
    m_cmbType=new QComboBox; m_cmbType->setFixedWidth(115);
    m_cmbType->addItem("Tous types");
    m_cmbAlee=new QComboBox; m_cmbAlee->setFixedWidth(115);
    m_cmbAlee->addItem("Toutes allées");
    for(char c='A';c<='F';++c) m_cmbAlee->addItem(QString("Allée ")+c);

    tbL->addWidget(mkLbl("Statut")); tbL->addWidget(m_cmbStatus);
    tbL->addWidget(mkLbl("Type"));   tbL->addWidget(m_cmbType);
    tbL->addWidget(mkLbl("Allée"));  tbL->addWidget(m_cmbAlee);
    tbL->addSpacing(8);

    auto mkBtn=[](const QString&t,const QString&bg,const QString&hov)->QPushButton*{
        auto*b=new QPushButton(t); b->setFixedHeight(32);
        b->setStyleSheet(QString("QPushButton{background:%1;color:white;font-weight:bold;"
                                 "border-radius:6px;padding:0 16px;border:none;font-size:12px;}"
                                 "QPushButton:hover{background:%2;}").arg(bg,hov));
        return b;
    };
    auto *btnR=mkBtn("🔄 Rafraîchir","#1f6feb","#388bfd");
    auto *btnC=mkBtn("✕ Fermer","#21262d","#30363d");
    btnC->setStyleSheet("QPushButton{background:#21262d;color:#8b949e;border:1px solid #30363d;"
                        "border-radius:6px;padding:0 16px;font-size:12px;}"
                        "QPushButton:hover{background:#30363d;color:#c9d1d9;}");
    tbL->addWidget(btnR); tbL->addWidget(btnC);
    root->addWidget(tb);

    // ── Compteurs ─────────────────────────────────────────────────────────────
    m_lblCounts=new QLabel("Chargement…");
    m_lblCounts->setAlignment(Qt::AlignCenter);
    m_lblCounts->setFixedHeight(30);
    m_lblCounts->setStyleSheet("background:#161b22;color:#c9d1d9;font-size:12px;"
                               "border-bottom:1px solid #21262d;");
    root->addWidget(m_lblCounts);

    // ── Vue 3D ────────────────────────────────────────────────────────────────
    m_view=new WarehouseView(this);
    m_view->setCursor(Qt::OpenHandCursor);
    root->addWidget(m_view,1);

    // ── Barre de détail ───────────────────────────────────────────────────────
    m_detailBar=new QLabel("Survolez un cube pour voir ses infos  |  Cliquez pour plus de détails");
    m_detailBar->setAlignment(Qt::AlignCenter);
    m_detailBar->setFixedHeight(36);
    m_detailBar->setStyleSheet("background:#161b22;color:#484f58;font-size:12px;"
                               "border-top:1px solid #21262d;");
    root->addWidget(m_detailBar);

    // ── Légende ───────────────────────────────────────────────────────────────
    QWidget *leg=new QWidget; leg->setFixedHeight(28);
    leg->setStyleSheet("background:#0d1117;border-top:1px solid #21262d;");
    QHBoxLayout *ll=new QHBoxLayout(leg);
    ll->setContentsMargins(16,4,16,4); ll->setSpacing(16);
    auto addLeg=[&](const QString&hex,const QString&lbl){
        QLabel*d=new QLabel; d->setFixedSize(12,12);
        d->setStyleSheet(QString("background:%1;border-radius:3px;").arg(hex));
        QLabel*t=new QLabel(lbl);
        t->setStyleSheet("color:#6e7681;font-size:11px;");
        ll->addWidget(d); ll->addWidget(t);
    };
    addLeg("#2ea043","Disponible"); addLeg("#1f6feb","Dispo+Client");
    addLeg("#da3633","Vendu");      addLeg("#d29922","Réservé");
    addLeg("#1a2640","Vide");
    ll->addStretch();
    QLabel*hint=new QLabel("🖱 Glisser = panoramique  |  Molette = zoom");
    hint->setStyleSheet("color:#484f58;font-size:11px;");
    ll->addWidget(hint);
    root->addWidget(leg);

    // ── Timer ─────────────────────────────────────────────────────────────────
    m_timer=new QTimer(this); m_timer->setInterval(30000);

    // ── Connexions ────────────────────────────────────────────────────────────
    connect(btnR,&QPushButton::clicked,this,&Stock3DDialog::refreshData);
    connect(btnC,&QPushButton::clicked,this,&QDialog::close);
    connect(m_timer,&QTimer::timeout,this,&Stock3DDialog::onAutoRefresh);
    connect(m_view,&WarehouseView::slotClicked,this,&Stock3DDialog::onSlotClicked);
    connect(m_cmbStatus,qOverload<int>(&QComboBox::currentIndexChanged),
            this,&Stock3DDialog::onFilterChanged);
    connect(m_cmbType,qOverload<int>(&QComboBox::currentIndexChanged),
            this,&Stock3DDialog::onFilterChanged);
    connect(m_cmbAlee,qOverload<int>(&QComboBox::currentIndexChanged),
            this,&Stock3DDialog::onFilterChanged);
}

void Stock3DDialog::loadData()  { loadFromDB(); pushToView(); updateCounters(); m_timer->start(); }
void Stock3DDialog::refreshData(){ loadFromDB(); pushToView(); updateCounters(); }
void Stock3DDialog::onAutoRefresh(){ refreshData(); }

void Stock3DDialog::loadFromDB()
{
    m_products.clear();
    QSqlQuery q;
    q.prepare("SELECT TO_CHAR(ID_PRODUIT) AS ID_PRODUIT,"
              "       TO_CHAR(ID_CLIENT)  AS ID_CLIENT,"
              "       TYPE_PRODUIT,POIDS_KG,PRIX_VENTE_ESTIME,STATUT,"
              "       TO_CHAR(DATE_DE_CREATION,'DD/MM/YYYY') AS DC,"
              "       TO_CHAR(DATE_DE_VENTE,   'DD/MM/YYYY') AS DV "
              "FROM PRODUIT ORDER BY ID_PRODUIT ASC");
    if(!q.exec()){qWarning()<<"[Stock3D]"<<q.lastError().text();return;}
    while(q.next()){
        Prod3D p;
        p.id=q.value("ID_PRODUIT").toString();
        p.idClient=q.value("ID_CLIENT").isNull()?"":q.value("ID_CLIENT").toString();
        p.type=q.value("TYPE_PRODUIT").toString();
        p.poids=q.value("POIDS_KG").toDouble();
        p.prix=q.value("PRIX_VENTE_ESTIME").toDouble();
        p.statut=q.value("STATUT").toString().trimmed();
        p.dateC=q.value("DC").toString();
        p.dateV=q.value("DV").isNull()?"":q.value("DV").toString();
        if(p.statut.startsWith("R",Qt::CaseInsensitive)&&
           p.statut.contains("serv",Qt::CaseInsensitive)) p.statut="Réservé";
        m_products.append(p);
    }
    // Peupler types
    QStringList types;
    for(const Prod3D&p:m_products) if(!types.contains(p.type)) types.append(p.type);
    types.sort();
    QString cur=m_cmbType->currentText();
    m_cmbType->blockSignals(true);
    while(m_cmbType->count()>1) m_cmbType->removeItem(1);
    for(const QString&t:types) m_cmbType->addItem(t);
    int ci=m_cmbType->findText(cur); if(ci>=0) m_cmbType->setCurrentIndex(ci);
    m_cmbType->blockSignals(false);
}

void Stock3DDialog::pushToView()
{ m_view->setProducts(m_products); onFilterChanged(); }

void Stock3DDialog::onFilterChanged()
{
    QString st=m_cmbStatus->currentIndex()==0?"all":m_cmbStatus->currentText();
    QString ty=m_cmbType->currentIndex()==0?"all":m_cmbType->currentText();
    QString al="all";
    if(m_cmbAlee->currentIndex()>0)
        al=QString(m_cmbAlee->currentText().back());
    m_view->setFilter(st,ty,al);
    updateCounters();
}

void Stock3DDialog::updateCounters()
{
    int tot=m_products.size(),dispo=0,vendu=0,resa=0;
    for(const Prod3D&p:m_products){
        if(p.statut=="Disponible")dispo++;
        else if(p.statut=="Vendu")vendu++;
        else if(p.statut=="Réservé")resa++;
    }
    m_lblCounts->setText(
        QString("  📦 Total : %1     ✅ Disponible : %2     🔴 Vendu : %3"
                "     ⏳ Réservé : %4     📊 Taux dispo : %5%  ")
        .arg(tot).arg(dispo).arg(vendu).arg(resa)
        .arg(tot>0?dispo*100/tot:0));
}

void Stock3DDialog::onSlotClicked(const QString &alee,int slot,int level,const Prod3D *prod)
{
    if(!prod||alee.isEmpty()){
        m_detailBar->setText("Survolez un cube pour voir ses infos  |  Cliquez pour plus de détails");
        m_detailBar->setStyleSheet("background:#161b22;color:#484f58;font-size:12px;"
                                   "border-top:1px solid #21262d;");
        return;
    }
    QString sc=prod->statut=="Disponible"?"#3fb950":
               prod->statut=="Vendu"?"#f85149":
               prod->statut=="Réservé"?"#e3b341":"#79c0ff";
    m_detailBar->setText(
        QString("  📍 Allée %1  /  Slot %2  /  Niveau %3     ▸     "
                "#%4     ▸     %5     ▸     %6     ▸     %7 kg     ▸     %8 DT%9  ")
        .arg(alee).arg(slot).arg(level).arg(prod->id)
        .arg(prod->statut,prod->type)
        .arg(prod->poids,0,'f',2).arg(prod->prix,0,'f',2)
        .arg(prod->idClient.isEmpty()?"":"     ▸     Client : "+prod->idClient));
    m_detailBar->setStyleSheet(
        QString("background:#0d1117;color:%1;font-size:12px;font-weight:bold;"
                "border-top:2px solid %1;").arg(sc));
}
