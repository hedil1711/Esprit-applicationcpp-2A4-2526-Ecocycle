#ifndef STOCK3DDIALOG_H
#define STOCK3DDIALOG_H

#include <QDialog>
#include <QWidget>
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QTimer>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QScrollArea>

// ─── Structure produit ────────────────────────────────────────────────────────
struct Prod3D {
    QString id, idClient, type, statut, dateC, dateV;
    double  poids = 0, prix = 0;
};

// ─── Widget de rendu isométrique ─────────────────────────────────────────────
class WarehouseView : public QWidget
{
    Q_OBJECT
public:
    explicit WarehouseView(QWidget *parent = nullptr);
    void setProducts(const QVector<Prod3D> &prods);
    void setFilter(const QString &status, const QString &type, const QString &alee);

signals:
    void slotClicked(const QString &alee, int slot, int level, const Prod3D *prod);

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void wheelEvent(QWheelEvent *) override;
    void leaveEvent(QEvent *) override;

private:
    // Layout constants
    static const int ALLEES  = 6;
    static const int SLOTS   = 15;
    static const int LEVELS  = 3;

    double m_zoom   = 1.0;
    double m_rotX   = 0.42;
    double m_rotY   = 0.52;
    QPointF m_pan   = {0, 0};
    bool    m_drag  = false;
    Qt::MouseButton m_dragButton = Qt::NoButton;
    QPoint  m_lastPos;
    int     m_hoverAi = -1, m_hoverSi = -1, m_hoverLi = -1;

    QString m_filterStatus = "all";
    QString m_filterType   = "all";
    QString m_filterAlee   = "all";

    QVector<Prod3D> m_products;

    // Slot grid [ai][si][li] -> prod index or -1
    int m_grid[6][15][3];

    struct SlotInfo { int ai, si, li; QPolygonF top; };
    QVector<SlotInfo> m_hitSlots; // built each paint

    void    rebuildGrid();
    QPointF isoProject(double x, double y, double z) const;
    double  getDepth(double si, double li, double ai) const;
    void    drawCube(QPainter &p, int ai, int si, int li, const Prod3D *prod, bool hover);
    int     hitTest(const QPoint &pt) const; // returns flat index into m_hitSlots
};

// ─── Dialog principal ─────────────────────────────────────────────────────────
class Stock3DDialog : public QDialog
{
    Q_OBJECT
public:
    explicit Stock3DDialog(QWidget *parent = nullptr);
    void loadData();
    void refreshData();

private slots:
    void onAutoRefresh();
    void onSlotClicked(const QString &alee, int slot, int level, const Prod3D *prod);
    void onFilterChanged();

private:
    WarehouseView  *m_view       = nullptr;
    QTimer         *m_timer      = nullptr;
    QLabel         *m_lblCounts  = nullptr;
    QLabel         *m_detailBar  = nullptr;
    QComboBox      *m_cmbStatus  = nullptr;
    QComboBox      *m_cmbType    = nullptr;
    QComboBox      *m_cmbAlee    = nullptr;

    QVector<Prod3D> m_products;

    void loadFromDB();
    void pushToView();
    void updateCounters();
};

#endif // STOCK3DDIALOG_H
