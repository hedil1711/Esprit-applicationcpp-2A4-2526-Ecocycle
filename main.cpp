#include "mainwindow.h"
#include "login.h"
#include "connection.h"
#include <QApplication>
#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    Connection c;
    if (c.createconnect()) {
        Login loginDialog;

        if (loginDialog.exec() == QDialog::Accepted) {

            // 1. Récupération de l'email saisi dans la fenêtre de Login
            QString emailUtilisateur = loginDialog.getEmail();

            MainWindow w;

            // 2. On applique les droits (cache les boutons) AVANT d'afficher la fenêtre
            w.appliquerDroitsAcces(emailUtilisateur);

            w.show();
            return a.exec();
        } else {
            qDebug() << "Connexion utilisateur annulée ou échouée. Application fermée.";
            return 0;
        }
    } else {
        qCritical() << "Échec de la connexion à la base de données. Application fermée.";
        return 1;
    }
}
