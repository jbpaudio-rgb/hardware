TARGET = GrainMaster
CPP_SOURCES = main.cpp
OPT = -Os
CPP_STANDARD = -std=gnu++17
C_SOURCES = fat/disk.c fat/allege.c
C_INCLUDES = -Ifat
LIBDAISY_DIR ?= ../libDaisy
# carte microSD : FatFS de libDaisy, avec nos options dans fat/ffconf.h
C_SOURCES += $(LIBDAISY_DIR)/Middlewares/Third_Party/FatFs/src/ff.c $(LIBDAISY_DIR)/Middlewares/Third_Party/FatFs/src/option/ccsbcs.c
SYSTEM_FILES_DIR = $(LIBDAISY_DIR)/core
include $(SYSTEM_FILES_DIR)/Makefile
