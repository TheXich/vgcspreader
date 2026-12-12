#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include <vector>

#include <QDialog>
#include <QGroupBox>
#include <QComboBox>
#include <QLabel>
#include <QSpinBox>
#include <QGridLayout>
#include <QPushButton>
#include <QTableWidget>
#include <QFutureWatcher>

#include "defensemovewindow.hpp"
#include "attackmovewindow.hpp"
#include "resultwindow.hpp"
#include "alertwindow.hpp"
#include "presetwindow.hpp"
#include "savedcalcwindow.hpp"
#include "turn.hpp"
#include "pokemon.hpp"
#include "regulation.hpp"
#include "tinyxml2.h"

typedef std::tuple<QString, Turn, defense_modifier> Preset;

struct SavedCalculation {
    QString name;
    int species;
    int form;
    int type1, type2;
    int nature;
    int ability;
    int item;
    std::array<int, 6> ivs;  // HP, ATK, DEF, SPATK, SPDEF, SPE
    std::array<int, 6> evs;
    std::vector<Turn> turns_def;
    std::vector<defense_modifier> modifiers_def;
    std::vector<Turn> turns_atk;
    std::vector<attack_modifier> modifiers_atk;
    std::vector<Pokemon> defending_pokemons_in_attack;
};

class MainWindow : public QDialog {
    Q_OBJECT

    private slots:
        void setDefendingPokemonSpecies(int index);
        void setDefendingPokemonForm(int index);
        void setButtonClickable(int row, int column);
        void eraseMove(bool checked);
        void addPreset(bool checked);
        void solveMoveDefense();
        void solveMoveAttack();
        void openMoveWindow(bool checked);
        void openMoveWindowEdit(bool checked);
        void moveTabChanged(int index);
        void clear(QAbstractButton* theButton);
        void calculate();
        void calculateStart();
        void calculateStop();
        void calculateFinished();
        void openSaveCalcDialog(bool checked);
        void openLoadCalcWindow(bool checked);
        void setRegulation(int index);

    private:
        struct HPGoalCheckbox { HPGoal goal; const char* object_name; const char* label; const char* tooltip; };
        static const std::vector<HPGoalCheckbox>& hpGoalCheckboxes();
        unsigned int getHPGoals() const; //HPGoal bitmask of the checked "Optimize HP for:" boxes
        DefenseMoveWindow* defense_move_window;
        AttackMoveWindow* attack_move_window;
        ResultWindow* result_window;
        AlertWindow* alert_window;
        PresetWindow* preset_window;
        SavedCalcWindow* saved_calc_window;

        QFutureWatcher<void> future_watcher;
        QFuture<FinalResult> future;
        Pokemon* selected_pokemon; //here because when i calculate damages i need this, but it can be done better (see calculate() for explanation)

        QGroupBox* defending_groupbox;
        QGroupBox* moves_groupbox;
        QDialogButtonBox* bottom_buttons;

        std::vector<QString> species_names;
        std::vector<QString> types_names;
        std::vector<QString> natures_names;
        std::vector<QString> abilities_names;
        std::vector<QString> items_names;
        std::vector<QString> moves_names;
        std::vector<QString> forms_names;

        std::vector<Turn> turns_def;
        std::vector<Turn> turns_atk;
        std::vector<defense_modifier> modifiers_def;
        std::vector<attack_modifier> modifiers_atk;
        std::vector<Pokemon> defending_pokemons_in_attack;
        std::vector<float> thresholds_def;
        std::vector<float> thresholds_atk;

        void createDefendingPokemonGroupBox();
        void createMovesGroupBox();
        void openMoveWindowDefense();
        void openMoveWindowAttack();
        void openMoveWindowEditDefense();
        void openMoveWindowEditAttack();
        void applyRegulationLists(); //rebuilds every species and item list so they match the selected format
        void switchToNationalDexIfIllegal(const int theDex, const int theForm, const int theItem = 0); //keeps loaded data usable when it does not belong to the selected format
        void LoadPresetsFromFile();
        void LoadSavedCalcsFromFile();
        void clearAll();

    protected:
        void reject();

    public:
        std::vector<Preset> presets; //HERE BECAUSE THIS PROGRAM IS A MESS
        tinyxml2::XMLDocument xml_preset; //THIS TOO
        std::vector<SavedCalculation> saved_calculations;
        tinyxml2::XMLDocument xml_saves;

        MainWindow();

        const std::vector<QString>& getSpeciesNames() const { return species_names; }
        const std::vector<QString>& getFormsNames() const { return forms_names; }
        const std::vector<QString>& getNaturesNames() const { return natures_names; }
        const std::vector<QString>& getAbilitiesNames() const { return abilities_names; }
        const std::vector<QString>& getTypesNames() const { return types_names; }
        const std::vector<QString>& getItemsNames() const { return items_names; }
        const std::vector<QString>& getMovesNames() const { return moves_names; }
        void addDefenseTurn(const Turn& theTurn, const defense_modifier& theModifier);
        void addAttackTurn(const Turn& theTurn, const Pokemon& theDefendingPokemon, const attack_modifier& theModifier);
        void addAsPreset(const QString& theName, const Turn& theTurn, const defense_modifier& theDefModifier);
        void solveMovePreset(const int index);
        void addAsSavedCalc(const QString& theName);
        void restoreFromSavedCalc(int index);

        //MISC
        static QString retrieveFormName(const int species, const int form);
        static bool isGMaxForm(int dex, int form);
        static void populateFormCombo(QComboBox* combo, int dex, int form_count);
        static void populateFormComboAndSelectFirst(QComboBox* combo, int dex, int form_count);
        static void setFormComboByFormIdx(QComboBox* combo, int form_idx);

        static void populateSortedComboBox(QComboBox* combo, const std::vector<QString>& names);
        static void populateSortedSpeciesComboBox(QComboBox* combo, const std::vector<QString>& names); //same, but hides the species banned by the current regulation
        static void populateSortedItemsComboBox(QComboBox* combo, const std::vector<QString>& names); //same, but hides the items banned by the current regulation
        static void setComboByOriginalIdx(QComboBox* combo, int originalIdx);
        static Move::Weather abilityToWeather(Ability ability);

        //PERSISTENCE
        static std::string userDataFilePath(const QString& theFileName); //absolute path inside the per-user data folder, migrating any file left behind by older versions
};

#endif // MAINWINDOW_HPP
