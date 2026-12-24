#pragma once

#include <QByteArray>
#include <QObject>
#include <QPointer>
#include <QTimer>

class QDBusVariant;
class QLocalSocket;
class QProcess;

class SystemTheme : public QObject {
    Q_OBJECT

public:
    explicit SystemTheme(QObject *parent = nullptr);

    bool darkMode() const { return m_darkMode; }
    qreal textScale() const { return m_textScale; }
    int windowRadius() const { return m_windowRadius; }

signals:
    void darkModeChanged(bool darkMode);
    void textScaleChanged(qreal textScale);
    void windowRadiusChanged(int radius);

public slots:
    void refresh();

private slots:
    void handlePortalSettingChanged(const QString &nameSpace, const QString &key,
                                    const QDBusVariant &value);
    void queryHyprlandRounding();
    void handleHyprlandEvents();

private:
    bool detectDarkMode() const;
    bool portalDarkMode(bool *known) const;
    bool qtDarkMode(bool *known) const;
    void setDarkMode(bool darkMode);
    qreal detectTextScale() const;
    void setTextScale(qreal textScale);
    void setWindowRadius(int radius);
    void connectHyprlandSocket();

    bool m_darkMode = true;
    qreal m_textScale = 1.0;
    int m_windowRadius = 0;
    QPointer<QLocalSocket> m_hyprSocket;
    QPointer<QProcess> m_hyprProcess;
    QByteArray m_hyprBuffer;
    QTimer m_reconnectTimer;
};
