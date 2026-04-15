/*****************************************************************************
* Copyright 2025-2026 -- Projet HAU803I                                      *
*                                                                            *
******************************************************************************
*                                                                            *
* Ajout projet : nettoyage des reads selon la politique retenue pour le      *
* projet HAU803I.                                                            *
*                                                                            *
* Règles métier (fixées par le prof) :                                       *
*                                                                            *
*   1. Si le read contient au moins un symbole N (acide nucléique non        *
*      déterminé), le read entier est rejeté. On ne remplace pas et on ne    *
*      tronque pas autour du N : la présence d'un N rend le read entier     *
*      inutilisable pour un mapping strict.                                  *
*                                                                            *
*   2. La qualité (Phred) n'est PAS utilisée comme critère de filtrage.     *
*      Le fait qu'une base ait un score de qualité faible ne justifie pas,  *
*      pour nous, de supprimer le read ni de tronquer : la qualité fournit  *
*      une information probabiliste qu'on peut conserver et exploiter         *
*      ultérieurement (par exemple pour pondérer les supports de k-mers),   *
*      mais on ne prend aucune décision binaire sur cette base.              *
*                                                                            *
* Options supplémentaires (désactivées par défaut) :                         *
*                                                                            *
*   3. Suppression optionnelle de linkers (adapters) connus en 5' ou en 3'. *
*                                                                            *
*      *** IMPORTANT : la séquence de l'adapter est FOURNIE par              *
*      l'utilisateur via adapter_5p / adapter_3p. Le ReadCleaner ne fait    *
*      PAS de détection automatique. ***                                    *
*                                                                            *
*      En pratique, en NGS, l'adapter est une séquence synthétique connue   *
*      a priori (elle dépend du kit/protocole de préparation de librairie : *
*      Illumina TruSeq, Nextera, NEB, etc.). C'est donc au pipeline amont   *
*      de savoir quel adapter passer. Les outils standards (cutadapt,       *
*      trimmomatic, fastp) fonctionnent exactement comme ça : l'utilisateur *
*      leur passe la séquence en argument.                                   *
*                                                                            *
*      Quelques exemples d'adapters Illumina courants (à titre indicatif) : *
*        - TruSeq R1 3' :  AGATCGGAAGAGCACACGTCTGAACTCCAGTCA                 *
*        - Nextera   3' :  CTGTCTCTTATACACATCT                              *
*        - smallRNA  3' :  TGGAATTCTCGGGTGCCAAGG                            *
*                                                                            *
*      La recherche est *exacte* : le read doit commencer (resp. finir)    *
*      par la chaîne donnée pour que la suppression ait lieu. Aucun         *
*      mismatch n'est toléré. On pourra relâcher cette contrainte dans     *
*      une v2 si nécessaire (recherche avec tolérance d'erreur, recherche  *
*      partielle en 3', ...).                                               *
*                                                                            *
*      Par défaut, adapter_5p et adapter_3p sont des chaînes vides, ce    *
*      qui signifie que cette option est désactivée et qu'aucune           *
*      suppression d'adapter n'est effectuée.                              *
*                                                                            *
*   4. Après la suppression éventuelle des linkers, un read plus court     *
*      que min_length est rejeté.                                           *
*                                                                            *
*****************************************************************************/

#ifndef __READ_CLEANER_H__
#define __READ_CLEANER_H__

#include <cstdlib>
#include <string>

#include "biological_sequence.h"

/**
 * \brief Configuration d'une passe de nettoyage de read.
 */
struct ReadCleanerSettings {

  /**
   * \brief Linker éventuel à supprimer du début du read s'il est présent.
   *
   * Si cette chaîne est non vide, le ReadCleaner vérifiera si le read
   * commence exactement par cette séquence et, le cas échéant, la
   * supprimera. Chaîne vide = option désactivée (aucune recherche de
   * linker en 5').
   *
   * Cette séquence doit être fournie par l'utilisateur : elle dépend du
   * protocole de séquençage utilisé. Le ReadCleaner ne devine aucun
   * adapter automatiquement.
   */
  std::string adapter_5p;

  /**
   * \brief Linker éventuel à supprimer de la fin du read s'il est présent.
   *
   * Mêmes remarques que pour adapter_5p.
   */
  std::string adapter_3p;

  /**
   * \brief Longueur minimale du read APRÈS suppression des linkers.
   * En dessous, le read est rejeté. 0 signifie « pas de filtre ».
   */
  size_t min_length;

  /**
   * \brief Valeurs par défaut : pas d'adapter (ni 5' ni 3'), min_length = 20.
   *
   * La règle « rejet si N » est toujours active (elle n'est pas
   * configurable car c'est une contrainte métier du projet).
   */
  ReadCleanerSettings()
    : adapter_5p(""), adapter_3p(""), min_length(20)
  {}

};


/**
 * \brief Un ReadCleaner applique la politique de nettoyage du projet sur
 * des BiologicalSequence : suppression des linkers optionnels, rejet de
 * tout read contenant au moins un N, filtre de longueur minimale.
 */
class ReadCleaner {

 private:

  /**
   * \brief Paramètres de nettoyage.
   */
  ReadCleanerSettings _settings;

  /**
   * \brief Renvoie vrai si la chaîne donnée contient au moins un caractère
   * 'N' ou 'n'.
   */
  bool _containsAnyN(const std::string &s) const;

 public:

  /**
   * \brief Constructeur à partir d'une configuration.
   */
  ReadCleaner(const ReadCleanerSettings &settings);

  /**
   * \brief Accès en lecture à la configuration courante.
   */
  inline const ReadCleanerSettings &settings() const { return _settings; }

  /**
   * \brief Applique les transformations et filtres du projet sur le read,
   * en place. Renvoie true si le read doit être conservé pour le mapping,
   * false s'il doit être rejeté.
   *
   * Ordre des opérations :
   *   1. suppression du linker 5' s'il est présent ;
   *   2. suppression du linker 3' s'il est présent ;
   *   3. rejet si le read résultant contient au moins un N ;
   *   4. rejet si la longueur du read résultant est < min_length.
   */
  bool apply(BiologicalSequence &seq) const;

};

#endif
/// Local Variables:
/// mode: c++
/// End:
