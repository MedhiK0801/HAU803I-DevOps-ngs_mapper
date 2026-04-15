/*****************************************************************************
* Copyright 2025-2026 -- Projet HAU803I                                      *
*                                                                            *
******************************************************************************
*                                                                            *
* Cœur du projet : mapping de reads NGS sur un génome de référence.          *
*                                                                            *
* Principe général (« seed-and-extend »)                                     *
* --------------------------------------                                    *
*                                                                            *
* On découpe le read en k-mers (chevauchants, pas = 1 par défaut). Pour      *
* chaque k-mer, on interroge un index de type KmerIndex (SuffixArray,      *
* HashIndex, ou FmIndex à venir) qui retourne la liste des positions où    *
* ce k-mer apparaît dans le génome de référence.                            *
* ou les positions où ce k-mer apparaît dans le génome de référence.        *
*                                                                            *
* Si un read de longueur L s'aligne parfaitement sur le génome à la         *
* position P, alors chacun de ses k-mers apparaît dans le génome à la       *
* position P+i (où i est la position du k-mer dans le read). Autrement dit, *
* tous les k-mers d'un alignement partagent le même « offset » défini       *
* par : offset = position_genome - position_read.                           *
*                                                                            *
* On vote donc dans une table (offset -> nombre de k-mers votants) et on    *
* retient le cluster majoritaire. On fait ça pour le brin direct et le     *
* brin reverse complément, et on garde le meilleur des deux.                 *
*                                                                            *
* Diagnostic des variations (cf. PDF projet §1)                              *
* --------------------------------------------                               *
*                                                                            *
* Une fois le cluster gagnant identifié, on examine les k-mers du read qui  *
* n'ont PAS voté pour cet offset :                                           *
*                                                                            *
*   - si tous ces k-mers sont absents du génome, le PDF du projet suggère  *
*     qu'il s'agit probablement d'une erreur de séquençage (les k-mers      *
*     fautifs n'ont aucun support ailleurs) ;                                *
*                                                                            *
*   - s'ils existent ailleurs dans le génome avec un support comparable à  *
*     celui des k-mers votants, alors c'est plutôt une variation             *
*     biologique (substitution, indel, ...) ;                                *
*                                                                            *
*   - si les k-mers manquants sont concentrés au milieu et forment un       *
*     bloc contigu de taille <= k, on qualifie la variation de              *
*     SUBSTITUTION ; sinon, INDEL (insertion ou délétion -- la distinction *
*     fine nécessiterait un alignement local, cf. pistes §7 du rapport).    *
*                                                                            *
*   - si les k-mers manquants sont aux extrémités uniquement, le mapping   *
*     est qualifié de PARTIAL.                                              *
*                                                                            *
*****************************************************************************/

#ifndef __READ_MAPPER_H__
#define __READ_MAPPER_H__

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "biological_sequence.h"
#include "kmer_index.h"

/**
 * \brief Un brin du génome.
 */
enum MappingStrand {
  STRAND_FORWARD = 0,  /**< Brin direct (celui du génome de référence). */
  STRAND_REVERSE = 1   /**< Brin complémentaire inversé.                 */
};

/**
 * \brief Statut de mapping d'un read.
 */
enum MappingStatus {
  STATUS_UNMAPPED,      /**< Aucun cluster avec assez de votes.           */
  STATUS_UNIQUE_EXACT,  /**< Tous les k-mers votent, aucune variation.    */
  STATUS_VARIATION,     /**< Cluster majoritaire + k-mers manquants internes. */
  STATUS_PARTIAL,       /**< K-mers manquants aux extrémités uniquement.  */
  STATUS_MULTI_MAPPED   /**< Plusieurs clusters d'égal support.            */
};

/**
 * \brief Type fin de variation diagnostiquée.
 */
enum VariationKind {
  VAR_NONE,             /**< Pas de variation.                           */
  VAR_SUBSTITUTION,     /**< Bloc manquant <= k, sous-remplacement.      */
  VAR_INDEL,            /**< Bloc manquant > k, insertion/suppression.   */
  VAR_SEQUENCING_ERROR  /**< K-mers fautifs absents partout du génome.   */
};

/**
 * \brief Résultat d'un mapping.
 */
struct MappingResult {
  std::string    read_name;
  MappingStatus  status;
  MappingStrand  strand;
  size_t         best_position;         /**< Position dans le génome direct. */
  size_t         num_kmers_total;
  size_t         num_kmers_supporting;
  VariationKind  variation_kind;

  MappingResult()
    : read_name(""), status(STATUS_UNMAPPED),
      strand(STRAND_FORWARD), best_position(0),
      num_kmers_total(0), num_kmers_supporting(0),
      variation_kind(VAR_NONE)
  {}
};

/**
 * \brief Conversion des enums en chaînes lisibles (pour log / TSV).
 */
const char *to_string(MappingStatus s);
const char *to_string(MappingStrand s);
const char *to_string(VariationKind v);


/**
 * \brief Configuration du mapper.
 */
struct MapperSettings {

  /**
   * \brief Taille des k-mers utilisés pour le seeding.
   */
  size_t k;

  /**
   * \brief Pas entre deux k-mers consécutifs extraits du read.
   * 1 = chevauchants ; >1 = on saute des positions (gain en vitesse,
   * perte en sensibilité).
   */
  size_t seed_step;

  /**
   * \brief Fraction minimale de k-mers du read qui doivent voter pour un
   * même offset pour qu'on accepte le hit.
   */
  double min_supporting_fraction;

  /**
   * \brief Nombre maximum d'occurrences tolérées par k-mer. Au-delà, le
   * k-mer est considéré comme « répétitif » et ignoré. Évite que les
   * séquences ultra-répétées du génome (TR, SINEs) explosent la table
   * de vote.
   */
  size_t max_hits_per_kmer;

  /**
   * \brief Valeurs par défaut raisonnables pour le projet.
   */
  MapperSettings()
    : k(15), seed_step(1),
      min_supporting_fraction(0.5),
      max_hits_per_kmer(1000)
  {}

};


/**
 * \brief Un ReadMapper encapsule le mapping de reads contre un génome
 * indexé.
 *
 * Pour supporter les deux brins, le constructeur prend deux indices :
 * un sur le génome direct, un sur son complémentaire inversé. L'objet
 * ne les possède pas ; ils doivent rester vivants tant que le mapper
 * est utilisé.
 */
class ReadMapper {

 private:

  /**
   * \brief Index sur le génome direct.
   */
  const KmerIndex &_fwd_index;

  /**
   * \brief Index sur le génome complémentaire inversé.
   */
  const KmerIndex &_rev_index;

  /**
   * \brief Longueur du génome. Utilisée pour convertir une position
   * dans le brin reverse vers une position dans le brin direct.
   */
  size_t _genome_length;

  /**
   * \brief Configuration.
   */
  MapperSettings _settings;

  /**
   * \brief Cluster de vote intermédiaire.
   *
   * `kmer_indices` liste les positions (dans le read) des k-mers
   * ayant voté pour cet offset. On en garde la trace pour pouvoir
   * diagnostiquer la variation.
   */
  struct _Cluster {
    long offset;
    std::vector<size_t> kmer_indices;
    _Cluster() : offset(0) {}
  };

  /**
   * \brief Trouve le meilleur cluster sur un brin donné.
   *
   * \param read Le read à analyser (déjà orienté dans le bon brin).
   * \param index Index du génome correspondant à ce brin.
   * \return Le cluster de plus grand support.
   */
  _Cluster _bestClusterOnStrand(const std::string &read,
                                const KmerIndex &index) const;

  /**
   * \brief Pose le diagnostic final (status + variation_kind) sur un
   * read à partir des clusters gagnants des deux brins.
   */
  void _diagnose(const std::string &read,
                 const _Cluster &fwd_best,
                 const _Cluster &rev_best,
                 MappingResult &out) const;

 public:

  /**
   * \brief Construit un mapper sur les deux indices fournis.
   *
   * \param fwd_index Index du génome direct.
   * \param rev_index Index du génome complémentaire inversé.
   * \param genome_length Longueur du génome (commune aux deux indices).
   * \param settings Configuration (k, seed_step, seuils, ...).
   */
  ReadMapper(const KmerIndex &fwd_index,
             const KmerIndex &rev_index,
             size_t genome_length,
             const MapperSettings &settings = MapperSettings());

  /**
   * \brief Mappe un read et renvoie le résultat.
   *
   * \param read_name Nom du read (copié tel quel dans le résultat).
   * \param read Séquence nucléique du read (majuscules A/C/G/T, pas de N).
   */
  MappingResult mapRead(const std::string &read_name,
                        const std::string &read) const;

  /**
   * \brief Helper : mappe une BiologicalSequence (utilise sa description
   * et son sequence()).
   */
  MappingResult mapRead(const BiologicalSequence &seq) const;

  /**
   * \brief Écrit la ligne TSV correspondant à un résultat sur le flux
   * donné. Champ d'en-tête à écrire en préambule :
   *   read\tstatus\tstrand\tposition\tvotes\ttotal\tvariation\n
   */
  static void writeTSVLine(const MappingResult &r,
                           std::ostream &os = std::cout);

  /**
   * \brief Écrit l'en-tête TSV sur le flux donné.
   */
  static void writeTSVHeader(std::ostream &os = std::cout);

};

#endif
/// Local Variables:
/// mode: c++
/// End:
