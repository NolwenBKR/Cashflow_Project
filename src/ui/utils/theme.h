#ifndef THEME_H
#define THEME_H

// Gestion du theme clair / sombre de toute l'application
namespace Theme {

enum class Mode { Clair, Sombre };

// Lit le choix memorise (clair par defaut)
Mode courant();

// Applique le theme a toute l'application et memorise le choix
void appliquer(Mode mode);

} // namespace Theme

#endif // THEME_H
