#include "dm.hpp"

namespace nofog {

void run() {
    auto lighting = workspace::lighting();
    if (!memory::valid(lighting))
        return;

    auto enabled = config::current().fullbright.enabled || config::current().nofog.enabled;
    auto& saved = api::store();

    saved.setValueIf("nofog", lighting, Offsets::Lighting::FogStart, 100000.0f, enabled);
    saved.setValueIf("nofog", lighting, Offsets::Lighting::FogEnd, 100000.0f, enabled);

    auto atmosphere = instance::findFirstChildOfClass(lighting, "Atmosphere"); // lazy but it works (ill add the offset later)
    if (!memory::valid(atmosphere))
        return;

    saved.setValueIf("nofogAtmosphere", atmosphere, Offsets::Atmosphere::Density, 0.0f, enabled);
    saved.setValueIf("nofogAtmosphere", atmosphere, Offsets::Atmosphere::Glare, 0.0f, enabled);
    saved.setValueIf("nofogAtmosphere", atmosphere, Offsets::Atmosphere::Haze, 0.0f, enabled);
    saved.setValueIf("nofogAtmosphere", atmosphere, Offsets::Atmosphere::Offset, 0.0f, enabled);
}

}
