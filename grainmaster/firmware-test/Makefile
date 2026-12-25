TARGET = GrainMasterTest
CPP_SOURCES = main.cpp
OPT = -Os
C_SOURCES = ../firmware/fat/disk.c ../firmware/fat/allege.c
C_INCLUDES = -I../firmware/fat
LIBDAISY_DIR ?= ../libDaisy
C_SOURCES += $(LIBDAISY_DIR)/Middlewares/Third_Party/FatFs/src/ff.c $(LIBDAISY_DIR)/Middlewares/Third_Party/FatFs/src/option/ccsbcs.c
SYSTEM_FILES_DIR = $(LIBDAISY_DIR)/core
include $(SYSTEM_FILES_DIR)/Makefile
