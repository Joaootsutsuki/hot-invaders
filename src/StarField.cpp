#include "StarField.h"
#include "Renderer.h"
#include <cstdlib>

void StarField::generate() {
    for (int i = 0; i < NSTARS; i++) {
        starX[i] = rand() % W;
        starY[i] = rand() % H;
    }
}

void StarField::draw(Renderer& r) const {
    for (int i = 0; i < NSTARS; i++)
        r.set(starX[i], starY[i], '.', 1);
}
