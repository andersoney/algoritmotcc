VENV_DIR = ./venv
PYTHON = $(VENV_DIR)/bin/python
PIP = $(VENV_DIR)/bin/pip
LINHA ?= 10
RAIZ ?= ..

.PHONY: all run tempo colisoes simtime setup clean

all: tempo colisoes

$(VENV_DIR)/.installed:
	python3 -m venv $(VENV_DIR)
	$(PIP) install matplotlib numpy
	touch $(VENV_DIR)/.installed

setup: $(VENV_DIR)/.installed

run: tempo

tempo: $(VENV_DIR)/.installed
	$(PYTHON) acompanhar_tempo.py --raiz $(RAIZ) --linha $(LINHA) --saida .

colisoes: $(VENV_DIR)/.installed
	$(PYTHON) acompanhar_tempo.py --raiz $(RAIZ) --linha 8 --saida .

simtime: $(VENV_DIR)/.installed
	$(PYTHON) acompanhar_tempo.py --raiz $(RAIZ) --linha 11 --saida .

clean:
	rm -f tempo_execucao_*.png tempo_execucao_*.pdf colisoes_*.png colisoes_*.pdf metrica_*.png metrica_*.pdf
