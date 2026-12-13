# Projet : PolyProto v2, avec le bootloader de la Daisy
# Le programme vit dans la flash QSPI de 8 Mo et tourne en SRAM (480 Ko disponibles).
TARGET = PolyProtoV2
CPP_SOURCES = main.cpp
OPT = -O2
APP_TYPE = BOOT_SRAM

# Chemin vers libDaisy (git submodule ou dossier voisin)
LIBDAISY_DIR ?= libDaisy

SYSTEM_FILES_DIR = $(LIBDAISY_DIR)/core
include $(SYSTEM_FILES_DIR)/Makefile
