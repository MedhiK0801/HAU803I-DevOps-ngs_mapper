/*****************************************************************************
* Copyright 2025-2026 -- Projet HAU803I                                      *
*                                                                            *
******************************************************************************
*                                                                            *
* Programme de test de la classe ReadCleaner.                                *
* Vérifie que la politique du projet est bien appliquée :                    *
*   - rejet systématique de tout read contenant au moins un N ;              *
*   - pas de filtre sur la qualité ;                                         *
*   - suppression optionnelle des linkers 5' et 3'.                          *
*                                                                            *
*****************************************************************************/

#include "read_cleaner.h"
#include "biological_sequence.h"

#include <iostream>
#include <string>
#ifdef NDEBUG
#  undef NDEBUG
#endif
#include <cassert>

using namespace std;

// Teste la suppression des adapters 5' et 3'.
void test_adapters() {
  cout << "[test_read_cleaner] adapters" << endl;
  ReadCleanerSettings cfg;
  cfg.adapter_5p = "GATC";
  cfg.adapter_3p = "AATT";
  cfg.min_length = 4;
  ReadCleaner cleaner(cfg);

  BiologicalSequence s;
  s.type(BiologicalSequence::STRICT_DNA);
  s.sequence("GATCACGTACGTAATT");
  bool kept = cleaner.apply(s);
  cout << "  input:  'GATCACGTACGTAATT'" << endl;
  cout << "  output: '" << s.sequence() << "' kept=" << kept << endl;
  assert(kept);
  assert(s.sequence() == "ACGTACGT");
}

// Teste le rejet systématique d'un read contenant au moins un N
// (même un seul N suffit).
void test_reject_N() {
  cout << "[test_read_cleaner] reject any read containing N" << endl;
  ReadCleanerSettings cfg;
  cfg.min_length = 4;
  ReadCleaner cleaner(cfg);

  BiologicalSequence s1;
  s1.type(BiologicalSequence::EXTENDED_DNA);
  s1.sequence("ACGTACNGTA"); // un seul N au milieu
  bool kept = cleaner.apply(s1);
  cout << "  single N : kept=" << kept << endl;
  assert(!kept);

  BiologicalSequence s2;
  s2.type(BiologicalSequence::EXTENDED_DNA);
  s2.sequence("ACGTACnGTA"); // n minuscule
  assert(!cleaner.apply(s2));

  BiologicalSequence s3;
  s3.type(BiologicalSequence::STRICT_DNA);
  s3.sequence("ACGTACGTA"); // aucun N
  assert(cleaner.apply(s3));
  assert(s3.sequence() == "ACGTACGTA");
}

// Un read dont les SEULS N sont dans le linker doit être accepté
// puisqu'on commence par supprimer le linker.
void test_N_only_in_adapter() {
  cout << "[test_read_cleaner] N only in adapter -> read kept" << endl;
  ReadCleanerSettings cfg;
  cfg.adapter_5p = "NNNN";
  cfg.min_length = 4;
  ReadCleaner cleaner(cfg);

  BiologicalSequence s;
  s.type(BiologicalSequence::EXTENDED_DNA);
  s.sequence("NNNNACGTACGT");
  bool kept = cleaner.apply(s);
  cout << "  output: '" << s.sequence() << "' kept=" << kept << endl;
  assert(kept);
  assert(s.sequence() == "ACGTACGT");
}

// La qualité n'entre pas en compte : un read de qualité pourrie mais
// sans N est conservé.
void test_quality_not_used() {
  cout << "[test_read_cleaner] low quality is NOT a reason to reject"
       << endl;
  ReadCleanerSettings cfg;
  cfg.min_length = 4;
  ReadCleaner cleaner(cfg);

  BiologicalSequence s;
  s.type(BiologicalSequence::STRICT_DNA);
  s.sequence("ACGTACGT");
  s.quality("!!!!!!!!"); // Phred = 0 partout
  bool kept = cleaner.apply(s);
  cout << "  all-Phred-0 read: kept=" << kept << endl;
  assert(kept);
}

// Un read trop court après retrait du linker est rejeté.
void test_min_length() {
  cout << "[test_read_cleaner] min_length filter" << endl;
  ReadCleanerSettings cfg;
  cfg.adapter_5p = "GATC";
  cfg.min_length = 10;
  ReadCleaner cleaner(cfg);

  BiologicalSequence s;
  s.type(BiologicalSequence::STRICT_DNA);
  s.sequence("GATCACGT"); // 8 -> 4 après linker, < 10 -> rejeté
  assert(!cleaner.apply(s));
}

int main() {
  test_adapters();
  test_reject_N();
  test_N_only_in_adapter();
  test_quality_not_used();
  test_min_length();
  cout << endl << "All read_cleaner tests passed." << endl;
  return 0;
}
