CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c99 -O2

PROGRAMA = tp3
FONTES = main.c cifra.c Frequencia.c kmp.c bmh.c jogo.c

# Detecta Windows
ifeq ($(OS),Windows_NT)
    EXE = .exe
    PYTHON ?= python
    EXEC = 
else
    EXE =
    PYTHON ?= python3
    EXEC = ./
endif

DADOS = dados
RESULTADOS = resultados

CSV_BUSCA = $(DADOS)/benchmark_busca.csv
CSV_CIFRA = $(DADOS)/benchmark_cifra.csv

# Criacao de diretorios
MKDIRS = $(PYTHON) -c "import os; os.makedirs('$(DADOS)', exist_ok=True); os.makedirs('$(RESULTADOS)/tabelas', exist_ok=True)"

# Limpeza multiplataforma
CLEAN_FILES = $(PYTHON) -c "import os; files = ['tp3', 'tp3.exe', 'testes', 'testes.exe', 'testes_jogo', 'testes_jogo.exe', 'benchmark_busca', 'benchmark_busca.exe', 'benchmark_cifra', 'benchmark_cifra.exe', 'copia.txt', 'bench_cifra_entrada.tmp', 'bench_cifra_saida.tmp', 'bau_misterioso.tmp']; [os.remove(f) for f in files if os.path.isfile(f)]"

CLEAN_DIRS = $(PYTHON) -c "import shutil, os; [shutil.rmtree(d, ignore_errors=True) for d in ['$(RESULTADOS)', '$(DADOS)', 'scripts/__pycache__']]"

.PHONY: all run clean benchmark benchmark-cifra tabelas graficos analise experimentos test testes test-jogo

# Compilacao principal
all: $(PROGRAMA)

$(PROGRAMA): $(FONTES) cifra.h Frequencia.h kmp.h bmh.h jogo.h
	$(CC) $(CFLAGS) -o $@$(EXE) $(FONTES)

# Execucao
run: $(PROGRAMA)
	$(EXEC)$(PROGRAMA)$(EXE)

# Testes
testes: testes.c kmp.c bmh.c cifra.c Frequencia.c kmp.h bmh.h cifra.h Frequencia.h
	$(CC) $(CFLAGS) -o $@$(EXE) testes.c kmp.c bmh.c cifra.c Frequencia.c

test: testes
	$(EXEC)testes$(EXE)

# Testes do minigame Bau Misterioso
testes_jogo: testes_jogo.c jogo.c cifra.c Frequencia.c jogo.h cifra.h Frequencia.h
	$(CC) $(CFLAGS) -o $@$(EXE) testes_jogo.c jogo.c cifra.c Frequencia.c

test-jogo: testes_jogo
	$(EXEC)testes_jogo$(EXE)

# Benchmark KMP x BMH
benchmark_busca: benchmark_busca.c cronometro.h kmp.c bmh.c kmp.h bmh.h
	$(CC) $(CFLAGS) -o $@$(EXE) benchmark_busca.c kmp.c bmh.c

benchmark: benchmark_busca
	$(MKDIRS)
	$(EXEC)benchmark_busca$(EXE) $(CSV_BUSCA)

# Benchmark complementar: cifra e frequencia
benchmark_cifra: benchmark_cifra.c cronometro.h cifra.c Frequencia.c cifra.h Frequencia.h
	$(CC) $(CFLAGS) -o $@$(EXE) benchmark_cifra.c cifra.c Frequencia.c

benchmark-cifra: benchmark_cifra
	$(MKDIRS)
	$(EXEC)benchmark_cifra$(EXE) $(CSV_CIFRA)

# Geracao de dados
$(CSV_BUSCA):
	$(MAKE) benchmark

$(CSV_CIFRA):
	$(MAKE) benchmark-cifra

# Analises
tabelas: $(CSV_BUSCA)
	$(PYTHON) scripts/gerar_tabelas.py

graficos: $(CSV_BUSCA)
	$(PYTHON) scripts/gerar_graficos.py

# Fluxo completo
experimentos:
	$(MAKE) test
	$(MAKE) benchmark
	$(MAKE) benchmark-cifra
	$(MAKE) tabelas
	$(MAKE) graficos

# Limpeza
clean:
	$(CLEAN_FILES)
	$(CLEAN_DIRS)