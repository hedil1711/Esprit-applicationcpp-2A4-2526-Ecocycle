#ifndef CLIENTHISTORYDIALOG_H
#define CLIENTHISTORYDIALOG_H

#include <QDialog>
#include <QSqlQueryModel>
#include <QVBoxLayout>
#include <QTableView>
#include <QLabel>
#include <QPushButton>
#include <QFrame>

class ClientHistoryDialog : public QDialog {
    Q_OBJECT
public:
    explicit ClientHistoryDialog(int clientId, QWidget *parent = nullptr);

private:
    int m_clientId;
    QTableView *viewProduits;
    QTableView *viewContrats;
    QLabel *lblTotalPoints;
    QFrame *statusCard;
    QLabel *iconLabel;

    void loadData();
};

#endif
