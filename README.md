# ngs_mapper

Outil de **mapping** de reads NGS sur un génome de référence, écrit en
C++98. Projet réalisé dans le cadre de l'UE **HAU803I — Développement
opérationnel avancé**, Master Bioinformatique, Université de Montpellier
(2025-2026).

L'outil prend en entrée un génome au format FASTA et un ou plusieurs
fichiers de reads au format FASTQ, puis produit un fichier tabulé
indiquant, pour chaque read, sa localisation la plus probable sur le
génome ainsi qu'un diagnostic sur la nature de l'alignement (exact,
variation, partiel ou non aligné).

Le pipeline n'a pas vocation à rivaliser avec des outils de production
comme BWA-MEM ou Bowtie2. Il a été conçu pour reconstruire les briques
fondamentales du mapping de manière lisible, modulaire et testable, et
pour comparer expérimentalement deux structures d'index distinctes dans
les mêmes conditions.

## Table des matières

- [Caractéristiques](#caractéristiques)
- [Compilation](#compilation)
- [Utilisation](#utilisation)
- [Architecture du projet](#architecture-du-projet)
- [Tests](#tests)
- [Résultats sur *E. coli*](#résultats-sur-escherichia-coli-k-12-mg1655)
- [Limites connues](#limites-connues)
- [Rapport](#rapport)
- [Documentation](#documentation)
- [Licence](#licence)
- [Remerciements](#remerciements)

## Caractéristiques

- Pipeline complet : lecture FASTA/FASTQ, nettoyage des reads, indexation
  du génome sur les deux brins, mapping seed-and-vote, sortie tabulée.
- **Deux structures d'index interchangeables** via une interface
  abstraite `KmerIndex` :
  - `SuffixArray` — tableau des suffixes (compact, *O(n)* entiers en
    mémoire).
  - `HashIndex` — table de hachage des *k*-mers (plus rapide, plus
    gourmand en mémoire).
- Validation croisée : les deux index produisent des résultats
  byte-identiques sur tous les jeux testés.
- Module de benchmark intégré (temps par phase, pic mémoire RSS).
- Tests unitaires pour chaque brique majeure.
- Compilation propre avec `-Wall -Wextra -ansi -pedantic`, zéro warning.

## Compilation

### Dépendances

- Compilateur C++ supportant la norme **C++98** (`g++ ≥ 4.8` ou
  `clang++ ≥ 3.4`).
- **GNU Make**.
- Aucune bibliothèque externe : tout repose sur la STL.

Le projet a été développé et testé sous Ubuntu / Pop!_OS 24.04 LTS.

### Construction

Le projet utilise un Makefile racine qui descend dans les sous-dossiers.
Pour tout compiler :

```sh
make
```

Il est aussi possible de ne compiler que les programmes en se plaçant
dans `src/` :

```sh
cd src/
make
```

La cible `make all` (par défaut) construit l'ensemble des programmes :

| Programme               | Rôle                                                   |
| ----------------------- | ------------------------------------------------------ |
| `ngs_mapper`            | Programme principal de mapping.                        |
| `lire_fichier`          | Outil de lecture / validation de fichiers FASTA/FASTQ. |
| `table_suffixes`        | Construction et inspection d'un tableau des suffixes.  |
| `test_prog_options`     | Tests des options de ligne de commande.                |
| `test_encoded_sequence` | Tests du module d'encodage des séquences.              |
| `test_read_cleaner`     | Tests du nettoyeur de reads.                           |
| `test_hash_index`       | Tests + validation croisée `SuffixArray` vs `HashIndex`. |
| `test_read_mapper`      | Tests du moteur de mapping.                            |

Pour nettoyer :

```sh
make clean
```

## Utilisation

### Mapping de base

```sh
./ngs_mapper -k 15 -f reference.fasta -O resultats.tsv reads.fastq
```

### Options

| Option              | Description                                                     |
| ------------------- | --------------------------------------------------------------- |
| `-k <entier>`       | Longueur des *k*-mers (défaut : 15).                            |
| `-f <fichier>`      | Fichier FASTA de référence (obligatoire).                       |
| `-O <fichier>`      | Fichier TSV de sortie (sinon `stdout`).                         |
| `--hash-index`      | Utilise `HashIndex` au lieu du tableau des suffixes par défaut. |
| `--benchmark`       | Active la mesure de temps et de mémoire.                        |
| `--benchmark-file`  | Écrit les mesures dans un fichier dédié.                        |
| `<fichiers FASTQ>`  | Un ou plusieurs fichiers de reads.                              |

### Format de sortie

Le fichier TSV contient une ligne par read avec les colonnes suivantes :

```
read_id   statut   strand   position   nb_kmers_total   nb_kmers_supportant
```

Les statuts possibles sont :

- `UNIQUE_EXACT` — tous les *k*-mers s'accordent sur une position
  unique.
- `VARIATION` — alignement plausible avec discordances compatibles
  d'une variation biologique ou d'une erreur de séquençage.
- `PARTIAL` — seule une partie du read soutient une localisation.
- `UNMAPPED` — aucune localisation cohérente n'a été retenue.

### Exemple complet avec benchmark

Le dossier `ressources/` contient une dizaine de fichiers FASTA et FASTQ
d'exemple, utilisables pour vérifier rapidement le bon fonctionnement
du pipeline.

```sh
make

./src/ngs_mapper -k 15 \
    -f data/ecoli_K12_MG1655.fasta \
    -O results/run1.tsv \
    --benchmark --benchmark-file results/run1.bench \
    data/run1.fastq
```

## Architecture du projet

```
hau803i_project/
├── Makefile                # Makefile racine (compile src/, ressources/, doc/)
├── README.md
├── .gitignore
├── src/                    # Sources et exécutables
│   ├── ngs_mapper.cpp      # Point d'entrée du programme principal
│   ├── kmer_index.h        # Interface abstraite des index
│   ├── suffix_array.{h,cpp}    # Implémentation tableau des suffixes
│   ├── hash_index.{h,cpp}      # Implémentation table de hachage
│   ├── read_mapper.{h,cpp}     # Algorithme seed-and-vote
│   ├── read_cleaner.{h,cpp}    # Nettoyage des reads
│   ├── biological_sequence.{h,cpp}
│   ├── encoded_sequence.{h,cpp}
│   ├── fasta_file_reader.{h,cpp}
│   ├── fastq_file_reader.{h,cpp}
│   ├── file_reader.{h,cpp}
│   ├── settings.{h,cpp}    # Gestion des options communes
│   ├── benchmark.{h,cpp}   # Mesures temps et mémoire
│   ├── test_*.cpp          # Tests unitaires
│   └── Makefile
├── ressources/             # Fichiers FASTA/FASTQ d'exemple pour les tests
├── external/               # Bibliothèques tierces
│   ├── optionparser/       # Parser d'options (header-only)
│   └── lanceur_benchmark/  # Scripts de benchmark comparatif
├── doc/                    # Configuration Doxygen
│   ├── Doxyfile
│   └── mainpage.dox
└── rapport/                # Rapport LaTeX (compilation séparée)
    ├── main.tex
    ├── sections/
    ├── figures/
    └── bibliographie.bib
```

L'interface `KmerIndex` permet à `ReadMapper` de manipuler indifféremment
un `SuffixArray` ou un `HashIndex`. Le passage de l'un à l'autre se fait
au démarrage du programme via l'option `--hash-index`, sans toucher au
reste du pipeline. Cette séparation permet de comparer rigoureusement
les deux structures sur exactement les mêmes données.

## Tests

Les exécutables `test_*` lancent chacun une suite de tests unitaires :

```sh
./test_encoded_sequence
./test_read_cleaner
./test_hash_index    # inclut la validation croisée SuffixArray vs HashIndex
./test_read_mapper
./test_prog_options
```

Tous les tests doivent passer sans warning ni erreur.

## Résultats sur *Escherichia coli* K-12 MG1655

Les benchmarks ont été conduits sur le génome de référence *E. coli*
K-12 MG1655 (4 641 652 pb) et sept fichiers de reads Illumina
(783 097 reads au total). Avec $k = 15$, en mono-thread :

| Outil                       | Mapping moyen | Temps moyen      | Pic mémoire |
| --------------------------- | ------------- | ---------------- | ----------- |
| `ngs_mapper` + SuffixArray  | 45,2 %        | 47,0 s           | 163 Mo      |
| `ngs_mapper` + HashIndex    | 45,2 %        | 39,5 s           | 1 140 Mo    |
| Bowtie2                     | 65,6 %        | 5,6 s (CPU user) | 24 Mo       |
| BWA-MEM                     | 72,3 %        | 2,8 s (CPU user) | 89 Mo       |

Le détail du protocole, des configurations testées et l'analyse complète
des résultats figurent dans le rapport.

## Limites connues

- L'algorithme de mapping reste volontairement simple : pas d'extension
  fine, pas de soft-clipping, pas de gestion exhaustive des indels. Le
  taux de mapping est donc nettement inférieur à celui des outils de
  production.
- L'indicateur mémoire interne du benchmark correspond à un pic RSS
  cumulé à l'échelle du processus, et non à la mémoire propre de chaque
  étape.
- Le programme est mono-thread.

## Rapport

Le rapport complet (~15 pages) décrit la démarche, les choix
d'implémentation, les complexités théoriques de chaque structure,
le protocole expérimental et l'analyse comparative avec BWA-MEM et
Bowtie2. Il est rédigé en LaTeX dans `rapport/` et compilé via :

```sh
cd rapport/
pdflatex main.tex
bibtex main
pdflatex main.tex
pdflatex main.tex
```

## Documentation

Une configuration Doxygen est fournie dans le dossier `doc/`. Pour
générer la documentation HTML :

```sh
cd doc/
make
```

La documentation sera produite dans `doc/docs/`. Les annotations Doxygen
dans le code restent partielles à ce stade.

## Licence

Le code initial fourni en travaux pratiques est diffusé sous licence
**CeCILL** (cf. en-têtes des fichiers du dossier `src/`). Les ajouts
réalisés dans le cadre de ce projet (modules `kmer_index`, `hash_index`,
`read_cleaner`, `read_mapper`, `benchmark`, `ngs_mapper` et tests
associés) sont diffusés sous la même licence pour assurer la cohérence
de l'ensemble.

Voir <http://www.cecill.info/> pour le texte complet de la licence.

## Remerciements

Ce projet réutilise et étend la base de code fournie en travaux
pratiques de l'UE HAU803I, en particulier les modules de lecture
FASTA/FASTQ, l'encodage compact des séquences biologiques et
l'implémentation initiale du tableau des suffixes.
