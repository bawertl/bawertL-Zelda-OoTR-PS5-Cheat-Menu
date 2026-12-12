#pragma once
#include "labels.hpp"
namespace ui040 {
// Display specification only. No gameplay implementation or activation.
inline constexpr std::array<Label,9> easy_profile_labels = {{
 {"Unendlich Magie","Infinite Magic"},
 {"Kein Fallschaden","No Fall Damage"},
 {"Unendlich tauchen","Infinite Diving"},
 {"Erhöhte Tauchtiefe (20)","Increased Dive Depth (20)"},
 {"Unendlich Bomben","Infinite Bombs"},
 {"Unendlich Pfeile","Infinite Arrows"},
 {"Unendlich Schleudermunition","Infinite Slingshot Ammo"},
 {"Maximale Rubine","Maximum Rupees"},
 {"Schadensmultiplikator ×2","Damage Multiplier ×2"}
}};
inline constexpr int planned_damage_multiplier=2;
inline constexpr int planned_damage_multiplier_max=5;
}
