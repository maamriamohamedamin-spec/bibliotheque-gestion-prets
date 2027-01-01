# Makefile — Application de gestion des prêts de livres (C99)
# Compatible GCC sous Windows (MinGW / TDM-GCC, Git Bash ou cmd) et Linux.
# Sous Windows, la cible par défaut construit l'application graphique
# (bibliotheque.exe, interface à boutons et onglets, API Win32).
# La version console reste disponible avec « make console ».

ifeq ($(origin CC),default)
CC = gcc
endif
CFLAGS   = -std=c99 -O2 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8

SRC = main.c ui.c date_utils.c livre.c adherent.c pret.c config.c fichier.c stats.c
OBJ = $(SRC:.c=.o)
OBJ_SANS_MAIN = $(filter-out main.o,$(OBJ))

# Modules communs à l'interface graphique (gui.c + logique métier, sans ui.c de la console)
GUI_SRC = gui.c ui.c date_utils.c livre.c adherent.c pret.c config.c fichier.c
GUI_OBJ = $(GUI_SRC:.c=.o)

# Détection de l'environnement : Windows + shell POSIX (Git Bash / MSYS), Windows cmd, ou Linux.
ifneq (,$(findstring sh,$(notdir $(SHELL))))
  ENV_POSIX = 1
endif

ifeq ($(OS),Windows_NT)
  EXE         = bibliotheque.exe
  CONSOLE_EXE = bibliotheque-console.exe
  TEST_EXE    = tests/test_unites.exe
  GUI_LIBS    = -mwindows -lgdi32 -luser32 -lmsimg32
  ifeq ($(ENV_POSIX),1)
    CLEAN_CMD = rm -f $(OBJ) $(GUI_OBJ) $(EXE) $(CONSOLE_EXE) tests/test_unites tests/test_unites.exe tests/*.o
    RUN_CMD   = ./$(EXE)
    RUN_CONSOLE_CMD = ./$(CONSOLE_EXE)
    TEST_CMD  = ./$(TEST_EXE)
  else
    CLEAN_CMD = del /Q *.o $(EXE) $(CONSOLE_EXE) tests\test_unites.exe tests\*.o 2>NUL
    RUN_CMD   = $(EXE)
    RUN_CONSOLE_CMD = $(CONSOLE_EXE)
    TEST_CMD  = tests\test_unites.exe
  endif
  GRAPHIQUE = 1
else
  EXE         = bibliotheque
  CONSOLE_EXE = bibliotheque
  TEST_EXE    = tests/test_unites
  GUI_LIBS    =
  CLEAN_CMD   = rm -f $(OBJ) $(GUI_OBJ) $(EXE) tests/test_unites tests/*.o
  RUN_CMD     = ./$(EXE)
  RUN_CONSOLE_CMD = ./$(EXE)
  TEST_CMD    = ./$(TEST_EXE)
  GRAPHIQUE  =
endif

ifeq ($(GRAPHIQUE),1)
all: $(EXE)

# Application graphique (interface à boutons : gui.c + modules métier)
$(EXE): $(GUI_OBJ)
	$(CC) $(CFLAGS) $(GUI_LIBS) -o $@ $(GUI_OBJ)

# Application console (cahier des charges : menus 1 à 8 + 0)
console: $(CONSOLE_EXE)

$(CONSOLE_EXE): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

run-console: $(CONSOLE_EXE)
	$(RUN_CONSOLE_CMD)
else
all: $(EXE)

$(EXE): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

console: $(EXE)
endif

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Tests unitaires (dates, règles de gestion)
test: $(TEST_EXE)
	$(TEST_CMD)

$(TEST_EXE): tests/test_unites.c $(OBJ_SANS_MAIN)
	$(CC) $(CFLAGS) -I. -o $@ tests/test_unites.c $(OBJ_SANS_MAIN)

run: $(EXE)
	$(RUN_CMD)

clean:
	-$(CLEAN_CMD)

.PHONY: all run run-console console clean test
