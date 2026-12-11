#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include <QCoreApplication>
#include <QWidget>

class SettingsPage : public QWidget
{
    Q_DECLARE_TR_FUNCTIONS(SettingsPage)

public:
    explicit SettingsPage(QWidget *parent = nullptr);
};

#endif // SETTINGSPAGE_H
