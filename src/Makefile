##############################################################################
# Copyright 2025-2026 -- Alban Mancheron                                     #
#                                                                            #
# Author: Alban Mancheron <alban.mancheron@umontpellier.fr>                  #
#                                                                            #
##############################################################################
#                                                                            #
# Ce logiciel est un programme informatique servant à illustrer les concepts #
# de DevOps vus dans le cadre de l'UE HAU803I.                               #
#                                                                            #
# Ce logiciel est régi par la licence CeCILL soumise au droit français et    #
# respectant les principes de diffusion des logiciels libres. Vous pouvez    #
# utiliser, modifier et/ou redistribuer ce programme sous les conditions     #
# de la licence CeCILL telle que diffusée par le CEA, le CNRS et l'INRIA     #
# sur le site "http://www.cecill.info".                                      #
#                                                                            #
# En contrepartie de l'accessibilité au code source et des droits de copie,  #
# de modification et de redistribution accordés par cette licence, il n'est  #
# offert aux utilisateurs qu'une garantie limitée.  Pour les mêmes raisons,  #
# seule une responsabilité restreinte pèse sur l'auteur du programme,  le    #
# titulaire des droits patrimoniaux et les concédants successifs.            #
#                                                                            #
# A cet égard  l'attention de l'utilisateur est attirée sur les risques      #
# associés au chargement,  à l'utilisation,  à la modification et/ou au      #
# développement et à la reproduction du logiciel par l'utilisateur étant     #
# donné sa spécificité de logiciel libre, qui peut le rendre complexe à      #
# manipuler et qui le réserve donc à des développeurs et des professionnels  #
# avertis possédant  des  connaissances  informatiques approfondies.  Les    #
# utilisateurs sont donc invités à charger  et  tester  l'adéquation  du     #
# logiciel à leurs besoins dans des conditions permettant d'assurer la       #
# sécurité de leurs systèmes et ou de leurs données et, plus généralement,   #
# à l'utiliser et l'exploiter dans les mêmes conditions de sécurité.         #
#                                                                            #
# Le fait que vous puissiez accéder à cet en-tête signifie que vous avez     #
# pris connaissance de la licence CeCILL, et que vous en avez accepté les    #
# termes.                                                                    #
#                                                                            #
##############################################################################


###################################
# Configuration de la compilation #
###################################

# Compilateur C+
CXX = g++

# Options de compilation
CXXFLAGS = -Wall -Wextra -ansi -pedantic

# Options pour l'édition des liens
LDFLAGS = 

# Masquage des commandes de compilation
# Il suffit de commenter cette ligne ou d'invoquer make avec l'argument MSQ="" pour voir apparaîre les commandes.
MSQ = @

# Répertoire (caché) contenant les dépendances entre
# les différents fichiers sources
DEPDIR = .dep


######################
# Fichiers du projet #
######################

# Définit la variable contenant tous les programmes à générer par défaut
PROGS = lire_fichier table_suffixes test_prog_options test_encoded_sequence test_read_cleaner test_hash_index test_read_mapper ngs_mapper

# Sources du programme lire_fichier
lire_fichier_SOURCES =				\
  lire_fichier.cpp				\
  file_reader.h file_reader.cpp			\
  fasta_file_reader.h fasta_file_reader.cpp	\
  fastq_file_reader.h fastq_file_reader.cpp	\
  biological_sequence.h biological_sequence.cpp

# Sources du programme table_suffixes
table_suffixes_SOURCES =		\
  table_suffixes.cpp			\
  suffix_array.h suffix_array.cpp

# Sources du programme test_prog_options
test_prog_options_SOURCES =	\
  test_prog_options.cpp		\
  settings.cpp settings.h

# Options de compilation spécifiques (en plus des options globales) du
# programme test_prog_options
test_prog_options_CXXFLAGS = -std=c++11 -I../external/optionparser/

# Sources du programme test_encoded_sequence
test_encoded_sequence_SOURCES =			\
  test_encoded_sequence.cpp			\
  encoded_sequence.cpp encoded_sequence.h

# Sources du programme test_read_cleaner (ajout projet)
test_read_cleaner_SOURCES =			\
  test_read_cleaner.cpp				\
  read_cleaner.cpp read_cleaner.h		\
  biological_sequence.cpp biological_sequence.h

# Sources du programme test_hash_index (ajout projet)
test_hash_index_SOURCES =			\
  test_hash_index.cpp				\
  hash_index.cpp hash_index.h			\
  suffix_array.cpp suffix_array.h

# Sources du programme test_read_mapper (ajout projet)
test_read_mapper_SOURCES =			\
  test_read_mapper.cpp				\
  read_mapper.cpp read_mapper.h			\
  kmer_index.h					\
  suffix_array.cpp suffix_array.h		\
  biological_sequence.cpp biological_sequence.h

# Sources du programme ngs_mapper (programme principal du projet)
# C'est le programme qui orchestre lecture FASTA/FASTQ + ReadCleaner +
# SuffixArray + ReadMapper, et qui s'appuie sur la classe Settings du
# prof pour le parsing d'arguments. Settings utilise optionparser, donc
# il faut les mêmes flags que test_prog_options.
ngs_mapper_SOURCES =				\
  ngs_mapper.cpp				\
  settings.cpp settings.h			\
  biological_sequence.cpp biological_sequence.h	\
  file_reader.cpp file_reader.h			\
  fasta_file_reader.cpp fasta_file_reader.h	\
  fastq_file_reader.cpp fastq_file_reader.h	\
  kmer_index.h					\
  suffix_array.cpp suffix_array.h		\
  hash_index.cpp hash_index.h			\
  read_cleaner.cpp read_cleaner.h		\
  read_mapper.cpp read_mapper.h		\
  benchmark.cpp benchmark.h

ngs_mapper_CXXFLAGS = -std=c++11 -I../external/optionparser/

#################################
# Calcul de la cible par défaut #
#################################

ifeq ($(wildcard $(DEPDIR)), )
# Cas où le répertoire $(DEPDIR) n'existe pas La cible par défaut va
# appeler la cible $(DEPDIR) [qui va créer le répertoire $(DEPDIR)]
# Puis appeler récursivement la commande make.
all: $(DEPDIR)
	$(MAKE)
else
# Cas où le répertoire $(DEPDIR) existe déjà Dans ce cas, la cible par
# défaut correspond à la génération des programmes contenus dans la
# variable $(PROGS)
all: $(PROGS)
# Le répertoire $(DEPDIR) existe, il faut inclure les fichiers qu'il
# contient et qui décrivent les dépendances entre les différents
# fichiers sources
include $(wildcard $(DEPDIR)/*)
endif

################################################
# Automatisation de la gestion des dépendances #
################################################

# L'outil 'make' propose un certain nombre de fonctions de
# manipulation de chaînes de caractères :
# - La fonction 'firstword' renvoie le premier mot de de son paramètre
#   Par exemple l'appel de la fonction 'firstword' sur la chaîne
#   ' toto titi tutu ' renvoie 'toto'
# - La fonction 'strip' supprime les espaces au début et à la fin de
#   son paramètre Par exemple l'appel de strip sur ' toto ' renvoie
#   'toto'

# La fonction 'reduce' suivante (qui n'existe pas nativement dans
# 'make') est une fonction récursive qui s'appelle avec une fonction
# en premier paramètre et une liste de mots (séparés par des espaces)
# en second paramètre.
# Cette fonction applique la fonction passée en paramètre sur deux
# arguments : la tête de la liste et la queue de la liste.
# Le cas d'arrêt est lorsque l'appel récursif produit la même valeur
# que la liste initiale
reduce = $(if $(strip $2),$(call reduce,$1,$(wordlist 2,$(words $2),$2),$(call $1,$(firstword $2),$3)),$3)

# La fonction 'check_uniq' suivante (qui n'existe pas nativement non
# plus) prend un élément à chercher et une liste en paramètre. Si
# l'élément cherché est présent dans la liste, la liste est renvoyée
# en l'état, sinon la liste est renvoyée avec l'élément ajouté à la
# fin.
check_uniq = $(if $(filter $1,$2),$2,$2 $1)

# La fonction 'uniq' suivante (elle non plus n'existe pas nativement)
# prend une liste en paramètre et renvoie la liste sans doublons.
uniq = $(call reduce,check_uniq,$1)

# Fonction permettant de définir les variables spécifiques associées à
# un programme.
# L'appel de 'add_program' avec le paramètre 'toto' va générer la
# variable 'toto_OBJECTS' qui va contenir tous les fichiers .o
# nécessaires à la fabrication du binaire 'toto'.
# Tous les fichiers "objects" seront par ailleurs préfixés de 'toto_'
# (e.g., si le fichier 'titi.cpp' fait partie des sources de 'toto',
# alors le fichier 'toto_titi.o' sera ajouté aux dépendances de 'toto'
# et la règle de fabrication de 'toto_titi.o' à partir de 'titi.cpp'
# sera générée.
define add_program =
  $(eval curcpp := $(filter %.cpp,$($(1)_SOURCES)))
  $(1)_OBJECTS = $(patsubst %.cpp,$(1)_%.o,$(curcpp))
  $(1): $$($(1)_OBJECTS)
	@echo "Fabrication du fichier '$$@' à partir de '$$^'"
	$(MSQ)$(CXX) $(LDFLAGS) $($(1)_LDFLAGS) $$^ $($(1)_LIBS:%=-l%) -o $(1)
	@echo
  $(1)_%.o: %.cpp
	@echo "Compilation du fichier '$$<'"
	@echo "- création du fichier de dépendances '$(DEPDIR)/$$(@:.o=.depend)'"
	@echo "- création du fichier '$$@'"
	$(MSQ)$(CXX) $(CXXFLAGS) $($(1)_CXXFLAGS) -MT $$@ -MMD -MP -MF $(DEPDIR)/$$(@:.o=.depend) -c -o $$@ $$<
	@echo
  OBJECTS += $$($(1)_OBJECTS)
endef

# Pour chaque programme de la variable $(PROGS) on appelle la fonction
# add_program
$(foreach prog, $(PROGS),$(eval $(call add_program,$(prog))))

# Construction de la liste de tous les fichiers requis pour le projet
# (avec suppression des doublons)
FILES=$(call uniq,$(foreach prog,$(PROGS),$($(prog)_SOURCES))) Makefile
# Extraction des fichiers .cpp de la liste des fichiers du projet
SOURCES=$(filter %.cpp,$(FILES))
# Extraction des fichiers .h de la liste des fichiers du projet
HEADERS=$(filter %.h,$(FILES))


####################
# Liste des cibles #
####################

# Cibles factices
.PHONY: all clean

# Suffixes des fichiers à gérer
.SUFFIXES: .h .cpp .o .depend

# Répertoire contenant les dépendances
$(DEPDIR):
	@echo "Création du répertoire de stockage des dépendances des fichiers sources"
	$(MSQ)mkdir -p "$@"

# Nettoyage
clean:
	@test -z "$(DEPDIR)" || echo "Suppression du répertoire contenant les dépendances ($(DEPDIR))"
	$(MSQ)test -z "$(DEPDIR)" || rm -rf "$(DEPDIR)"
	@test -z "$(PROGS)" || echo "Suppression des programmes ($(PROGS))"
	$(MSQ)test -z "$(PROGS)" || rm -f $(PROGS)
	@test -z "$(OBJECTS)" || echo "Suppression des fichiers binaires ($(OBJECTS))"
	$(MSQ)test -z "$(OBJECTS)" || rm -f $(OBJECTS)
	@echo "Suppression des fichiers de backup"
	$(MSQ)rm -f *~
	@echo
