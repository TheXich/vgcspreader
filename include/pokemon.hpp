#ifndef _POKEMON_HPP_
#define _POKEMON_HPP_

#include <string>
#include <array>
#include <vector>
#include <tuple>
#include <math.h>
#include <cmath>
#include <mutex>

#include "stats.hpp"
#include "modifier.hpp"
#include "pokemondb.hpp"
#include "types.hpp"
#include "abilities.hpp"
#include "item.hpp"
#include "defenseresult.hpp"
#include "attackresult.hpp"
#include "move.hpp"
#include <QDebug>

class Turn;

// defense_modifier: HP%, mod_DEF, mod_SPDEF, tera_type, terastallized, sword_of_ruin, beads_of_ruin, tablets_of_ruin, vessel_of_ruin, helping_hand, friend_guard, protect, reflect, light_screen, aurora_veil
typedef std::tuple<float, int16_t, int16_t, Type, bool, bool, bool, bool, bool, bool, bool, bool, bool, bool, bool> defense_modifier;
// attack_modifier: mod_ATK, mod_SPATK, tera_type, terastallized, tablets_of_ruin, vessel_of_ruin, sword_of_ruin, beads_of_ruin, helping_hand, friend_guard, protect, reflect, light_screen, aurora_veil
typedef std::tuple<int16_t, int16_t, Type, bool, bool, bool, bool, bool, bool, bool, bool, bool, bool, bool> attack_modifier;
typedef std::pair<DefenseResult, AttackResult> FinalResult;

class EVCalculationInput;

enum Priority {
    PRIORITY_DEFENSE,
    PRIORITY_ATTACK
};

// HP goals: optional HP-number targets the defensive search tries to hit (bitmask, see Pokemon::hpGoalsMet)
enum HPGoal : unsigned int {
    HP_GOAL_NONE       = 0,
    HP_GOAL_SUBSTITUTE = 1 << 0, // HP = 4n+1: one more Substitute (cost floor(HP/4), needs HP > cost)
    HP_GOAL_LEFTOVERS  = 1 << 1, // HP = 16n: max Leftovers recovery (floor(HP/16))
    HP_GOAL_SITRUS     = 1 << 2, // HP even: Super Fang leaves exactly 50% so Sitrus Berry activates
    HP_GOAL_GRASSY     = 1 << 3, // HP = 16n: max Grassy Terrain recovery (floor(HP/16))
    HP_GOAL_BURN       = 1 << 4, // HP = 16n-1: min burn damage (floor(HP/16))
    HP_GOAL_LEECH_SEED = 1 << 5, // HP = 8n-1: min Leech Seed damage (floor(HP/8))
    HP_GOAL_COUNT      = 6
};

enum Status {
    NO_STATUS,
    BURNED,
    POISONED,
    PARALYZED
};

class Pokemon {
    private:
        static const float type_matrix[18][18]; //C STYLE FOR CONVENIENCE

        unsigned int pokedex_number;
        Stats stats;
        std::vector<std::array<uint8_t, 6>> base;
        std::array<uint16_t, 6> total;
        std::array<uint16_t, 6> boosted;
        std::vector<std::array<Ability, 3>> possible_abilities;
        Ability ability;
        Item item;
        float current_hp_percentage;
        std::vector<std::array<Type, 2>> types;
        Status status;
        bool grounded;
        unsigned int formes_number;
        unsigned int form;
        Type tera_type;
        bool terastallized;
        static std::mutex buffer_mutex;
        static std::mutex result_mutex;
        bool abort_calculation; //this variable is needed to request a stop for the resistMove function
        std::vector<float> def_roll_thresholds; // per-turn max allowed KO prob (0=survive all, 6.25=survive 93.75%, ...)
        std::vector<float> atk_roll_thresholds; // per-turn min required KO prob (100=KO all, 93.75=KO 93.75%, ...)
        unsigned int hp_goals; // HPGoal bitmask the defensive search tries to satisfy

        // Per-turn field ability flags (set before each damage call)
        bool ruin_sword;    // Sword of Ruin active: ×0.75 to this Pokémon's DEF
        bool ruin_beads;    // Beads of Ruin active: ×0.75 to this Pokémon's SpDef
        bool ruin_tablets;  // Tablets of Ruin active: ×0.75 to this Pokémon's ATK
        bool ruin_vessel;   // Vessel of Ruin active: ×0.75 to this Pokémon's SpAtk
        bool helping_hand;  // Helping Hand active: ×1.5 to moves used by this Pokémon
        bool friend_guard;  // Friend Guard active (ally ability): ×0.75 to damage received by this Pokémon
        bool protect;       // this Pokémon used Protect: it takes no damage unless the move goes through it (Unseen Fist)
        bool reflect;       // Reflect up on this Pokémon's side: ×2732/4096 to physical damage received
        bool light_screen;  // Light Screen up on this Pokémon's side: ×2732/4096 to special damage received
        bool aurora_veil;   // Aurora Veil up on this Pokémon's side: ×2732/4096 to both physical and special damage received

        void calculateTotal();
        std::vector<int> getDamage(const Pokemon& theAttacker, Move theMove) const;
        float calculateWeatherModifier(const Move& theMove) const;
        unsigned int calculateTerrainModifier(const Pokemon& theAttacker, const Move& theMove) const;
        float calculateStabModifier(const Pokemon& theAttacker, const Move& theMove) const;
        float calculateTargetModifier(const Move& theMove) const;
        float calculateCritModifier(const Move& theMove) const;
        float calculateBurnModifier(const Pokemon& theAttacker, const Move& theMove) const;
        float calculateOtherModifier(const Pokemon& theAttacker, const Move& theMove) const;
        float calculateTypeModifier(const Pokemon& theAttacker, const Move& theMove) const;

        int pokeRound(const float theValue) const;
        uint16_t calculateAttackInMove(const Pokemon& theAttacker, const Move& theMove) const;
        uint16_t calculateDefenseInMove(const Move& theMove) const;
        unsigned int calculateMoveBasePowerInAttack(const Pokemon& theAttacker, const Move& theMove) const;
        void calculateMoveTypeInAttack(const Pokemon& theAttacker, Move& theMove) const;

        DefenseResult resistMove(const std::vector<Turn>& theTurn, const std::vector<defense_modifier>& theDefModifiers);
        AttackResult koMove(const std::vector<Turn>& theTurn, const std::vector<Pokemon>& theDefendingPokemon, const std::vector<attack_modifier>& theAtkModifier);
        void recomputeDefenseDisplay(DefenseResult& theResult, const unsigned int theIndex, const std::vector<Turn>& theTurn, const std::vector<defense_modifier>& theDefModifiers) const;
        void recomputeAttackDisplay(AttackResult& theResult, const unsigned int theIndex, const std::vector<Turn>& theTurn, const std::vector<Pokemon>& theDefendingPokemon, const std::vector<attack_modifier>& theAtkModifier) const;
        void recursiveDamageCalculation(Pokemon theDefendingPokemon, std::vector<int>& theIntVector, std::vector<bool>& theBerryVector, std::vector<std::pair<Pokemon, Move>>& theVector, const unsigned int theHitNumber, std::vector<std::pair<Pokemon, Move>>::iterator& it) const;
        uint8_t calculateEVSNextStat(Pokemon thePokemon, const Stats::Stat& theStat, const unsigned int theStartingEVS) const;
        std::pair<std::vector<std::tuple<uint8_t, uint8_t, uint8_t>>, std::vector<std::tuple<uint8_t, uint8_t, uint8_t>>> resistMoveLoop(const std::vector<Turn>& theTurn, const std::vector<defense_modifier>& theDefModifiers, const bool isSimplified, const Move::Category simplifiedType, const bool applyHPGoals); //returns a pair because the two vectors are used for two different euristhics
        void resistMoveLoopThread(Pokemon theDefender, const std::vector<Turn>& theTurn, std::vector<std::tuple<uint8_t, uint8_t, uint8_t>>& theResult, const std::vector<defense_modifier>& theDefModifiers, std::vector<std::vector<float>>& theResultBuffer, const unsigned int theAssignableEVS); //IS THIS A MONSTER? YES IT IS, FORGIVE ME

    public:
        static PokemonDB db;

        Pokemon() = delete;
        Pokemon(const unsigned int thePokedexNumber, const Stats& theStats = Stats());

        void setLevel(const uint8_t theLevel) { stats.setLevel(theLevel); calculateTotal(); }
        void setNature(const Stats::Nature& theNature) { stats.setNature(theNature); calculateTotal(); }
        void setAllIV(const uint8_t hp, const uint8_t atk, const uint8_t def, const uint8_t spatk, const uint8_t spdef, const uint8_t spe) { stats.setAllIV(hp, atk, def, spatk, spdef, spe); calculateTotal(); }
        void setIV(const Stats::Stat theStat, const uint8_t theValue) { stats.setIV(theStat, theValue); calculateTotal(); }
        void setAllEV(const uint8_t hp, const uint8_t atk, const uint8_t def, const uint8_t spatk, const uint8_t spdef, const uint8_t spe) { stats.setAllEV(hp, atk, def, spatk, spdef, spe); calculateTotal(); }
        void setEV(const Stats::Stat theStat, const uint8_t theValue) { stats.setEV(theStat, theValue); calculateTotal(); }
        void setAllModifier(const int16_t atk, const int16_t def, const int16_t spatk, const int16_t spdef, const int16_t spe) { stats.setAllModifier(atk, def, spatk, spdef, spe); calculateTotal(); }
        void setModifier(const Stats::Stat theStat, const int16_t theValue) { stats.setModifier(theStat, theValue); calculateTotal(); }
        void setStatus(const Status theStatus) { status = theStatus; }
        void setCurrentHPPercentage(const float theHPPercentage) { if( theHPPercentage <= 100 ) current_hp_percentage = theHPPercentage; else current_hp_percentage = 100;  }
        void setPossibleAbilities(const std::vector<std::array<Ability, 3>> thePossibleAbilities) { possible_abilities = thePossibleAbilities; }
        void setAbility(const Ability theAbility) { ability = theAbility; }
        void setItem(const Item theItem) { item = theItem; calculateTotal(); }
        void setType(const unsigned int theIndex, const Type& theType) { types[form][theIndex] = theType; }
        void setGrounded(const bool theValue) { grounded = theValue; }
        void setForm(const unsigned int theForm) { if( theForm < formes_number ) { form = theForm; ability = possible_abilities[form][0]; calculateTotal(); } }
        void setTeraType(const Type theType) { tera_type = theType; }
        void setTerastallized(const bool value) { terastallized = value; }
        void setRuinSword(const bool v) { ruin_sword = v; }
        void setRuinBeads(const bool v) { ruin_beads = v; }
        void setRuinTablets(const bool v) { ruin_tablets = v; }
        void setRuinVessel(const bool v) { ruin_vessel = v; }
        void setHelpingHand(const bool v) { helping_hand = v; }
        void setFriendGuard(const bool v) { friend_guard = v; }
        void setProtect(const bool v) { protect = v; }
        void setReflect(const bool v) { reflect = v; }
        void setLightScreen(const bool v) { light_screen = v; }
        void setAuroraVeil(const bool v) { aurora_veil = v; }
        void abortCalculation() { abort_calculation = true; }

        unsigned int getPokedexNumber() const { return pokedex_number; }
        uint8_t getLevel() const { return stats.getLevel(); }
        uint8_t getIV(const Stats::Stat& theStat) const { return stats.getIV(theStat); }
        uint8_t getEV(const Stats::Stat& theStat) const { return stats.getEV(theStat); }
        uint8_t getBaseStat(const Stats::Stat& theStat) const { return base[form][theStat]; }
        uint16_t getStat(const Stats::Stat& theStat) const { return total[theStat]; }
        uint16_t getBoostedStat(const Stats::Stat& theStat) const { return boosted[theStat]; }
        Stats::Nature getNature() const { return stats.getNature(); }
        Status getStatus() const { return status; }
        std::vector<std::array<Type, 2>> getTypes() const { return types; }
        float getCurrentHPPercentage() const { return current_hp_percentage; }
        uint16_t getCurrentHP() const { return ( boosted[Stats::HP] * current_hp_percentage ) / 100; }
        std::vector<std::array<Ability, 3>> getPossibleAbilities() const { return possible_abilities; }
        Ability getAbility() const { return ability; }
        int16_t getModifier(Stats::Stat theStat) const { return stats.getModifier(theStat); }
        Item getItem() const { return item; }
        bool isGrounded() const { return grounded; }
        unsigned int getForm() const { return form; }
        unsigned int getFormesNumber() const { return formes_number; }
        Type getTeraType() const { return tera_type; }
        bool isTerastallized() const { return terastallized; }
        bool getRuinSword() const { return ruin_sword; }
        bool getRuinBeads() const { return ruin_beads; }
        bool getRuinTablets() const { return ruin_tablets; }
        bool getRuinVessel() const { return ruin_vessel; }
        bool getHelpingHand() const { return helping_hand; }
        bool getFriendGuard() const { return friend_guard; }
        bool getProtect() const { return protect; }
        bool getReflect() const { return reflect; }
        bool getLightScreen() const { return light_screen; }
        bool getAuroraVeil() const { return aurora_veil; }
        float getDEFTier() const;
        float getSPDEFTier() const;

        std::vector<int> getDamageInt(const Turn& theTurn) const;
        std::vector<float> getDamagePercentage(const Turn& theTurn) const;
        float getKOProbability(const Turn& theTurn) const;
        FinalResult calculateEVSDistrisbution(const EVCalculationInput& theInput); //this function is generally not thread safe, we call it in a separate thread but we know what we're doing :D
        int outspeedPokemon(const std::vector<Pokemon>& theVector);

        static unsigned int hpGoalsMet(const unsigned int theGoals, const unsigned int theHP); //subset of theGoals that theHP satisfies
};

class EVCalculationInput { //this class is here to encapsulate the input for the evs distribution calculation function (which has 6 arguments and Qtconcurrent does not like it
    public:
        std::vector<Turn> def_turn;
        std::vector<Turn> atk_turn;
        std::vector<Pokemon> defending_pokemon;
        std::vector<attack_modifier> atk_modifier;
        std::vector<defense_modifier> def_modifier;
        Priority priority;
        std::vector<float> def_roll_thresholds; // per-turn max KO prob allowed (empty = all 0.0)
        std::vector<float> atk_roll_thresholds; // per-turn min KO prob required (empty = all 100.0)
        unsigned int hp_goals = HP_GOAL_NONE; // HPGoal bitmask
};

#endif
