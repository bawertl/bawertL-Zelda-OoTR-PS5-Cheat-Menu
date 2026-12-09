/* SPDX-License-Identifier: GPL-3.0-only */
/* Exact item actor names listed in Oberon v3.0.0 gpu/vk/oot_cheat_items.h.
 * kind 0=unique gear, 1=consumable. No quest flags or bottle slots. */
#define BGH30_ITEMS(X) \
 X("Deku-Schild", "Deku Shield", "Weapon_Shield_Deku", 0, 0, 0) \
 X("Hylia-Schild", "Hylian Shield", "Weapon_Shield_Hylian", 0, 0, 1) \
 X("Spiegelschild", "Mirror Shield", "Weapon_Shield_Mirror", 0, 0, 2) \
 X("Goronen-Gewand", "Goron Tunic", "Armor_Adult_Goron", 0, 1, 5) \
 X("Zora-Gewand", "Zora Tunic", "Armor_Adult_Zora", 0, 1, 1) \
 X("Eisenstiefel", "Iron Boots", "Armor_Adult_HeavyBoot", 0, 2, 2) \
 X("Gleitstiefel", "Hover Boots", "Armor_Adult_HoverBoot", 0, 2, 3) \
 X("Deku-Stäbe", "Deku Sticks", "Item_DekuStick", 1, 3, 0) \
 X("Deku-Nüsse", "Deku Nuts", "Item_DekuNut", 1, 4, 3) \
 X("Bomben", "Bombs", "Item_Bomb", 1, 5, 1) \
 X("Krabbelminen", "Bombchus", "Item_Bombchu", 1, 6, 3) \
 X("Pfeile", "Arrows", "Item_Arrow_Normal", 1, 7, 2) \
 X("Deku-Kerne", "Deku Seeds", "Item_DekuSeed", 1, 4, 1) \
 X("Wundererbsen", "Magic Beans", "Item_MagicBean", 1, 4, 4) \
 X("Kokiri-Schwert", "Kokiri Sword", "Weapon_Sword_Kokiri", 0, 8, 4) \
 X("Riesenklinge", "Giant's Knife", "Weapon_Sword_Giant", 0, 8, 0) \
 X("Biggoron-Schwert", "Biggoron's Sword", "Weapon_Sword_Biggoron", 0, 8, 3) \
 X("Feenschleuder", "Fairy Slingshot", "Weapon_Range_SlingShot", 0, 9, 0) \
 X("Feenbogen", "Fairy Bow", "Weapon_Range_Bow", 0, 10, 3)
#define BGH30_COUNT 19
