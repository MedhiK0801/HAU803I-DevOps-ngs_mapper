/*****************************************************************************
* Copyright 2025-2026 -- Projet HAU803I                                      *
*                                                                            *
******************************************************************************
*                                                                            *
* ngs_mapper -- programme principal de mapping de reads NGS sur un génome.   *
*                                                                            *
* Utilisation :                                                              *
*                                                                            *
*   ngs_mapper -f <genome.fa> -o <output.tsv> -k <kmer_size> [options]       *
*              <reads1.fq> [<reads2.fq> ...]                                 *
*                                                                            *
*   ngs_mapper --help    pour l'aide complète                                *
*                                                                            *
* Pipeline interne :                                                         *
*   1. Lit le ou les fichiers FASTA passés via -f / --reference-file et     *
*      concatène toutes les séquences en un seul génome de référence.       *
*   2. Construit un SuffixArray sur le génome direct et un autre sur son    *
*      reverse complement.                                                   *
*   3. Lit les fichiers FASTQ (ou FASTA) de reads passés en arguments       *
*      positionnels.                                                         *
*   4. Pour chaque read, applique le ReadCleaner :                          *
*        - rejet de tout read contenant un N ;                               *
*        - filtre de longueur minimale (par défaut k).                      *
*   5. Mappe les reads conservés via ReadMapper.                            *
*   6. Écrit les résultats sous forme TSV :                                  *
*        read \t status \t strand \t position \t votes \t total \t variation*
*   7. Affiche un résumé : nb lus / rejetés / mappés / non-mappés.          *
*                                                                            *
* Conventions :                                                              *
*   - les arguments de ligne de commande sont parsés via la classe         *
*     Settings du prof (singleton, basée sur optionparser) ;                *
*   - les lecteurs FastaFileReader/FastqFileReader du prof sont utilisés   *
*     pour lire les fichiers d'entrée ;                                     *
*   - la classe BiologicalSequence (étendue avec reverseComplement) sert   *
*     de représentation interne des reads et du génome.                     *
*                                                                            *
*****************************************************************************/

#include "settings.h"
#include "biological_sequence.h"
#include "file_reader.h"
#include "fasta_file_reader.h"
#include "fastq_file_reader.h"
#include "kmer_index.h"
#include "suffix_array.h"
#include "hash_index.h"
#include "read_cleaner.h"
#include "read_mapper.h"
#include "benchmark.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <sys/stat.h>
#include <vector>

using namespace std;

// -----------------------------------------------------------------------------
// Utilitaires.
// -----------------------------------------------------------------------------

// Vérifie si un fichier existe (utilisé pour la protection --force-overwrite).
static bool _fileExists(const string &filename) {
  struct stat sb;
  return (stat(filename.c_str(), &sb) == 0);
}

// -----------------------------------------------------------------------------
// Type biologique utilisé pour ouvrir les FileReader.
//
// On utilise UNKNOWN pour bénéficier de l'auto-détection du type biologique
// implémentée dans la classe FileReader du prof : tant que le type vaut
// UNKNOWN, isValidSymbol() retourne true pour TOUS les caractères, donc
// rien n'est filtré à la lecture (les N en particulier sont préservés).
// Après lecture du premier read, le reader appelle automatiquement
// autoDetectBiologicalType() pour figer le type au plus restrictif qui
// matche le contenu (typiquement EXTENDED_DNA ou STRICT_DNA pour de
// l'ADN), et ce type sera utilisé pour les reads suivants.
//
// Conséquence : notre ReadCleaner reçoit les reads avec leurs N intacts
// (au moins pour le premier read, et ensuite pour tous les autres tant
// que l'auto-détection a choisi un type qui accepte les N).
// -----------------------------------------------------------------------------
static const BiologicalSequence::BiologicalType _READ_TYPE
  = BiologicalSequence::UNKNOWN;

// Ouvre un fichier au format FASTA ou FASTQ et renvoie le bon reader. Le
// pointeur retourné est alloué dynamiquement et doit être détruit par
// l'appelant. Retourne NULL si le format n'est pas reconnu.
//
// Cette fonction est inspirée du `initializeReader` de lire_fichier.cpp.
static FileReader *_openFileReader(const string &filename) {
  FileReader *reader = new FastaFileReader();
  reader->open(filename, _READ_TYPE);
  if (reader->isValidFormat()) {
    return reader;
  }
  delete reader;
  reader = new FastqFileReader();
  reader->open(filename, _READ_TYPE);
  if (reader->isValidFormat()) {
    return reader;
  }
  delete reader;
  return NULL;
}

// -----------------------------------------------------------------------------
// Phase 1 : chargement du génome de référence.
// -----------------------------------------------------------------------------
//
// On parcourt tous les fichiers FASTA passés en --reference-file et on
// concatène les séquences en une seule chaîne. La classe SuffixArray du prof
// indexe une chaîne unique, donc un génome multi-chromosomes est traité
// comme une seule longue chaîne (limitation à mentionner dans le rapport :
// un read qui s'aligne à cheval sur deux chromosomes pourrait être
// faussement mappé ; on l'évite en pratique en séparant les concaténations
// par un caractère X qui n'apparaît pas dans le génome, mais ici on reste
// simple pour cette première version).
static string _loadGenome(const Settings &s) {
  string genome;
  for (size_t i = 0; i < s.reference_filenames.size(); ++i) {
    const string &filename = s.reference_filenames[i];
    cerr << "[ngs_mapper] reading reference '" << filename << "'..." << endl;

    FileReader *reader = _openFileReader(filename);
    if (!reader) {
      cerr << "[ngs_mapper] ERROR: cannot read '" << filename << "'" << endl;
      exit(2);
    }
    reader->warn = false;

    BiologicalSequence bs = reader->nextSequence();
    while (bs.length() > 0) {
      genome.append(bs.sequence());
      bs = reader->nextSequence();
    }
    delete reader;
  }
  cerr << "[ngs_mapper] reference total length: " << genome.size()
       << " bp" << endl;
  return genome;
}

// -----------------------------------------------------------------------------
// Phase 2 : reverse complement du génome.
//
// On utilise la méthode reverseComplement() ajoutée à BiologicalSequence
// pour obtenir le génome antisens. C'est l'unique moment où ce calcul est
// fait : ensuite on indexe les deux brins une bonne fois pour toutes.
// -----------------------------------------------------------------------------
static string _reverseComplementGenome(const string &genome) {
  BiologicalSequence wrapper;
  wrapper.type(_READ_TYPE);
  wrapper.sequence(genome);
  return wrapper.reverseComplement().sequence();
}

// -----------------------------------------------------------------------------
// Phase 3 : ouverture du fichier de sortie. On respecte le contrat de
// Settings : si le fichier existe et que --force-overwrite n'est pas
// passé, on abandonne sans écraser.
// -----------------------------------------------------------------------------
static ofstream *_openOutput(const Settings &s) {
  const string &out = s.output_filename;
  if (out.empty()) {
    // Pas de fichier de sortie demandé => on écrira sur stdout via NULL.
    return NULL;
  }
  if (_fileExists(out) && !s.force_overwrite) {
    cerr << "[ngs_mapper] ERROR: output file '" << out
         << "' already exists. Use -O instead of -o, or pass "
         << "--force-overwrite to overwrite." << endl;
    exit(3);
  }
  ofstream *ofs = new ofstream(out.c_str());
  if (!ofs->is_open()) {
    cerr << "[ngs_mapper] ERROR: cannot open output file '" << out << "'"
         << endl;
    delete ofs;
    exit(3);
  }
  return ofs;
}

// -----------------------------------------------------------------------------
// Statistiques de mapping (pour le résumé en fin d'exécution).
// -----------------------------------------------------------------------------
struct _Stats {
  size_t nb_reads_total;
  size_t nb_reads_rejected;        // rejetés par ReadCleaner
  size_t nb_reads_mapped;
  size_t nb_reads_unmapped;
  size_t nb_reads_unique_exact;
  size_t nb_reads_variation;
  size_t nb_reads_partial;
  _Stats()
    : nb_reads_total(0), nb_reads_rejected(0),
      nb_reads_mapped(0), nb_reads_unmapped(0),
      nb_reads_unique_exact(0), nb_reads_variation(0),
      nb_reads_partial(0)
  {}
};

static void _printStats(const _Stats &st, ostream &os) {
  os << endl
     << "[ngs_mapper] === SUMMARY ===" << endl
     << "  reads read     : " << st.nb_reads_total << endl
     << "  rejected (N)   : " << st.nb_reads_rejected << endl
     << "  mapped         : " << st.nb_reads_mapped << endl
     << "    unique exact : " << st.nb_reads_unique_exact << endl
     << "    variation    : " << st.nb_reads_variation << endl
     << "    partial      : " << st.nb_reads_partial << endl
     << "  unmapped       : " << st.nb_reads_unmapped << endl;
}

// -----------------------------------------------------------------------------
// Phase 4 : pipeline principal : lecture des reads, nettoyage, mapping.
// -----------------------------------------------------------------------------
static _Stats _processReads(const Settings &s,
                            const ReadMapper &mapper,
                            const ReadCleaner &cleaner,
                            ostream &out) {
  _Stats st;

  ReadMapper::writeTSVHeader(out);

  for (size_t i = 0; i < s.query_filenames.size(); ++i) {
    const string &filename = s.query_filenames[i];
    cerr << "[ngs_mapper] processing reads file '" << filename << "'..."
         << endl;

    FileReader *reader = _openFileReader(filename);
    if (!reader) {
      cerr << "[ngs_mapper] ERROR: cannot read '" << filename << "'" << endl;
      exit(4);
    }
    reader->warn = (s.verbosity >= Settings::VERBOSITY_LEVEL_WARN);

    BiologicalSequence bs = reader->nextSequence();
    while (bs.length() > 0) {
      ++st.nb_reads_total;

      if (!cleaner.apply(bs)) {
        ++st.nb_reads_rejected;
        bs = reader->nextSequence();
        continue;
      }

      MappingResult r = mapper.mapRead(bs.description(), bs.sequence());
      ReadMapper::writeTSVLine(r, out);

      switch (r.status) {
        case STATUS_UNIQUE_EXACT:
          ++st.nb_reads_unique_exact;
          ++st.nb_reads_mapped;
          break;
        case STATUS_VARIATION:
          ++st.nb_reads_variation;
          ++st.nb_reads_mapped;
          break;
        case STATUS_PARTIAL:
          ++st.nb_reads_partial;
          ++st.nb_reads_mapped;
          break;
        case STATUS_MULTI_MAPPED:
          ++st.nb_reads_mapped;
          break;
        case STATUS_UNMAPPED:
        default:
          ++st.nb_reads_unmapped;
          break;
      }

      bs = reader->nextSequence();
    }
    delete reader;
  }
  return st;
}

// -----------------------------------------------------------------------------
// Extraction du flag --hash-index avant l'appel à Settings::init().
//
// La classe Settings du prof ne connaît évidemment pas notre option
// --hash-index (spécifique à notre projet). Plutôt que de modifier
// settings.cpp pour l'y ajouter, on scanne argv en amont : si on trouve
// le flag, on le retire du tableau (décalage) et on met use_hash à true.
// De cette façon, Settings::init() ne voit jamais ce flag et ne proteste
// pas.
//
// Cette approche est défendable : elle laisse la classe Settings du prof
// intacte et ajoute une option spécifique à notre programme d'une façon
// minimalement invasive.
// -----------------------------------------------------------------------------
static bool _extractHashIndexFlag(int &argc, char **argv) {
  bool use_hash = false;
  int write_pos = 1; // on conserve toujours argv[0] = nom du programme
  for (int read_pos = 1; read_pos < argc; ++read_pos) {
    std::string arg(argv[read_pos]);
    if (arg == "--hash-index") {
      use_hash = true;
      // on saute cet argument (on ne l'écrit pas dans write_pos)
    } else {
      argv[write_pos++] = argv[read_pos];
    }
  }
  argc = write_pos;
  argv[argc] = NULL; // convention : argv est NULL-terminé
  return use_hash;
}

static bool _extractBenchmarkFlag(int &argc, char **argv) {
  bool enable_benchmark = false;
  int write_pos = 1;
  for (int read_pos = 1; read_pos < argc; ++read_pos) {
    std::string arg(argv[read_pos]);
    if (arg == "--benchmark") {
      enable_benchmark = true;
    } else {
      argv[write_pos++] = argv[read_pos];
    }
  }
  argc = write_pos;
  argv[argc] = NULL;
  return enable_benchmark;
}

static std::string _extractBenchmarkFileOption(int &argc, char **argv) {
  std::string filename;
  int write_pos = 1;
  for (int read_pos = 1; read_pos < argc; ++read_pos) {
    std::string arg(argv[read_pos]);
    if (arg == "--benchmark-file") {
      if ((read_pos + 1) >= argc) {
        std::cerr << "[ngs_mapper] ERROR: missing filename after --benchmark-file"
                  << std::endl;
        exit(1);
      }
      filename = argv[++read_pos];
    } else {
      argv[write_pos++] = argv[read_pos];
    }
  }
  argc = write_pos;
  argv[argc] = NULL;
  return filename;
}

// -----------------------------------------------------------------------------
// main : orchestration du pipeline.
// -----------------------------------------------------------------------------
int main(int argc, char **argv) {

  // Extraction de l'option --hash-index (spécifique projet) AVANT de
  // laisser Settings::init parser le reste.
  bool use_hash_index = _extractHashIndexFlag(argc, argv);
  bool enable_benchmark = _extractBenchmarkFlag(argc, argv);
  std::string benchmark_filename = _extractBenchmarkFileOption(argc, argv);
  if (!benchmark_filename.empty()) {
    enable_benchmark = true;
  }

  // Parse les arguments via la classe Settings du prof.
  Settings::init(argc, argv);
  const Settings &s = Settings::getInstance();

  if (s.verbosity >= Settings::VERBOSITY_LEVEL_INFO) {
    cerr << s << endl;
  }

  // Vérifications minimales.
  if (s.reference_filenames.empty()) {
    cerr << "[ngs_mapper] ERROR: no reference file. "
         << "Use -f|--reference-file <file>." << endl;
    return 1;
  }
  if (s.query_filenames.empty()) {
    cerr << "[ngs_mapper] ERROR: no query file (reads). "
         << "Pass them as positional arguments." << endl;
    return 1;
  }

  BenchmarkRecorder benchmark;
  if (enable_benchmark) {
    benchmark.start();
  }

  // Phase 1 : chargement du génome.
  if (enable_benchmark) {
    benchmark.startPhase();
  }
  string genome = _loadGenome(s);
  if (enable_benchmark) {
    benchmark.stopPhase("load_reference");
  }
  if (genome.empty()) {
    cerr << "[ngs_mapper] ERROR: empty reference." << endl;
    return 2;
  }

  // Phase 2 : reverse complement.
  cerr << "[ngs_mapper] computing reverse complement of reference..."
       << endl;
  if (enable_benchmark) {
    benchmark.startPhase();
  }
  string genome_rc = _reverseComplementGenome(genome);
  if (enable_benchmark) {
    benchmark.stopPhase("reverse_complement");
  }

  // Phase 3 : construction des deux index.
  // On choisit dynamiquement entre SuffixArray et HashIndex selon le
  // flag --hash-index. Les deux classes héritent de KmerIndex, ce qui
  // nous permet de les manipuler uniformément via un pointeur de base.
  // L'allocation est dynamique (avec `new`) parce que le choix se fait
  // à l'exécution ; la désallocation est explicite (delete) en fin de
  // programme pour éviter les fuites.
  KmerIndex *fwd_index;
  KmerIndex *rev_index;
  if (use_hash_index) {
    if (enable_benchmark) {
      benchmark.startPhase();
    }
    cerr << "[ngs_mapper] building hash index on forward strand (k="
         << s.kmer_length << ")..." << endl;
    fwd_index = new HashIndex(genome, s.kmer_length);
    if (enable_benchmark) {
      benchmark.stopPhase("build_index_forward");
      benchmark.startPhase();
    }
    cerr << "[ngs_mapper] building hash index on reverse strand (k="
         << s.kmer_length << ")..." << endl;
    rev_index = new HashIndex(genome_rc, s.kmer_length);
    if (enable_benchmark) {
      benchmark.stopPhase("build_index_reverse");
    }
  } else {
    if (enable_benchmark) {
      benchmark.startPhase();
    }
    cerr << "[ngs_mapper] building suffix array on forward strand..."
         << endl;
    fwd_index = new SuffixArray(genome);
    if (enable_benchmark) {
      benchmark.stopPhase("build_index_forward");
      benchmark.startPhase();
    }
    cerr << "[ngs_mapper] building suffix array on reverse strand..."
         << endl;
    rev_index = new SuffixArray(genome_rc);
    if (enable_benchmark) {
      benchmark.stopPhase("build_index_reverse");
    }
  }
  cerr << "[ngs_mapper] using index type: " << fwd_index->name() << endl;

  // Phase 4 : configuration du cleaner et du mapper.
  ReadCleanerSettings cleaner_cfg;
  cleaner_cfg.min_length = s.kmer_length; // un read plus court que k est inutile
  ReadCleaner cleaner(cleaner_cfg);

  MapperSettings mapper_cfg;
  mapper_cfg.k = s.kmer_length;
  ReadMapper mapper(*fwd_index, *rev_index, genome.size(), mapper_cfg);

  // Phase 5 : ouverture du fichier de sortie.
  ofstream *ofs = _openOutput(s);
  ostream &out = ofs ? *ofs : cout;

  // Phase 6 : traitement des reads.
  if (enable_benchmark) {
    benchmark.startPhase();
  }
  _Stats st = _processReads(s, mapper, cleaner, out);
  if (enable_benchmark) {
    benchmark.stopPhase("map_reads");
  }

  if (ofs) {
    ofs->close();
    delete ofs;
  }

  // Phase 7 : résumé.
  if (s.verbosity >= Settings::VERBOSITY_LEVEL_INFO) {
    _printStats(st, cerr);
  }

  if (enable_benchmark) {
    if (!benchmark_filename.empty()) {
      std::ofstream bench_ofs(benchmark_filename.c_str());
      if (!bench_ofs.is_open()) {
        std::cerr << "[ngs_mapper] ERROR: cannot open benchmark file '"
                  << benchmark_filename << "'" << std::endl;
        delete fwd_index;
        delete rev_index;
        return 3;
      }
      benchmark.writeTSV(bench_ofs);
      bench_ofs.close();
    }
    benchmark.printSummary(std::cerr);
  }

  // Libération des index alloués dynamiquement.
  delete fwd_index;
  delete rev_index;

  return 0;
}
