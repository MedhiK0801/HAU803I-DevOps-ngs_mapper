##############################################################################
# Copyright 2024-2025 -- Alban Mancheron                                     #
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

# Récupère le répertoire courant
CURRENT_DIRECTORY := $(realpath $(dir $(firstword $(MAKEFILE_LIST))))
# - La variable 'MAKEFILE_LIST' contient la liste des noms de Makefile
#   invoqués par la commande 'make'.
# - La fonction 'firstword' permet de récupérer la première valeur de
#   la liste.
# - La fonction 'dir' permet de récupérer la partie correspondant au
#   répertoire du nom de fichier passé en paramètre qui est ici le
#   chemin absolu de la racine au Makefile.
# - La fonction 'realpath' permet de récupérer le chemin canonique
#   (absolu, sans liens de navigation '.' ou '..', sans liens
#   symboliques, sans séparateurs répétés) à partir de la racine du
#   système de fichier.

# Générateur de documentation
DOXYGEN_CMD := doxygen

# Fichier de configuration
DOXYGEN_CONFIG := $(CURRENT_DIRECTORY)/Doxyfile
ifeq ($(realpath $(DOXYGEN_CONFIG)),)
  $(error "Le fichier '$(DOXYGEN_CONFIG)' n'a pas été trouvé.")
endif

# Récupère le répertoire destination racine de la documentation
DOXYGEN_OUTPUTDIR := $(strip $(shell grep '^OUTPUT_DIRECTORY ' "$(DOXYGEN_CONFIG)" | cut -d'=' -f2))
# - La commande de shell invoquée (grep) permet de récupérer la ligne
#   qui définit le nom du répertoire qui contiendra la documentation
#   générée ; cette ligne est de la forme:
#   OUTPUT_DIRECTORY = <répertoire>
#   En passant cette ligne à la commande cut (via le '|') on la
#   découpe utilisant le symbole '=' (option '-d') et on récupère le
#   second champ (option '-f').
# - La fonction 'strip' permet d'enlever les espaces blancs avant et
#   après la chaîne de caractère (ici le nom du répertoire qui
#   contiendra la documentation).
ifeq ($(DOXYGEN_OUTPUTDIR),)
  # Si rien n'est spécifié, c'est que tout doit apparaître dans le répertoire courant.
  DOXYGEN_OUTPUTDIR := $(CURRENT_DIRECTORY)
else
  ifeq ($(patsubst /%,,$(DOXYGEN_OUTPUTDIR)),)
    # Le répertoire destination est déjà un répertoire absolu.
    # Il faut juste le rendre canonique
    DOXYGEN_OUTPUTDIR := $(abspath $(DOXYGEN_OUTPUTDIR))
  else
    # Le répertoire destination est un répertoire relatif, donc à
    # créer par rapport à la valeur de la variable
    # CURRENT_DIRECTORY.
    DOXYGEN_OUTPUTDIR := $(abspath $(CURRENT_DIRECTORY)/$(DOXYGEN_OUTPUTDIR))
  endif
  # Contrairement à la fonction 'realpath' qui vérifie l'existence du
  # chemin, la fonction 'abspath' renvoie juste un chemin absolu, même
  # si le chemin n'existe pas.
endif

# Liste des cibles qui seront générées
TARGETS = 
# Liste des sous-répertoires qui seront créés
ifeq ($(DOXYGEN_OUTPUTDIR),$(CURRENT_DIRECTORY))
  TARGETS_SUBDIRS =
else
  TARGETS_SUBDIRS = "$(DOXYGEN_OUTPUTDIR)"
endif

# Récupère si la documentation HTML doit être générée
DOXYGEN_HTML := $(strip $(shell grep '^GENERATE_HTML ' "$(DOXYGEN_CONFIG)" | cut -d'=' -f2 | tr '[[:lower:]]' '[[:upper:]]'))
ifeq ($(DOXYGEN_HTML),YES)
  # Récupère le répertoire destination de la documentation HTML
  DOXYGEN_HTML_OUTPUTDIR := $(strip $(shell grep '^HTML_OUTPUT ' "$(DOXYGEN_CONFIG)" | cut -d'=' -f2))
  valid := true
  ifeq ($(DOXYGEN_HTML_OUTPUTDIR),)
    DOXYGEN_HTML_OUTPUTDIR := $(DOXYGEN_OUTPUTDIR)
    valid := false
  else
    ifeq ($(patsubst /%,,$(DOXYGEN_HTML_OUTPUTDIR)),)
      # Le répertoire destination est déjà un répertoire absolu.
      # Il faut juste le rendre canonique
      DOXYGEN_HTML_OUTPUTDIR := $(abspath $(DOXYGEN_HTML_OUTPUTDIR))
    else
      # Le répertoire destination est un répertoire relatif, donc à
      # créer par rapport à la valeur de la variable
      # DOXYGEN_OUTPUTDIR.
      DOXYGEN_HTML_OUTPUTDIR := $(abspath $(DOXYGEN_OUTPUTDIR)/$(DOXYGEN_HTML_OUTPUTDIR))
    endif
    subdir=$(subst $(DOXYGEN_OUTPUTDIR),,$(DOXYGEN_HTML_OUTPUTDIR))
    ifeq ($(subdir),)
      # Si subdir est vide c'est que ce n'est pas un sous-répertoire
      valid := false
    else
      ifeq ($(subdir),$(DOXYGEN_HTML_OUTPUTDIR))
        # Si subdir est égal au répertoire DOXYGEN_HTML_OUTPUTDIR
        # c'est que ce n'est pas non plus un sous-répertoire
        valid := false
      endif
    endif
  endif
  ifeq ($(valid),true)
    TARGETS += html
    ifeq ($(DOXYGEN_OUTPUTDIR),$(CURRENT_DIRECTORY))
      TARGETS_SUBDIRS += "$(DOXYGEN_HTML_OUTPUTDIR)"
    endif
  else
    $(error "Ce makefile refuse de générer de la documentation HTML si celle-ci n'est pas crée dans un sous-répertoire de '$(DOXYGEN_OUTPUTDIR)' (or votre configuration aboutirait à générer la documentation HTML dans le répertoire '$(DOXYGEN_HTML_OUTPUTDIR)'). Veuillez adapter le paramètre 'HTML_OUTPUT' du fichier '$(DOXYGEN_CONFIG)'")
  endif
endif

# Récupère si la documentation LaTeX doit être générée
DOXYGEN_LATEX := $(strip $(shell grep '^GENERATE_LATEX ' "$(DOXYGEN_CONFIG)" | cut -d'=' -f2 | tr '[[:lower:]]' '[[:upper:]]'))
ifeq ($(DOXYGEN_LATEX),YES)
  # Récupère le répertoire destination de la documentation LaTeX
  DOXYGEN_LATEX_OUTPUTDIR := $(strip $(shell grep '^LATEX_OUTPUT ' "$(DOXYGEN_CONFIG)" | cut -d'=' -f2))
  valid := true
  ifeq ($(DOXYGEN_LATEX_OUTPUTDIR),)
    DOXYGEN_LATEX_OUTPUTDIR := $(DOXYGEN_OUTPUTDIR)
    valid := false
  else
    ifeq ($(patsubst /%,,$(DOXYGEN_LATEX_OUTPUTDIR)),)
      # Le répertoire destination est déjà un répertoire absolu.
      # Il faut juste le rendre canonique
      DOXYGEN_LATEX_OUTPUTDIR := $(abspath $(DOXYGEN_LATEX_OUTPUTDIR))
    else
      # Le répertoire destination est un répertoire relatif, donc à
      # créer par rapport à la valeur de la variable
      # DOXYGEN_OUTPUTDIR.
      DOXYGEN_LATEX_OUTPUTDIR := $(abspath $(DOXYGEN_OUTPUTDIR)/$(DOXYGEN_LATEX_OUTPUTDIR))
    endif
    subdir=$(subst $(DOXYGEN_OUTPUTDIR),,$(DOXYGEN_LATEX_OUTPUTDIR))
    ifeq ($(subdir),)
      # Si subdir est vide c'est que ce n'est pas un sous-répertoire
      valid := false
    else
      ifeq ($(subdir),$(DOXYGEN_LATEX_OUTPUTDIR))
        # Si subdir est égal au répertoire DOXYGEN_LATEX_OUTPUTDIR
        # c'est que ce n'est pas non plus un sous-répertoire
        valid := false
      endif
    endif
  endif
  ifeq ($(valid),true)
    TARGETS += latex pdf
    ifeq ($(DOXYGEN_OUTPUTDIR),$(CURRENT_DIRECTORY))
      TARGETS_SUBDIRS += "$(DOXYGEN_LATEX_OUTPUTDIR)" "$(DOXYGEN_OUTPUTDIR)/refman.pdf"
    endif
    TARGETS_SUBDIRS += "$(DOXYGEN_OUTPUTDIR)/refman.pdf"
  else
    $(error "Ce makefile refuse de générer de la documentation LaTeX (et donc pdf) si celle-ci n'est pas crée dans un sous-répertoire de '$(DOXYGEN_OUTPUTDIR)' (or votre configuration aboutirait à générer la documentation LaTeX dans le répertoire '$(DOXYGEN_LATEX_OUTPUTDIR)'). Veuillez adapter le paramètre 'LaTeX_OUTPUT' du fichier '$(DOXYGEN_CONFIG)'")
  endif
endif

# Masquage des commandes de compilation
# Il suffit de commenter cette ligne ou d'invoquer make avec l'argument MSQ="" pour voir apparaîre les commandes.
MSQ = @

####################
# Liste des cibles #
####################

# Cibles factices
.PHONY: all clean $(TARGETS)

all: $(TARGETS)

$(TARGETS): run

run: $(DOXYGEN_CONFIG)
	@echo "Génération de la documentation"
	$(MSQ)$(DOXYGEN_CMD) $(DOXYGEN_CONFIG)

ifneq ($(findstring pdf,$(TARGETS)),)
  # Comme son nom l'indique, la fonction findstring cherche la chaîne
  # donnée en premier argument dans le second paramètre et renvoie la
  # chaîne si elle est trouvée et la chaîne vide sinon. On aurait pû
  # écrire "ifeq ($(findstring pdf,$(TARGETS)),pdf)", mais c'est plus
  # rapide de vérifier qu'une chaîne est vide plutôt que de comparer
  # deux chaîne non vides...

pdf: $(DOXYGEN_OUTPUTDIR)/documentation.pdf

$(DOXYGEN_OUTPUTDIR)/documentation.pdf: latex
	@echo "Génération de la documentation au format PDF"
	$(MSQ)$(MAKE) -C "${DOXYGEN_LATEX_OUTPUTDIR}"
	$(MSQ)mv "${DOXYGEN_LATEX_OUTPUTDIR}/refman.pdf" "$@"
	@echo "Fichier '$@' créé"

endif

info:
	@echo "CURRENT_DIRECTORY: '$(CURRENT_DIRECTORY)'"
	@echo "DOXYGEN_CMD: '$(DOXYGEN_CMD)'"
	@echo "DOXYGEN_CONFIG: '$(DOXYGEN_CONFIG)'"
	@echo "DOXYGEN_OUTPUTDIR: '$(DOXYGEN_OUTPUTDIR)'"
	@echo "TARGETS: '$(TARGETS)'"
	@echo "DOXYGEN_HTML: '$(DOXYGEN_HTML)'"
	@echo "DOXYGEN_HTML_OUTPUTDIR: '$(DOXYGEN_HTML_OUTPUTDIR)'"
	@echo "DOXYGEN_LATEX: '$(DOXYGEN_LATEX)'"
	@echo "DOXYGEN_LATEX_OUTPUTDIR: '$(DOXYGEN_LATEX_OUTPUTDIR)'"

# Nettoyage
clean:
	@echo "Suppression des répertoires contenant la documentation s'ils existent ($(TARGETS_SUBDIRS))"
	$(MSQ)rm -rf $(TARGETS_SUBDIRS)
	@echo "Suppression des fichiers de backup"
	$(MSQ)rm -f *~
	@echo
