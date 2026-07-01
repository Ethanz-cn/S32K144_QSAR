#====================================================================================================
#
#    @file        Makefile
#    @version     1.0.1
#
#    @brief       Integration Framework - Internal build application Makefile.
#    @details     File used to build the the framework application.
#
#===================================================================================================
#    Platform        : ARM
#    Build Version   : S32K14x_MCAL_1_0_1_RTM_ASR_REL_4_3_REV_0001_20190620
#
#   (c) Copyright 2006-2016 Freescale Semiconductor, Inc. 
#       Copyright 2017 - 2018 NXP
#       All Rights Reserved.
#
#    This file contains sample code only. It is not part of the production code deliverables.
#
#====================================================================================================
#

################################################################################
# Command separator
################################################################################
#
	# running on windows command prompt
	COMMAND_SEPARATOR = &&
	COMMAND_INTERPRETER = cmd

################################################################################
# Path to the root directory of the project
################################################################################
ifeq ($(ROOT_DIR),)
ROOT_DIR :=  .
endif

#
################################################################################
# Load and check the configuration
################################################################################
SAMPLE_APP_NAME := S32K144_QSAR
CFG_MAK_FILE := $(ROOT_DIR)/make/config.mak

DERIVATIVE := S32K144

#
# Including local configuration file
#
-include $(CFG_MAK_FILE)
# Check the dev dir
$(shell echo makefile root  dir  $(abspath $(ROOT_DIR))  1>&2)
#
# Including cygwin environment tools (absolute paths)
#
include $(MAKE_DEV_DIR)/tools.mak


# Check the dev dir
ifeq ($(strip $(DEV_DIR)),)
$(error Development directory path (DEV_DIR) is empty)
endif


#current_dir = $(shell pwd)


# Check the Build dir
ifeq ($(strip $(BUILD_DIR)),)
$(error Build directory path (BUILD_DIR) is empty)
endif

# Check the device name
ifeq ($(strip $(DERIVATIVE)),)
$(error Device name (DERIVATIVE) is empty)
endif

# Check the toolchain name
ifeq ($(strip $(TOOLCHAIN)),)
$(error Toolchain name (TOOLCHAIN) is empty)
endif
	
ifeq ($(TOOLCHAIN),gcc)
    ifeq ($(GCC_DIR),)
    $(error Toolchain name GCC_DIR is empty)
    endif
    TOOLCHAIN_DIR := $(GCC_DIR)
    ACTIVE_TOOL := gccarm
endif

# Check the Toolchain dir
ifeq ($(strip $(TOOLCHAIN_DIR)),)
$(error TOOLCHAIN directory path $(TOOLCHAIN_DIR) is empty)
endif
#

# Check log file
ifeq ($(strip $(BUILD_LOG)),)
BUILD_LOG = build.log
$(shell echo Using default BUILD_LOG: $(BUILD_LOG). Other options - file_name or None 1>&2)
endif

ifneq ($(strip $(BUILD_LOG)),None)
CAPTURE_OUTPUT = 2>&1 | $(TEE) -a $(OUT_DIR)/$(BUILD_LOG); \
if test ! "$${PIPESTATUS[0]}" -eq 0 ; then  \
 $(ECHO) ERROR: Build of $(SAMPLE_APP_NAME) has failed >>$(OUT_DIR)/$(BUILD_LOG); \
 $(DO_BEFORE_BUILD_FAIL) \
 exit 1; fi;
else
CAPTURE_OUTPUT :=
endif

# Flags used for SUPERVISOR mode
USED_RUNMODE =  SUPR 
MODEFLAG = -DMCAL_ENABLE_SUPERVISOR_MODE
$(shell echo Using runmode SUPERVISOR 1>&2)

################################################################################
# Path conversion utilities
################################################################################
winpath = $(patsubst /cygdrive/$(word 2,$(subst /, , $(1)))%,$(word 2,$(subst /, ,$(1))):%,$(1))
# cygpath = $(if $(findstring :,$(1)),/cygdrive/$(subst :,,$(1)),$(1))
# cmdpath = $(subst /,\,$(1))

################################################################################
# Builder specific options defined in the included make
#
#	CC; LD; AS ... 			generators
#	CCOPT; LDOPT; ASOPT		their options
#	LIBS; INCLUDE_DIRS; SRC_FILES	system libs, inlude dirs, and sourceinclude files
#
#	EXE_EXT				test file extentions
#	COMPILE_C_FILE			macro called for "C -> OBJ" rule
#	COMPILE_S_FILE			macro called for "S -> OBJ" rule (could be blank)
#	LINK_O_FILES			macro called for "OBJ -> $(EXE_EXT)" rule
#
################################################################################
# Include the sample specification make file
include $(MAKE_DEV_DIR)/files.mak

#include general compiler options options
include  $(MAKE_DEV_DIR)/compiler_options.mak



# Create Output directory
OUT_DIR			= $(BUILD_DIR)/build

# define object creation macro
ifneq ($(strip $(BUILD_LOG)),None)
CAPTURE_OUTPUT = 2>&1 | $(TEE) -a $(OUT_DIR)/$(BUILD_LOG); \
if test ! "$${PIPESTATUS[0]}" -eq 0 ; then  \
 $(ECHO) ERROR: Build of $(SAMPLE_APP_NAME) has failed >>$(OUT_DIR)/$(BUILD_LOG); \
 $(DO_BEFORE_BUILD_FAIL) \
 exit 1; fi;
else
CAPTURE_OUTPUT :=
endif



# List of all source file names (.c files in SRC_DIRS directories and SRC_FILES)
SRC_FILES := $(foreach DIR,$(SRC_DIRS), $(wildcard $(call winpath, $(DIR))/*.c)) $(foreach FILE, $(SRC_FILES), $(call winpath, $(FILE)))
OUT_FILES     := $(foreach DIR,$(SRC_DIRS),$(notdir $(wildcard $(DIR)/*.c))) $(notdir $(SRC_FILES))
PARSE_FILES := $(OUT_FILES:.c=.par)
OUT_FILES := $(OUT_FILES:.c=.o)
OUT_FILES := $(OUT_FILES:.C=.o)
OUT_FILES := $(OUT_FILES:.s=.o)
OUT_FILES := $(OUT_FILES:.asm=.o)
OUT_FILES := $(sort $(OUT_FILES))

# Append directories of the SRC_FILES
SRC_DIRS += $(dir $(SRC_FILES))
#$(shell echo down $(SRC_DIRS) 1>&2)

# List of include files (must be in the cygwin path format since they are used in prerequisities)
INCLUDE_FILES := $(foreach DIR, $(INCLUDE_DIRS), $(wildcard $(DIR)/*.h))

# List of include directories (must be in the windows path format since it's passed to the compiler)
INCLUDE_DIRS := $(foreach DIR, $(INCLUDE_DIRS), $(call winpath, $(DIR)))
# print path to used linker script files

$(shell echo Linker command file = $(LINKER_DEFS) 1>&2)

OBJ_OUTPUT_PATH1 = $(BUILD_DIR)


#$(eval $(call targetcheck_rule))
#macros used for building the source files
COMPILE_C_FILE = $(CC) $(ccopt) -DFILE_BASENAME=$(basename $(notdir $<)) -c $(call winpath, $<) $(addprefix -I, $(INCLUDE_DIRS)) -o $(call winpath, $(OUT_DIR)/$@)                 
COMPILE_S_FILE = $(AS) $(asopt)   $(call winpath, $<) -o $(call winpath, $(OUT_DIR)/$@)
# linking options


LINK_O_FILES = $(LD) -Xlinker -Map=$(MAPFILE) $(ldopt) -T $(foreach LINKER_DEF, $(LINKER_DEFS), $(call winpath, $(LINKER_DEF))) $(addprefix $(call winpath, $(OUT_DIR)/), $(OUT_FILES)) $(call winpath, $(LIBS)) -o $(call winpath, $@)



# Print a delimiter line after the make header log

$(shell echo --------------------------------------------------------------------------------- 1>&2)
################################################################################
# Clean and build targets
################################################################################
.PHONY: build

build: clean
	$(MKDIR) -p $(OUT_DIR)
	@$(ECHO) Start full rebuild, output dir ready: $(realpath $(OUT_DIR))
	@$(MAKE) $(OUT_DIR)/$(SAMPLE_APP_NAME).$(EXE_EXT)

vpath %.c $(addsuffix :, $(SRC_DIRS))
vpath %.C $(addsuffix :, $(SRC_DIRS))
vpath %.s $(addsuffix :, $(SRC_DIRS))
vpath %.asm $(addsuffix :, $(SRC_DIRS))
vpath %.o $(OUT_DIR)

$(OUT_DIR)/$(SAMPLE_APP_NAME).$(EXE_EXT): $(OUT_FILES) $(LIBS) $(LINKER_DEF)
	$(shell echo Linking 1>&2)  $(call LINK_O_FILES)  $(call CAPTURE_OUTPUT)

%.o : %.c $(INCLUDE_FILES)
	$(shell echo Building Source File 1>&2) $(call COMPILE_C_FILE)  $(call CAPTURE_OUTPUT)
	
%.o : %.C $(INCLUDE_FILES)
	$(shell echo Building Source Files 1>&2) $(call COMPILE_C_FILE)  $(call CAPTURE_OUTPUT)

%.o : %.asm
	$(shell echo Processing ASM File 1>&2) $(call COMPILE_S_FILE)  $(call CAPTURE_OUTPUT)
	
%.o : %.s
	$(shell echo Processing S File 1>&2) $(call COMPILE_S_FILE)  $(call CAPTURE_OUTPUT)	


################################################################################
# Clean targets
################################################################################
.PHONY: clean
clean:
	@$(ECHO) Cleaning files inside $(realpath($(OUT_DIR)))...
	$(RM) $(OUT_DIR)/*

################################################################################
# Makefile debug targets
################################################################################
print-%: ; $(error DEBUG Info: $* is $($*) ($(value $*)) (from $(origin $*)))

