/*****************************************************************************
* Copyright 2025-2026 -- Projet HAU803I                                      *
*                                                                            *
******************************************************************************
*                                                                            *
* Programme de test de la classe ReadMapper.                                 *
*                                                                            *
*****************************************************************************/

#include "read_mapper.h"
#include "suffix_array.h"
#include "biological_sequence.h"

#include <iostream>
#include <string>
#ifdef NDEBUG
#  undef NDEBUG
#endif
#include <cassert>

using namespace std;

// Helper : construit un genome de référence et ses deux indices.
struct TestFixture {
  string genome;
  string genome_rc;       // reverse complement du génome
  SuffixArray *fwd;
  SuffixArray *rev;

  TestFixture(const string &g) : genome(g) {
    // Pour simplifier, on calcule le reverse complement ici à la main.
    genome_rc.resize(g.size(), 'N');
    for (size_t i = 0; i < g.size(); ++i) {
      char c = g[g.size() - 1 - i];
      switch (c) {
        case 'A': genome_rc[i] = 'T'; break;
        case 'T': genome_rc[i] = 'A'; break;
        case 'C': genome_rc[i] = 'G'; break;
        case 'G': genome_rc[i] = 'C'; break;
        default:  genome_rc[i] = 'N';
      }
    }
    fwd = new SuffixArray(genome);
    rev = new SuffixArray(genome_rc);
  }

  ~TestFixture() {
    delete fwd;
    delete rev;
  }
};


// Test 1 : un read qui correspond exactement au génome doit être
// trouvé en UNIQUE_EXACT à la bonne position.
void test_unique_exact() {
  cout << "[test_read_mapper] unique exact match" << endl;
  TestFixture f(
    "AAAAAAAAAAAAAAAAAAAA"   // 0-19
    "ACGTACGTACGTACGTACGT"   // 20-39
    "CACTGAGCATCGATCGTAGC"   // 40-59 (motif unique)
    "CCCCCCCCCCCCCCCCCCCC"   // 60-79
  );
  MapperSettings cfg;
  cfg.k = 8;
  cfg.min_supporting_fraction = 0.5;

  ReadMapper mapper(*f.fwd, *f.rev, f.genome.size(), cfg);

  // Read = sous-chaîne du génome en position 40
  string read = "CACTGAGCATCGATCGTAGC";  // 20 pb
  MappingResult r = mapper.mapRead("r1", read);
  cout << "  status=" << to_string(r.status)
       << " strand=" << to_string(r.strand)
       << " pos=" << r.best_position
       << " votes=" << r.num_kmers_supporting << "/" << r.num_kmers_total
       << endl;
  assert(r.status == STATUS_UNIQUE_EXACT);
  assert(r.strand == STRAND_FORWARD);
  assert(r.best_position == 40);
}

// Test 2 : un read qui correspond au brin reverse doit être trouvé
// à la bonne position, avec strand = REVERSE.
void test_reverse_strand() {
  cout << "[test_read_mapper] reverse strand match" << endl;
  TestFixture f(
    "TTTTTTTTTT"            // 0-9
    "CACTGAGCATCGATCGTAGC"  // 10-29 (motif unique)
    "GGGGGGGGGG"            // 30-39
  );
  MapperSettings cfg;
  cfg.k = 8;
  ReadMapper mapper(*f.fwd, *f.rev, f.genome.size(), cfg);

  // Read = reverse complement du motif (la séquence lue par le séquenceur)
  string motif = "CACTGAGCATCGATCGTAGC";
  string rc(motif.size(), 'N');
  for (size_t i = 0; i < motif.size(); ++i) {
    char c = motif[motif.size() - 1 - i];
    switch (c) {
      case 'A': rc[i] = 'T'; break;
      case 'T': rc[i] = 'A'; break;
      case 'C': rc[i] = 'G'; break;
      case 'G': rc[i] = 'C'; break;
    }
  }
  MappingResult r = mapper.mapRead("r_rc", rc);
  cout << "  status=" << to_string(r.status)
       << " strand=" << to_string(r.strand)
       << " pos=" << r.best_position
       << " votes=" << r.num_kmers_supporting << "/" << r.num_kmers_total
       << endl;
  assert(r.status == STATUS_UNIQUE_EXACT);
  assert(r.strand == STRAND_REVERSE);
  assert(r.best_position == 10);
}

// Test 3 : un read absent du génome donne UNMAPPED.
void test_unmapped() {
  cout << "[test_read_mapper] unmapped read" << endl;
  TestFixture f("AAAAAAAAAAAAAAAAAAAAAAAA"); // 24 A
  MapperSettings cfg;
  cfg.k = 8;
  ReadMapper mapper(*f.fwd, *f.rev, f.genome.size(), cfg);
  MappingResult r = mapper.mapRead("ghost", "CGCGCGCGCGCGCGCG");
  cout << "  status=" << to_string(r.status) << endl;
  assert(r.status == STATUS_UNMAPPED);
}

// Test 4 : substitution au milieu du read. Le k-mer muté disparaît, mais
// les k-mers avant et après votent pour le même offset, et il n'existe
// pas ailleurs dans le génome -> VARIATION.
void test_substitution() {
  cout << "[test_read_mapper] central substitution" << endl;
  // Génome avec un motif unique non répétitif en position 10.
  string motif = "CACTGAGCATCGATCGTAGCATCGTGATC";  // 29 pb, sans répétition
  TestFixture f(
    string("TTTTTTTTTT") + motif + string("GGGGGGGGGG")
  );
  MapperSettings cfg;
  cfg.k = 8;
  cfg.min_supporting_fraction = 0.3;
  ReadMapper mapper(*f.fwd, *f.rev, f.genome.size(), cfg);

  // Read = motif, avec une mutation au milieu.
  string read = motif;
  read[14] = (read[14] == 'A') ? 'C' : 'A';  // flip
  MappingResult r = mapper.mapRead("mut", read);
  cout << "  status=" << to_string(r.status)
       << " strand=" << to_string(r.strand)
       << " pos=" << r.best_position
       << " var=" << to_string(r.variation_kind)
       << " votes=" << r.num_kmers_supporting << "/" << r.num_kmers_total
       << endl;
  assert(r.status == STATUS_VARIATION);
  assert(r.strand == STRAND_FORWARD);
  assert(r.best_position == 10);
  // Les k-mers cassés ne devraient pas exister ailleurs dans ce génome
  // court et non répétitif -> diagnostiqué comme erreur de séquençage,
  // OU substitution selon la structure du génome. On accepte les deux.
  assert(r.variation_kind == VAR_SEQUENCING_ERROR ||
         r.variation_kind == VAR_SUBSTITUTION);
}

int main() {
  test_unique_exact();
  test_reverse_strand();
  test_unmapped();
  test_substitution();
  cout << endl << "All read_mapper tests passed." << endl;
  return 0;
}
