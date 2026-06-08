#ifndef LOGIN_H
#define LOGIN_H

#include <QDialog>
#include <QMap>
#include <QProcess> // <-- AJOUTÉ : Pour lancer le script Python

namespace Ui {
class Login;
}

class Login : public QDialog
{
    Q_OBJECT

public:
    explicit Login(QWidget *parent = nullptr);
    ~Login();

    QString getEmail() const;

private slots:
    void on_btn_login_clicked();
    void on_btn_forgot_clicked();
    void on_btn_reset_clicked();
    void on_btn_back_clicked();

    // --- AJOUTS POUR LE FACE ID ---
    void on_btn_faceid_clicked();   // Clic sur le bouton Face ID
    void onFaceAuthOutput();        // Récupération de la réponse du script Python

private:
    Ui::Login *ui;

    QMap<QString, QString> utilisateurs;
    void chargerUtilisateurs();

    // --- AJOUTS POUR LE FACE ID ---
    QMap<QString, QString> emailToImage; // Association E-mail -> Image (1.jpg, etc.)
    QProcess *pythonProcess;             // Le processus qui exécute le script Python
};

#endif // LOGIN_H
