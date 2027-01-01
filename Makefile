# Makefile — Application de gestion des prêts de livres (C99)
# Compatible GCC sous Windows (MinGW / TDM-GCC, Git Bash ou cmd).
# Construit l'application graphique (bibliotheque.exe, interface à boutons
# et onglets, API Win32) et les tests unitaires.

ifeq ($(origin CC),default)
CC = gcc
endif
CFLAGS   = -std=c99 -O2 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8

SRC = ui.c date_utils.c livre.c adherent.c pret.c config.c fichier.c
OBJ = $(SRC:.c=.o)

# Application graphique : gui.c + modules métier
GUI_SRC = gui.c $(SRC)
GUI_OBJ = $(GUI_SRC:.c=.o)

# Détection de l'environnement : Windows + shell POSIX (Git Bash / MSYS), Windows cmd.
ifneq (,$(findstring sh,$(notdir $(SHELL))))
  ENV_POSIX = 1
endif

ifeq ($(OS),Windows_NT)
  EXE       = bibliotheque.exe
  TEST_EXE  = tests/test_unites.exe
  GUI_LIBS  = -mwindows -lgdi32 -luser32 -lmsimg32
  ifeq ($(ENV_POSIX),1)
    CLEAN_CMD = rm -f $(OBJ) $(GUI_OBJ) $(EXE) tests/test_unites tests/test_unites.exe tests/*.o
    RUN_CMD   = ./$(EXE)
    TEST_CMD  = ./$(TEST_EXE)
  else
    CLEAN_CMD = del /Q *.o $(EXE) tests\test_unites.exe tests\*.o 2>NUL
    RUN_CMD   = $(EXE)
    TEST_CMD  = tests\test_unites.exe
  endif
  GRAPHIQUE = 1
else
  EXE       = bibliotheque.exe
  TEST_EXE  = tests/test_unites
  GUI_LIBS  =
  CLEAN_CMD = rm -f $(OBJ) $(GUI_OBJ) $(EXE) tests/test_unites tests/*.o
  RUN_CMD   = ./$(EXE)
  TEST_CMD  = ./$(TEST_EXE)
  GRAPHIQUE =
endif

ifeq ($(GRAPHIQUE),1)
all: $(EXE)

# Application graphique (interface à boutons : gui.c + modules métier)
$(EXE): $(GUI_OBJ)
	$(CC) $(CFLAGS) $(GUI_LIBS) -o $@ $(GUI_OBJ)
else
# L'interface graphique utilise l'API Win32 : hors Windows, seuls les tests sont construits.
all: test
endif

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Tests unitaires (dates, règles de gestion)
test: $(TEST_EXE)
	$(TEST_CMD)

$(TEST_EXE): tests/test_unites.c $(OBJ)
	$(CC) $(CFLAGS) -I. -o $@ tests/test_unites.c $(OBJ)

run: $(EXE)
	$(RUN_CMD)

clean:
	-$(CLEAN_CMD)

.PHONY: all run clean test
