// Textes de la fenêtre du lanceur (français / anglais, selon la langue du système) : tous dans textes.cpp.
#pragma once

namespace wk {

enum Texte {
    T_TitreFenetre, T_Marque, T_SousMarque,
    // Accueil
    T_Bienvenue, T_AccueilIntro, T_AccueilEtape1, T_AccueilEtape2, T_AccueilEtape3, T_AccueilNote, T_Commencer,
    // Choix des fichiers
    T_ChoixTitre, T_ChoixIntro, T_SlotJeu, T_SlotMaj, T_SlotJeuAide, T_SlotMajAide, T_AucunFichier, T_Parcourir,
    T_JeuDeBase, T_MiseAJour2, T_Retour, T_Continuer, T_DialogueJeu, T_DialogueMaj, T_FichierRefuse,
    T_ErrNonStfs, T_ErrAutreJeu, T_ErrNiJeuNiMaj, T_ErrIllisible, T_ErrTronque, T_ErrMajVersion, T_ErrInverseJeu,
    T_ErrInverseMaj, T_ErrDossierMixte, T_ErrDossier, T_ErrVersionImage,
    // Vérification
    T_VerifTitre, T_VerifFichiers, T_VerifDejaPrepare, T_VerifEspace, T_VerifEspaceBas, T_VerifOutils, T_VerifExtraction,
    T_VerifVersion, T_VerifOk, T_VerifOkDetail, T_LancerRecompilation, T_VerifEchec, T_MauvaiseCopieDetail, T_ShaImage,
    T_AutresFichiers, T_OuvrirJournal, T_Detail,
    // Progression
    T_ProgTitre, T_ProgIntro, T_EtOutils, T_EtPreparation, T_EtXenon, T_EtImports, T_EtConfiguration, T_EtCompilation,
    T_EtInstallation, T_TempsRestant, T_TempsMin, T_TempsMoinsMin, T_Calcul, T_ProgEchec, T_Reessayer, T_ProgFini,
    // Réglages
    T_Reglages, T_OuvrirDossier, T_OngletAffichage, T_OngletImage, T_OngletSonManette, T_OngletClavier, T_Enregistrer, T_Defauts,
    T_Mode, T_ModeAide, T_ModeFenetre, T_ModePleinEcran, T_ModeSansBordure, T_Taille, T_TailleAide, T_Vsync, T_VsyncAide,
    T_Cadence, T_CadenceAide, T_Illimitee, T_CadenceEcran, T_Oui, T_Non, T_Sauvegardes, T_EtatIps, T_EtatCopies, T_EtatCopie, T_EtatSansCopie, T_EtatAJour, T_EtatARecompiler,
    T_AideChoisir, T_AideQuitter, T_AideChanger, T_AideEnregistrer, T_Echelle, T_EchelleAide,
    T_AaAucun, T_Msaa, T_MsaaAide, T_MsaaAuto, T_Active, T_Desactive, T_Agrandissement, T_AgrandissementAide, T_AgrLineaire, T_Nettete, T_NetteteAide, T_Luminosite, T_LuminositeAide, 
    T_Volume, T_VolumeAide, T_Vibrations, T_VibrationsAide,
    T_PasserLogos, T_PasserLogosAide, T_Langue, T_LangueAide, T_LangueAuto, 
    T_ClavierAide, T_ParDefaut, T_AppuyerTouche, T_Reinitialiser,
    T_CmdA, T_CmdB, T_CmdX, T_CmdY, T_CmdStart, T_CmdBack, T_CmdLb, T_CmdRb, T_CmdLt, T_CmdRt, T_CmdHaut, T_CmdBas,
    T_CmdGauche, T_CmdDroite, T_CmdClicG, T_CmdClicD, T_CmdSgH, T_CmdSgB, T_CmdSgG, T_CmdSgD, T_CmdSdH, T_CmdSdB,
    T_CmdSdG, T_CmdSdD,
    // Jouer
    T_Jouer, T_Recompiler, T_SousTitreJeu, T_Donnees, T_NouvelleVersion, T_ConfirmRecompTitre,
    T_ConfirmRecomp, T_Annuler, T_SortieCode, T_Sortie3, T_Sortie4, T_Sortie5, T_Sortie6, T_Sortie7, T_VoirJournalJeu, T_Fermer,
    // Erreurs et fermeture
    T_ErreurTitre, T_ErreurDemarrage, T_QuitterTitre, T_Quitter, T_QuitterOui, T_ErrEcritureConfig,
    // Linux, étapes, ménage, raccourcis, désinstallation, anciennes installations, dépendances
    T_PasDeSelecteur, T_EtapeJeu, T_EtapeInstallation, T_EtapeJouer, T_GarderCompilation, T_GarderCompilationAide, T_IconeBureau,
    T_Desinstaller, T_DesinstTitre, T_DesinstIntro, T_DesinstSauvegardes, T_DesinstGarde, T_DesinstGardeSauv, T_ConfirmSauvTitre,
    T_ConfirmSauv, T_Supprimer, T_DesinstEnCours, T_DesinstFini, T_DesinstFiniDetail, T_ErrSuppression, T_AnciennesTitre,
    T_AnciennesIntro, T_PasMaintenant, T_TailleGo, T_DepTitre, T_DepPacman, T_DepAutre, T_Installer,
    // Options O1
    T_CouperFocus, T_CouperFocusAide, T_ZoneMorte, T_ZoneMorteAide, T_Ecran, T_EcranAide,
    T_RestaurerTitre, T_RestaurerConfirm, T_RestaurerOui, T_Restauree, T_ErrRestauration,
    // Options O2
    T_Prereglage, T_PrereglageAide, T_Economie, T_Equilibre, T_Qualite, T_Personnalise,
    // Options O3
    T_Joueur1, T_Joueur2, T_JoueursAide, T_ManetteN,
    // Options O4
    T_AfficherPerfs, T_AfficherPerfsAide, T_NotifSucces, T_NotifSuccesAide, T_ParLanceur, T_ParLanceurAide, 
    T_Daltonisme, T_DaltonismeAide, T_Protanopie, T_Deuteranopie, T_Tritanopie,
    // Remappage de la manette
    T_OngletManette, T_ManetteAide, T_AppuyerBouton, T_BoutonDefaut, T_ReinitialiserManette, T_AucunBouton,
    T_Icones, T_IconesAide, T_IconesAuto,
    // Succès, rapport de bug
    T_Succes, T_EtatSucces, T_Rapport, T_RapportPret, T_ErrRapport, T_MenuMods, T_MenuModsAide,
    NbTextes
};

// Langues du jeu, numéros XLanguage de la Xbox (runtime/src/config.h, LangueXbox)
enum { LangueEn = 1, LangueJa, LangueDe, LangueFr, LangueEs, LangueIt };
void choisirLangue(int xbox);
int langue();
const char* tr(Texte t);    // UTF-8

} // namespace wk
