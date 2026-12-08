QT += core sql
QT -= gui
CONFIG += console c++11
CONFIG -= app_bundle
TEMPLATE = app
TARGET = edna_tests
SRC = ../../src
SOURCES += main.cpp \
    $$SRC/database/DatabaseManager.cpp \
    $$SRC/database/repositories/AccountRepository.cpp \
    $$SRC/database/repositories/CategoryRepository.cpp \
    $$SRC/database/repositories/TransactionRepository.cpp \
    $$SRC/core/models/Compte.cpp \
    $$SRC/core/models/Category.cpp \
    $$SRC/core/models/Transaction.cpp \
    $$SRC/core/services/ImportExportService.cpp
