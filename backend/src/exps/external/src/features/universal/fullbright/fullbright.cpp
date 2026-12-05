#include "dm.hpp"

namespace fullbright {

void run() {
    auto lighting = workspace::lighting();
    if (!memory::valid(lighting))
        return;

    auto& saved = api::store();

    saved.setValue("fullbright", lighting, Offsets::Lighting::Ambient, visual::Vec3{1, 1, 1});
    saved.setValue("fullbright", lighting, Offsets::Lighting::OutdoorAmbient, visual::Vec3{1, 1, 1});
    saved.setValue("fullbright", lighting, Offsets::Lighting::Brightness, 2.0f);
    saved.setValue("fullbright", lighting, Offsets::Lighting::ClockTime, 12.0f);
    saved.setValue("fullbright", lighting, Offsets::Lighting::ShadowSoftness, 0.0f);
    saved.setValue("fullbright", lighting, Offsets::Lighting::ExposureCompensation, 0.0f);
    saved.setValue("fullbright", lighting, Offsets::Lighting::GlobalShadows, false);
}

}
