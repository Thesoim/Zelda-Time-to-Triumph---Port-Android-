/*
    Zelda Time to Triumph - Android port entry point
    Original game: Copyright (C) 2007-2009 Vincent Jouillat
*/
#include <SDL/SDL.h>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <sys/stat.h>
#include <unistd.h>

#include "Keyboard.h"
#include "Generique.h"
#include "Jeu.h"
#include "Carte.h"
#include "Encyclopedie.h"
#include "Poissons.h"
#include "Audio.h"
#include "../native/platform/platform.h"

static Keyboard* gKb = NULL;
static Jeu* gGame = NULL;

static int z3tContext() {
    if (!gKb) return z3t::CTX_SCREEN;
    if (gKb->getMode() == 3) return z3t::CTX_TITLE;      // main (title) screen
    if (gKb->getMode() != 0) return z3t::CTX_SCREEN;
    if (gGame && (gGame->getMenu() || gGame->getText())) return z3t::CTX_MENU;
    return z3t::CTX_GAME;
}

static void z3tAutosave() {
    if (!gKb || !gGame || gKb->getMode() != 0) return;
    Joueur* j = gGame->getJoueur();
    if (!j || j->getVie() <= 0 || gGame->getStop() || gGame->getTransition() || gGame->getText()) return;
    j->save();
}

int main(int argc, char** argv) {
    if (argc && argv);
    std::srand(std::time(NULL));
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) == -1) {
        printf("Could not load SDL : %s\n", SDL_GetError());
        exit(-1);
    }
#ifdef __ANDROID__
    { const char* base = SDL_AndroidGetInternalStoragePath(); if (base) chdir(base); }   // "data/" lives in the app's files dir
#endif
    mkdir("data", 0777);
    mkdir("data/save", 0777);
    SDL_ShowCursor(SDL_DISABLE);

    SDL_Surface* gpScreen = SDL_SetVideoMode(320, 240, 32, 0);

    Audio* gpAudio = new Audio();
    Jeu* gpJeu = new Jeu(gpAudio);
    Carte* gpCarte = new Carte(gpJeu);
    Encyclopedie* gpEncyclopedie = new Encyclopedie(gpJeu);
    Poissons* gpPoissons = new Poissons(gpJeu);
    Keyboard* gpKeyboard = new Keyboard(gpJeu, gpCarte, gpEncyclopedie, gpPoissons, gpScreen, 2, false);
    gpJeu->setKeyboard(gpKeyboard);
    Generique* gpGenerique = new Generique(gpJeu);
    gpJeu->setGenerique(gpGenerique);
    gpGenerique->initLogo();
    gKb = gpKeyboard; gGame = gpJeu;
    z3t::gContextFn = z3tContext;
    z3t::gAutosaveFn = z3tAutosave;

    bool gLoop = true;
    Uint32 lastAnimTime = SDL_GetTicks();

    while (gLoop) {
        if (gpKeyboard->gererClavier() == -1) gLoop = false;
        switch (gpKeyboard->getMode()) {
            case 0 : //jeu normal
                gpJeu->draw(gpScreen); break;
            case 1 : //disclamer
            case 2 : //logo
            case 3 : //titre
            case 14 : //générique score
            case 17 : //menu d'aide 1
            case 18 : //menu d'aide 2
            case 24 : //menu d'aide 3
            case 25 : //items de troc
            case 28 : //image de fin
                gpGenerique->draw(gpScreen); break;
            case 4 : //selection
                gpGenerique->drawSelection(gpScreen, gpKeyboard->getLigne(), 
                    gpKeyboard->getColonne()); break;
            case 6 : //options
                gpGenerique->drawOption(gpScreen, gpKeyboard->getLigneOption(),
                gpKeyboard->getVolume()/8, gpKeyboard->getVolson()/8); break;
            case 7 : //charger partie
                gpGenerique->drawCharger(gpScreen, gpKeyboard->getLigne(), 
                    gpKeyboard->getLigneVal()); break;
            case 8 : //générique intro
                gpGenerique->drawIntro(gpScreen, gpKeyboard->getIntro()); break;
            case 9 : //effacer partie
                gpGenerique->drawEffacerSave(gpScreen, gpKeyboard->getLigne(), 
                    gpKeyboard->getLigneVal()); break;
            case 10 : //générique début chez link
                gpGenerique->drawDebut(gpScreen); break;
            case 11 : //générique fin
                gpGenerique->drawFin(gpScreen); break;
            case 12 : //carte
            case 22 : //carte téléportation
                gpCarte->draw(gpScreen); break;
            case 13 : //encyclopédie des monstres
                gpEncyclopedie->draw(gpScreen); break;
            case 15 : //records
            case 19 : //rang 100%
            case 20 : //rang ultime
            case 21 : //rang de rapidité
                gpGenerique->drawRecord(gpScreen, gpKeyboard->getLigneRecord(),
                    gpKeyboard->getColonneRecord()); break;
            case 16 : //effacer record
                gpGenerique->drawEffacer(gpScreen, gpKeyboard->getLigneVal()); break;
            case 23 : //encyclopédie des poissons
                gpPoissons->draw(gpScreen); break;
            case 26 : //générique vers présent
            case 27 : //générique vers passé
                gpGenerique->drawToPresent(gpScreen); break;
            default : break;
        }
        
        SDL_Flip(gpScreen);

        if (SDL_GetTicks() < lastAnimTime + 20) SDL_Delay(lastAnimTime+20-SDL_GetTicks());
        lastAnimTime = SDL_GetTicks();
    }

    z3t::gContextFn = NULL; z3t::gAutosaveFn = NULL;
    gKb = NULL; gGame = NULL;
    delete gpPoissons;
    delete gpEncyclopedie;
    delete gpGenerique;
    delete gpKeyboard;
    delete gpCarte;
    delete gpJeu;
    delete gpAudio;
    SDL_Quit();
    exit(0);
    return 0;
}
