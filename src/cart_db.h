#pragma once
/* Cartridge facts the image does not carry: identified by the CRC32 of the
 * whole image (zlib), as Genesis Plus GX does. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>

/* Cartridges by CRC32 of the image, from the game list of Genesis Plus GX
 * (core/cart_hw/sms_cart.c): the Codemasters mapper; Game Gear images of
 * Master System games, which the Game Gear runs in its SMS mode; games for
 * PAL consoles. */
static const uint32_t codies_crc[] = {
    0x29822980u, // Cosmic Spacehead
    0x8813514Bu, // Excellent Dizzy Collection, The [Proto]
    0xB9664AE1u, // Fantastic Dizzy
    0xA577CE46u, // Micro Machines
    0xEA5C3A6Fu, // Dinobasher - Starring Bignose the Caveman [Proto]
    0xAA140C9Cu, // Excellent Dizzy Collection, The [SMS-GG]
    0xC888222Bu, // Fantastic Dizzy [SMS-GG]
    0x6CAA625Bu, // Cosmic Spacehead [GG]
    0x152F0DCCu, // Drop Zone
    0x5E53C7F7u, // Ernie Els Golf
    0xD9A7F170u, // Man Overboard!
    0xF7C524F6u, // Micro Machines [GG]
    0xC21E6CD0u, // Micro Machines [GG] [Proto]
    0xDBE8895Cu, // Micro Machines 2 - Turbo Tournament
    0xC1756BEEu, // Pete Sampras Tennis
    0xC597BA5Du, // Pete Sampras Tennis (US)
    0x72981057u, // CJ Elephant Fugitive
    0x3ACE6335u, // CJ Elephant Fugitive [Proto]
    0x2306AAF4u, // Dinobasher - Starring Bignose the Caveman [GG] [Proto]
};
static const uint32_t ggms_crc[] = {
    0xAA140C9Cu, // Excellent Dizzy Collection, The [SMS-GG]
    0xC888222Bu, // Fantastic Dizzy [SMS-GG]
    0x59840FD6u, // Castle of Illusion - Starring Mickey Mouse [SMS-GG]
    0xCC521975u, // Cave Dude [Proto] [SMS-GG]
    0x1D93246Eu, // Olympic Gold [A][SMS-GG]
    0xA2F9C7AFu, // Olympic Gold [B][SMS-GG]
    0x01EAB89Du, // Out Run Europa [SMS-GG]
    0xF037EC00u, // Out Run Europa (US) [SMS-GG]
    0xE5F789B9u, // Predator 2 [SMS-GG]
    0x311D2863u, // Prince of Persia [A][SMS-GG]
    0x45F058D6u, // Prince of Persia [B][SMS-GG]
    0x56201996u, // R.C. Grand Prix [SMS-GG]
    0x10DBBEF4u, // Super Kick Off [SMS-GG]
    0xC8381DEFu, // Taito Chase H.Q [SMS-GG]
    0xDA8E95A9u, // WWF Wrestlemania Steel Cage Challenge [SMS-GG]
    0x6630E5FDu, // Aerial Assault (TW) [SMS-GG]
    0x6F8E46CFu, // Alex Kidd in Miracle World (TW) [SMS-GG]
    0x5E4B454Eu, // Argos no Juujiken (TW) [SMS-GG]
    0x98F64975u, // Black Belt (TW) [SMS-GG]
    0x9942B69Bu, // Castle of Illusion - Starring Mickey Mouse (J) [SMS-GG]
    0x55F929CEu, // Choplifter (TW) [SMS-GG]
    0xAD9FF469u, // Cyber Shinobi, The (TW) [SMS-GG]
    0xFB163003u, // Doki Doki Penguin Land - Uchuu-Daibouken (TW) [SMS-GG]
    0xF4F848C2u, // Double Dragon (TW) [SMS-GG]
    0x96E16FE4u, // E-SWAT [v1] (TW) [SMS-GG]
    0xB948752Eu, // Final Bubble Bobble (TW) [SMS-GG]
    0x44136A72u, // Forgotten Worlds (TW) [SMS-GG]
    0x6FE448A5u, // Great Basketball (TW) [SMS-GG]
    0xB6207F0Du, // Hokuto no Ken (TW) [SMS-GG]
    0x4762E022u, // Kung Fu Kid (TW) [SMS-GG]
    0x7EAED675u, // Lord of Sword (TW) [SMS-GG]
    0x3382D73Fu, // Olympic Gold (TW) [SMS-GG]
    0x354BEE78u, // Paperboy [v1] (TW) [SMS-GG]
    0xCAFD2D83u, // Prince of Persia (TW) [SMS-GG]
    0xCACDF759u, // Quartet (TW) [SMS-GG]
    0xE532716Fu, // R-Type (TW) [SMS-GG]
    0x9C76FB3Au, // Rastan Saga (J) [SMS-GG]
    0x7D59283Bu, // Scramble Spirits (TW) [SMS-GG]
    0x89EFCC22u, // Secret Command (TW) [SMS-GG]
    0xD0263024u, // Seishun Scandal (TW) [SMS-GG]
    0xAB67C6BDu, // Shadow Dancer - The Secret Of Shinobi (TW) [SMS-GG]
    0xAC2EA669u, // Shadow of the Beast (TW) [SMS-GG]
    0x63A7F906u, // Strider (TW) [SMS-GG]
    0xD282EF71u, // Submarine Attack (TW) [SMS-GG]
    0x7BB81E3Du, // Taito Chase H.Q (J) [SMS-GG]
    0x98CF1254u, // Thunder Blade (TW) [SMS-GG]
};

/* Master System games made for 50 Hz: they need the PAL timing (REGION_EUROPE
 * in the list), on a 60 Hz console they run 1.2 times too fast. */
static const uint32_t pal_crc[] = {
    0x29822980u, // Cosmic Spacehead
    0x8813514Bu, // Excellent Dizzy Collection, The [Proto]
    0xB9664AE1u, // Fantastic Dizzy
    0xA577CE46u, // Micro Machines
    0x72420F38u, // Addams Family, The
    0x2D48C1D3u, // Back to the Future Part III
    0x1CBB7BF1u, // Battlemaniacs (BR)
    0x1B10A951u, // Bram Stoker's Dracula
    0xC0E25D62u, // California Games II
    0x45C50294u, // Jogos de Verao II (BR)
    0xC9DBF936u, // Home Alone
    0xA109A6FEu, // Power Strike II
    0x0047B615u, // Predator2
    0xF42E145Cu, // Quest for the Shaven Yak Starring Ren Hoek & Stimpy (BR)
    0x9F951756u, // RoboCop 3
    0xF8176918u, // Sensible Soccer
    0x1575581Du, // Shadow of the Beast
    0x96B3F29Eu, // Sonic Blast (BR)
    0x5B3B922Cu, // Sonic the Hedgehog 2 [V0]
    0xD6F2BFCAu, // Sonic the Hedgehog 2 [V1]
    0xCA1D3752u, // Space Harrier [50 Hz]
    0x85CFC9C9u, // Taito Chase H.Q.
    0x332A847Du, // NBA Jam [Proto]
};

static inline bool cart_crc_listed(const uint32_t *list, size_t count, uint32_t crc) {
    for (size_t i = 0; i < count; ++i)
        if (list[i] == crc) return true;
    return false;
}

/* The region tag of a file name: "Alien 3 (Europe).sms", "... (Europe, Brazil)
 * (En).sms" (No-Intro), "(E)", "(EB)" (GoodTools).  A game sold in Europe and
 * not in a 60 Hz country was made for PAL consoles; "(USA, Europe)", "(UE)"
 * and names without a tag are not such. */
static inline bool cart_name_is_pal(const char *name) {
    static const char *const pal[] = { "Europe", "E", "EB" };
    static const char *const ntsc[] = { "USA", "Japan", "Korea", "Taiwan", "Asia" };
    for (const char *p = strchr(name, '('); p; p = strchr(p, '(')) {
        const char *const end = strchr(++p, ')');
        if (!end) break;
        bool in_europe = false, in_ntsc = false;
        while (p < end) { // the regions of this pair of brackets
            while (p < end && *p == ' ') ++p;
            size_t n = 0;
            while (p + n < end && p[n] != ',') ++n;
            for (size_t i = 0; i < sizeof(pal) / sizeof(*pal); ++i)
                if (strlen(pal[i]) == n && !strncasecmp(p, pal[i], n)) in_europe = true;
            for (size_t i = 0; i < sizeof(ntsc) / sizeof(*ntsc); ++i)
                if (strlen(ntsc[i]) == n && !strncasecmp(p, ntsc[i], n)) in_ntsc = true;
            p += n;
            if (p < end) ++p; // the comma
        }
        if (in_europe) return !in_ntsc;
    }
    return false;
}

/* zlib CRC32 (reflected 0xEDB88320) with a 16-entry nibble table */
static inline uint32_t cart_crc32(const uint8_t *p, size_t n) {
    static const uint32_t nibble[16] = {
        0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu, 0x76DC4190u, 0x6B6B51F4u,
        0x4DB26158u, 0x5005713Cu, 0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu,
        0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu,
    };
    uint32_t crc = 0xFFFFFFFFu;
    while (n--) {
        crc ^= *p++;
        crc = (crc >> 4) ^ nibble[crc & 15u];
        crc = (crc >> 4) ^ nibble[crc & 15u];
    }
    return ~crc;
}
