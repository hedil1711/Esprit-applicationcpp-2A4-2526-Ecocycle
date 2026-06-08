#include "connection.h"
#include "configmanager.h"

bool Connection::createconnect() {
    QSqlDatabase db = QSqlDatabase::addDatabase("QODBC");
    QString connStr = ConfigManager::instance().getValue("ORACLE_DB_CONN", "");
    db.setDatabaseName(connStr);

    if (db.open()) return true;
    else {
        qDebug() << "Erreur de connexion Oracle:" << db.lastError().text();
        return false;
    }
}
