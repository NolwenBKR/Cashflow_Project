#ifndef MESSAGEBOXUTILS_H
#define MESSAGEBOXUTILS_H

#include <QAbstractButton>
#include <QCoreApplication>
#include <QMessageBox>

namespace MessageBoxUtils {

inline QMessageBox::StandardButton question(
    QWidget *parent,
    const QString &title,
    const QString &text,
    QMessageBox::StandardButtons buttons = QMessageBox::Yes | QMessageBox::No,
    QMessageBox::StandardButton defaultButton = QMessageBox::No)
{
    QMessageBox dialog(QMessageBox::Question, title, text, buttons, parent);
    if (QAbstractButton *yes = dialog.button(QMessageBox::Yes)) {
        yes->setText(QCoreApplication::translate("MessageBoxUtils", "Oui"));
    }
    if (QAbstractButton *no = dialog.button(QMessageBox::No)) {
        no->setText(QCoreApplication::translate("MessageBoxUtils", "Non"));
    }
    dialog.setDefaultButton(defaultButton);
    return static_cast<QMessageBox::StandardButton>(dialog.exec());
}

} // namespace MessageBoxUtils

#endif // MESSAGEBOXUTILS_H
