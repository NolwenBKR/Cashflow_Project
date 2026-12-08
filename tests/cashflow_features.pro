QT += core gui sql widgets testlib

CONFIG += testcase c++11
TEMPLATE = app
TARGET = tst_cashflow_features

INCLUDEPATH += ../src

SOURCES += \
    tst_cashflow_features.cpp \
    ../src/core/models/Budget.cpp \
    ../src/core/models/Category.cpp \
    ../src/core/models/Transaction.cpp \
    ../src/database/DatabaseManager.cpp \
    ../src/database/repositories/BudgetRepository.cpp \
    ../src/database/repositories/TransactionRepository.cpp \
    ../src/ui/components/CategoryBadge.cpp \
    ../src/ui/dialogs/BudgetDialog.cpp

HEADERS += ../src/ui/dialogs/BudgetDialog.h \
    ../src/ui/components/CategoryBadge.h
