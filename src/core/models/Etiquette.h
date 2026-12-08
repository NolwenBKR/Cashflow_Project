#ifndef ETIQUETTE_H
#define ETIQUETTE_H

#include "BaseModel.h"

#include <QString>

class Etiquette : public BaseModel<Etiquette>
{
public:
    Etiquette() = default;
    Etiquette(int id, const QString &nom, const QString &couleur = QString());

    QString nom() const;
    void setNom(const QString &nom);

    QString couleur() const;
    void setCouleur(const QString &couleur);

private:
    QString m_nom;
    QString m_couleur;
};

#endif // ETIQUETTE_H
