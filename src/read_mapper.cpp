/*****************************************************************************
* Copyright 2025-2026 -- Projet HAU803I                                      *
*****************************************************************************/

#include "read_mapper.h"

#include <algorithm>
#include <map>

using namespace std;

// -----------------------------------------------------------------------------
// Conversion des enums en chaînes lisibles.
// -----------------------------------------------------------------------------

const char *to_string(MappingStatus s) {
  switch (s) {
    case STATUS_UNMAPPED:     return "UNMAPPED";
    case STATUS_UNIQUE_EXACT: return "UNIQUE_EXACT";
    case STATUS_VARIATION:    return "VARIATION";
    case STATUS_PARTIAL:      return "PARTIAL";
    case STATUS_MULTI_MAPPED: return "MULTI_MAPPED";
  }
  return "?";
}

const char *to_string(MappingStrand s) {
  return (s == STRAND_FORWARD) ? "+" : "-";
}

const char *to_string(VariationKind v) {
  switch (v) {
    case VAR_NONE:             return "none";
    case VAR_SUBSTITUTION:     return "substitution";
    case VAR_INDEL:            return "indel";
    case VAR_SEQUENCING_ERROR: return "seq_error";
  }
  return "?";
}


// -----------------------------------------------------------------------------
// ReadMapper implementation.
// -----------------------------------------------------------------------------

ReadMapper::ReadMapper(const KmerIndex &fwd_index,
                       const KmerIndex &rev_index,
                       size_t genome_length,
                       const MapperSettings &settings):
  _fwd_index(fwd_index), _rev_index(rev_index),
  _genome_length(genome_length), _settings(settings)
{
}

// -----------------------------------------------------------------------------
// Recherche du meilleur cluster sur un brin donné.
//
// Idée :
//   1. on découpe le read en k-mers (positions 0, seed_step, 2*seed_step, ...);
//   2. pour chacun, on demande à l'index ses positions dans le génome ;
//   3. pour chaque position trouvée, on calcule l'offset = pos_genome - pos_read ;
//   4. on vote dans une map offset -> liste des indices de k-mers qui ont voté ;
//   5. à la fin, on retient le cluster au plus gros support.
//
// Complexité : pour un read de longueur L et un k-mer présent c fois en moyenne
// dans le génome, le coût est O(L * (k + log n + c)) (extraction + recherche
// SA + vote). Pour c ~ 1 et L petit devant n, c'est dominé par la recherche
// dans le SA.
// -----------------------------------------------------------------------------
ReadMapper::_Cluster
ReadMapper::_bestClusterOnStrand(const string &read,
                                 const KmerIndex &index) const {
  _Cluster best;

  if (read.size() < _settings.k) return best;

  size_t L = read.size();
  size_t nb_kmers = (L - _settings.k) / _settings.seed_step + 1;

  // Table de vote : offset -> indices (dans le read) des k-mers qui ont voté.
  // On utilise std::map (ordonnée) pour rester compatible -ansi.
  map<long, vector<size_t> > votes;

  for (size_t i = 0; i < nb_kmers; ++i) {
    size_t read_pos = i * _settings.seed_step;
    string kmer = read.substr(read_pos, _settings.k);

    size_t support = index.nbOccurrences(kmer);
    if (support == 0) continue;
    if (support > _settings.max_hits_per_kmer) continue; // k-mer répétitif

    vector<size_t> positions = index.occurrences(kmer);
    for (size_t j = 0; j < positions.size(); ++j) {
      // offset = pos_genome - pos_read_dans_read. On utilise long pour
      // autoriser des offsets négatifs (faux match en bord de génome).
      long offset = static_cast<long>(positions[j])
                  - static_cast<long>(read_pos);
      votes[offset].push_back(i);
    }
  }

  // Parcours pour garder le cluster de plus grand support.
  for (map<long, vector<size_t> >::iterator it = votes.begin();
       it != votes.end(); ++it) {
    if (it->second.size() > best.kmer_indices.size()) {
      best.offset = it->first;
      best.kmer_indices = it->second;
    }
  }

  return best;
}

// -----------------------------------------------------------------------------
// Diagnostic final.
//
// On choisit le brin dont le cluster a le plus de votes. Ensuite on
// interprète la topologie des k-mers manquants :
//
//   - tous présents : UNIQUE_EXACT
//   - trou aux extrémités seulement : PARTIAL
//   - trou interne seulement : VARIATION
//     * taille du trou <= k : SUBSTITUTION
//     * taille du trou > k  : INDEL
//   - k-mers manquants absents du génome entier : SEQUENCING_ERROR
//
// Pour le SEQUENCING_ERROR, on teste : les k-mers du read qui n'ont pas
// voté, ont-ils au moins une occurrence dans le génome ? S'ils sont tous
// absents du génome, ils ne correspondent pas à une mutation biologique
// (qui apparaîtrait souvent ailleurs) mais à du bruit de séquençage.
// -----------------------------------------------------------------------------
void ReadMapper::_diagnose(const string &read,
                           const _Cluster &fwd_best,
                           const _Cluster &rev_best,
                           MappingResult &out) const {

  size_t L = read.size();
  if (L < _settings.k) {
    out.status = STATUS_UNMAPPED;
    return;
  }

  size_t nb_kmers = (L - _settings.k) / _settings.seed_step + 1;
  out.num_kmers_total = nb_kmers;

  // Choix du brin gagnant.
  const _Cluster *winner;
  MappingStrand strand;
  if (fwd_best.kmer_indices.size() >= rev_best.kmer_indices.size()) {
    winner = &fwd_best;
    strand = STRAND_FORWARD;
  } else {
    winner = &rev_best;
    strand = STRAND_REVERSE;
  }
  out.strand = strand;
  out.num_kmers_supporting = winner->kmer_indices.size();

  // Seuil de support minimal.
  size_t min_required =
      static_cast<size_t>(_settings.min_supporting_fraction * nb_kmers);
  if (min_required == 0) min_required = 1;
  if (winner->kmer_indices.size() < min_required) {
    out.status = STATUS_UNMAPPED;
    return;
  }

  // Calcul de la position dans le brin direct. Si on a gagné sur reverse,
  // l'offset est relatif au génome reverse, il faut reconvertir.
  if (strand == STRAND_FORWARD) {
    out.best_position = static_cast<size_t>(winner->offset);
  } else {
    // position_forward = genome_length - read_length - offset_reverse
    long pos = static_cast<long>(_genome_length)
             - static_cast<long>(L)
             - winner->offset;
    out.best_position = (pos >= 0) ? static_cast<size_t>(pos) : 0;
  }

  // Cas idéal : tous les k-mers votent.
  if (winner->kmer_indices.size() == nb_kmers) {
    out.status = STATUS_UNIQUE_EXACT;
    out.variation_kind = VAR_NONE;
    return;
  }

  // On regarde où se situent les k-mers qui ont voté pour localiser
  // les trous. kmer_indices peut être dans un ordre quelconque, on
  // prend donc min et max.
  size_t first_voted = winner->kmer_indices[0];
  size_t last_voted  = winner->kmer_indices[0];
  for (size_t i = 1; i < winner->kmer_indices.size(); ++i) {
    if (winner->kmer_indices[i] < first_voted) first_voted = winner->kmer_indices[i];
    if (winner->kmer_indices[i] > last_voted)  last_voted  = winner->kmer_indices[i];
  }

  bool gap_at_start = (first_voted > 0);
  bool gap_at_end   = (last_voted < nb_kmers - 1);

  // Si le trou est uniquement aux extrémités (pas de trou interne), c'est
  // du PARTIAL. On le détecte en vérifiant que dans la plage
  // [first_voted, last_voted] tous les indices sont présents.
  bool has_internal_gap = false;
  {
    vector<bool> voted(nb_kmers, false);
    for (size_t i = 0; i < winner->kmer_indices.size(); ++i) {
      voted[winner->kmer_indices[i]] = true;
    }
    for (size_t i = first_voted; i <= last_voted; ++i) {
      if (!voted[i]) { has_internal_gap = true; break; }
    }
  }

  if (!has_internal_gap && (gap_at_start || gap_at_end)) {
    out.status = STATUS_PARTIAL;
    out.variation_kind = VAR_NONE;
    return;
  }

  // À partir d'ici il y a un trou interne. On regarde si les k-mers
  // manquants existent au moins quelque part dans le génome.
  out.status = STATUS_VARIATION;
  const KmerIndex &idx = (strand == STRAND_FORWARD) ? _fwd_index : _rev_index;

  // On se limite aux k-mers manquants *internes* (entre first_voted et last_voted).
  bool any_exists_elsewhere = false;
  size_t nb_missing_internal = 0;
  vector<bool> voted(nb_kmers, false);
  for (size_t i = 0; i < winner->kmer_indices.size(); ++i) {
    voted[winner->kmer_indices[i]] = true;
  }
  for (size_t i = first_voted; i <= last_voted; ++i) {
    if (voted[i]) continue;
    ++nb_missing_internal;
    size_t read_pos = i * _settings.seed_step;
    string kmer = read.substr(read_pos, _settings.k);
    if (idx.nbOccurrences(kmer) > 0) {
      any_exists_elsewhere = true;
    }
  }

  if (!any_exists_elsewhere) {
    out.variation_kind = VAR_SEQUENCING_ERROR;
  } else {
    // Heuristique simple pour distinguer substitution d'indel :
    //   substitution -> brise environ k k-mers consécutifs
    //   indel        -> brise plus que k k-mers à cause du décalage
    if (nb_missing_internal <= _settings.k) {
      out.variation_kind = VAR_SUBSTITUTION;
    } else {
      out.variation_kind = VAR_INDEL;
    }
  }
}

MappingResult ReadMapper::mapRead(const string &read_name,
                                  const string &read) const {
  MappingResult r;
  r.read_name = read_name;

  // Important : notre read est supposé ne pas contenir de N (le
  // ReadCleaner est censé les avoir rejetés au préalable). On ne
  // vérifie pas ici pour éviter un coût répété ; un read contenant un N
  // ne trouvera simplement pas de k-mers votants -> STATUS_UNMAPPED.

  // Pour gérer le brin reverse, le mapper calcule lui-même le
  // reverse complement du read (pas besoin d'un 2e index inversé pour
  // le READ -- les 2 indices portent sur le GÉNOME).
  //
  // Attention : notre _rev_index est un index sur le GÉNOME reverse.
  // Pour retrouver un read qui provient du brin reverse du génome, il
  // suffit de chercher le read tel quel dans cet index.
  _Cluster fwd_best = _bestClusterOnStrand(read, _fwd_index);
  _Cluster rev_best = _bestClusterOnStrand(read, _rev_index);

  _diagnose(read, fwd_best, rev_best, r);
  return r;
}

MappingResult ReadMapper::mapRead(const BiologicalSequence &seq) const {
  return mapRead(seq.description(), seq.sequence());
}

void ReadMapper::writeTSVHeader(ostream &os) {
  os << "read\tstatus\tstrand\tposition\tvotes\ttotal\tvariation\n";
}

void ReadMapper::writeTSVLine(const MappingResult &r, ostream &os) {
  os << r.read_name << '\t'
     << to_string(r.status) << '\t'
     << to_string(r.strand) << '\t';
  if (r.status == STATUS_UNMAPPED) {
    os << '-' << '\t';
  } else {
    os << r.best_position << '\t';
  }
  os << r.num_kmers_supporting << '\t'
     << r.num_kmers_total << '\t'
     << to_string(r.variation_kind) << '\n';
}
