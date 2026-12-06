#include "Etiquette.h"

Etiquette::Etiquette(int id, const QString &nom, const QString &couleur)
    : m_nom(nom)
    , m_couleur(couleur)
{
    setId(id);
}

QString Etiquette::nom() const { return m_nom; }
void Etiquette::setNom(const QString &nom) { m_nom = nom; }

QString Etiquette::couleur() const { return m_couleur; }
void Etiquette::setCouleur(const QString &couleur) { m_couleur = couleur; }
