/*****************************************************************************
* Copyright 2025-2026 -- Projet HAU803I                                      *
*                                                                            *
******************************************************************************
*                                                                            *
* Programme de test croisé entre HashIndex et SuffixArray.                   *
*                                                                            *
* Puisque les deux classes exposent la même API publique (contains,          *
* nbOccurrences, occurrences), on peut vérifier qu'elles retournent          *
* exactement les mêmes réponses sur n'importe quel jeu de requêtes.          *
* C'est la meilleure garantie de correction qu'on puisse obtenir sans        *
* référence externe (BWA, etc.).                                             *
*                                                                            *
*****************************************************************************/

#include "hash_index.h"
#include "suffix_array.h"

#include <algorithm>
#include <iostream>
#include <set>
#include <string>
#include <vector>
#ifdef NDEBUG
#  undef NDEBUG
#endif
#include <cassert>

using namespace std;

// Petit générateur d'ADN pseudo-aléatoire déterministe.
// On n'utilise pas <random> pour rester sous -ansi -pedantic.
static unsigned long _seed_state = 12345UL;
static char _next_dna() {
  // xorshift très basique, largement suffisant pour générer des textes
  // d'essai.
  _seed_state ^= _seed_state << 13;
  _seed_state ^= _seed_state >> 7;
  _seed_state ^= _seed_state << 17;
  static const char A[4] = {'A','C','G','T'};
  return A[_seed_state & 3];
}

static string _random_dna(size_t n) {
  string s(n, 'A');
  for (size_t i = 0; i < n; ++i) s[i] = _next_dna();
  return s;
}

// Compare deux listes de positions à l'ordre près.
static bool _same_positions(vector<size_t> a, vector<size_t> b) {
  sort(a.begin(), a.end());
  sort(b.begin(), b.end());
  return a == b;
}

// Test 1 : cas simple et facile à vérifier à la main.
void test_basic() {
  cout << "[test_hash_index] basic cross-check" << endl;
  string text = "ACGTACGTACGT"; // 12 caractères
  size_t k = 4;
  HashIndex   hi(text, k);
  SuffixArray sa(text);

  // ACGT apparaît 3 fois (positions 0, 4, 8)
  assert(hi.contains("ACGT"));
  assert(sa.contains("ACGT"));
  assert(hi.nbOccurrences("ACGT") == 3);
  assert(sa.nbOccurrences("ACGT") == 3);
  assert(_same_positions(hi.occurrences("ACGT"), sa.occurrences("ACGT")));

  // CGTA apparaît 2 fois (positions 1, 5)
  assert(hi.nbOccurrences("CGTA") == 2);
  assert(sa.nbOccurrences("CGTA") == 2);

  // TTTT n'apparaît pas
  assert(!hi.contains("TTTT"));
  assert(!sa.contains("TTTT"));
  assert(hi.nbOccurrences("TTTT") == 0);
  assert(sa.nbOccurrences("TTTT") == 0);
}

// Test 2 : batterie de textes et de valeurs de k aléatoires.
void test_random() {
  cout << "[test_hash_index] randomized cross-check (5 trials)" << endl;
  for (int trial = 0; trial < 5; ++trial) {
    size_t n = 200 + (trial * 200);
    size_t k = 5 + (trial % 4);
    string text = _random_dna(n);

    HashIndex   hi(text, k);
    SuffixArray sa(text);

    // Pour chaque k-mer effectivement présent dans le texte, vérifier
    // que hi et sa donnent les mêmes réponses.
    set<string> kmers;
    for (size_t i = 0; i + k <= n; ++i) {
      kmers.insert(text.substr(i, k));
    }

    for (set<string>::const_iterator it = kmers.begin();
         it != kmers.end(); ++it) {
      assert(hi.contains(*it) == sa.contains(*it));
      assert(hi.nbOccurrences(*it) == sa.nbOccurrences(*it));
      assert(_same_positions(hi.occurrences(*it), sa.occurrences(*it)));
    }

    // Tester aussi quelques k-mers aléatoires (probablement absents).
    for (int j = 0; j < 20; ++j) {
      string q = _random_dna(k);
      assert(hi.contains(q) == sa.contains(q));
      assert(hi.nbOccurrences(q) == sa.nbOccurrences(q));
    }

    cout << "  trial " << (trial + 1) << "/5: n=" << n << " k=" << k
         << " distinct_kmers=" << kmers.size() << " OK" << endl;
  }
}

// Test 3 : cas limite — requête de longueur différente de k.
void test_edge_cases() {
  cout << "[test_hash_index] edge cases" << endl;
  string text = "ACGTACGT";
  HashIndex hi(text, 4);

  // requête trop courte
  assert(!hi.contains("ACG"));
  assert(hi.nbOccurrences("ACG") == 0);
  // requête trop longue
  assert(!hi.contains("ACGTA"));
  assert(hi.nbOccurrences("ACGTA") == 0);

  // texte trop court pour k
  string empty_text = "";
  HashIndex empty(empty_text, 5);
  assert(!empty.contains("AAAAA"));
}

int main() {
  test_basic();
  test_random();
  test_edge_cases();
  cout << endl << "All hash_index tests passed." << endl;
  return 0;
}
