#ifndef POUBELLE3DDIALOG_H
#define POUBELLE3DDIALOG_H

#include <QDialog>
#include <QProcess>
#include <Qt3DCore/QTransform>
#include "poubelle.h"

namespace Qt3DExtras {
class Qt3DWindow;
}

class Poubelle3DDialog : public QDialog {
    Q_OBJECT
public:
    explicit Poubelle3DDialog(int idPoubelle, QWidget *parent = nullptr);
    ~Poubelle3DDialog();

private slots:
    void onCameraDataReceived();

private:
    Poubelle currentPoubelle;
    QWidget *container;
    QProcess *aiProcess;
    Qt3DCore::QTransform *poubelleTransform;
};

#endif // POUBELLE3DDIALOG_H
