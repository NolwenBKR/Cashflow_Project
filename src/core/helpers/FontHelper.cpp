#include "FontHelper.h"

#include <QFontDatabase>

namespace FontHelper {

bool loadApplicationFonts(QString *error)
{
    const char *fontResources[] = {
        ":/fonts/Inter_24pt-Regular.ttf",
        ":/fonts/Inter_24pt-SemiBold.ttf",
        ":/fonts/SpaceGrotesk-Bold.ttf",
        ":/fonts/SpaceGrotesk-SemiBold.ttf"
    };

    const int fontCount = sizeof(fontResources) / sizeof(fontResources[0]);
    for (int i = 0; i < fontCount; ++i) {
        const QString resource = QString::fromLatin1(fontResources[i]);
        if (QFontDatabase::addApplicationFont(resource) < 0) {
            if (error) {
                *error = QStringLiteral("Impossible de charger la police : %1").arg(resource);
            }
            return false;
        }
    }

    return true;
}

} // namespace FontHelper
