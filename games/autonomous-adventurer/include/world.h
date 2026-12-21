#pragma once
#include <stdint.h>
#include <stddef.h>

namespace adventure {
enum Terrain : uint8_t { Forest, Plains, Marsh, Hills, Ruins, Town };
enum Event : uint8_t { Awoke, Travel, Forage, Beast, Victory, Wounded, Found, Rested, Trade, Retreat, Defeat, LevelUp, Hungry };
enum Intent : uint8_t { Explore, Recover, Supply, Return };
struct State {
    uint32_t magic, seed, rng, day, steps;
    int32_t x, y;
    uint16_t xp, gold, encounters;
    uint8_t hp, maxHP, food, level, gear, event, intent;
};
constexpr uint32_t MAGIC = 0x41445631;
inline uint32_t hash(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; return x ^ (x >> 16);
}
inline uint32_t random(State &s, uint32_t n) {
    s.rng = s.rng * 1664525U + 1013904223U;
    return n ? (s.rng >> 8) % n : 0;
}
inline uint8_t bound(int n, int lo, int hi) { return uint8_t(n < lo ? lo : n > hi ? hi : n); }
inline uint16_t add16(uint16_t n, unsigned add) { return uint16_t(add > 65535U - n ? 65535U : n + add); }
inline Terrain terrain(uint32_t seed, int32_t x, int32_t y) {
    if (!x && !y) return Town;
    uint32_t v = hash(seed ^ (uint32_t(x) * 0x9e3779b9U) ^ (uint32_t(y) * 0x85ebca6bU)) % 100;
    return v < 30 ? Forest : v < 56 ? Plains : v < 69 ? Hills : v < 79 ? Marsh : v < 93 ? Ruins : Town;
}
inline const char *terrainName(Terrain t) {
    static const char *names[] = {"Forest", "Plains", "Marsh", "Hills", "Ruins", "Village"};
    return names[t];
}
inline const char *eventName(uint8_t e) {
    static const char *names[] = {"A journey begins", "On the road", "Gathered food", "A beast appears", "Won a battle", "Wounded in battle", "Found a treasure", "Rested at camp", "Traded in town", "Retreated safely", "Rescued by villagers", "Gained a level", "Hunger takes its toll"};
    return e <= Hungry ? names[e] : "Unknown";
}
inline const char *intentName(uint8_t i) {
    static const char *names[] = {"Exploring", "Resting", "Seeking food", "Returning home"};
    return i <= Return ? names[i] : "Unknown";
}
inline State fresh(uint32_t seed) {
    State s{}; s.magic = MAGIC; s.seed = seed; s.rng = hash(seed); s.day = 1;
    s.hp = s.maxHP = 24; s.food = 12; s.level = 1; s.gold = 5; return s;
}
inline bool valid(const State &s) {
    return s.magic == MAGIC && s.day && s.level >= 1 && s.level <= 20 &&
        s.maxHP == 24 + (s.level - 1) * 3 && s.hp > 0 && s.hp <= s.maxHP &&
        s.food <= 30 && s.gear <= 5 && s.event <= Hungry && s.intent <= Return &&
        s.x >= -1000000 && s.x <= 1000000 && s.y >= -1000000 && s.y <= 1000000;
}
inline void gain(State &s, unsigned xp) {
    s.xp = add16(s.xp, xp);
    if (s.level < 20 && s.xp >= s.level * 12U) {
        s.xp -= s.level * 12U; ++s.level; s.maxHP += 3;
        s.hp = bound(s.hp + 3, 1, s.maxHP); s.event = LevelUp;
    }
}
inline void rescue(State &s) {
    if (s.hp) return;
    s.x = s.y = 0; s.hp = s.maxHP; s.food = 8;
    s.gold /= 2; s.intent = Explore; s.event = Defeat;
}
inline void cycleIntent(State &s) { s.intent = (s.intent + 1) % 4; }
inline void move(State &s, bool home) {
    if (home && (s.x || s.y)) {
        if (s.x) s.x += s.x > 0 ? -1 : 1;
        else s.y += s.y > 0 ? -1 : 1;
    } else {
        switch (random(s, 4)) {
        case 0: if (s.x < 1000000) ++s.x; break;
        case 1: if (s.x > -1000000) --s.x; break;
        case 2: if (s.y < 1000000) ++s.y; break;
        case 3: if (s.y > -1000000) --s.y; break;
        }
    }
}
inline void tick(State &s) {
    ++s.steps; if (s.steps % 12 == 0 && s.day < UINT32_MAX) ++s.day;
    if (s.steps % 3 == 0 && s.food) --s.food;
    Terrain t = terrain(s.seed, s.x, s.y);
    if (s.intent == Return && (s.x || s.y)) {
        move(s, true); s.event = Retreat;
    } else if (t == Town && (s.intent != Explore || s.hp < s.maxHP / 2 || s.food < 5 || random(s, 4) == 0)) {
        s.hp = s.maxHP; s.food = bound(s.food + 8, 0, 30);
        if (s.gold >= 20 + s.gear * 12 && s.gear < 5) { s.gold -= 20 + s.gear * 12; ++s.gear; }
        else if (s.gold >= 2) s.gold -= 2;
        s.event = Trade; s.intent = Explore;
    } else if (s.intent == Recover || (s.hp < s.maxHP / 3 && s.food > 3)) {
        s.hp = bound(s.hp + (s.food ? 5 : 1), 0, s.maxHP); s.event = Rested;
        if (s.hp == s.maxHP || !s.food) s.intent = Explore;
    } else if (s.intent == Supply || s.food < 4) {
        s.food = bound(s.food + 3 + random(s, 5), 0, 30); s.event = Forage;
        if (s.food >= 14) s.intent = Explore;
    } else {
        move(s, false); t = terrain(s.seed, s.x, s.y);
        uint32_t roll = random(s, 100);
        if (roll < 22 && t != Town) {
            s.encounters = add16(s.encounters, 1);
            unsigned threat = 2 + random(s, 5) + (t == Ruins ? 3 : 0);
            unsigned damage = threat > s.gear ? threat - s.gear : 1;
            s.hp = bound(int(s.hp) - int(damage), 0, s.maxHP);
            if (s.hp && random(s, 10) + s.level + s.gear >= 5) {
                s.gold = add16(s.gold, 2 + random(s, 8)); s.event = Victory; gain(s, 4);
            } else s.event = Wounded;
        } else if (roll < (t == Ruins ? 55U : 37U)) {
            s.gold = add16(s.gold, 3 + random(s, 12)); s.event = Found; gain(s, 2);
        } else if (roll < 56) {
            s.food = bound(s.food + 2 + random(s, 4), 0, 30); s.event = Forage;
        } else s.event = Travel;
    }
    if (!s.food && s.steps % 3 == 0) {
        s.hp = bound(int(s.hp) - 2, 0, s.maxHP); s.event = Hungry;
    }
    rescue(s);
}
}
