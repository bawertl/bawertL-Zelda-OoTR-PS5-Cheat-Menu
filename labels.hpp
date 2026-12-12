#pragma once
#include <array>
#include <string_view>
namespace ui040 {
struct Label { std::string_view de,en; };
inline constexpr std::array<Label,8> player_labels = {{
    {"Unendlich Leben","Infinite Health"},
    {"Unendlich Magie","Infinite Magic"},
    {"Kein Fallschaden","No Fall Damage"},
    {"Unendlich Tauchen","Infinite Diving"},
    {"Erhöhte Tauchtiefe (20)","Increased Dive Depth (20)"},
    {"Supersprung","Super Jump"},
    {"Laufgeschwindigkeit","Super Speed"},
    {"Noclip & Flugmodus","Noclip & Fly Mode"}
}};
inline constexpr std::array<Label,8> equipment_labels = {{
    {"Unendlich Rubine","Infinite Rupees"},
    {"Unendlich Bomben","Infinite Bombs"},
    {"Unendlich Pfeile","Infinite Arrows"},
    {"Unendlich Steinschleuder-Munition","Infinite Slingshot Ammo"},
    {"Maximale Geldbörse","Maximum Wallet"},
    {"100 Skulltula-Symbole","100 Gold Skulltula Tokens"},
    {"Ein-Treffer-Kill","One Hit Kill"},
    {"Schadensmultiplikator","Damage Multiplier"}
}};
inline constexpr std::array<Label,4> time_labels = {{
    {"Morgen 06:00","Morning 06:00"},
    {"Mittag 12:00","Noon 12:00"},
    {"Abend 18:00","Evening 18:00"},
    {"Mitternacht 00:00","Midnight 00:00"}
}};
inline constexpr std::array<Label,31> travel_labels = {{
    {"Kokiri-Wald","Kokiri Forest"},
    {"Hyrule-Ebene","Hyrule Field"},
    {"Kakariko","Kakariko Village"},
    {"Marktplatz","Market"},
    {"Schloss Hyrule / Ganon","Hyrule Castle / Ganon"},
    {"Verlorene Wälder","Lost Woods"},
    {"Heilige Lichtung","Sacred Forest Meadow"},
    {"Hylia-See","Lake Hylia"},
    {"Friedhof","Graveyard"},
    {"Todesberg-Pfad","Death Mountain Trail"},
    {"Todesberg-Krater","Death Mountain Crater"},
    {"Goronia","Goron City"},
    {"Zora-Fluss","Zora River"},
    {"Zoras Reich","Zora's Domain"},
    {"Zoras Quelle","Zora's Fountain"},
    {"Gerudo-Tal","Gerudo Valley"},
    {"Gerudo-Festung","Gerudo Fortress"},
    {"Gespensterwüste","Haunted Wasteland"},
    {"Wüstenkoloss","Desert Colossus"},
    {"Deku-Baum","Deku Tree"},
    {"Dodongos Höhle","Dodongo's Cavern"},
    {"Jabu-Jabus Bauch","Jabu-Jabu's Belly"},
    {"Waldtempel","Forest Temple"},
    {"Feuertempel","Fire Temple"},
    {"Wassertempel","Water Temple"},
    {"Schattentempel","Shadow Temple"},
    {"Geistertempel","Spirit Temple"},
    {"Grund des Brunnens","Bottom of the Well"},
    {"Eishöhle","Ice Cavern"},
    {"Gerudo-Trainingsarena","Gerudo Training Ground"},
    {"Ganons Schloss","Ganon's Castle"}
}};
inline constexpr std::array<Label,6> songs_labels = {{
    {"Zeldas Wiegenlied","Zelda's Lullaby"},
    {"Vogelscheuchenlied","Scarecrow's Song"},
    {"Salias Lied","Saria's Song"},
    {"Hymne der Sonne","Sun's Song"},
    {"Hymne der Zeit","Song of Time"},
    {"Hymne des Sturms","Song of Storms"}
}};
inline constexpr std::array<Label,19> shop_labels = {{
    {"Deku-Schild","Deku Shield"},
    {"Hylia-Schild","Hylian Shield"},
    {"Spiegelschild","Mirror Shield"},
    {"Goronen-Gewand","Goron Tunic"},
    {"Zora-Gewand","Zora Tunic"},
    {"Eisenstiefel","Iron Boots"},
    {"Gleitstiefel","Hover Boots"},
    {"Deku-Stäbe","Deku Sticks"},
    {"Deku-Nüsse","Deku Nuts"},
    {"Bomben","Bombs"},
    {"Krabbelminen","Bombchus"},
    {"Pfeile","Arrows"},
    {"Deku-Kerne","Deku Seeds"},
    {"Wundererbsen","Magic Beans"},
    {"Kokiri-Schwert","Kokiri Sword"},
    {"Riesenklinge","Giant's Knife"},
    {"Biggoron-Schwert","Biggoron's Sword"},
    {"Feenschleuder","Fairy Slingshot"},
    {"Feenbogen","Fairy Bow"}
}};
}
