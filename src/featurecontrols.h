#pragma once

#include <Qt>
#include <algorithm>

class FeatureControls {
public:
    bool bumpEnabled = true;
    float pathSpeed = 1.0f;

    void handleKeyPress(int key) {
        switch (key) {
        case Qt::Key_B:
            // toggle bump mapping on/off
            bumpEnabled = !bumpEnabled;
            break;

        case Qt::Key_Plus:
        case Qt::Key_Equal:
            // increase path speed
            pathSpeed = std::min(pathSpeed + 0.5f, 3.0f);
            break;

        case Qt::Key_Minus:
        case Qt::Key_Underscore:
            // decrease path speed
            pathSpeed = std::max(pathSpeed - 0.5f, 0.5f);
            break;
        }
    }
};
