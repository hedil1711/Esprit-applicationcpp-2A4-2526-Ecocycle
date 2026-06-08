#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <QString>
#include <QJsonObject>
#include <QJsonDocument>
#include <QProcess>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QStringList>

class ConfigManager {
public:
    static ConfigManager& instance() {
        static ConfigManager inst;
        return inst;
    }

    bool load() {
        QString appDir = QCoreApplication::applicationDirPath();
        QString scriptName = "config_manager.py";
        QString scriptPath;

        // Search locations:
        // 1. Current working directory
        // 2. Application executable directory
        // 3. Parent directory, 2 levels up, 3 levels up (to find project root in debug/release builds)
        QStringList searchPaths = {
            QDir::currentPath(),
            appDir,
            QDir(appDir).filePath(".."),
            QDir(appDir).filePath("../.."),
            QDir(appDir).filePath("../../..")
        };

        for (const QString &path : searchPaths) {
            QString fullPath = QDir(path).absoluteFilePath(scriptName);
            if (QFile::exists(fullPath)) {
                scriptPath = QDir(fullPath).canonicalPath();
                break;
            }
        }

        if (scriptPath.isEmpty()) {
            qWarning() << "ConfigManager: config_manager.py not found in search paths!";
            return false;
        }

        qDebug() << "ConfigManager: Using config manager script at:" << scriptPath;

        QProcess process;
        process.start("python", QStringList() << scriptPath << "get_json");
        if (!process.waitForFinished(5000)) {
            qWarning() << "ConfigManager: Failed to execute config_manager.py (timeout or crash). Error:" << process.errorString();
            return false;
        }

        QByteArray output = process.readAllStandardOutput().trimmed();
        QJsonParseError parseError;
        QJsonDocument doc = QJsonDocument::fromJson(output, &parseError);
        if (parseError.error != QJsonParseError::NoError) {
            qWarning() << "ConfigManager: Failed to parse JSON from config script:" << parseError.errorString();
            qWarning() << "ConfigManager: Script output was:" << output;
            return false;
        }

        m_keys = doc.object();
        qDebug() << "ConfigManager: Successfully loaded keys from DOCX file.";
        return true;
    }

    QString getValue(const QString &key, const QString &defaultValue = "") const {
        if (m_keys.contains(key)) {
            return m_keys.value(key).toString();
        }
        return defaultValue;
    }

private:
    ConfigManager() {
        load();
    }
    QJsonObject m_keys;
};

#endif // CONFIGMANAGER_H
