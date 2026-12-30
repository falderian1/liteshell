#pragma once

#include <QColor>
#include <QFileSystemWatcher>
#include <QObject>
#include <QString>

class Theme : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QColor window READ window NOTIFY changed)
    Q_PROPERTY(QColor windowText READ windowText NOTIFY changed)
    Q_PROPERTY(QColor inactiveText READ inactiveText NOTIFY changed)
    Q_PROPERTY(QColor button READ button NOTIFY changed)
    Q_PROPERTY(QColor buttonText READ buttonText NOTIFY changed)
    Q_PROPERTY(QColor view READ view NOTIFY changed)
    Q_PROPERTY(QColor viewText READ viewText NOTIFY changed)
    Q_PROPERTY(QColor highlight READ highlight NOTIFY changed)
    Q_PROPERTY(QColor highlightedText READ highlightedText NOTIFY changed)
    Q_PROPERTY(QColor hover READ hover NOTIFY changed)
    Q_PROPERTY(QColor pressed READ pressed NOTIFY changed)
    Q_PROPERTY(QColor border READ border NOTIFY changed)
    Q_PROPERTY(QColor panel READ panel NOTIFY changed)
    Q_PROPERTY(QColor proSurface READ proSurface NOTIFY changed)
    Q_PROPERTY(int iconRevision READ iconRevision NOTIFY changed)

public:
    explicit Theme(QObject *parent = nullptr);

    QColor window() const { return m_window; }
    QColor windowText() const { return m_windowText; }
    QColor inactiveText() const { return m_inactiveText; }
    QColor button() const { return m_button; }
    QColor buttonText() const { return m_buttonText; }
    QColor view() const { return m_view; }
    QColor viewText() const { return m_viewText; }
    QColor highlight() const { return m_highlight; }
    QColor highlightedText() const { return m_highlightedText; }
    QColor hover() const { return m_hover; }
    QColor pressed() const { return m_pressed; }
    QColor border() const { return m_border; }
    QColor panel() const { return m_panel; }
    QColor proSurface() const { return m_proSurface; }
    int iconRevision() const { return m_iconRevision; }

    Q_INVOKABLE void reload();

Q_SIGNALS:
    void changed();

private:
    void watchFile(const QString &path);
    QColor m_window;
    QColor m_windowText;
    QColor m_inactiveText;
    QColor m_button;
    QColor m_buttonText;
    QColor m_view;
    QColor m_viewText;
    QColor m_highlight;
    QColor m_highlightedText;
    QColor m_hover;
    QColor m_pressed;
    QColor m_border;
    QColor m_panel;
    QColor m_proSurface;
    int m_iconRevision = 1;
    QString m_iconThemeName;
    QFileSystemWatcher m_watcher;
};
