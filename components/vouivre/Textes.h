// Tous les textes, en français et en anglais, dans le même ordre. 26 caractères au plus ; « 0 » est remplacé par un chiffre dans T_COEUR, T_MONDE et T_BUT.
#pragma once
namespace V{
enum{T_NOM=0,T_PHRASE=5,T_COEUR=10,T_GARDIEN,T_LIBRE,T_SERIE,T_NEUF,T_CHOIX,T_VOL,T_LANGUE,T_RECORD,T_VOLUME,T_MONDE,T_CIEL,T_BUT,T_PORTE,T_PUR,T_VIE,T_SCORE,T_SUITE,T_CHUTE,T_ENCORE,T_TITRE,T_FIN,T_PAUSE=T_FIN+11,T_REPRENDRE,T_QUITTER,T_NB};
#define Z "\0"
static const char TEXTE_FR[]=
  "L'Aube sur les Crêtes" Z "L'Archipel d'Azur" Z "Les Gorges Rouges" Z "La Nuit Boréale" Z "Le Coeur de Cendre" Z
  "La vouivre s'éveille." Z "Le vent porte au large." Z "La terre s'est ouverte." Z "Même la nuit se consume." Z "Ici tout a commencé." Z
  "Coeur purifié ! Reste 0" Z "Le gardien s'éveille !" Z "Le ciel est libre !" Z "Série d'anneaux !" Z
  "Nouvelle épopée" Z "Choisir un monde" Z "Vol libre" Z "English" Z "Record " Z "Volume " Z "Monde 0" Z "Le ciel est à toi." Z "Purifie les 0 coeurs" Z
  "Franchis le portail d'or" Z "Monde purifié" Z "Vitalité x20  " Z "Score " Z "A : continuer" Z "La vouivre est tombée" Z "Reprendre ce monde" Z "Écran titre" Z
  "Le coeur s'est éteint." Z "Sur cinq mondes, le vent" Z "reprend son chant." Z Z "La cavalière et sa bête" Z "n'ont plus qu'à voler." Z Z
  "Un jeu écrit par Claude" Z "pour la Gamebuino META" Z Z "Merci d'avoir joué." Z "Pause" Z "Reprendre" Z "Quitter le jeu";
static const char TEXTE_EN[]=
  "Dawn over the Ridges" Z "The Azure Archipelago" Z "The Red Gorges" Z "The Boreal Night" Z "The Heart of Ash" Z
  "The wyvern awakens." Z "The wind blows seaward." Z "The earth split open." Z "Even the night burns." Z "Here it all began." Z
  "Heart purified! 0 left" Z "The guardian awakens!" Z "The sky is free!" Z "Ring streak!" Z
  "New adventure" Z "Choose a world" Z "Free flight" Z "Français" Z "Best " Z "Volume " Z "World 0" Z "The sky is yours." Z "Purify the 0 hearts" Z
  "Enter the golden portal" Z "World purified" Z "Vitality x20  " Z "Score " Z "A: continue" Z "The wyvern has fallen" Z "Retry this world" Z "Title screen" Z
  "The heart has gone out." Z "Over five worlds, the wind" Z "sings once more." Z Z "The rider and her wyvern" Z "need only fly." Z Z
  "A game written by Claude" Z "for the Gamebuino META" Z Z "Thank you for playing." Z "Pause" Z "Resume" Z "Quit game";
#undef Z
}
