QT += core gui sql widgets charts network svg

CONFIG += c++11

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    src/core/helpers/FontHelper.cpp \
    src/core/helpers/OpenSslHelper.cpp \
    src/core/models/Recurrence.cpp \
    src/core/services/BourseService.cpp \
    src/core/services/DataNotifier.cpp \
    src/core/services/ImportExportService.cpp \
    src/core/models/Budget.cpp \
    src/core/models/Category.cpp \
    src/core/models/Compte.cpp \
    src/core/models/Etiquette.cpp \
    src/core/models/Transaction.cpp \
    src/core/router/AppRouter.cpp \
    src/core/router/Route.cpp \
    src/database/DatabaseManager.cpp \
    src/database/repositories/AccountRepository.cpp \
    src/database/repositories/BudgetRepository.cpp \
    src/database/repositories/CategoryRepository.cpp \
    src/database/repositories/EtiquetteRepository.cpp \
    src/database/repositories/RecurrenceRepository.cpp \
    src/database/repositories/TransactionRepository.cpp \
    src/main.cpp \
    src/resources/routes/routes.cpp \
    src/ui/components/table.cpp \
    src/ui/components/PageHeader.cpp \
    src/ui/components/Icon.cpp \
    src/ui/components/IconButton.cpp \
    src/ui/components/CategoryBadge.cpp \
    src/ui/components/TagBadge.cpp \
    src/ui/dialogs/BudgetDialog.cpp \
    src/ui/dialogs/RecurrenceDialog.cpp \
    src/ui/dialogs/TransactionDialog.cpp \
    src/ui/views/Budgets/BudgetsPage.cpp \
    src/ui/views/MainWindow/mainwindow.cpp \
    src/ui/dialogs/CategoryTagDialog.cpp \
    src/ui/dialogs/CompteDialog.cpp \
    src/ui/dialogs/ResetDialog.cpp \
    src/ui/utils/Formatage.cpp \
    src/ui/utils/theme.cpp \
    src/ui/views/Categories/CategoriesPage.cpp \
    src/ui/views/Comptes/ComptesPage.cpp \
    src/ui/views/Recurrences/RecurrencesPage.cpp \
    src/ui/views/ImportExport/ImportExportPage.cpp \
    src/ui/views/Rapports/rapportspage.cpp \
    src/ui/views/Settings/SettingsPage.cpp \
    src/ui/views/TableauDeBord/TableauDeBordPage.cpp \
    src/ui/views/Bourse/BoursePage.cpp \
    src/ui/views/Transactions/TransactionsPage.cpp

HEADERS += \
    src/core/helpers/FontHelper.h \
    src/core/helpers/OpenSslHelper.h \
    src/core/interfaces/IRecurrenceRepository.h \
    src/core/models/Recurrence.h \
    src/core/services/BourseService.h \
    src/core/services/DataNotifier.h \
    src/core/services/ImportExportService.h \
    src/core/interfaces/IAccountRepository.h \
    src/core/interfaces/IBudgetRepository.h \
    src/core/interfaces/ICategoryRepository.h \
    src/core/interfaces/IEtiquetteRepository.h \
    src/core/interfaces/ITransactionRepository.h \
    src/core/models/BaseModel.h \
    src/core/models/Budget.h \
    src/core/models/Category.h \
    src/core/models/Compte.h \
    src/core/models/Etiquette.h \
    src/core/models/Transaction.h \
    src/core/router/AppRouter.h \
    src/core/router/Route.h \
    src/database/DatabaseManager.h \
    src/database/repositories/AccountRepository.h \
    src/database/repositories/BudgetRepository.h \
    src/database/repositories/CategoryRepository.h \
    src/database/repositories/EtiquetteRepository.h \
    src/database/repositories/RecurrenceRepository.h \
    src/database/repositories/TransactionRepository.h \
    src/resources/routes/routes.h \
    src/ui/components/table.h \
    src/ui/components/PageHeader.h \
    src/ui/components/Icon.h \
    src/ui/components/IconButton.h \
    src/ui/components/CategoryBadge.h \
    src/ui/components/TagBadge.h \
    src/ui/dialogs/BudgetDialog.h \
    src/ui/dialogs/RecurrenceDialog.h \
    src/ui/dialogs/TransactionDialog.h \
    src/ui/views/Budgets/BudgetsPage.h \
    src/ui/views/MainWindow/mainwindow.h \
    src/ui/dialogs/CategoryTagDialog.h \
    src/ui/dialogs/CompteDialog.h \
    src/ui/dialogs/ResetDialog.h \
    src/ui/utils/Formatage.h \
    src/ui/utils/theme.h \
    src/ui/views/Categories/CategoriesPage.h \
    src/ui/views/Comptes/ComptesPage.h \
    src/ui/views/Recurrences/RecurrencesPage.h \
    src/ui/views/ImportExport/ImportExportPage.h \
    src/ui/views/Rapports/rapportspage.h \
    src/ui/views/Settings/SettingsPage.h \
    src/ui/views/TableauDeBord/TableauDeBordPage.h \
    src/ui/views/Bourse/BoursePage.h \
    src/ui/views/Transactions/TransactionsPage.h

FORMS += \
    src/ui/views/MainWindow/mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    src/resources/ressources.qrc \
    src/ui/themes/themes.qrc

DISTFILES += \
    src/resources/styles/light.qss

TRANSLATIONS += \
    src/resources/translations/cashflood_fr.ts \
    src/resources/translations/cashflood_en.ts
