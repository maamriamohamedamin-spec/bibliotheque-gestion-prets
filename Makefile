# Makefile — Application de gestion des prêts de livres (C99)
# Compatible GCC sous Windows (MinGW / TDM-GCC, Git Bash ou cmd) et Linux.

# Sous Windows, préférer le gcc de MinGW/TDM-GCC (exécutable autonome, sans DLL externe).
ifeq ($(origin CC),default)
CC = gcc
endif
CFLAGS   = -std=c99 -O2 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8
LDFLAGS  =

SRC = main.c ui.c date_utils.c livre.c adherent.c pret.c config.c fichier.c stats.c
OBJ = $(SRC:.c=.o)
OBJ_SANS_MAIN = $(filter-out main.o,$(OBJ))

# Détection de l'environnement : Windows + shell POSIX (Git Bash / MSYS), Windows cmd, ou Linux.
ifneq (,$(findstring sh,$(notdir $(SHELL))))
  ENV_POSIX = 1
endif

ifeq ($(OS),Windows_NT)
  EXE       = bibliotheque.exe
  TEST_EXE  = tests/test_unites.exe
  ifeq ($(ENV_POSIX),1)
    CLEAN_CMD = rm -f $(OBJ) $(EXE) tests/test_unites tests/test_unites.exe tests/*.o
    RUN_CMD   = ./$(EXE)
    TEST_CMD  = ./$(TEST_EXE)
  else
    CLEAN_CMD = del /Q *.o $(EXE) tests\test_unites.exe tests\*.o 2>NUL
    RUN_CMD   = $(EXE)
    TEST_CMD  = tests\test_unites.exe
  endif
else
  EXE       = bibliotheque
  TEST_EXE  = tests/test_unites
  CLEAN_CMD = rm -f $(OBJ) $(EXE) tests/test_unites tests/*.o
  RUN_CMD   = ./$(EXE)
  TEST_CMD  = ./$(TEST_EXE)
endif

all: $(EXE)

$(EXE): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Tests unitaires (dates, règles de gestion)
test: $(TEST_EXE)
	$(TEST_CMD)

$(TEST_EXE): tests/test_unites.c $(OBJ_SANS_MAIN)
	$(CC) $(CFLAGS) -I. -o $@ tests/test_unites.c $(OBJ_SANS_MAIN) $(LDFLAGS)

run: $(EXE)
	$(RUN_CMD)

clean:
	-$(CLEAN_CMD)

.PHONY: all run clean test
